#include <filesystem>

#include "FileManager.h"
#include "interfaces/Log.h"

namespace GESA
{
    namespace File
    {
        void FileManager::onInit()
        {
            GESA_VERBOSE("FileManager initialized");
        }

        void FileManager::onDestroy()
        {
            GESA_VERBOSE("FileManager shutting down, closing " + std::to_string(_openFiles.size()) + " open files");

            //close all files
            for (std::pair<const uint64_t, OpenFile>& pair : _openFiles)
            {
                GESA_VERBOSE("Closing file: " + pair.second.path + " (handle: " + std::to_string(pair.first) + ")");
                pair.second.stream.close(); // do not call close(handle) as it produces undefined behaviour
            }
                
            _openFiles.clear();
            _mountedPath.clear();

            GESA_VERBOSE("FileManager destroyed");
        }

        void FileManager::onUpdate()
        {
            
        }

        void FileManager::mount(const std::string& dirPath)
        {
            GESA_VERBOSE("Mounting path: " + dirPath);
            _mountedPath = dirPath;
        }

        bool FileManager::resolvePath(std::string& path) const
        {
            if (path.empty())
            {
                GESA_WARNING("Empty path");
                return false;
            }

            if (isAbsolute(path))
            {
                if (path.compare(0, _mountedPath.size(), _mountedPath) == 0)
                {
                    return true;
                }
                GESA_WARNING("Path outside mounted directory: " + path);
                return false;
            }

            path = _mountedPath + "/" + path;
            return true;
        }

        bool FileManager::isAbsolute(const std::string& path) const
        {
            if (path.empty()) return false;
            if (path[0] == '/' || path[0] == '\\') return true;
            if (path.size() > 1 && path[1] == ':') return true; // C:\ windows
            return false;
        }

        FileHandle FileManager::open(const std::string& path, FileMode mode, bool forceCreate)
        {
            GESA_VERBOSE("Opening file: " + path + " (mode: " + std::to_string(static_cast<int>(mode)) + ", forceCreate: " + (forceCreate ? "true" : "false") + ")");

            //first we need to resolve the path in the mount system
            std::string resolvedPath = path;
            if (!resolvePath(resolvedPath))
            {
                GESA_WARNING("FileManager::open - Trying to access a non project dir with path " << path << " and mounted path " << _mountedPath);
                return { 0 };
            }

            //check if file is already open
            for (std::pair<const uint64_t, OpenFile>& pair : _openFiles)
            {
                if (pair.second.path == resolvedPath)
                {
                    GESA_WARNING("File already open: " + resolvedPath);
                    return { 0 }; //already open
                }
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
                {
                    GESA_ERROR("File does not exist and forceCreate is false: " + resolvedPath);
                    return { 0 }; //file does not exist and we are not forcing creation
                }

                GESA_VERBOSE("File does not exist, creating: " + resolvedPath);
                //forceCreate is true, the file will be created when opened with ios::out
            }
            else if (forceCreate && mode != FileMode::APPEND)
            {
                GESA_VERBOSE("File exists, truncating: " + resolvedPath);
                //file exists, forceCreate is true and mode is not append, truncate the file
                flags |= std::ios::trunc;
            }

            file f(resolvedPath, flags);

            if (!f.is_open())
            {
                GESA_ERROR("Failed to open file: " + resolvedPath);
                return { 0 }; //could not open the file
            }

            _nextId++;
            _openFiles[_nextId] = { resolvedPath, std::move(f), mode };

            GESA_VERBOSE("File opened successfully: " + resolvedPath + " (handle: " + std::to_string(_nextId) + ")");
            return { _nextId };
        }

        void FileManager::close(FileHandle handle)
        {
            std::unordered_map<uint64_t, OpenFile>::iterator it = _openFiles.find(handle.id);
            if (it == _openFiles.end())
            {
                GESA_WARNING("Trying to close invalid handle: " + std::to_string(handle.id));
                return;
            }

            GESA_VERBOSE("Closing file: " + it->second.path + " (handle: " + std::to_string(handle.id) + ")");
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
                GESA_ERROR("Read failed, invalid handle: " + std::to_string(handle.id));
                return result;
            }

            //check if file is opened for reading
            if (it->second.mode == FileMode::WRITE || it->second.mode == FileMode::APPEND)
            {
                result.status = FileStatus::FAILED;
                result.errorMessage = "FILE NOT OPENED FOR READING!";
                GESA_ERROR("Read failed, file not opened for reading: " + it->second.path);
                return result;
            }

            file& f = it->second.stream;

            if (!f.is_open())
            {
                result.status = FileStatus::NOT_FOUND;
                result.errorMessage = "FILE NOT OPENED, OR IT DOES NOT EXIST!";
                GESA_ERROR("Read failed, file not open: " + it->second.path);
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
                GESA_ERROR("Read error on file: " + it->second.path);
                return result;
            }

            result.status = FileStatus::SUCCESS;
            GESA_VERBOSE("Read " + std::to_string(size) + " bytes from: " + it->second.path);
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
                GESA_ERROR("Write failed, invalid handle: " + std::to_string(handle.id));
                return result;
            }

            //check if file is opened for writing
            if (it->second.mode == FileMode::READ)
            {
                result.status = FileStatus::FAILED;
                result.errorMessage = "FILE NOT OPENED FOR WRITING!";
                GESA_ERROR("Write failed, file not opened for writing: " + it->second.path);
                return result;
            }

            file& f = it->second.stream;
            f.write(reinterpret_cast<const char*>(data.data()), data.size());

            if (!f.good())
            {
                result.status = FileStatus::FAILED;
                result.errorMessage = "FILE WRITE ERROR!";
                GESA_ERROR("Write error on file: " + it->second.path);
                return result;
            }

            result.bytesWritten = data.size();
            result.status = FileStatus::SUCCESS;

            GESA_VERBOSE("Wrote " + std::to_string(data.size()) + " bytes to: " + it->second.path);
            return result;
        }

        bool FileManager::rename(const std::string& oldPath, const std::string& newPath)
        {
            std::string resolvedOld = oldPath;
            if (!resolvePath(resolvedOld)) return false;

            std::string resolvedNew = newPath;
            if (!resolvePath(resolvedNew)) return false;

            std::filesystem::rename(resolvedOld, resolvedNew);
            return true;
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