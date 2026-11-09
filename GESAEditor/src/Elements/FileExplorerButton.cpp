#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <imgui_internal.h>

#include <filesystem>

#include "Elements/FileExplorerButton.h"
#include "interfaces/EventBus.h"
#include "Editor/EditorEvents.h"
namespace GESA
{
	namespace Editor
	{
		FileExplorerButton::FileExplorerButton(const std::string& filePath, unsigned int textureId)
		{
			_path = filePath;
			_textureId = textureId;
            _name = std::filesystem::path(filePath).filename().string();
		}

		void FileExplorerButton::onInit()
		{

		}

        void FileExplorerButton::onDraw()
        {
            ImGui::PushID(_path.c_str());

            ImGui::ImageButton("##fileButton", (ImTextureID)(intptr_t)_textureId, ImVec2(96, 96));

            if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
            {
                GESA::Event::EventBus::publish<FileDoubleClickedEvent>({_path});
            }
            else if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
            {
                GESA::Event::EventBus::publish<FileSelectedEvent>({_path});
            }

            if (ImGui::IsItemHovered() && ImGui::IsKeyPressed(ImGuiKey_Delete))
            {
                GESA::Event::EventBus::publish<FileDeletedEvent>({_path});
            }

            if (ImGui::IsItemClicked(ImGuiMouseButton_Right))
            {
                ImGui::OpenPopup("FileContextMenu");
            }

            if (ImGui::BeginPopup("FileContextMenu"))
            {
                if (ImGui::MenuItem("Delete"))
                {
                    GESA::Event::EventBus::publish<FileDeletedEvent>({_path});
                }

                if (ImGui::MenuItem("Rename"))
                {
                    _renaming = true;
                    strncpy(_renameBuffer, _name.c_str(), sizeof(_renameBuffer));
                }

                ImGui::EndPopup();
            }

            if (_renaming)
            {
                ImGui::OpenPopup("RenamePopup");
            }

            if (ImGui::BeginPopupModal("RenamePopup", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
            {
                ImGui::InputText("##rename", _renameBuffer, sizeof(_renameBuffer));
                ImGui::SameLine();
                if (ImGui::Button("OK"))
                {
                    GESA::Event::EventBus::publish<FileRenamedEvent>({_path, std::string(_renameBuffer)});
                    _renaming = false;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel"))
                {
                    _renaming = false;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }

            ImGui::TextWrapped("%s", _name.c_str());

            ImGui::PopID();
        }

		void FileExplorerButton::onDestroy()
		{

		}
	}
}