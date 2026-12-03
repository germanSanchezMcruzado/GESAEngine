#pragma once
#include "Panels/IEditorPanel.h"
#include "Scenes.h"
#include "PanelsRegistry.h"
namespace GESA
{
	namespace Scene
	{
		class GameObject;
	}

	namespace Editor
	{
		class SceneHierarchyPanel : public IEditorPanel
		{
			public:
				SceneHierarchyPanel();
				~SceneHierarchyPanel() override = default;

				void onInit() override;
				void onDraw() override;
				void onDestroy() override;

			private:

				void loadScene(uint64_t);
				void loadScene(std::string path);

				void refresh();

				void drawGOs();
				void drawEntityNode(Scene::GameObject* go, int id);

				void drawToolBar();

				void createGameObject(Scene::GameObject* parent);
				void deleteGameObject(Scene::GameObject* go);
				void reparentGameObject(Scene::GameObject* go, Scene::GameObject* newParent);
				void saveScene();
				void selectGo(Scene::GameObject* go);

				std::vector<Scene::GameObject*> _rootObjects;
				Scene::Scene* _actualScene;
				Scene::GameObject* _selectedGO;

				//rename state
				bool _renaming;
				char _renameBuffer[256];
				Scene::GameObject* _renamingGO;

				//drag and drop
				Scene::GameObject* _draggedGO;

				//suscriptions
				uint64_t _scenedOpenedSuscription;
				uint64_t _sceneCreateRequestSuscription;
				uint64_t _sceneDeletedSuscription;
				uint64_t _sceneRenameRequestSuscription;
				uint64_t _scenePathChangeRequestSuscription;

				float _iconZoom;
		};

		REGISTER_EDITOR_PANEL(SceneHierarchyPanel)
	}
}
