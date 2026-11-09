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
		/// Editor app class. Manages the lifecycle of the editor.
		/// Responsible for creating, managing and saving projects.
		/// The editor is a composition of panels, which are registered and loaded.
		/// Each panel can be moved, closed or opened.
		/// EditorApp only accepts EditorPanel as children.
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
				void openProject(const std::string& fPath);
				void createProject(const std::string& folderPath, const std::string& projectName);

				void spawnPanels();

				void renderDockSpace(); 


				IntroPanel* _introPanel;
				EditorRuntime _runtime;

				Event::EventBus::SubscriptionID _projectOpenedSId;
				Event::EventBus::SubscriptionID _exitEditorSId;
				Event::EventBus::SubscriptionID _projectCreatedSId;

				


		};
	}
}