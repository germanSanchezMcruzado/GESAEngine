#include <imgui.h>
#include <filesystem>

#include "Panels/SceneHierarchyPanel.h"
#include "EditorProject.h"
#include "GameObject.h"
#include "Scene.h"
#include "Scenes.h"
#include "Transform.h"
#include "interfaces/EventBus.h"
#include "EditorEvents.h"

namespace GESA
{
	namespace Editor
	{
		SceneHierarchyPanel::SceneHierarchyPanel()
		{
			_actualScene = nullptr;
			selectGo(nullptr);
			_renaming = false;
			_renameBuffer[0] = '\0';
			_renamingGO = nullptr;
			_draggedGO = nullptr;
			_iconZoom = 1;
		}

		void SceneHierarchyPanel::onInit()
		{
			uint64_t bi = Scene::Scenes::getDefaultSceneIndex();

			loadScene(bi);

			_scenedOpenedSuscription = GESA::Event::EventBus::subscribe<GESA::Editor::Event::SceneOpenedEvent>(
				[this](const GESA::Editor::Event::SceneOpenedEvent& event) {
					loadScene(event.filePath);
				}
			);

			_sceneRenameRequestSuscription = GESA::Event::EventBus::subscribe<GESA::Editor::Event::SceneRenameRequestEvent>(
				[this](const GESA::Editor::Event::SceneRenameRequestEvent& event) {
					//try to rename the scene if possible
					uint64_t bi = Scene::Scenes::getSceneIdByPath(event.oldSceneLocalPath);

					if (bi == UINT64_MAX)
					{
						GESA_ERROR("Cannot rename scene path not found");
					}

					Scene::Scenes::renameSceneById(bi, event.newName);
				}
			);

			_scenePathChangeRequestSuscription = GESA::Event::EventBus::subscribe<GESA::Editor::Event::ScenePathChangeRequestEvent>(
				[this](const GESA::Editor::Event::ScenePathChangeRequestEvent& event) {
					//try to rename the scene if possible
					uint64_t bi = Scene::Scenes::getSceneIdByPath(event.oldPath);

					if (bi == UINT64_MAX)
					{
						GESA_ERROR("Cannot change scene path, path not found");
					}

					Scene::Scenes::moveSceneById(bi, event.newPath);
				}
			);

			_sceneCreateRequestSuscription = GESA::Event::EventBus::subscribe<GESA::Editor::Event::SceneCreateRequestEvent>(
				[this](const GESA::Editor::Event::SceneCreateRequestEvent& event) {
					Scene::Scene* nS = Scene::Scenes::createScene(event.sceneName,event.folderPath);
					if (nS != nullptr)
					{
						GESA_LOG("Scene created");
						loadScene(nS->getBuildIndex());
					}
					else
					{
						GESA_WARNING("Scene coult not be created");
					}
				}
			);

			_sceneDeletedSuscription = GESA::Event::EventBus::subscribe<GESA::Editor::Event::SceneDeletedEvent>([this](const GESA::Editor::Event::SceneDeletedEvent& event)
			{
				//the scene was removed from file so unregister it
				uint64_t sId = Scene::Scenes::getSceneIdByPath(event.filePath);

				// Check if the deleted scene was the one we had loaded.
				if (_actualScene != nullptr && _actualScene->getBuildIndex() == sId)
				{
					// The scene for that path is gone from the registry; if we were
					// pointing to it, drop the pointer and load the default.
					_actualScene = nullptr;
					loadScene(Scene::Scenes::getDefaultSceneIndex());
				}

				//if exists call remove
				if (sId != UINT64_MAX)
				{
					Scene::Scenes::removeSceneById(sId);
				}

			});
		}

		void SceneHierarchyPanel::onDraw()
		{
			ImGui::Begin("Scene Hierarchy");

			//toolbar
			drawToolBar();

			ImGui::Separator();

			if (_actualScene != nullptr)
			{
				// + button
				if (ImGui::Button("+"))
				{
					createGameObject(nullptr);
				}

				ImGui::SameLine();

				// scene name centered
				float availWidth = ImGui::GetContentRegionAvail().x;
				float textWidth = ImGui::CalcTextSize(_actualScene->getName().c_str()).x;
				float saveButtonWidth = ImGui::CalcTextSize("Save").x + ImGui::GetStyle().FramePadding.x * 2.0f;

				ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (availWidth - textWidth - saveButtonWidth) * 0.5f);
				ImGui::Text("%s", _actualScene->getName().c_str());

				ImGui::SameLine();

				// save button aligned right
				ImGui::SetCursorPosX(ImGui::GetWindowWidth() - saveButtonWidth - ImGui::GetStyle().WindowPadding.x);
				if (ImGui::Button("Save"))
				{
					saveScene();
				}

				ImGui::Separator();

				// draw nodes
				drawGOs();

				// delete with Delete/Supr key
				if (_selectedGO != nullptr && !_renaming)
				{
					if (ImGui::IsKeyPressed(ImGuiKey_Delete))
					{
						deleteGameObject(_selectedGO);
						selectGo(nullptr);
						refresh();
					}
				}

				// click empty space to deselect
				if (ImGui::IsMouseClicked(0) && ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered())
				{
					selectGo(nullptr);

					if (_renaming)
					{
						_renaming = false;
						_renamingGO = nullptr;
					}
				}

				// context menu empty space
				if (ImGui::BeginPopupContextWindow("##HierarchyContext", ImGuiPopupFlags_NoOpenOverItems | ImGuiPopupFlags_MouseButtonRight))
				{
					if (ImGui::MenuItem("Create Empty"))
					{
						createGameObject(nullptr);
					}

					ImGui::EndPopup();
				}

				// drop on empty space -> reparent to root
				if (ImGui::BeginDragDropTarget())
				{
					const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("HIERARCHY_GO");
					if (payload != nullptr)
					{
						Scene::GameObject* dropped = *(Scene::GameObject**)payload->Data;
						reparentGameObject(dropped, nullptr);
						refresh();
					}
					ImGui::EndDragDropTarget();
				}
			}

			ImGui::End();
		}

		void SceneHierarchyPanel::onDestroy()
		{
			GESA::Event::EventBus::unsubscribe<GESA::Editor::Event::SceneOpenedEvent>(_scenedOpenedSuscription);
			GESA::Event::EventBus::unsubscribe<GESA::Editor::Event::SceneDeletedEvent>(_sceneDeletedSuscription);
			GESA::Event::EventBus::unsubscribe<GESA::Editor::Event::SceneCreateRequestEvent>(_sceneCreateRequestSuscription);
			GESA::Event::EventBus::unsubscribe<GESA::Editor::Event::SceneRenameRequestEvent>(_sceneRenameRequestSuscription);

			_actualScene = nullptr;
			selectGo(nullptr);
			_renamingGO = nullptr;
			_renaming = false;
			_draggedGO = nullptr;
			_rootObjects.clear();
		}

		void SceneHierarchyPanel::loadScene(uint64_t bi)
		{
			Scene::Scenes::loadById(bi);

			Scene::Scene* s = Scene::Scenes::getSceneById(bi);

			if (s == nullptr) return;

			_actualScene = s;
			selectGo(nullptr);
			_renaming = false;
			_renamingGO = nullptr;

			refresh();
		}

		void SceneHierarchyPanel::loadScene(std::string path)
		{
			Scene::Scenes::loadByPath(path);

			Scene::Scene* s = Scene::Scenes::getSceneByPath(path);

			if (s == nullptr) return;

			_actualScene = s;
			selectGo(nullptr);
			_renaming = false;
			_renamingGO = nullptr;

			refresh();
		}

		void SceneHierarchyPanel::refresh()
		{
			_rootObjects.clear();

			std::vector<Scene::GameObject*> gOs = Scene::Scenes::getAllGameObjectsBySceneName(_actualScene->getName());

			for (Scene::GameObject* g : gOs)
			{
				Scene::Transform* t = g->getComponent<Scene::Transform>();
				if (t == nullptr || t->getParent() == nullptr)
				{
					_rootObjects.push_back(g);
				}
			}
		}

		void SceneHierarchyPanel::drawGOs()
		{
			for (int i = 0; i < _rootObjects.size(); ++i)
			{
				ImGui::SetWindowFontScale(_iconZoom); 
				drawEntityNode(_rootObjects[i], i);
				ImGui::SetWindowFontScale(1.0f);
			}
		}

		void SceneHierarchyPanel::drawEntityNode(Scene::GameObject* go, int id)
		{
			ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_FramePadding;

			if (_selectedGO == go)
			{
				flags |= ImGuiTreeNodeFlags_Selected;
			}

			Scene::Transform* t = go->getComponent<Scene::Transform>();
			bool hasChildren = (t != nullptr && t->getChildCount() > 0);

			if (!hasChildren)
			{
				flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
			}

			// rename inline
			if (_renaming && _renamingGO == go)
			{
				flags |= ImGuiTreeNodeFlags_AllowOverlap;

				ImGui::TreeNodeEx((void*)(intptr_t)id, flags, "");

				ImGui::SameLine();
				ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);

				if (ImGui::InputText("##rename", _renameBuffer, sizeof(_renameBuffer), ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll))
				{
					go->setName(std::string(_renameBuffer));
					_renaming = false;
					_renamingGO = nullptr;
				}

				if (!ImGui::IsItemActive() && ImGui::IsMouseClicked(0))
				{
					_renaming = false;
					_renamingGO = nullptr;
				}

				if (ImGui::IsKeyPressed(ImGuiKey_Escape))
				{
					_renaming = false;
					_renamingGO = nullptr;
				}

				if (hasChildren)
				{
					ImGui::TreePop();
				}

				return;
			}

			bool open = ImGui::TreeNodeEx((void*)(intptr_t)id, flags, "%s", go->getName().c_str());

			// select on click
			if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
			{
				selectGo(go);
			}

			// hover highlight select on right click too
			if (ImGui::IsItemClicked(ImGuiMouseButton_Right))
			{
				selectGo(go);
			}

			// drag source
			if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID))
			{
				ImGui::SetDragDropPayload("HIERARCHY_GO", &go, sizeof(Scene::GameObject*));
				ImGui::Text("%s", go->getName().c_str());
				ImGui::EndDragDropSource();
			}

			// drop target
			if (ImGui::BeginDragDropTarget())
			{
				const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("HIERARCHY_GO");
				if (payload != nullptr)
				{
					Scene::GameObject* dropped = *(Scene::GameObject**)payload->Data;

					if (dropped != go)
					{
						Scene::Transform* destTransform = go->getComponent<Scene::Transform>();

						if (destTransform != nullptr)
						{
							reparentGameObject(dropped, go);
							refresh();
						}
					}
				}
				ImGui::EndDragDropTarget();
			}

			// context menu
			if (ImGui::BeginPopupContextItem())
			{
				if (ImGui::MenuItem("Rename"))
				{
					_renaming = true;
					_renamingGO = go;
					std::string name = go->getName();
					strncpy(_renameBuffer, name.c_str(), sizeof(_renameBuffer) - 1);
					_renameBuffer[sizeof(_renameBuffer) - 1] = '\0';
				}

				if (ImGui::MenuItem("Delete"))
				{
					deleteGameObject(go);

					if (_selectedGO == go)
					{
						selectGo(nullptr);
					}

					refresh();
					ImGui::EndPopup();
					if (hasChildren && open)
					{
						ImGui::TreePop();
					}
					return;
				}

				if (ImGui::MenuItem("Create child"))
				{
					createGameObject(go);
				}

				ImGui::EndPopup();
			}

			if (open && hasChildren)
			{
				std::vector<Scene::Transform*> children;
				for (int i = 0; i < t->getChildCount(); i++)
				{
					children.push_back(t->getChild(i));
				}

				for (int i = 0; i < children.size(); ++i)
				{
					drawEntityNode(children[i]->getGameObject(), id * 1000 + i);
				}
				ImGui::TreePop();
			}
		}

		void SceneHierarchyPanel::drawToolBar()
		{
			ImGui::PushID("SceneHierarchyToolBar");

			float w = ImGui::GetWindowWidth();
			float h = ImGui::GetWindowHeight();

			ImGui::SameLine(w * 0.75f); 

			if (ImGui::Button("-",ImVec2(w*0.025f,25)) )
			{
				_iconZoom -= 0.1;
			}

			ImGui::SameLine();

			ImGui::Text("%.0f%%",_iconZoom * 100);

			ImGui::SameLine();

			if (ImGui::Button("+",ImVec2(w*0.025f,25)) )
			{
				_iconZoom += 0.1;
			}

			_iconZoom = std::max(0.5f, std::min(_iconZoom, 3.0f));

			ImGui::PopID();
		}

		void SceneHierarchyPanel::createGameObject(Scene::GameObject* parent)
		{
			if (parent == nullptr)
			{
				Scene::Scenes::instantiate("new gameObject", _actualScene->getBuildIndex());
				refresh();
				return;
			}

			Scene::Transform* t = parent->getComponent<Scene::Transform>();

			if (t == nullptr)
			{
				Scene::Scenes::instantiate("new gameObject", _actualScene->getBuildIndex());
				refresh();
				GESA_WARNING("SceneHierarchyPanel::createGameObject - Trying to create child of non transform object");
				return;
			}

			Scene::GameObject* child = Scene::Scenes::instantiate("new gameObject", _actualScene->getBuildIndex());

			child->getComponent<Scene::Transform>()->setParent(t);
			refresh();
		}

		void SceneHierarchyPanel::deleteGameObject(Scene::GameObject* go)
		{
			if (go == nullptr) return;

			if (_actualScene == nullptr) return;

			Scene::Scenes::remove(go);
		}

		void SceneHierarchyPanel::reparentGameObject(Scene::GameObject* go, Scene::GameObject* newParent)
		{
			Scene::Transform* goTransform = go->getComponent<Scene::Transform>();

			if (goTransform == nullptr) return;

			if (newParent == nullptr)
			{
				goTransform->setParent(nullptr);
				return;
			}

			Scene::Transform* parentTransform = newParent->getComponent<Scene::Transform>();

			if (parentTransform == nullptr) return;

			goTransform->setParent(parentTransform);
		}

		void SceneHierarchyPanel::saveScene()
		{
			if (_actualScene == nullptr) return;

			Scene::Scenes::saveSceneById(_actualScene->getBuildIndex());
		}

		void SceneHierarchyPanel::selectGo(Scene::GameObject* go)
		{
			GESA::Event::EventBus::publish<GESA::Editor::Event::GameObjectSelectedEvent>({ go });
			_selectedGO = go;
		}
	}
}