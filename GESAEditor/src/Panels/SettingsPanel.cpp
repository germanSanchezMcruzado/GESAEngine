#include<imgui.h>

#include "Panels/SettingsPanel.h"
#include "EditorEvents.h"
#include "interfaces/EventBus.h"
#include "interfaces/Log.h"
#include "Input.h"
#include "interfaces/NameFactory.h"

namespace GESA
{
	namespace Editor
	{
		SettingsPanel::SettingsPanel()
		{
			_selectedRegion = SettingsSection::General;
			_selectedLogLevel = _lastSelectedLogLevel = 0;
		}

		void SettingsPanel::onInit()
		{
			_settingsOpenedSID = Event::EventBus::subscribe<SettingsOpenedEvent>([this](const SettingsOpenedEvent& event) 
			{
				setActive(true);
			});

			_selectedLogLevel = (int)GESA::Logging::Log::getLevel();
		}

		void SettingsPanel::onDraw()
		{
			if (!_active) return;

			ImGui::Begin("Settings", &_active);

			drawSideBar();

			ImGui::SameLine();
			ImGui::BeginChild("##SelectedContent",ImVec2(0,0));

			switch (_selectedRegion)
			{
				case GESA::Editor::SettingsPanel::SettingsSection::General:
					drawGeneral();
					break;
				case GESA::Editor::SettingsPanel::SettingsSection::Input:
					drawInput();
					break;
				case GESA::Editor::SettingsPanel::SettingsSection::Windowing:
					drawWindowing();
					break;
				case GESA::Editor::SettingsPanel::SettingsSection::Scenes:
					drawScenes();
					break;
				default:

				break;
			}

			ImGui::EndChild();
			ImGui::End();
		}

		void SettingsPanel::onDestroy()
		{
			GESA::Event::EventBus::unsubscribe<SettingsOpenedEvent>(_settingsOpenedSID);
		}

		void SettingsPanel::drawGeneral()
		{
			ImGui::Text("Logging");

			ImGui::BeginChild("##LoggingSection",ImVec2(0,0),ImGuiChildFlags_Borders);
			
			//logging section
			ImGui::Text("Log level");
			ImGui::SameLine();
			ImGui::Separator();
			ImGui::SameLine();

			const char* options[] = {"Verbose","Info","Warning","Error"};

			ImGui::Combo("##Label", &_selectedLogLevel, options, IM_ARRAYSIZE(options));	

			if (_selectedLogLevel != _lastSelectedLogLevel)
			{
				//log level just changed
				GESA::Logging::Log::setLevel(GESA::Logging::LogLevel(_selectedLogLevel));
				GESA_VERBOSE("Changed log level to " + std::string(options[_selectedLogLevel]));
			}

			_lastSelectedLogLevel = _selectedLogLevel;

			ImGui::EndChild();
		}

		void SettingsPanel::drawInput()
		{
			ImGui::Text("Input");

			ImGui::Text("Input providing");

			ImGui::Separator();

			float itemHeight = ImGui::GetFrameHeightWithSpacing();
			int providerCount = (int)GESA::Input::InputRegistry::getAllProvidersNames().size();
			float listHeight = itemHeight * (providerCount > 0 ? providerCount : 1) + 8.0f;
			float buttonWidth = 30.0f;
			float spacing = 8.0f;
			float listWidth = ImGui::GetContentRegionAvail().x - buttonWidth - spacing;

			ImGui::BeginChild("##InputProvidersRegion", ImVec2(listWidth, listHeight), ImGuiChildFlags_Borders);
			drawInputProviders();
			ImGui::EndChild();

			ImGui::SameLine();

			ImGui::SetCursorPosY(ImGui::GetCursorPosY() + listHeight - ImGui::GetFrameHeight());

			if (ImGui::Button("+", ImVec2(buttonWidth, 0)))
			{

			}
		}

		void SettingsPanel::drawInputProviders()
		{

		}

		void SettingsPanel::drawScenes()
		{

		}

		void SettingsPanel::drawWindowing()
		{

		}

		void SettingsPanel::drawSideBar()
		{
			ImGui::BeginChild("##sideBar", ImVec2(150, 0), ImGuiChildFlags_Borders);

			bool isGeneral = (_selectedRegion == SettingsSection::General);

			if (isGeneral)
			{
				ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.3f, 0.5f, 0.8f, 1.0f));
			}

			if (ImGui::Selectable("General", isGeneral))
			{
				_selectedRegion = SettingsSection::General;
			}

			if (isGeneral)
			{
				ImGui::PopStyleColor();
			}

			bool isInput = (_selectedRegion == SettingsSection::Input);

			if (isInput)
			{
				ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.3f, 0.5f, 0.8f, 1.0f));
			}

			if (ImGui::Selectable("Input", isInput))
			{
				_selectedRegion = SettingsSection::Input;
			}

			if (isInput)
			{
				ImGui::PopStyleColor();
			}

			bool isWindowing = (_selectedRegion == SettingsSection::Windowing);

			if (isWindowing)
			{
				ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.3f, 0.5f, 0.8f, 1.0f));
			}

			if (ImGui::Selectable("Windowing", isWindowing))
			{
				_selectedRegion = SettingsSection::Windowing;
			}

			if (isWindowing)
			{
				ImGui::PopStyleColor();
			}

			bool isScenes = (_selectedRegion == SettingsSection::Scenes);

			if (isScenes)
			{
				ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.3f, 0.5f, 0.8f, 1.0f));
			}

			if (ImGui::Selectable("Scenes", isScenes))
			{
				_selectedRegion = SettingsSection::Scenes;
			}

			if (isScenes)
			{
				ImGui::PopStyleColor();
			}

			ImGui::EndChild();
		}

	}
}