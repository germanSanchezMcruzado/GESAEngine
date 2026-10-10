#include "SceneManager.h"
#include "Scene.h"

#include "interfaces/Log.h"

namespace GESA
{
	namespace Scene
	{
		uint64_t SceneManager::_globalSceneBuildingIndex = 1;

		// ISystem
		void SceneManager::onInit()
		{
			GESA_VERBOSE("SceneManager initialized");
		}

		void SceneManager::onUpdate()
		{
			for (IScene * s : _activeScenes)
			{
				if (!s->getActive()) continue; //Scene also checks the active of its components, but this is for safety

				s->onUpdate();
			}
		}

		void SceneManager::onDestroy()
		{
			for (auto& pair : _scenes)
			{
				pair.second->onDestroy();
				delete pair.second;
			}

			_scenes.clear();
			_nameToIdMap.clear();
			_activeScenes.clear();
			_loadedScenes.clear();
		}

		// Getters
		uint64_t SceneManager::getSceneId(const std::string& name)
		{
			auto it = _nameToIdMap.find(name);

			if (it == _nameToIdMap.end())
			{
				GESA_LOG("SceneManager::getSceneId - Scene not found: " << name);
				return 0;
			}

			return it->second;
		}

		const std::string& SceneManager::getSceneName(uint64_t bi)
		{
			static const std::string empty = "";

			IScene* s = getScene(bi);

			if (!s)
			{
				GESA_LOG("SceneManager::getSceneName - Scene not found with buildIndex: " << bi);
				return empty;
			}

			return s->getName();
		}

		// Load / Unload

		//Loads a scene withouth modyfing the rest (by buildIndex, scene must already be loaded in memory)
		void SceneManager::loadAdditive(uint64_t bi)
		{
			IScene* s = getScene(bi);

			if (s == nullptr)
			{
				GESA_WARNING("SceneManager::loadAdditive - Scene not found with buildIndex: " << bi);
				return;
			}

			for (IScene* scene : _activeScenes)
			{
				if (scene == s)
				{
					GESA_LOG("SceneManager::loadAdditive - Scene already active: " << bi);
					return;
				}
			}

			_activeScenes.push_back(s);
			GESA_LOG("SceneManager::loadAdditive - Scene loaded: " << bi);
		}

		//Loads a scene without modyfing the rest (by name, loads from file if needed)
		void SceneManager::loadAdditive(const std::string& name)
		{
			if (!ensureLoaded(name)) return;

			IScene* s = getScene(name);

			if (s == nullptr) return;

			for (IScene* scene : _activeScenes)
			{
				if (scene == s)
				{
					GESA_LOG("SceneManager::loadAdditive - Scene already active: " << name);
					return;
				}
			}

			_activeScenes.push_back(s);
			GESA_LOG("SceneManager::loadAdditive - Scene loaded: " << name);
		}

		//Unloads a scene without modyfing the rest
		void SceneManager::unloadAdditive(uint64_t bi)
		{
			IScene* s = getScene(bi);

			if (s == nullptr)
			{
				GESA_WARNING("SceneManager::unloadAdditive - Scene not found with buildIndex: " << bi);
				return;
			}

			_activeScenes.erase(std::remove(_activeScenes.begin(), _activeScenes.end(), s), _activeScenes.end());

			unloadScene(s);

			GESA_LOG("SceneManager::unloadAdditive - Scene unloaded: " << bi);
		}

		//Unloads a scene without modyfing the rest
		void SceneManager::unloadAdditive(const std::string& name)
		{
			IScene* s = getScene(name);

			if (s == nullptr)
			{
				GESA_WARNING("SceneManager::unloadAdditive - Scene not found: " << name);
				return;
			}

			_activeScenes.erase(std::remove(_activeScenes.begin(), _activeScenes.end(), s), _activeScenes.end());

			unloadScene(s);

			GESA_LOG("SceneManager::unloadAdditive - Scene unloaded: " << name);
		}

		//Loads a scene modyfing the rest, unloading all (by buildIndex, scene must already be loaded in memory)
		void SceneManager::load(uint64_t bi)
		{
			IScene* s = getScene(bi);

			if (s == nullptr)
			{
				GESA_WARNING("SceneManager::load - Scene not found with buildIndex: " << bi);
				return;
			}

			//Unload all currently active scenes
			for (IScene* active : _activeScenes)
			{
				if (active != s)
				{
					unloadScene(active);
				}
			}

			_activeScenes.clear();

			_activeScenes.push_back(s);
			GESA_LOG("SceneManager::load - Scene loaded (exclusive): " << bi);
		}

		//Loads a scene modyfing the rest, unloading all (by name, loads from file if needed)
		void SceneManager::load(const std::string& name)
		{
			if (!ensureLoaded(name)) return;

			IScene* s = getScene(name);

			if (s == nullptr) return;

			//Unload all currently active scenes
			for (IScene* active : _activeScenes)
			{
				if (active != s)
				{
					unloadScene(active);
				}
			}

			_activeScenes.clear();

			_activeScenes.push_back(s);
			GESA_LOG("SceneManager::load - Scene loaded (exclusive): " << name);
		}

		//Unloads all scenes from memory
		void SceneManager::unload()
		{
			for (IScene* active : _activeScenes)
			{
				unloadScene(active);
			}

			_activeScenes.clear();
			GESA_LOG("SceneManager::unload - All scenes unloaded");
		}

		// GameObjects & Components
		IGameObject* SceneManager::instantiate(const std::string& name, uint64_t scene)
		{
			IScene* s = getScene(scene);

			if (s == nullptr)
			{
				GESA_WARNING("SceneManager::instantiate - Scene not found with buildIndex: " << scene);
				return nullptr;
			}

			return s->instantiate(name);
		}

		void SceneManager::remove(IGameObject* go)
		{
			if (go == nullptr)
			{
				GESA_WARNING("SceneManager::remove - Tried to remove a null GameObject");
				return;
			}

			IScene* s = getScene(go->getSceneId());

			if (s == nullptr)
			{
				GESA_ERROR("SceneManager::remove - Scene not found for GameObject: " << go->getName());
				return;
			}

			s->remove(go);
		}

		IComponent* SceneManager::addComponent(IGameObject* go, const std::type_index& type)
		{
			if (go == nullptr)
			{
				GESA_WARNING("SceneManager::addComponent - Tried to add component to a null GameObject");
				return nullptr;
			}

			IScene* s = getScene(go->getSceneId());

			if (s == nullptr)
			{
				GESA_ERROR("SceneManager::addComponent - Scene not found for GameObject: " << go->getName());
				return nullptr;
			}

			return s->addComponent(go, type);
		}

		void SceneManager::removeComponent(IGameObject* go, const std::type_index& type)
		{
			if (go == nullptr)
			{
				GESA_WARNING("SceneManager::removeComponent - Tried to remove component from a null GameObject");
				return;
			}

			IScene* s = getScene(go->getSceneId());

			if (s == nullptr)
			{
				GESA_ERROR("SceneManager::removeComponent - Scene not found for GameObject: " << go->getName());
				return;
			}

			s->removeComponent(go, type);
		}

		IGameObject* SceneManager::getGameObjectOfType(const std::type_index& type, uint64_t bi)
		{
			IScene* s = getScene(bi);

			if (s == nullptr)
			{
				GESA_WARNING("SceneManager::getGameObjectOfType - Scene not found with buildIndex: " << bi);
				return nullptr;
			}

			return s->getGameObjectOfType(type);
		}

		std::vector<IGameObject*> SceneManager::getGameObjectsOfType(const std::type_index& type, uint64_t bi)
		{
			IScene* s = getScene(bi);

			if (s == nullptr)
			{
				GESA_WARNING("SceneManager::getGameObjectsOfType - Scene not found with buildIndex: " << bi);
				return {};
			}

			return s->getGameObjectsOfType(type);
		}

		// Scene access
		IScene* SceneManager::getScene(uint64_t bi)
		{
			auto it = _scenes.find(bi);

			if (it == _scenes.end()) return nullptr;

			return it->second;
		}

		IScene* SceneManager::getScene(const std::string& name)
		{
			auto it = _nameToIdMap.find(name);

			if (it == _nameToIdMap.end()) return nullptr;

			return _scenes[it->second];
		}

		// Protected
		//method to create an empty scene that has not been serialized and it has no id assigned
		IScene* SceneManager::createScene(const std::string& name)
		{
			if (_nameToIdMap.find(name) != _nameToIdMap.end())
			{
				GESA_WARNING("SceneManager::createScene - Scene already exists with name: " << name);
				return nullptr;
			}

			IScene* scene = new Scene();

			if (scene == nullptr)
			{
				GESA_ERROR("SceneManager::createScene - Failed to allocate Scene: " << name);
				return nullptr;
			}

			scene->setBuildIndex(_globalSceneBuildingIndex++);
			scene->setName(name);

			_scenes[scene->getBuildIndex()] = scene;
			_nameToIdMap[name] = scene->getBuildIndex();
			_loadedScenes[name] = true;

			scene->onInit();

			GESA_LOG("SceneManager::createScene - Scene created: " << name << " (buildIndex: " << scene->getBuildIndex() << ")");

			return scene;
		}

		//method to create an empty scene that has been serialized and it has id assigned
		IScene* SceneManager::createScene(const std::string& name, uint64_t bi)
		{
			if (_scenes.find(bi) != _scenes.end())
			{
				GESA_WARNING("SceneManager::createScene - Scene already exists with buildIndex: " << bi);
				return nullptr;
			}

			if (_nameToIdMap.find(name) != _nameToIdMap.end())
			{
				GESA_WARNING("SceneManager::createScene - Scene already exists with name: " << name);
				return nullptr;
			}

			IScene* scene = new Scene();

			if (scene == nullptr)
			{
				GESA_ERROR("SceneManager::createScene - Failed to allocate Scene: " << name);
				return nullptr;
			}

			scene->setBuildIndex(bi);
			scene->setName(name);

			_scenes[scene->getBuildIndex()] = scene;
			_nameToIdMap[name] = scene->getBuildIndex();
			_loadedScenes[name] = true;

			if (bi >= _globalSceneBuildingIndex)
			{
				_globalSceneBuildingIndex = bi + 1;
			}

			scene->onInit();

			GESA_LOG("SceneManager::createScene - Scene created from serialization: " << name << " (buildIndex: " << bi << ")");

			return scene;
		}

		void SceneManager::removeScene(const std::string& name)
		{
			IScene* s = getScene(name);

			if (s == nullptr)
			{
				GESA_WARNING("SceneManager::removeScene - Scene not found: " << name);
				return;
			}

			uint64_t bi = s->getBuildIndex();

			//Remove from active scenes if it was active
			_activeScenes.erase(std::remove(_activeScenes.begin(), _activeScenes.end(), s), _activeScenes.end());

			s->onDestroy();

			delete s;

			_scenes.erase(bi);
			_nameToIdMap.erase(name);
			_loadedScenes.erase(name);
			_scenePaths.erase(name);

			GESA_LOG("SceneManager::removeScene - Scene removed: " << name << " (buildIndex: " << bi << ")");
		}

		// Private

		//Registers a scene by name and path without loading it into memory
		void SceneManager::registerScene(const std::string& name, const std::string& path)
		{
			if (_scenePaths.find(name) != _scenePaths.end())
			{
				GESA_WARNING("SceneManager::registerScene - Scene already registered: " << name);
				return;
			}

			_scenePaths[name] = path;
			_loadedScenes[name] = false;

			GESA_LOG("SceneManager::registerScene - Scene registered: " << name << " (path: " << path << ")");
		}

		//Ensures a scene is loaded in memory, deserializes from file if needed
		bool SceneManager::ensureLoaded(const std::string& name)
		{
			//Check if already loaded in memory
			auto loadedIt = _loadedScenes.find(name);

			if (loadedIt != _loadedScenes.end() && loadedIt->second)
			{
				return true;
			}

			//Check if we have a path registered for this scene
			auto pathIt = _scenePaths.find(name);

			if (pathIt == _scenePaths.end())
			{
				GESA_WARNING("SceneManager::ensureLoaded - No path registered for scene: " << name);
				return false;
			}

			//TODO: Call SceneSerializer to deserialize the scene from pathIt->second
			//The serializer will call createScene(name, bi), instantiate, addComponent, etc.
			GESA_WARNING("SceneManager::ensureLoaded - Serialization not implemented yet for scene: " << name);
			return false;
		}

		//Unloads a scene from memory, calls destroy, frees memory, marks as not loaded so it can be reloaded from file later
		void SceneManager::unloadScene(IScene* s)
		{
			if (s == nullptr) return;

			std::string name = s->getName();
			uint64_t bi = s->getBuildIndex();

			s->onDestroy();

			delete s;

			_scenes.erase(bi);
			_nameToIdMap.erase(name);
			_loadedScenes[name] = false;

			GESA_LOG("SceneManager::unloadScene - Scene unloaded from memory: " << name << " (buildIndex: " << bi << ")");
		}
	}
}
