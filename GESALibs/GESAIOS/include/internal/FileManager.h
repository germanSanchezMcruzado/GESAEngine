#pragma once
#include <unordered_map>
#include <vector>
#include <fstream>

#include "interfaces/IFile.h"

namespace GESA
{
    class Engine;
	namespace Editor { class EditorRuntime; }

    namespace File
    {
        using file = std::fstream;

        /// <summary>
        /// Class that handles the file loading and writing, also async.
        /// Has mounted paths to substitute the paths with the expressions
        /// //paths aliases MUST follow ALIAS_NAME://
        /// </summary>
        class FileManager : public IFileSystem
        {
            public:

                void onInit() override;       //sets up the system
                void onUpdate() override; // update internal state each frame
                void onDestroy() override;    // release resources 

                void mount(const std::string& alias, const std::string& realPath) override;
                void unmount(const std::string& alias) override;

                FileHandle open(const std::string& path, FileMode mode = FileMode::READ, bool forceCreate = false) override;
                void close(FileHandle handle) override;

                FileReadResult read(FileHandle handle) override;
                FileWriteResult write(FileHandle handle, const std::vector<uint8_t>& data) override;
                bool exists(const std::string& path) const override;

            private:

                friend class GESA::Engine;
				friend class GESA::Editor::EditorRuntime;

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

                void resolvePath(std::string& path) const;

                uint64_t _nextId = 0;

                std::unordered_map<std::string, std::string> _mountedPaths;
                std::unordered_map<uint64_t, OpenFile> _openFiles;
        };
    }
}