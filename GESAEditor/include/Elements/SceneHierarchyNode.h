#pragma once
#include "Elements/EditorElement.h"
#include "Editor/EditorEvents.h"

#include "Scenes.h"
#include "Transform.h"

namespace GESA
{
	namespace Editor
	{
		/// <summary>
		/// Class derived from EditorElement that receives a gameobject and replicates it owns childs independently
		/// Functions using imguis and calling scene events
		/// </summary>
		class SceneHierarchyNode : public EditorElement
		{
			public:
				SceneHierarchyNode(Scene::GameObject* gameObject, uint64_t sceneIndex);
				SceneHierarchyNode(const std::string& sceneName, uint64_t sceneIndex); 
				virtual ~SceneHierarchyNode() = default;

				void onInit() override;
				std::vector<SceneHierarchyNode*>& getChildren() { return _children; }
				void onDraw() override;
				void onDestroy() override;

			private :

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
		};
	}
}
