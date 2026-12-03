#include <imgui.h>

#include "Panels/SettingsPanel.h"
#include "EditorEvents.h"
#include "interfaces/EventBus.h"
#include "interfaces/Log.h"
#include "Input.h"
#include "interfaces/NameFactory.h"
#include "Scenes.h"

namespace GESA
{
	namespace Editor
	{
		SettingsPanel::SettingsPanel()
		{
			_selectedRegion = SettingsSection::General;
			_selectedLogLevel = _lastSelectedLogLevel = 0;
			_selectedWindowSystem = Windowing::WindowRegistry::getAllProvidersNames()[0];
			_showAddWindowPopup = false;
			memset(_newWindowName, 0, sizeof(_newWindowName));
			memset(_newWindowTitle, 0, sizeof(_newWindowTitle));
			_newWindowWidth = 1920;
			_newWindowHeight = 1080;
		}

		void SettingsPanel::onInit()
		{
			_settingsOpenedSID = GESA::Event::EventBus::subscribe<GESA::Editor::Event::SettingsOpenedEvent>([this](const GESA::Editor::Event::SettingsOpenedEvent& event)
			{
				setActive(true);
			});

			_selectedLogLevel = (int)GESA::Logging::Log::getLevel();

			// load registered input providers
			std::vector<std::string> providersNames = GESA::Input::InputRegistry::getAllProvidersNames();

			for (const std::string& s : providersNames)
			{
				_addedProviders[s] = false;
			}

			_addedProviders[providersNames[0]] = true;

			// default window
			Windowing::WindowConfig defaultWindow;
			defaultWindow.name = "MainWindow";
			defaultWindow.title = "GESA Application";
			defaultWindow.width = 1920;
			defaultWindow.height = 1080;
			_windows.push_back(defaultWindow);
		}

		void SettingsPanel::onDraw()
		{
			if (!_active) { return; }

			ImGui::Begin("Settings", &_active);

			drawSideBar();

			ImGui::SameLine();
			ImGui::BeginChild("##SelectedContent", ImVec2(0, 0));

			switch (_selectedRegion)
			{
				case SettingsSection::General:
					drawGeneral();
					break;
				case SettingsSection::Input:
					drawInput();
					break;
				case SettingsSection::Windowing:
					drawWindowing();
					break;
				case SettingsSection::Scenes:
					drawScenes();
					break;
				default:
					break;
			}

			ImGui::EndChild();

			ImGui::BeginChild("##BottomToolBar", ImVec2(0, 40), ImGuiChildFlags_Borders);

			float buttonWidth = 80.0f;
			ImGui::SetCursorPosX(ImGui::GetWindowWidth() - buttonWidth - ImGui::GetStyle().WindowPadding.x);
			ImGui::SetCursorPosY((40.0f - ImGui::GetFrameHeight()) * 0.5f);

			if (ImGui::Button("Apply", ImVec2(buttonWidth, 0)))
			{
				GESA::Editor::Event::SettingsAppliedEvent e;

				e.inputConfig = getInputConfig();
				e.windowingConfig = getWindowingConfig();

				GESA::Event::EventBus::publish<GESA::Editor::Event::SettingsAppliedEvent>(e);
			}


			ImGui::EndChild();

			ImGui::End();
		}

		void SettingsPanel::onDestroy()
		{
			GESA::Event::EventBus::unsubscribe<GESA::Editor::Event::SettingsOpenedEvent>(_settingsOpenedSID);
		}

		Input::InputConfig SettingsPanel::getInputConfig() const
		{
			Input::InputConfig config;

			for (const std::pair<const std::string, bool>& pair : _addedProviders)
			{
				if (pair.second)
				{
					config.inputProviders.push_back(pair.first);
				}
			}

			return config;
		}

		Windowing::WindowingConfig SettingsPanel::getWindowingConfig() const
		{
			Windowing::WindowingConfig config;

			std::vector<std::string> windowSystems = GESA::Windowing::WindowRegistry::getAllProvidersNames();
			if (std::find(windowSystems.begin(),windowSystems.end(),_selectedWindowSystem) != windowSystems.end())
			{
				config.windowSystemName = _selectedWindowSystem;
			}

			config.windowsConfigurations = _windows;

			return config;
		}

		//Sidebar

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

		//General

		void SettingsPanel::drawGeneral()
		{
			ImGui::Text("Logging");

			ImGui::BeginChild("##LoggingSection", ImVec2(0, 0), ImGuiChildFlags_Borders);

			// logging section
			ImGui::Text("Log level");
			ImGui::SameLine();
			ImGui::Separator();
			ImGui::SameLine();

			const char* options[] = { "Verbose", "Info", "Warning", "Error" };

			ImGui::Combo("##Label", &_selectedLogLevel, options, IM_ARRAYSIZE(options));

			if (_selectedLogLevel != _lastSelectedLogLevel)
			{
				// log level just changed
				GESA::Logging::Log::setLevel(GESA::Logging::LogLevel(_selectedLogLevel));
				GESA_VERBOSE("Changed log level to " + std::string(options[_selectedLogLevel]));
			}

			_lastSelectedLogLevel = _selectedLogLevel;

			ImGui::EndChild();
		}

		//Input

		void SettingsPanel::drawInput()
		{
			ImGui::Text("Input");
			ImGui::Separator();

			ImGui::BeginChild("##InputProviding", ImVec2(0, 0), ImGuiChildFlags_Borders);

			ImGui::Text("Input providing");
			ImGui::Separator();

			// provider list
			drawInputProviders();

			// centered add button
			float buttonWidth = 150.0f;
			float availWidth = ImGui::GetContentRegionAvail().x;
			ImGui::SetCursorPosX((availWidth - buttonWidth) * 0.5f);

			if (ImGui::Button("Add provider", ImVec2(buttonWidth, 0)))
			{
				ImGui::OpenPopup("##ProviderAddingPopup");
			}

			// popup drawn every frame
			drawInputAddPopup();

			ImGui::EndChild();
		}

		void SettingsPanel::drawInputProviders()
		{
			if (ImGui::BeginTable("##ProviderTable", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
			{
				ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
				ImGui::TableSetupColumn("##Del", ImGuiTableColumnFlags_WidthFixed, 25.0f);

				std::string toRemove = "";

				for (const std::pair<const std::string, bool>& pair : _addedProviders)
				{
					if (!pair.second) { continue; }

					ImGui::PushID(pair.first.c_str());
					ImGui::TableNextRow();

					ImGui::TableNextColumn();
					ImGui::Text("%s", pair.first.c_str());

					// remove provider button
					ImGui::TableNextColumn();
					if (ImGui::SmallButton("x"))
					{
						toRemove = pair.first;
					}

					ImGui::PopID();
				}

				ImGui::EndTable();

				// remove outside iteration to avoid invalidation
				if (!toRemove.empty())
				{
					//Check minimum one stays
					int c = 0;
					for (std::pair<std::string, bool> pair : _addedProviders)
					{
						c += pair.second;
					}

					if (c <= 1)
					{
						GESA_WARNING("Cannot remove all providers, keep one for safety");
						return;
					}

					_addedProviders[toRemove] = false;
					GESA_LOG("Settings: removed input provider " + toRemove);
				}
			}
		}

		void SettingsPanel::drawInputAddPopup()
		{
			if (ImGui::BeginPopup("##ProviderAddingPopup"))
			{
				std::vector<std::string> providersNames = GESA::Input::InputRegistry::getAllProvidersNames();

				for (const std::string& s : providersNames)
				{
					// skip already added
					std::unordered_map<std::string, bool>::iterator pIt = _addedProviders.find(s);
					if (pIt != _addedProviders.end() && pIt->second)
					{
						continue;
					}

					if (ImGui::MenuItem(s.c_str()))
					{
						_addedProviders[s] = true;
						GESA_LOG("Settings: added input provider " + s);
					}
				}

				ImGui::EndPopup();
			}
		}

		//Windowing

		void SettingsPanel::drawWindowing()
		{
			ImGui::Text("Windowing");
			ImGui::Separator();

			ImGui::BeginChild("##WindowingSection", ImVec2(0, 0), ImGuiChildFlags_Borders);

			// window system selector
			std::vector<std::string> windowSystems = GESA::Windowing::WindowRegistry::getAllProvidersNames();

			ImGui::Text("Window system");
			ImGui::SameLine();

			if (windowSystems.empty())
			{
				ImGui::TextDisabled("No window systems registered");
			}
			else
			{
				// build combo items
				std::string preview = _selectedWindowSystem;

				if (ImGui::BeginCombo("##WindowSystem", preview.c_str()))
				{
					for (int i = 0; i < (int)windowSystems.size(); i++)
					{
						bool selected = (windowSystems[i] == _selectedWindowSystem);

						if (ImGui::Selectable(windowSystems[i].c_str(), selected))
						{
							_selectedWindowSystem = windowSystems[i];
							GESA_LOG("Settings: window system changed to " + windowSystems[i]);
						}

						if (selected)
						{
							ImGui::SetItemDefaultFocus();
						}
					}

					ImGui::EndCombo();
				}
			}

			ImGui::Spacing();
			ImGui::Separator();
			ImGui::Spacing();

			// window configurations list
			ImGui::Text("Window configurations");
			ImGui::Spacing();

			drawWindowList();

			// add window button
			float buttonWidth = 150.0f;
			float availWidth = ImGui::GetContentRegionAvail().x;
			ImGui::SetCursorPosX((availWidth - buttonWidth) * 0.5f);

			if (ImGui::Button("Add window", ImVec2(buttonWidth, 0)))
			{
				_showAddWindowPopup = true;
				memset(_newWindowName, 0, sizeof(_newWindowName));
				memset(_newWindowTitle, 0, sizeof(_newWindowTitle));
				_newWindowWidth = 1280;
				_newWindowHeight = 720;
				ImGui::OpenPopup("##AddWindowPopup");
			}

			// add window popup
			if (ImGui::BeginPopup("##AddWindowPopup"))
			{
				ImGui::Text("New window configuration");
				ImGui::Separator();

				ImGui::InputText("Name", _newWindowName, sizeof(_newWindowName));
				ImGui::InputText("Title", _newWindowTitle, sizeof(_newWindowTitle));
				ImGui::InputInt("Width", &_newWindowWidth);
				ImGui::InputInt("Height", &_newWindowHeight);

				ImGui::Spacing();

				if (ImGui::Button("Create"))
				{
					if (strlen(_newWindowName) > 0)
					{
						Windowing::WindowConfig wc;
						wc.name = _newWindowName;
						wc.title = (strlen(_newWindowTitle) > 0) ? _newWindowTitle : _newWindowName;
						wc.width = (_newWindowWidth > 0) ? _newWindowWidth : 800;
						wc.height = (_newWindowHeight > 0) ? _newWindowHeight : 600;
						_windows.push_back(wc);
						GESA_LOG("Settings: added window config " + wc.name);
						ImGui::CloseCurrentPopup();
					}
				}

				ImGui::SameLine();

				if (ImGui::Button("Cancel"))
				{
					ImGui::CloseCurrentPopup();
				}

				ImGui::EndPopup();
			}

			ImGui::EndChild();
		}

		void SettingsPanel::drawWindowList()
		{
			if (_windows.empty())
			{
				ImGui::TextDisabled("No windows configured");
				return;
			}

			if (ImGui::BeginTable("##WindowTable", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable))
			{
				ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
				ImGui::TableSetupColumn("Title", ImGuiTableColumnFlags_WidthStretch);
				ImGui::TableSetupColumn("Width", ImGuiTableColumnFlags_WidthFixed, 60.0f);
				ImGui::TableSetupColumn("Height", ImGuiTableColumnFlags_WidthFixed, 60.0f);
				ImGui::TableSetupColumn("##Del", ImGuiTableColumnFlags_WidthFixed, 25.0f);
				ImGui::TableHeadersRow();

				int toRemove = -1;

				for (int i = 0; i < (int)_windows.size(); i++)
				{
					ImGui::PushID(i);
					ImGui::TableNextRow();

					ImGui::TableNextColumn();
					ImGui::Text("%s", _windows[i].name.c_str());

					ImGui::TableNextColumn();
					ImGui::Text("%s", _windows[i].title.c_str());

					ImGui::TableNextColumn();
					ImGui::Text("%d", _windows[i].width);

					ImGui::TableNextColumn();
					ImGui::Text("%d", _windows[i].height);

					ImGui::TableNextColumn();
					if (ImGui::SmallButton("x"))
					{
						toRemove = i;
					}

					ImGui::PopID();
				}

				ImGui::EndTable();

				// remove outside iteration
				if (toRemove >= 0)
				{
					if (_windows.size() <= 1)
					{
						GESA_WARNING("Cannot remove all windows, keep one for safety");
						return;
					}

					GESA_LOG("Settings: removed window config " + _windows[toRemove].name);
					_windows.erase(_windows.begin() + toRemove);
				}
			}
		}

		//Scenes

		void SettingsPanel::drawScenes()
		{
			ImGui::Text("Scenes");
			ImGui::Separator();

			ImGui::BeginChild("##ScenesSection", ImVec2(0, 0), ImGuiChildFlags_Borders);

			//Draw table of scenes and one bool, the default bi
			Scene::ScenesConfig config = Scene::Scenes::dumpConfig();

			if (ImGui::BeginTable("##ScenesTable", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable))
			{
				ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
				ImGui::TableSetupColumn("Path", ImGuiTableColumnFlags_WidthStretch);
				ImGui::TableSetupColumn("Build Index", ImGuiTableColumnFlags_WidthStretch);
				ImGui::TableSetupColumn("Set Default", ImGuiTableColumnFlags_WidthFixed,100);
				ImGui::TableHeadersRow();

				for (int i = 0; i < config.scenes.size(); i++)
				{
					Scene::SceneEntry& e = config.scenes[i];

					ImGui::PushID(i);

					ImGui::TableNextRow();
					ImGui::TableNextColumn();
					ImGui::Text(e.name.c_str());
					ImGui::TableNextColumn();
					ImGui::Text(e.path.c_str());
					ImGui::TableNextColumn();
					ImGui::Text(std::to_string(e.buildIndex).c_str());
					ImGui::TableNextColumn();

					bool isDefault = (config.defaultSceneIndex == e.buildIndex);
					if (ImGui::Checkbox("##default", &isDefault))
					{
						Scene::Scenes::setDefaultScene(e.buildIndex);
					}

					ImGui::PopID();
				}

				ImGui::EndTable();
			}

			ImGui::EndChild();
		}
	}
}