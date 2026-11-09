#pragma once
#include "Panels/EditorPanel.h"
#include "Panels/PanelsRegistry.h"
#include "interfaces/EventBus.h"
#include "Elements/SceneHierarchyNode.h"

namespace GESA
{
	namespace Scene
	{
		class Scene;
	}

	namespace Editor
	{

		class SceneHierarchyPanel : public EditorPanel
		{
			REGISTER_EDITOR_PANEL(SceneHierarchyPanel)
			public:
				SceneHierarchyPanel();
				~SceneHierarchyPanel() = default;

				void onInit() override;
				void onDraw() override;
				void onDestroy() override;

			private:

				void loadScene(const std::string& path);
				void buildHierarchy(Scene::Scene* scene);
				void rebuildHierarchy(uint64_t sceneIndex);
				void saveAllScenes();

				std::unordered_map<uint64_t, SceneHierarchyNode*> _roots;

				Event::EventBus::SubscriptionID _scenedOpenedSubId;
				Event::EventBus::SubscriptionID _createSubId;
				Event::EventBus::SubscriptionID _deleteSubId;
				Event::EventBus::SubscriptionID _renameSubId;
				Event::EventBus::SubscriptionID _reparentSubId;

				bool _pendingRebuild;
				uint64_t _pendingRebuildScene;
		};
	}
}
