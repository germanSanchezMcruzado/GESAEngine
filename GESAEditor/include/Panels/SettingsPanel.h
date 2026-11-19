#pragma once

#include "IEditorPanel.h"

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

			private:
				enum class SettingsSection
				{
					General,Input,Windowing,Scenes
				};

				void drawSideBar();
				void drawGeneral();
				void drawInput();
				void drawWindowing();
				void drawScenes();

				//input
				void drawInputProviders();

				unsigned int _settingsOpenedSID;

				SettingsSection _selectedRegion;

				//general settings
				int _lastSelectedLogLevel;
				int _selectedLogLevel;
		};
	}
}
