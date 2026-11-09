#include <imgui.h>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>

#include "Panels/SceneHierarchyPanel.h"
#include "Editor/EditorEvents.h"
#include "Editor/EditorState.h"
#include "Scene.h"
#include "Scenes.h"
#include "Transform.h"

namespace GESA
{
	namespace Editor
	{
		SceneHierarchyPanel::SceneHierarchyPanel()
		{
			_pendingRebuild = false;
			_pendingRebuildScene = 0;
		}

		void SceneHierarchyPanel::onInit()
		{
			EditorPanel::onInit();

			_scenedOpenedSubId = Event::EventBus::subscribe<SceneOpenedEvent>([this](SceneOpenedEvent event) {
				loadScene(event.path);
			});

			_createSubId = Event::EventBus::subscribe<ObjectCreateEvent>([this](ObjectCreateEvent event) {
				Scene::GameObject* go = Scene::Scenes::instantiate("New GameObject", event.sceneIndex);
				if (go == nullptr) return;

				// If has parent, reparent
				if (event.parentGoId != UINT64_MAX)
				{
					Scene::GameObject* parentGo = Scene::Scenes::getGameObject(event.parentGoId, event.sceneIndex);
					if (parentGo != nullptr)
					{
						Scene::Transform* parentT = parentGo->getComponent<Scene::Transform>();
						Scene::Transform* childT = go->getComponent<Scene::Transform>();
						if (parentT != nullptr && childT != nullptr)
						{
							childT->setParent(parentT);
						}
					}
				}

				_pendingRebuild = true;
				_pendingRebuildScene = event.sceneIndex;
			});

			_deleteSubId = Event::EventBus::subscribe<ObjectDeleteEvent>([this](ObjectDeleteEvent event) {
				Scene::GameObject* go = Scene::Scenes::getGameObject(event.goId, event.sceneIndex);
				if (go == nullptr) return;

				Scene::Scenes::remove(go);
				_pendingRebuild = true;
				_pendingRebuildScene = event.sceneIndex;
			});

			_renameSubId = Event::EventBus::subscribe<ObjectRenameEvent>([this](ObjectRenameEvent event) {
				Scene::GameObject* go = Scene::Scenes::getGameObject(event.goId, event.sceneIndex);
				if (go == nullptr) return;

				go->setName(event.newName);
			});

			_reparentSubId = Event::EventBus::subscribe<ObjectReparentEvent>([this](ObjectReparentEvent event) {
				Scene::GameObject* go = Scene::Scenes::getGameObject(event.goId, event.sceneIndex);
				if (go == nullptr) return;

				Scene::Transform* childT = go->getComponent<Scene::Transform>();
				if (childT == nullptr) return;

				if (event.newParentGoId == UINT64_MAX)
				{
					// Unparent
					childT->setParent(nullptr);
				}
				else
				{
					Scene::GameObject* parentGo = Scene::Scenes::getGameObject(event.newParentGoId, event.sceneIndex);
					if (parentGo != nullptr)
					{
						Scene::Transform* parentT = parentGo->getComponent<Scene::Transform>();
						if (parentT != nullptr)
						{
							childT->setParent(parentT);
						}
					}
				}

				_pendingRebuild = true;
				_pendingRebuildScene = event.sceneIndex;
			});
		}

		void SceneHierarchyPanel::onDraw()
		{
			if (_pendingRebuild)
			{
				rebuildHierarchy(_pendingRebuildScene);
				_pendingRebuild = false;
			}

			ImGui::Begin("Scene Hierarchy");

			// Save button
			if (ImGui::Button("Save"))
			{
				saveAllScenes();
			}

			ImGui::SameLine();
			ImGui::Text("(Ctrl+S)");

			// Ctrl+S shortcut
			if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S))
			{
				saveAllScenes();
			}

			ImGui::Separator();

			// Draw all active scenes
			for (std::pair<const uint64_t, SceneHierarchyNode*>& entry : _roots)
			{
				entry.second->onDraw();
			}

			ImGui::End();
		}

		void SceneHierarchyPanel::onDestroy()
		{
			Event::EventBus::unsubscribe<SceneOpenedEvent>(_scenedOpenedSubId);
			Event::EventBus::unsubscribe<ObjectCreateEvent>(_createSubId);
			Event::EventBus::unsubscribe<ObjectDeleteEvent>(_deleteSubId);
			Event::EventBus::unsubscribe<ObjectRenameEvent>(_renameSubId);
			Event::EventBus::unsubscribe<ObjectReparentEvent>(_reparentSubId);

			// Free root nodes
			for (std::pair<const uint64_t, SceneHierarchyNode*>& entry : _roots)
			{
				entry.second->onDestroy();
				delete entry.second;
			}
			_roots.clear();

			EditorPanel::onDestroy();
		}

		void SceneHierarchyPanel::loadScene(const std::string& path)
		{
			// Read scene json to get the name
			std::ifstream file(path);
			if (!file.is_open()) return;

			nlohmann::json sceneJson = nlohmann::json::parse(file);
			file.close();

			if (!sceneJson.contains("bi")) return;

			// Clear previous roots
			for (std::pair<const uint64_t, SceneHierarchyNode*>& entry : _roots)
			{
				entry.second->onDestroy();
				delete entry.second;
			}
			_roots.clear();

			// Load the scene by name
			uint64_t bi = sceneJson.value("bi", (uint64_t)0);
			Scene::Scenes::load(bi);
	
			Scene::Scene* scene = Scene::Scenes::getScene(bi);
			if (!scene) return;

			buildHierarchy(scene);

			GESA_LOG("Scene loaded");
		}

		void SceneHierarchyPanel::buildHierarchy(Scene::Scene* scene)
		{
			uint64_t bi = scene->getBuildIndex();

			// Create root node for the scene
			SceneHierarchyNode* root = new SceneHierarchyNode(scene->getName(), bi);
			_roots[bi] = root;

			// Only add root-level GOs (those without a parent Transform)
			std::vector<Scene::GameObject*> objects = Scene::Scenes::getAllGameObjects(bi);
			for (Scene::GameObject* go : objects)
			{
				Scene::Transform* t = go->getComponent<Scene::Transform>();
				if (t != nullptr && t->getParent() != nullptr) continue; // skip children, they are added recursively

				SceneHierarchyNode* child = new SceneHierarchyNode(go, bi);
				child->onInit(); // generates children from transform hierarchy
				root->getChildren().push_back(child);
			}
		}

		void SceneHierarchyPanel::rebuildHierarchy(uint64_t sceneIndex)
		{
			// Find and destroy existing root
			std::unordered_map<uint64_t, SceneHierarchyNode*>::iterator it = _roots.find(sceneIndex);
			if (it != _roots.end())
			{
				it->second->onDestroy();
				delete it->second;
				_roots.erase(it);
			}

			Scene::Scene* scene = Scene::Scenes::getScene(sceneIndex);
			if (scene == nullptr) return;

			buildHierarchy(scene);
		}

		void SceneHierarchyPanel::saveAllScenes()
		{
			for (std::pair<const uint64_t, SceneHierarchyNode*>& entry : _roots)
			{
				Scene::Scenes::saveScene(entry.first);
			}

			EditorState::getOpenedProject()->regenerateProjectFiles();

			GESA_LOG("All scenes saved");
		}
	}
}
