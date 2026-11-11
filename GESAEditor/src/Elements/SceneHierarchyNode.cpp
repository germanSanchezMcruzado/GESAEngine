#include <imgui.h>
#include <cstring>

#include "Elements/SceneHierarchyNode.h"
#include "interfaces/EventBus.h"
#include "Editor/EditorEvents.h"
#include "Scenes.h"
#include "Transform.h"


namespace GESA
{
	namespace Editor
	{
		SceneHierarchyNode::SceneHierarchyNode(Scene::GameObject* gameObject, uint64_t sceneIndex) 
		{
			_gameObject = gameObject;
			_sceneIndex = sceneIndex;
			_selected = false;
			_renaming = false;
			std::memset(_renameBuffer, 0, sizeof(_renameBuffer));
		}

		SceneHierarchyNode::SceneHierarchyNode(const std::string& sceneName, uint64_t sceneIndex)
		{
			_gameObject = nullptr;
			_name = sceneName;
			_sceneIndex = sceneIndex;
			_selected = false;
			_renaming = false;
			std::memset(_renameBuffer, 0, sizeof(_renameBuffer));
		}

		void SceneHierarchyNode::onInit()
		{
			//If root node we skip, children are added externally
			if (_gameObject == nullptr) return;

			Scene::Transform* transform = _gameObject->getComponent<Scene::Transform>();
			
			if (transform != nullptr)
			{			
				//Insert all the children (any order)
				for (size_t i = 0; i < transform->getChildCount(); i++)
				{
					SceneHierarchyNode* childrenNode = new SceneHierarchyNode(transform->getChild(i)->getGameObject(), _sceneIndex);
					childrenNode->onInit();
					_children.push_back(childrenNode);
				}
			}
		}

		void SceneHierarchyNode::onDraw()
		{
			//Resolve the label: scene name for root, gameobject name otherwise
			const char* label = _gameObject ? _gameObject->getName().c_str() : _name.c_str();

			ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;

			//If the node is leaf we add the flag
			if (_children.size() <= 0)
			{
				flags |= ImGuiTreeNodeFlags_Leaf;
			}

			//If its selected
			if (_selected)
			{
				flags |= ImGuiTreeNodeFlags_Selected;
			}

			//Root node is open by default
			if (!_gameObject)
			{
				flags |= ImGuiTreeNodeFlags_DefaultOpen;
			}

			//Use gameobject id as imgui id, or name hash for root
			void* nodeId = _gameObject 	? (void*)(intptr_t)_gameObject->getId() : (void*)(intptr_t)std::hash<std::string>{}(_name);

			// If renaming, show input instead of tree label
			if (_renaming && _gameObject)
			{
				drawRenameInput();
				return;
			}

			bool open = ImGui::TreeNodeEx(nodeId, flags, "%s", label);

			// Left click — select and publish event
			if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
			{
				_selected = !_selected;

				if (_selected && _gameObject)
				{
					ObjectSelectedEvent evt;
					evt.sceneIndex = _sceneIndex;
					evt.goId = _gameObject->getId();
					Event::EventBus::publish(evt);
				}
			}

			// Right click — context menu
			if (ImGui::BeginPopupContextItem())
			{
				drawContextMenu();
				ImGui::EndPopup();
			}

			// Drag and drop
			if (_gameObject)
			{
				handleDragDrop();
			}

			if (open)
			{
				for (SceneHierarchyNode* child : _children)
				{
					child->onDraw();
				}

				ImGui::TreePop();
			}
		}

		void SceneHierarchyNode::drawContextMenu()
		{
			if (ImGui::MenuItem("Create"))
			{
				ObjectCreateEvent evt;
				evt.sceneIndex = _sceneIndex;
				evt.parentGoId = _gameObject ? _gameObject->getId() : UINT64_MAX;
				Event::EventBus::publish(evt);
			}

			if (_gameObject)
			{
				if (ImGui::MenuItem("Rename"))
				{
					beginRename();
				}

				if (ImGui::MenuItem("Delete"))
				{
					ObjectDeleteEvent evt;
					evt.sceneIndex = _sceneIndex;
					evt.goId = _gameObject->getId();
					Event::EventBus::publish(evt);
					return;
				}

				if (_gameObject->getComponent<Scene::Transform>()->getParent() != nullptr)
				{
					if (ImGui::MenuItem("Unparent"))
					{
						ObjectReparentEvent evt;
						evt.sceneIndex = _sceneIndex;
						evt.goId = _gameObject->getId();
						evt.newParentGoId = UINT64_MAX;
						Event::EventBus::publish(evt);
						return;
					}
				}
			}
		}

		void SceneHierarchyNode::handleDragDrop()
		{
			// Drag source
			if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID))
			{
				uint64_t goId = _gameObject->getId();
				ImGui::SetDragDropPayload("HIERARCHY_NODE", &goId, sizeof(uint64_t));
				ImGui::Text("%s", _gameObject->getName().c_str());
				ImGui::EndDragDropSource();
			}

			// Drop target
			if (ImGui::BeginDragDropTarget())
			{
				const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("HIERARCHY_NODE");
				if (payload != nullptr)
				{
					uint64_t draggedGoId = *(const uint64_t*)payload->Data;

					// Don't reparent to itself
					uint64_t targetId = _gameObject ? _gameObject->getId() : UINT64_MAX;
					if (draggedGoId != targetId)
					{
						ObjectReparentEvent evt;
						evt.sceneIndex = _sceneIndex;
						evt.goId = draggedGoId;
						evt.newParentGoId = targetId;
						Event::EventBus::publish(evt);
					}
				}
				ImGui::EndDragDropTarget();
			}
		}

		void SceneHierarchyNode::beginRename()
		{
			_renaming = true;
			_renameFrames = 0;
			std::strncpy(_renameBuffer, _gameObject->getName().c_str(), sizeof(_renameBuffer) - 1);
			_renameBuffer[sizeof(_renameBuffer) - 1] = '\0';
		}

		void SceneHierarchyNode::drawRenameInput()
		{
			ImGui::SetKeyboardFocusHere();
    
			if (ImGui::InputText("##rename", _renameBuffer, sizeof(_renameBuffer), ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll))
			{
				std::string newName(_renameBuffer);
				if (!newName.empty() && newName != _gameObject->getName())
				{
					ObjectRenameEvent evt;
					evt.sceneIndex = _sceneIndex;
					evt.goId = _gameObject->getId();
					evt.newName = newName;
					Event::EventBus::publish(evt);
				}
				_renaming = false;
			}

			_renameFrames++;

			if (_renameFrames > 2)
			{
				if (ImGui::IsKeyPressed(ImGuiKey_Escape) || (!ImGui::IsItemActive() && !ImGui::IsItemFocused()))
				{
					_renaming = false;
				}
			}
		}

		void SceneHierarchyNode::onDestroy()
		{
			//Free memory
			for (SceneHierarchyNode* child : _children)
			{
				child->onDestroy();
				delete child;
			}

			_children.clear();
		}

	}
}
