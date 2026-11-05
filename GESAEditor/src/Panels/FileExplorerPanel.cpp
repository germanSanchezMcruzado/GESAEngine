#include <filesystem>
#include <stb_image.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <imgui_internal.h>
#include "imgui_impl_opengl3_loader.h"

#include "Panels/FileExplorerPanel.h"
#include "Editor/EditorState.h"
#include "Editor/EditorEvents.h"
#include "interfaces/EventBus.h"
#include "interfaces/Log.h"

namespace GESA
{
    namespace Editor
    {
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

        FileExplorerPanel::FileExplorerPanel() : EditorPanel("FileExplorerPanel")
        {

        }

        void FileExplorerPanel::onInit()
        {
            std::string editorPath = EditorState::getEnginePath() + "/GESAEditor";
            _fileIconTexture = loadTexture(editorPath + "/resources/images/fileIcon.png");
            _folderIconTexture = loadTexture(editorPath + "/resources/images/folderIcon.png");

            _state.actualFolder = EditorState::getOpenedProject()->getProjectFolder();
            refreshFolder();

            GESA::Event::EventBus::subscribe<FileDoubleClickedEvent>([this](const FileDoubleClickedEvent& event)
            {
                if (std::filesystem::is_directory(event.filePath))
                {
                    _state.actualFolder = event.filePath;
                    refreshFolder();
                }
            });

            GESA::Event::EventBus::subscribe<FileRenamedEvent>([this](const FileRenamedEvent& event)
                {
                    GESA_LOG("Renamed file" << event.path);
                }
            );

            GESA::Event::EventBus::subscribe<FileDeletedEvent>([this](const FileDeletedEvent& event)
                {
                    GESA_LOG("Deleted file" << event.filePath);
                }
            );

            GESA::Event::EventBus::subscribe<FileSelectedEvent>([this](const FileSelectedEvent& event)
                {
                    GESA_LOG("Selected file" << event.filePath);
                }
            );

        }

        void FileExplorerPanel::onDraw()
        {
            ImGui::Begin("File Explorer");

            std::string rootFolder = EditorState::getOpenedProject()->getProjectFolder() + "/data";
            if (_state.actualFolder != rootFolder)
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

            ImGui::End();
        }

        void FileExplorerPanel::onDestroy()
        {
            if (_fileIconTexture != 0) glDeleteTextures(1, &_fileIconTexture);
            if (_folderIconTexture != 0) glDeleteTextures(1, &_folderIconTexture);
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
    }
}