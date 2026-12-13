#pragma once
#include <unordered_map>
#include <vector>
#include <fstream>

#include "interfaces/IFile.h"

namespace GESA
{
    class Engine;

    namespace File
    {
        using file = std::fstream;

        /// <summary>
        /// Class that handles the file loading and writing, also async.
        /// Has mounted path to substitute the paths with the expressions
        /// </summary>
        class FileManager : public IFileSystem
        {
            public:

                void onInit() override; //sets up the system
                void onUpdate() override; // update internal state each frame
                void onDestroy() override; // release resources 

                void mount(const std::string& dirPath) override;

                FileHandle open(const std::string& path, FileMode mode = FileMode::READ, bool forceCreate = false) override;
                void close(FileHandle handle) override;

                FileReadResult read(FileHandle handle) override;
                FileWriteResult write(FileHandle handle, const std::vector<uint8_t>& data) override;
                bool exists(const std::string& path) const override;
                bool rename(const std::string& oldPath, const std::string& newPath ) override;
                bool move(const std::string& oldPath, const std::string& newPath) override;
                bool remove(const std::string& path) override;
                bool isLocalPath(const std::string& path) const override;

                const std::string& getMountedPath() const override;

                bool isDir(const std::string& path) const override;
                std::vector<std::string> getDirectoryFiles(const std::string& dir, bool recursive = true) const override;
                void iterateDir(const std::string& dir, std::function<void(const std::string&)> callback, bool recursive = true) const override;

                std::string getFileExtension(const std::string& path) const override;

            private:

                friend class GESA::Engine;
                
                bool isAbsolute(const std::string& path) const;
                bool toRelative(const std::string& absolutePath, std::string& outRelative) const;

                FileManager() = default;
                ~FileManager() = default;
                FileManager(const FileManager&) = delete;
                FileManager& operator=(const FileManager&) = delete;

                struct OpenFile
                {
                    std::string path;
                    file stream;
                    FileMode mode;
                };

                bool resolvePath(std::string& path) const;

                uint64_t _nextId = 0;

                std::string _mountedPath;
                std::unordered_map<uint64_t, OpenFile> _openFiles;
        };
    }
}