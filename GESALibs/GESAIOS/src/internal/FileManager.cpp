#include "FileManager.h"

namespace GESA
{
    namespace File
    {
        void FileManager::onInit()
        {
        
        }

        void FileManager::onDestroy()
        {
            //close all files
            for (std::pair<const uint64_t, OpenFile>& pair : _openFiles)
            {
                pair.second.stream.close(); // do not call close(handle) as it produces undefined behaviour
            }
                
            _openFiles.clear();
            _mountedPaths.clear();
        }

        void FileManager::onUpdate(float dt)
        {
            
        }

        void FileManager::mount(const std::string& alias, const std::string& realPath)
        {
            _mountedPaths[alias] = realPath;
        }

        void FileManager::unmount(const std::string& alias)
        {
            _mountedPaths.erase(alias);
        }

        void FileManager::resolvePath(std::string& path) const
        {
            for (const std::pair<const std::string, std::string>& pair : _mountedPaths)
            {
                // Searchs "alias://"
                std::string prefix = pair.first + "://";

                if (path.compare(0, prefix.size(), prefix) == 0)
                {
                    path = pair.second + "/" + path.substr(prefix.size());
                    return;
                }
            }
        }

        /// <summary>
        /// Opens a file with the specified mode. If forceCreate is true, creates the file if it doesn't exist
        /// and truncates it if it exists (except in APPEND mode). If forceCreate is false, fails if the file doesn't exist.
        /// Returns a FileHandle with id 0 if the file could not be opened or is already open.
        /// </summary>
        FileHandle FileManager::open(const std::string& path, FileMode mode, bool forceCreate)
        {
            //first we need to resolve the path in the mount system
            std::string resolvedPath = path;
            resolvePath(resolvedPath);

            //check if file is already open
            for (std::pair<const uint64_t, OpenFile>& pair : _openFiles)
            {
                if (pair.second.path == resolvedPath)
                    return { 0 }; //already open
            }

            std::ios::openmode flags = std::ios::binary;
            switch (mode)
            {
                case FileMode::READ:
                    flags |= std::ios::in;
                    break;
                case FileMode::WRITE:
                    flags |= std::ios::out;
                    break;
                case FileMode::READ_WRITE:
                    flags |= std::ios::in | std::ios::out;
                    break;
                case FileMode::APPEND:
                    flags |= std::ios::out | std::ios::app;
                    break;
            }

            //if the file does not exist
            if (!exists(resolvedPath))
            {
                if (!forceCreate)
                    return { 0 }; //file does not exist and we are not forcing creation

                //forceCreate is true, the file will be created when opened with ios::out
            }
            else if (forceCreate && mode != FileMode::APPEND)
            {
                //file exists, forceCreate is true and mode is not append, truncate the file
                flags |= std::ios::trunc;
            }

            file f(resolvedPath, flags);

            if (!f.is_open()) return { 0 }; //could not open the file

            _nextId++;
            _openFiles[_nextId] = { resolvedPath, std::move(f), mode };
            return { _nextId };
        }

        void FileManager::close(FileHandle handle)
        {
            std::unordered_map<uint64_t, OpenFile>::iterator it = _openFiles.find(handle.id);
            if (it == _openFiles.end()) return;

            it->second.stream.close();
            _openFiles.erase(it);
        }

        FileReadResult FileManager::read(FileHandle handle)
        {
            std::unordered_map<uint64_t, OpenFile>::iterator it = _openFiles.find(handle.id);
            
            FileReadResult result;
            result.status = FileStatus::NOT_STARTED;

            if (it == _openFiles.end())
            {
                result.status = FileStatus::NOT_FOUND;
                result.errorMessage = "FILE NOT OPENED, OR IT DOES NOT EXIST!";
                return result;
            }

            //check if file is opened for reading
            if (it->second.mode == FileMode::WRITE || it->second.mode == FileMode::APPEND)
            {
                result.status = FileStatus::FAILED;
                result.errorMessage = "FILE NOT OPENED FOR READING!";
                return result;
            }

            file& f = it->second.stream;

            if (!f.is_open())
            {
                result.status = FileStatus::NOT_FOUND;
                result.errorMessage = "FILE NOT OPENED, OR IT DOES NOT EXIST!";
                return result;
            }

            //seek size
            f.seekg(0, std::ios::end);
            size_t size = f.tellg();

            f.seekg(0, std::ios::beg);

            result.data.resize(size);
            f.read(reinterpret_cast<char*>(result.data.data()), size);

            if (!f.good())
            {
                result.status = FileStatus::FAILED;
                result.errorMessage = "FILE READ ERROR!";
                return result;
            }

            result.status = FileStatus::SUCCESS;
            return result;
        }

        FileWriteResult FileManager::write(FileHandle handle, const std::vector<uint8_t>& data)
        {
            std::unordered_map<uint64_t, OpenFile>::iterator it = _openFiles.find(handle.id);
            
            FileWriteResult result;
            result.status = FileStatus::NOT_STARTED;
            result.bytesWritten = 0;

            if (it == _openFiles.end())
            {
                result.status = FileStatus::NOT_FOUND;
                result.errorMessage = "FILE NOT OPENED, OR IT DOES NOT EXIST!";
                return result;
            }

            //check if file is opened for writing
            if (it->second.mode == FileMode::READ)
            {
                result.status = FileStatus::FAILED;
                result.errorMessage = "FILE NOT OPENED FOR WRITING!";
                return result;
            }

            file& f = it->second.stream;
            f.write(reinterpret_cast<const char*>(data.data()), data.size());

            if (!f.good())
            {
                result.status = FileStatus::FAILED;
                result.errorMessage = "FILE WRITE ERROR!";
                return result;
            }

            result.bytesWritten = data.size();
            result.status = FileStatus::SUCCESS;

            return result;
        }

        bool FileManager::exists(const std::string& path) const
        {
            std::string resolved = path;
            resolvePath(resolved);

            std::ifstream file(resolved);
            return file.good();
        }
    }
}