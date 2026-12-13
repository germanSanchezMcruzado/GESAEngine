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

        bool FileManager::toRelative(const std::string& absolutePath, std::string& outRelative) const
        {
            std::filesystem::path abs(absolutePath);
            std::filesystem::path mount(_mountedPath);

            std::filesystem::path rel = abs.lexically_relative(mount);

            //if its empty or goes back
            if (rel.empty() || rel.generic_string().rfind("..", 0) == 0)
            {
                GESA_WARNING("FileManager::toRelative - path outside mount: " + absolutePath);
                return false;
            }

            outRelative = rel.generic_string(); // forward slashes
            return true;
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

        bool FileManager::move(const std::string& oldPath, const std::string& newPath)
        {
            GESA_VERBOSE("Moving file: " + oldPath + " -> " + newPath);

            std::string resolvedOld = oldPath;
            if (!resolvePath(resolvedOld))
            {
                GESA_WARNING("Move failed, invalid source path: " + oldPath);
                return false;
            }

            std::string resolvedNew = newPath;
            if (!resolvePath(resolvedNew))
            {
                GESA_WARNING("Move failed, invalid destination path: " + newPath);
                return false;
            }

            // verify the file exists
            if (!exists(oldPath))
            {
                GESA_ERROR("Move failed, source file does not exist: " + resolvedOld);
                return false;
            }

            // verify dest does not exist
            if (exists(newPath))
            {
                GESA_ERROR("Move failed, destination already exists: " + resolvedNew);
                return false;
            }

            // close file if opened
            for (std::pair<const uint64_t, OpenFile>& pair : _openFiles)
            {
                if (pair.second.path == resolvedOld)
                {
                    GESA_ERROR("Move failed, file is currently open: " + resolvedOld);
                    return false;
                }
            }

            // create all the dirs
            std::filesystem::path destPath(resolvedNew);
            if (destPath.has_parent_path())
            {
                std::error_code ec;
                std::filesystem::create_directories(destPath.parent_path(), ec);
                if (ec)
                {
                    GESA_ERROR("Move failed, could not create destination directory: " + ec.message());
                    return false;
                }
            }

            // move the file
            std::error_code ec;
            std::filesystem::rename(resolvedOld, resolvedNew, ec);

            if (ec)
            {
                GESA_WARNING("Rename failed, trying copy+remove: " + ec.message());

                std::filesystem::copy_file(resolvedOld, resolvedNew, std::filesystem::copy_options::overwrite_existing, ec);
                if (ec)
                {
                    GESA_ERROR("Move failed during copy: " + ec.message());
                    return false;
                }

                std::filesystem::remove(resolvedOld, ec);
                if (ec)
                {
                    GESA_ERROR("Move succeeded copy but failed to remove original: " + ec.message());
                    return false;
                }
            }

            GESA_VERBOSE("File moved successfully: " + resolvedOld + " -> " + resolvedNew);
            return true;
        }

        bool FileManager::exists(const std::string& path) const
        {
            std::string resolved = path;
            resolvePath(resolved);

            std::ifstream file(resolved);
            return file.good();
        }

        bool FileManager::remove(const std::string& path)
        {
            GESA_VERBOSE("Removing file: " + path);

            std::string resolvedPath = path;
            if (!resolvePath(resolvedPath))
            {
                GESA_WARNING("Remove failed, invalid path: " + path);
                return false;
            }

            // verify it exists
            if (!exists(path))
            {
                GESA_ERROR("Remove failed, file does not exist: " + resolvedPath);
                return false;
            }

            //check is not opened
            for (std::pair<const uint64_t, OpenFile>& pair : _openFiles)
            {
                if (pair.second.path == resolvedPath)
                {
                    GESA_ERROR("Remove failed, file is currently open: " + resolvedPath);
                    return false;
                }
            }

            std::error_code ec;

            //if its a dir recurse
            if (std::filesystem::is_directory(resolvedPath, ec))
            {
                for (const std::filesystem::directory_entry& entry : std::filesystem::recursive_directory_iterator(resolvedPath, ec))
                {
                    if (ec)
                    {
                        GESA_ERROR("Remove failed while iterating directory: " + ec.message());
                        return false;
                    }

                    std::string entryPath = entry.path().string();
                    for (std::pair<const uint64_t, OpenFile>& pair : _openFiles)
                    {
                        if (pair.second.path == entryPath)
                        {
                            GESA_ERROR("Remove failed, file inside directory is currently open: " + entryPath);
                            return false;
                        }
                    }
                }

                std::uintmax_t removedCount = std::filesystem::remove_all(resolvedPath, ec);
                if (ec)
                {
                    GESA_ERROR("Remove failed on directory: " + ec.message());
                    return false;
                }

                GESA_VERBOSE("Directory removed successfully: " + resolvedPath + " (" + std::to_string(removedCount) + " entries)");
            }
            else
            {
                if (!std::filesystem::remove(resolvedPath, ec) || ec)
                {
                    GESA_ERROR("Remove failed on file: " + (ec ? ec.message() : std::string("unknown error")));
                    return false;
                }

                GESA_VERBOSE("File removed successfully: " + resolvedPath);
            }

            return true;
        }

        bool FileManager::isLocalPath(const std::string& path) const
        {
            return !isAbsolute(path);
        }

        const std::string& FileManager::getMountedPath() const
        {
	        return _mountedPath;
        }

        bool FileManager::isDir(const std::string& path) const
        {
            std::string resolved = path;

            if (!resolvePath(resolved))
            {
                return false;
            }

            std::error_code ec;
            return std::filesystem::is_directory(resolved, ec);
        }

        void FileManager::iterateDir(const std::string& dir, std::function<void(const std::string&)> callback, bool recursive) const
        {
            std::string resolved = dir;
            if (!resolvePath(resolved))
            {
                GESA_WARNING("FileManager::iterateDir - invalid dir: " + dir);
                return;
            }

            std::error_code ec;
            if (!std::filesystem::is_directory(resolved, ec))
            {
                GESA_WARNING("FileManager::iterateDir - not a directory: " + resolved);
                return;
            }

            if (recursive)
            {
                for (const std::filesystem::directory_entry& entry : std::filesystem::recursive_directory_iterator(resolved, ec))
                {
                    if (ec)
                    {
                        GESA_ERROR("FileManager::iterateDir - iteration error: " + ec.message());
                        return;
                    }

                    if (!entry.is_regular_file()) continue;

                    std::string rel;
                    if (toRelative(entry.path().string(), rel)) callback(rel);
                }
            }
            else
            {
                for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator(resolved, ec))
                {
                    if (ec)
                    {
                        GESA_ERROR("FileManager::iterateDir - iteration error: " + ec.message());
                        return;
                    }

                    if (!entry.is_regular_file()) continue;

                    std::string rel;
                    if (toRelative(entry.path().string(), rel)) callback(rel);
                }
            }
        }

        std::vector<std::string> FileManager::getDirectoryFiles(const std::string& dir, bool recursive) const
        {
            std::vector<std::string> files;
            iterateDir(dir, [&files](const std::string& p) { files.push_back(p); }, recursive);
            return files;
        }

        std::string FileManager::getFileExtension(const std::string& path) const
        {
            std::string resolved = path;

            if (!resolvePath(resolved))
            {
                return "";
            }

            if (isDir(path))
            {
                return "";
            }

            return std::filesystem::path(resolved).extension().string();
        }

    }
}