#pragma once
#include "IEditorSystem.h"
#include "Editor/EditorRuntime.h"
#include "interfaces/EventBus.h"

namespace GESA
{
	namespace Editor
	{
		class IntroPanel;

		/// <summary>
		/// Editor app class. Manages the full lifecycle of the editor.
		/// Orchestrates project creation/opening/saving through events.
		/// Constructor is lightweight; onInit() does the heavy setup.
		/// </summary>
		class EditorApp : public IEditorSystem
		{
			public:
				EditorApp();
				~EditorApp() = default;

				void onInit() override;
				void onDraw() override;
				void onDestroy() override;

				void addChild(IEditorSystem* child) override;
				void removeChild(IEditorSystem* child) override;

			private:
				// Setup (called from onInit)
				bool initWindow();
				void initImGui();
				void discoverEnginePath();
				void subscribeEvents();

				// Project lifecycle
				void openProject(const std::string& fPath);
				void createProject(const std::string& folderPath, const std::string& projectName);
				void saveProject();
				void onStructureChanged();
				void closeCurrentProject();

				// UI
				void renderDockSpace();
				void spawnPanels();

				IntroPanel* _introPanel = nullptr;
				EditorRuntime _runtime;

				Event::EventBus::SubscriptionID _projectOpenedSId;
				Event::EventBus::SubscriptionID _exitEditorSId;
				Event::EventBus::SubscriptionID _projectCreatedSId;
				Event::EventBus::SubscriptionID _saveProjectSId;
				Event::EventBus::SubscriptionID _structureChangedSId;
		};
	}
}
