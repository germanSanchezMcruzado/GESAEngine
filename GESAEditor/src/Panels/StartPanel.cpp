#include "Panels/StartPanel.h"
#include "EditorApp.h"
#include "EditorEvents.h"
#include "tinyfiledialogs.h"

#include <interfaces/EventBus.h>

#include <imgui.h>

namespace GESA
{
	namespace Editor
	{
		StartPanel::StartPanel() 
		{

		}

		void StartPanel::onInit()
		{

		}

		void StartPanel::onDraw()
		{
			ImGuiViewport* viewport = ImGui::GetMainViewport();
			ImVec2 viewportSize = viewport->Size;

			ImGui::SetNextWindowPos(viewport->Pos);
			ImGui::SetNextWindowSize(viewportSize);

			ImGuiWindowFlags flags = ImGuiWindowFlags_NoResize
				| ImGuiWindowFlags_NoMove
				| ImGuiWindowFlags_NoCollapse
				| ImGuiWindowFlags_NoTitleBar
				| ImGuiWindowFlags_NoDocking
				| ImGuiWindowFlags_NoBringToFrontOnFocus;

			ImGui::Begin("##StartPanel", nullptr, flags);

			float titleScale = viewportSize.x / 1280.0f;
			if (titleScale < 0.8f) titleScale = 0.8f;
			if (titleScale > 2.0f) titleScale = 2.0f;

			float buttonWidth = viewportSize.x * 0.15f;
			if (buttonWidth < 160.0f) buttonWidth = 160.0f;
			if (buttonWidth > 300.0f) buttonWidth = 300.0f;

			float buttonHeight = viewportSize.y * 0.05f;
			if (buttonHeight < 36.0f) buttonHeight = 36.0f;
			if (buttonHeight > 50.0f) buttonHeight = 50.0f;

			float spacing = ImGui::GetStyle().ItemSpacing.y;
			float titleHeight = ImGui::GetFontSize() * titleScale;
			float blockHeight = titleHeight + spacing * 6.0f + buttonHeight * 3.0f;
			float startY = (viewportSize.y - blockHeight) * 0.5f;

			ImGui::SetCursorPosY(startY);

			const char* title = "Welcome to GESA Editor";
			ImVec2 titleSize = ImGui::CalcTextSize(title);
			titleSize.x *= titleScale;

			ImGui::SetCursorPosX((viewportSize.x - titleSize.x) * 0.5f);
			ImGui::SetWindowFontScale(titleScale);
			ImGui::TextColored(ImVec4(0.85f, 0.85f, 0.85f, 1.0f), "%s", title);
			ImGui::SetWindowFontScale(1.0f);

			ImGui::Spacing();
			ImGui::Spacing();
			ImGui::Spacing();

			float buttonX = (viewportSize.x - buttonWidth) * 0.5f;

			ImGui::SetCursorPosX(buttonX);
			if (ImGui::Button("Open Project", ImVec2(buttonWidth, buttonHeight)))
			{
				onOpenProject();
			}

			ImGui::Spacing();

			ImGui::SetCursorPosX(buttonX);
			if (ImGui::Button("Create Project", ImVec2(buttonWidth, buttonHeight)))
			{
				onCreateProject();
			}

			ImGui::Spacing();

			ImGui::SetCursorPosX(buttonX);
			if (ImGui::Button("Exit", ImVec2(buttonWidth, buttonHeight)))
			{
				onExit();
			}

			ImGui::End();
		}

		void StartPanel::onDestroy()
		{

		}

		void StartPanel::onOpenProject()
		{
			char const* filterPatterns[1] = { "*.gesa" };
			char* selectedPath = tinyfd_openFileDialog("Open Project", "", 1, filterPatterns, "GESA Project (*.gesa)", 0);

			if (selectedPath)
			{
				GESA::Editor::Event::ProjectOpenedEvent event;
				event.gesaFilePath = std::string(selectedPath);
				GESA::Event::EventBus::publish(event);
			}
		}

		void StartPanel::onCreateProject()
		{
			char* selectedFolder = tinyfd_selectFolderDialog("Select Project Folder", "");

			if (selectedFolder)
			{
				char const* name = tinyfd_inputBox("Project Name", "Enter the project name:", "NewProject");

				if (name)
				{
					GESA::Editor::Event::ProjectCreatedEvent event;
					event.folderPath = std::string(selectedFolder);
					event.projectName = std::string(name);
					GESA::Event::EventBus::publish(event);
				}
			}
		}

		void StartPanel::onExit()
		{
			GESA::Editor::Event::ProjectExitEvent event;
			GESA::Event::EventBus::publish(event);
		}
	}
}
