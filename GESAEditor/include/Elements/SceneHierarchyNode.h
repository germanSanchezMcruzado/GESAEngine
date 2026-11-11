#pragma once
#include "Elements/EditorElement.h"
#include <string>
#include <vector>

namespace GESA
{
	namespace Scene { class GameObject; }

	namespace Editor
	{
		/// <summary>
		/// Tree node for the scene hierarchy panel.
		/// Receives a GameObject pointer and replicates its transform children recursively.
		/// Root nodes (no GameObject) represent a scene by name.
		/// </summary>
		class SceneHierarchyNode : public EditorElement
		{
			public:
				SceneHierarchyNode(Scene::GameObject* gameObject, uint64_t sceneIndex);
				SceneHierarchyNode(const std::string& sceneName, uint64_t sceneIndex);
				virtual ~SceneHierarchyNode() = default;

				void onInit() override;
				void onDraw() override;
				void onDestroy() override;

				std::vector<SceneHierarchyNode*>& getChildren() { return _children; }

			private:
				void drawContextMenu();
				void handleDragDrop();
				void beginRename();
				void drawRenameInput();

				Scene::GameObject* _gameObject;
				std::vector<SceneHierarchyNode*> _children;
				std::string _name;
				uint64_t _sceneIndex;
				bool _selected;
				bool _renaming;
				char _renameBuffer[256];
				int _renameFrames = 0;
		};
	}
}
