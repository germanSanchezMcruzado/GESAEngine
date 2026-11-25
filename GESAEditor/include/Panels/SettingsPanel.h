#pragma once
#include <unordered_map>
#include <string>
#include <vector>

#include "IEditorPanel.h"
#include "interfaces/IInput.h"
#include "interfaces/IWindow.h"
#include "PanelsRegistry.h"

namespace GESA
{
	namespace Editor
	{
		class EditorApp;

		class SettingsPanel : public IEditorPanel
		{
			public:
				SettingsPanel();
				~SettingsPanel() override = default;

				void onInit() override;
				void onDraw() override;
				void onDestroy() override;

				Input::InputConfig getInputConfig() const;
				Windowing::WindowingConfig getWindowingConfig() const;

			private:
				enum class SettingsSection
				{
					General, Input, Windowing, Scenes
				};

				void drawSideBar();
				void drawGeneral();
				void drawInput();
				void drawWindowing();
				void drawScenes();

				// input
				void drawInputProviders();
				void drawInputAddPopup();

				// windowing
				void drawWindowList();

				unsigned int _settingsOpenedSID;

				SettingsSection _selectedRegion;

				// general settings
				int _lastSelectedLogLevel;
				int _selectedLogLevel;

				// input config
				std::unordered_map<std::string, bool> _addedProviders;

				// windowing config
				std::string _selectedWindowSystem;
				std::vector<Windowing::WindowConfig> _windows;
				bool _showAddWindowPopup;
				char _newWindowName[128];
				char _newWindowTitle[128];
				int _newWindowWidth;
				int _newWindowHeight;
		};

		REGISTER_EDITOR_PANEL(SettingsPanel)
	}
}