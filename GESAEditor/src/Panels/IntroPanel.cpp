#include <imgui.h>

#include "tinyfiledialogs.h"

#include "Panels/IntroPanel.h"
#include "Editor/EditorEvents.h"
#include "interfaces/EventBus.h"

namespace GESA
{
	namespace Editor
	{
		IntroPanel::IntroPanel() : EditorPanel("IntroPanel")
		{

		}

		void IntroPanel::onInit()
		{

		}

		void IntroPanel::onDraw()
		{
			ImGui::SetNextWindowPos(ImVec2(0, 0));
			ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
			ImGui::Begin(_name.c_str(), nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoDocking);

			ImVec2 windowSize = ImGui::GetWindowSize();

			// Title
			ImGui::SetWindowFontScale(2.0f);
			const char* title = "Welcome to GESA Editor";
			ImVec2 titleSize = ImGui::CalcTextSize(title);
			ImGui::SetCursorPos(ImVec2((windowSize.x - titleSize.x) / 2, windowSize.y * 0.25f));
			ImGui::Text(title);
			ImGui::SetWindowFontScale(1.0f);

			// Buttons
			ImVec2 buttonSize = ImVec2(windowSize.x / 3, windowSize.y / 12);
			float centerX = (windowSize.x - buttonSize.x) / 2;
			float gap = buttonSize.y * 0.5f;

			ImGui::SetCursorPos(ImVec2(centerX, windowSize.y * 0.45f));
			if (ImGui::Button("Create Project", buttonSize))
			{
				const char* folder = tinyfd_selectFolderDialog("Choose project folder", "");
				if (folder)
				{
					const char* name = tinyfd_inputBox("Project Name", "Enter project name:", "NewProject");
					if (name)
					{
						CreateProjectEvent event;
						event.projectPath = folder;
						event.projectName = name;
						GESA::Event::EventBus::publish(event);
					}
				}
			}

			ImGui::SetCursorPos(ImVec2(centerX, windowSize.y * 0.45f + buttonSize.y + gap));
			if (ImGui::Button("Open Project", buttonSize))
			{
				const char* filters[] = { "*.gesa" };
				const char* file = tinyfd_openFileDialog("Open Project", "", 1, filters, "GESA Project", 0);
				if (file)
				{
					OpenProjectEvent event;
					event.projectPath = file;
					GESA::Event::EventBus::publish(event);
				}
			}

			ImGui::SetCursorPos(ImVec2(centerX, windowSize.y * 0.45f + 2 * (buttonSize.y + gap)));
			if (ImGui::Button("Exit", buttonSize))
			{
				ExitEditorEvent event;
				GESA::Event::EventBus::publish(event);
			}

			ImGui::End();
		}

		void IntroPanel::onDestroy()
		{

		}
	}
}
