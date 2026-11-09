#include <filesystem>
#include <fstream>
#include <stb_image.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <imgui_internal.h>
#include "imgui_impl_opengl3_loader.h"

#include "Panels/FileExplorerPanel.h"
#include "Editor/EditorState.h"
#include "Editor/EditorEvents.h"
#include "interfaces/Log.h"

namespace GESA
{
    namespace Editor
    {
        //Register of basic know editor file extensions
        static void openWithSystemEditor(const std::string& path)
        {
            #ifdef _WIN32
                system(("start \"\" \"" + path + "\"").c_str());
            #elif __APPLE__
                system(("open \"" + path + "\" &").c_str());
            #elif __linux__
                system(("xdg-open \"" + path + "\" &").c_str());
            #endif
        }

        REGISTER_EDITOR_FILE_OPEN_FUNCTION(scene, ".scene", [](const std::string& path) {
            Event::EventBus::publish<SceneOpenedEvent>({path});
        })

        static unsigned int loadTexture(const std::string& path)
        {
            int width, height, channels;
            unsigned char* pixels = stbi_load(path.c_str(), &width, &height, &channels, 4);
            if (!pixels)
            {
                return 0;
            }

            unsigned int textureId;
            glGenTextures(1, &textureId);
            glBindTexture(GL_TEXTURE_2D, textureId);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
            stbi_image_free(pixels);

            return textureId;
        }

        static unsigned int _fileIconTexture = 0;
        static unsigned int _folderIconTexture = 0;

        FileExplorerPanel::FileExplorerPanel()
        {

        }

        void FileExplorerPanel::onInit()
        {
            std::string editorPath = EditorState::getEnginePath() + "/GESAEditor";
            _fileIconTexture = loadTexture(editorPath + "/resources/images/fileIcon.png");
            _folderIconTexture = loadTexture(editorPath + "/resources/images/folderIcon.png");

            _state.actualFolder = EditorState::getOpenedProject()->getProjectFolder();
            refreshFolder();

            _fileDoubleClickedSId = GESA::Event::EventBus::subscribe<FileDoubleClickedEvent>([this](const FileDoubleClickedEvent& event)
            {
                if (std::filesystem::is_directory(event.filePath))
                {
                    _state.actualFolder = event.filePath;
                    refreshFolder();
                }
                else
                {
                    //call the function if present
                    std::unordered_map<std::string, FileOpenedFunction>& registry = getFileOpenedFunctionRegistry();
                    std::string extension = std::filesystem::path(event.filePath).extension().string();
                    if (registry.find(extension) == registry.end())
                    {
                        GESA_WARNING("FileExplorerPanel::onInit - Extension unknown, opening in default mode");
                        openWithSystemEditor(event.filePath);
                        return;
                    }

                    registry[extension](event.filePath);
                }
            });

            _fileRenamedSId = GESA::Event::EventBus::subscribe<FileRenamedEvent>([this](const FileRenamedEvent& event)
            {
                std::filesystem::path oldPath(event.path);
                std::filesystem::path newPath = oldPath.parent_path() / event.newName;
                std::filesystem::rename(oldPath, newPath);
                GESA_LOG("Renamed: " << event.path << " -> " << newPath.string());
                refreshFolder();
                EditorState::getOpenedProject()->parseProjectFiles();
                EditorState::getOpenedProject()->regenerateProjectFiles();
            });

            _fileDeletedSId = GESA::Event::EventBus::subscribe<FileDeletedEvent>([this](const FileDeletedEvent& event)
            {
                std::filesystem::remove_all(event.filePath);
                GESA_LOG("Deleted: " << event.filePath);
                refreshFolder();
                EditorState::getOpenedProject()->parseProjectFiles();
                EditorState::getOpenedProject()->regenerateProjectFiles();
            });

            _fileSelectedSId = GESA::Event::EventBus::subscribe<FileSelectedEvent>([this](const FileSelectedEvent& event)
            {
                GESA_LOG("Selected: " << event.filePath);
            });

            _createFolderSId = GESA::Event::EventBus::subscribe<CreateFolderEvent>([this](const CreateFolderEvent& event)
            {
                _creatingFolder = true;
                _showCreateModal = true;
                memset(_createNameBuffer, 0, sizeof(_createNameBuffer));
            });

            _createSceneSId = GESA::Event::EventBus::subscribe<CreateSceneEvent>([this](const CreateSceneEvent& event)
            {
                _creatingFolder = false;
                _showCreateModal = true;
                memset(_createNameBuffer, 0, sizeof(_createNameBuffer));
            });

            _refreshSId = GESA::Event::EventBus::subscribe<RefreshExplorerEvent>([this](const RefreshExplorerEvent& event)
            {
                refreshFolder();
            });

            _showInExplorerSId = GESA::Event::EventBus::subscribe<ShowInExplorerEvent>([this](const ShowInExplorerEvent& event)
            {
                #ifdef _WIN32
                    system(("explorer \"" + _state.actualFolder + "\"").c_str());
                #elif __APPLE__
                    system(("open \"" + _state.actualFolder + "\"").c_str());
                #elif __linux__
                    system(("xdg-open \"" + _state.actualFolder + "\" &").c_str());
                #endif
            });

            _copyPathSId = GESA::Event::EventBus::subscribe<CopyPathEvent>([this](const CopyPathEvent& event)
            {
                ImGui::SetClipboardText(_state.actualFolder.c_str());
            });

            //init menu
            _optionsMenu.onInit();

        }

        void FileExplorerPanel::onDraw()
        {
            ImGui::Begin("File Explorer");

            if (_state.actualFolder != EditorState::getOpenedProject()->getProjectFolder())
            {
                if (ImGui::Button("<- Back"))
                {
                    std::filesystem::path parent = std::filesystem::path(_state.actualFolder).parent_path();
                    _state.actualFolder = parent.string();
                    refreshFolder();
                }
            }

            ImGui::Separator();

            float panelWidth = ImGui::GetContentRegionAvail().x;
            int columns = (int)(panelWidth / 90.0f);
            if (columns < 1) columns = 1;

            ImGui::Columns(columns, nullptr, false);

            for (int i = 0; i < _state.buttons.size(); ++i)
            {
                _state.buttons[i].onDraw();
                ImGui::NextColumn();
            }

            ImGui::Columns(1);

            if (ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Right))
            {
                ImGui::OpenPopup("FileOptionsMenu");
            }

            _optionsMenu.onDraw();

            // Create modal
            if (_showCreateModal)
            {
                ImGui::OpenPopup("CreatePopup");
                _showCreateModal = false;
            }

            if (ImGui::BeginPopupModal("CreatePopup", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
            {
                ImGui::Text(_creatingFolder ? "Folder name:" : "File name:");
                ImGui::InputText("##createName", _createNameBuffer, sizeof(_createNameBuffer));

                if (ImGui::Button("OK") && strlen(_createNameBuffer) > 0)
                {
                    if (_creatingFolder)
                    {
                        std::string newPath = _state.actualFolder + "/" + _createNameBuffer;
                        std::filesystem::create_directory(newPath);
                        GESA_LOG("Created folder: " << newPath);
                    }
                    else
                    {
                        std::string newPath = _state.actualFolder + "/" + _createNameBuffer + ".scene";
                        nlohmann::json emptyScene;
                        emptyScene["name"] = _createNameBuffer;
                        emptyScene["gameObjects"] = nlohmann::json::array();
                        std::ofstream file(newPath);
                        file << emptyScene.dump(4);
                        file.close();
                        GESA_LOG("Created scene: " << newPath);
                    }

                    refreshFolder();
                    EditorState::getOpenedProject()->parseProjectFiles();
                    EditorState::getOpenedProject()->regenerateProjectFiles();
                    ImGui::CloseCurrentPopup();
                }

                ImGui::SameLine();

                if (ImGui::Button("Cancel"))
                {
                    ImGui::CloseCurrentPopup();
                }

                ImGui::EndPopup();
            }

            ImGui::End();
        }

        void FileExplorerPanel::onDestroy()
        {
            if (_fileIconTexture != 0) glDeleteTextures(1, &_fileIconTexture);
            if (_folderIconTexture != 0) glDeleteTextures(1, &_folderIconTexture);

            GESA::Event::EventBus::unsubscribe<FileSelectedEvent>(_fileSelectedSId);            
            GESA::Event::EventBus::unsubscribe<FileRenamedEvent>(_fileRenamedSId);            
            GESA::Event::EventBus::unsubscribe<FileDoubleClickedEvent>(_fileDoubleClickedSId);          
            GESA::Event::EventBus::unsubscribe<FileDeletedEvent>(_fileDeletedSId);
            GESA::Event::EventBus::unsubscribe<CreateFolderEvent>(_createFolderSId);
            GESA::Event::EventBus::unsubscribe<CreateSceneEvent>(_createSceneSId);
            GESA::Event::EventBus::unsubscribe<RefreshExplorerEvent>(_refreshSId);
            GESA::Event::EventBus::unsubscribe<ShowInExplorerEvent>(_showInExplorerSId);
            GESA::Event::EventBus::unsubscribe<CopyPathEvent>(_copyPathSId);
        }

        void FileExplorerPanel::refreshFolder()
        {
            _state.buttons.clear();

            std::vector<std::filesystem::directory_entry> entries;
            for (std::filesystem::directory_iterator it(_state.actualFolder); it != std::filesystem::directory_iterator(); ++it)
            {
                entries.push_back(*it);
            }

            _state.buttons.reserve(entries.size()); 

            for (int i = 0; i < entries.size(); ++i)
            {
                std::string path = entries[i].path().string();
                bool isDirectory = entries[i].is_directory();
                unsigned int icon = isDirectory ? _folderIconTexture : _fileIconTexture;
                _state.buttons.push_back(FileExplorerButton(path, icon));
            }
        }

        std::unordered_map<std::string, FileExplorerPanel::FileOpenedFunction>& FileExplorerPanel::getFileOpenedFunctionRegistry()
		{
			static std::unordered_map<std::string, FileExplorerPanel::FileOpenedFunction> functionRegistry;
			return functionRegistry;
		}

		void FileExplorerPanel::registerFileOpenFunction(const std::string& extension, FileOpenedFunction function)
		{
			std::unordered_map<std::string, FileExplorerPanel::FileOpenedFunction>& registry = getFileOpenedFunctionRegistry();

			if (registry.find(extension) != registry.end())
			{
                GESA_WARNING("FileExplorerPanel::registerFileOpenFunction - Trying to add a function for an already existing pair of extension-function");
			}

			registry[extension] = function;
		}
    }
}