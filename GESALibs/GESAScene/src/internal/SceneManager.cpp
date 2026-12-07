#include <nlohmann/json.hpp>
#include "interfaces/Log.h"
#include "File.h"

#include "SceneManager.h"
#include "Scene.h"
#include "SceneSerializer.h"

#include "Transform.h"


namespace GESA
{
	namespace Scene
	{
		uint64_t SceneManager::_defaultBuildIndex = UINT64_MAX;

		// ISystem
		//Loads the default scene configured
		void SceneManager::onInit()
		{
			GESA_VERBOSE("SceneManager::onInit() - initialized, loading default scene");

			if (Scene::_mode == ExecutionMode::Running)
			{
				load(_defaultBuildIndex);

				if (!ensureLoaded(_defaultBuildIndex))
				{
					GESA_ERROR("SceneManager::onInit - could not load default scene");
				}
			}
		}

		void SceneManager::onUpdate()
		{
			for (IScene* s : _activeScenes)
			{
				if (!s->getActive()) continue; //Scene also checks the active of its components, but this is for safety

				s->onUpdate();
			}
		}

		void SceneManager::onDestroy()
		{
			//registry's destructor will clean up loaded scenes and maps
			_activeScenes.clear();
		}

		// Scene queries 
		uint64_t SceneManager::getSceneIdByName(const std::string& name)
		{
			return _registry.getSceneIdByName(name);
		}

		uint64_t SceneManager::getSceneIdByPath(const std::string& path)
		{
			return _registry.getSceneIdByPath(path);
		}

		const std::string& SceneManager::getSceneNameById(uint64_t bi)
		{
			return _registry.getSceneNameById(bi);
		}

		const std::string& SceneManager::getSceneNameByPath(const std::string& path)
		{
			return _registry.getSceneNameByPath(path);
		}

		const std::string& SceneManager::getScenePathById(uint64_t bi)
		{
			return _registry.getScenePathById(bi);
		}

		const std::string& SceneManager::getScenePathByName(const std::string& name)
		{
			return _registry.getScenePathByName(name);
		}

		IScene* SceneManager::getSceneById(uint64_t bi)
		{
			return _registry.getSceneById(bi);
		}

		IScene* SceneManager::getSceneByName(const std::string& name)
		{
			return _registry.getSceneByName(name);
		}

		IScene* SceneManager::getSceneByPath(const std::string& path)
		{
			return _registry.getSceneByPath(path);
		}

		bool SceneManager::isSceneLoaded(uint64_t bi)
		{
			return _registry.isSceneLoaded(bi);
		}

		// Load / Unload

		//Loads a scene without modifying the rest 
		void SceneManager::loadAdditive(uint64_t bi)
		{
			if (!ensureLoaded(bi)) return;

			IScene* s = _registry.getSceneById(bi);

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

		//Unloads a scene without modifying the rest
		void SceneManager::unloadAdditive(uint64_t bi)
		{
			IScene* s = _registry.getSceneById(bi);

			if (s == nullptr)
			{
				GESA_WARNING("SceneManager::unloadAdditive - Scene not found with buildIndex: " << bi);
				return;
			}

			_activeScenes.erase(std::remove(_activeScenes.begin(), _activeScenes.end(), s), _activeScenes.end());

			_registry.detachScene(bi);

			GESA_LOG("SceneManager::unloadAdditive - Scene unloaded: " << bi);
		}

		//Loads a scene modifying the rest, unloading all (by buildIndex, loads from file if needed)
		void SceneManager::load(uint64_t bi)
		{
			if (!ensureLoaded(bi)) return;

			IScene* s = _registry.getSceneById(bi);

			if (s == nullptr)
			{
				GESA_WARNING("SceneManager::load - Scene not found with buildIndex: " << bi);
				return;
			}

			//Unload all currently active scenes except the one we want
			for (IScene* active : _activeScenes)
			{
				if (active != s)
				{
					_registry.detachScene(active->getBuildIndex());
				}
			}

			_activeScenes.clear();
			_activeScenes.push_back(s);

			GESA_LOG("SceneManager::load - Scene loaded (exclusive): " << bi);
		}

		//Unloads all scenes from memory
		void SceneManager::unload()
		{
			for (IScene* active : _activeScenes)
			{
				_registry.detachScene(active->getBuildIndex());
			}

			_activeScenes.clear();
			GESA_LOG("SceneManager::unload - All scenes unloaded");
		}

		// GameObjects & Components
		IGameObject* SceneManager::instantiate(const std::string& name, uint64_t scene)
		{
			IScene* s = _registry.getSceneById(scene);

			if (s == nullptr)
			{
				GESA_WARNING("SceneManager::instantiate - Scene not found with buildIndex: " << scene);
				return nullptr;
			}

			IGameObject* gO = s->instantiate(name);
			addComponent(gO, typeid(Transform));

			return gO;
		}

		void SceneManager::remove(IGameObject* go)
		{
			if (go == nullptr)
			{
				GESA_WARNING("SceneManager::remove - Tried to remove a null GameObject");
				return;
			}

			IScene* s = _registry.getSceneById(go->getSceneId());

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

			IScene* s = _registry.getSceneById(go->getSceneId());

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

			IScene* s = _registry.getSceneById(go->getSceneId());

			if (s == nullptr)
			{
				GESA_ERROR("SceneManager::removeComponent - Scene not found for GameObject: " << go->getName());
				return;
			}

			s->removeComponent(go, type);
		}

		IGameObject* SceneManager::getGameObjectOfType(const std::type_index& type, uint64_t bi)
		{
			IScene* s = _registry.getSceneById(bi);

			if (s == nullptr)
			{
				GESA_WARNING("SceneManager::getGameObjectOfType - Scene not found with buildIndex: " << bi);
				return nullptr;
			}

			return s->getGameObjectOfType(type);
		}

		IGameObject* SceneManager::getGameObject(const uint64_t goId, uint64_t scene)
		{
			IScene* s = _registry.getSceneById(scene);

			if (s == nullptr)
			{
				GESA_WARNING("SceneManager::getGameObject - Scene not found with buildIndex: " << scene);
				return nullptr;
			}

			return s->getGameObject(goId);
		}

		std::vector<IGameObject*> SceneManager::getGameObjectsOfType(const std::type_index& type, uint64_t bi)
		{
			IScene* s = _registry.getSceneById(bi);

			if (s == nullptr)
			{
				GESA_WARNING("SceneManager::getGameObjectsOfType - Scene not found with buildIndex: " << bi);
				return {};
			}

			return s->getGameObjectsOfType(type);
		}

		std::vector<IGameObject*> SceneManager::getAllGameObjects(uint64_t scene)
		{
			IScene* s = _registry.getSceneById(scene);

			if (s == nullptr)
			{
				GESA_WARNING("SceneManager::getAllGameObjects - Scene not found: " << scene);
				return {};
			}

			return s->getAllGameObjects();
		}

		// Protected

		//Receives parsed scenes config, delegates scene registration to registry, keeps manager-level config
		bool SceneManager::configure(ScenesConfig& config)
		{
			if (config.maxGoId == UINT64_MAX)
			{
				GESA_ERROR("SceneManager::configure - No valid maxGoId");
				return false;
			}

			if (config.defaultSceneIndex == UINT64_MAX)
			{
				GESA_ERROR("SceneManager::configure - No valid default scene bi");
				return false;
			}

			if (!_registry.configure(config))
			{
				GESA_ERROR("SceneManager::configure - Registry failed to configure");
				return false;
			}

			Scene::_gId = config.maxGoId + 1;

			if (_registry.getSceneNameById(config.defaultSceneIndex).empty())
			{
				GESA_ERROR("SceneManager::configure - Default scene build index is not assigned to an actual scene");
				return false;
			}

			_defaultBuildIndex = config.defaultSceneIndex;

			GESA_LOG("SceneManager::configure - Configured (default bi: " << _defaultBuildIndex << ", maxGoId: " << config.maxGoId << ")");
			return true;
		}

		ScenesConfig SceneManager::dumpConfig()
		{
			ScenesConfig config = _registry.dumpConfig();
			config.maxGoId = Scene::_gId;
			config.defaultSceneIndex = _defaultBuildIndex;
			return config;
		}

		void SceneManager::setDefaultScene(uint64_t bi)
		{
			if (_registry.getSceneNameById(bi).empty())
			{
				GESA_WARNING("SceneManager::setDefaultScene - Scene does not exist with bi: " << bi);
				return;
			}

			_defaultBuildIndex = bi;

			GESA_LOG("SceneManager::setDefaultScene - Default bi changed to " << bi);
		}

		void SceneManager::setExecutionMode(ExecutionMode mode)
		{
			Scene::_mode = mode;
		}

		//method to create an empty scene with auto-generated bi
		IScene* SceneManager::createScene(const std::string& name, const std::string& dir)
		{
			std::string path = dir.empty() ? (name + ".scene") : (dir + "/" + name + ".scene");

			uint64_t bi = _registry.registerScene(name, path);
			if (bi == UINT64_MAX)
			{
				GESA_ERROR("SceneManager::createScene - Failed to register scene: " << name);
				return nullptr;
			}

			Scene* scene = new Scene();
			scene->setBuildIndex(bi);
			scene->setName(name);

			if (!_registry.attachScene(bi, scene))
			{
				delete scene;
				_registry.removeScene(bi);
				GESA_ERROR("SceneManager::createScene - Failed to attach scene: " << name);
				return nullptr;
			}

			scene->onInit();

			saveScene(bi);

			GESA_LOG("SceneManager::createScene - Scene created: " << name << " (buildIndex: " << bi << ")");
			return scene;
		}

		//method to create an empty scene with known bi (used during deserialization flows)
		IScene* SceneManager::createScene(const std::string& name, const std::string& dir, uint64_t bi)
		{
			std::string path = dir.empty() ? (name + ".scene") : (dir + "/" + name + ".scene");

			if (!_registry.registerScene(name, path, bi))
			{
				GESA_ERROR("SceneManager::createScene - Failed to register scene: " << name);
				return nullptr;
			}

			Scene* scene = new Scene();
			scene->setBuildIndex(bi);
			scene->setName(name);

			if (!_registry.attachScene(bi, scene))
			{
				delete scene;
				_registry.removeScene(bi);
				GESA_ERROR("SceneManager::createScene - Failed to attach scene: " << name);
				return nullptr;
			}

			scene->onInit();

			GESA_LOG("SceneManager::createScene - Scene created from serialization: " << name << " (buildIndex: " << bi << ")");
			return scene;
		}

		bool SceneManager::removeScene(uint64_t bi)
		{
			std::string path = getScenePathById(bi);
			if (path == "") return false;

			//remove from active list if present
			IScene* s = _registry.getSceneById(bi);
			if (s != nullptr)
			{
				_activeScenes.erase(std::remove(_activeScenes.begin(), _activeScenes.end(), s), _activeScenes.end());
			}

			return _registry.removeScene(bi) && File::File::remove(path);
		}

		bool SceneManager::renameScene(uint64_t bi, const std::string& newName)
		{
			std::string oldPath = getScenePathById(bi);

			if (oldPath == "") return false;
			if (!_registry.renameScene(bi, newName)) return false;

			//rename the old and new path
			std::string newPath = oldPath;
			size_t lastSlash = newPath.rfind('/');
			if (lastSlash != std::string::npos)
			{
				newPath = newPath.substr(0, lastSlash + 1) + newName + ".scene";
			}
			else
			{
				newPath = newName + ".scene";
			}

			return File::File::rename(oldPath, newPath);
		}

		bool SceneManager::moveScene(uint64_t bi, const std::string& newPath)
		{
			std::string oldPath = getScenePathById(bi);
			if (oldPath == "") return false;

			return _registry.moveScene(bi, newPath) && File::File::move(oldPath, newPath);
		}

		// Private

		//Ensures a scene is loaded by buildIndex, reads from file if needed
		bool SceneManager::ensureLoaded(uint64_t bi)
		{
			//if already in memory, nothing to do
			if (_registry.isSceneLoaded(bi)) return true;

			//get path from registry
			const std::string& path = _registry.getScenePathById(bi);

			if (path.empty())
			{
				GESA_WARNING("SceneManager::ensureLoaded - No path registered for buildIndex: " << bi);
				return false;
			}

			//read scene file
			File::FileHandle handle = File::File::open(path, File::FileMode::READ);
			File::FileReadResult result = File::File::read(handle);
			File::File::close(handle);

			if (!result.succeeded())
			{
				GESA_ERROR("SceneManager::ensureLoaded - Failed to read scene file: " << path << " (" << result.errorMessage << ")");
				return false;
			}

			//parse JSON
			nlohmann::json sceneJson;

			try
			{
				sceneJson = nlohmann::json::parse(result.data.begin(), result.data.end());
			}
			catch (const nlohmann::json::parse_error& e)
			{
				GESA_ERROR("SceneManager::ensureLoaded - Failed to parse scene JSON: " << e.what());
				return false;
			}

			//deserialize
			Scene* s = new Scene();
			s->onInit();
			SceneSerializer::deserialize(sceneJson, s);

			//validate bi matches what the registry expects
			if (s->getBuildIndex() != bi)
			{
				GESA_WARNING("SceneManager::ensureLoaded - File bi " << s->getBuildIndex() << " does not match expected bi " << bi);
				s->onDestroy();
				delete s;
				return false;
			}

			//hand it to the registry
			if (!_registry.attachScene(bi, s))
			{
				s->onDestroy();
				delete s;
				return false;
			}

			//fix up transforms
			for (IGameObject* go : s->getAllGameObjects())
			{
				Transform* t = static_cast<Transform*>(go->getComponent(typeid(Transform)));
				if (t) t->setup();
			}

			GESA_LOG("SceneManager::ensureLoaded - Scene loaded from file: " << bi);
			return true;
		}

		// Save
		void SceneManager::saveScene(uint64_t bi)
		{
			IScene* s = _registry.getSceneById(bi);

			if (s == nullptr)
			{
				GESA_WARNING("SceneManager::saveScene - Scene not loaded with buildIndex: " << bi);
				return;
			}

			const std::string& path = _registry.getScenePathById(bi);

			if (path.empty())
			{
				GESA_WARNING("SceneManager::saveScene - No path registered for buildIndex: " << bi);
				return;
			}

			//serialize
			nlohmann::json sceneJson = SceneSerializer::serialize(static_cast<Scene*>(s));

			std::string jsonStr = sceneJson.dump(4);
			std::vector<uint8_t> data(jsonStr.begin(), jsonStr.end());

			//write to file
			File::FileHandle handle = File::File::open(path, File::FileMode::WRITE, true);
			File::FileWriteResult result = File::File::write(handle, data);
			File::File::close(handle);

			if (!result.succeeded())
			{
				GESA_ERROR("SceneManager::saveScene - Failed to write scene file: " << path << " (" << result.errorMessage << ")");
				return;
			}

			GESA_LOG("SceneManager::saveScene - Scene saved: " << bi << " (path: " << path << ")");
		}
	}
}