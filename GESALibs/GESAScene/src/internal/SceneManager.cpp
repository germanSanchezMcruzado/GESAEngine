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
		uint64_t SceneManager::_globalSceneBuildingIndex = 1;
		uint64_t SceneManager::_defaultBuildIndex = -1;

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
			for (IScene * s : _activeScenes)
			{
				if (!s->getActive()) continue; //Scene also checks the active of its components, but this is for safety

				s->onUpdate();
			}
		}

		void SceneManager::onDestroy()
		{
			for (std::pair<const uint64_t, IScene*>& pair : _scenes)
			{
				pair.second->onDestroy();
				delete pair.second;
			}

			_scenes.clear();
			_nameToIdMap.clear();
			_biToNameMap.clear();
			_activeScenes.clear();
			_loadedScenes.clear();
		}

		// Getters
		//gets by name or path
		uint64_t SceneManager::getSceneId(const std::string& name)
		{

			std::string finalName = name;
			for (std::pair<std::string, std::string> pair : _scenePaths)
			{
				if (pair.second == name)
				{
					//we found the path (it was a path)
					finalName = pair.first;
					break;
				}
			}

			std::unordered_map<std::string, uint64_t>::iterator it = _nameToIdMap.find(finalName);

			if (it == _nameToIdMap.end())
			{
				GESA_LOG("SceneManager::getSceneId - Scene not found: " << finalName);
				return UINT64_MAX;
			}
			else
			{
				return it->second;
			}

			return UINT64_MAX;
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

		//Loads a scene withouth modyfing the rest (by buildIndex, loads from file if needed)
		void SceneManager::loadAdditive(uint64_t bi)
		{
			if (!ensureLoaded(bi)) return;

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

		//Loads a scene modyfing the rest, unloading all (by buildIndex, loads from file if needed)
		void SceneManager::load(uint64_t bi)
		{
			if (!ensureLoaded(bi)) return;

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

		//Loads a scene modyfing the rest, unloading all (by name, loads from file if needed) loads from path OR name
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

			IGameObject * gO = s->instantiate(name);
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

		IGameObject* SceneManager::getGameObject(const uint64_t goId, uint64_t scene)
		{
			IScene* s = getScene(scene);

			if (s == nullptr)
			{
				GESA_WARNING("SceneManager::getGameObject - Scene not found with buildIndex: " << scene);
				return nullptr;
			}

			return s->getGameObject(goId);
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
			std::unordered_map<uint64_t, IScene*>::iterator it = _scenes.find(bi);

			if (it == _scenes.end()) return nullptr;

			return it->second;
		}

		IScene* SceneManager::getScene(const std::string& name)
		{
			std::unordered_map<std::string, uint64_t>::iterator it = _nameToIdMap.find(name);

			if (it != _nameToIdMap.end())
			{
				return _scenes[it->second];
			}

			// Try by path
			for (std::pair<std::string, std::string> pair : _scenePaths)
			{
				if (pair.second == name)
				{
					return getScene(pair.first);
				}
			}

			return nullptr;
		}

		// Protected


		//Receives parsed scenes config and registers all scenes with their paths, buildIndexes, and sets up counters
		bool SceneManager::configure(ScenesConfig& config)
		{
			if (config.scenes.empty())
			{
				GESA_ERROR("SceneManager::configure - No scenes in config");
				return false;
			}

			if (config.maxGoId == UINT64_MAX)
			{
				GESA_ERROR("SceneManager::configure - No valid maxGoId");
				return false;
			}

			if (config.defaultSceneIndex == UINT64_MAX)
			{
				GESA_ERROR("SceneManager::configure - No valid scene bi");
				return false;
			}

			//Register all scenes and track max counters
			uint64_t maxBi = 0;

			for (const SceneEntry& entry : config.scenes)
			{
				if (entry.name.empty() || entry.path.empty())
				{
					GESA_WARNING("SceneManager::configure - Scene entry missing name or path, skipping");
					continue;
				}

				if (entry.buildIndex >= UINT64_MAX)
				{
					registerScene(entry.name, entry.path, entry.buildIndex);
					if (entry.buildIndex > maxBi) maxBi = entry.buildIndex;
				}
				else
				{
					registerScene(entry.name, entry.path);
				}
			}

			//Set counters to max + 1 so new creations don't collide
			_globalSceneBuildingIndex = maxBi + 1;
			Scene::_gId = config.maxGoId + 1;

			if (_biToNameMap.find(config.defaultSceneIndex) == _biToNameMap.end())
			{
				GESA_ERROR("SceneManager::configure - Default scene build index is not assigned to an actual scene");
				return false;
			}

			_defaultBuildIndex = config.defaultSceneIndex;

			GESA_LOG("SceneManager::configure - Configured " << _scenePaths.size() << " scenes (maxBi: " << maxBi << ", maxGoId: " << config.maxGoId << ")");
			return true;
		}

		ScenesConfig SceneManager::dumpConfig()
		{
			ScenesConfig config;
			config.maxGoId = Scene::_gId;
			config.defaultSceneIndex = _defaultBuildIndex;

			for (const std::pair<const std::string, uint64_t>& entry : _nameToIdMap)
			{
				SceneEntry se;
				se.name = entry.first;
				se.buildIndex = entry.second;
				se.path = _scenePaths[entry.first];
				config.scenes.push_back(se);
			}

			return config;
		}

		void SceneManager::setDefaultScene(uint64_t bi)
		{
			if (_biToNameMap.find(bi) == _biToNameMap.end() || bi > _globalSceneBuildingIndex)
			{
				GESA_WARNING("SceneManager::setDefaultScene - Scene does not exists with bi: " << bi << " or bi is too high");
				return;
			}

			_defaultBuildIndex = bi;

			GESA_LOG("SceneManager::setDefaultScene - Default bi changed to " << bi);
		}

		void SceneManager::setExecutionMode(ExecutionMode mode)
		{
			Scene::_mode = mode;
		}

		//method to create an empty scene that has not been serialized and it has no id assigned
		IScene* SceneManager::createScene(const std::string& name,const std::string& dir)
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
			_biToNameMap[scene->getBuildIndex()] = name;
			_scenePaths[name] = dir.empty() ? (name + ".scene") : (dir + "/" + name + ".scene");
			_loadedScenes[name] = true;

			scene->onInit();

			saveScene(name);

			GESA_LOG("SceneManager::createScene - Scene created: " << name << " (buildIndex: " << scene->getBuildIndex() << ")");

			return scene;
		}

		//method to create an empty scene that has been serialized and it has id assigned
		IScene* SceneManager::createScene(const std::string& name, const std::string& dir, uint64_t bi)
		{
			if (_biToNameMap.find(bi) != _biToNameMap.end())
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
			_scenePaths[name] = dir.empty() ? (name + ".scene") : (dir + "/" + name + ".scene");
			_biToNameMap[bi] = name;
			_loadedScenes[name] = true;

			scene->onInit();

			GESA_LOG("SceneManager::createScene - Scene created from serialization: " << name << " (buildIndex: " << bi << ")");

			return scene;
		}

		bool SceneManager::removeScene(const std::string& name)
		{
			std::unordered_map<std::string, uint64_t>::iterator it = _nameToIdMap.find(name);

			if (it == _nameToIdMap.end())
			{
				GESA_WARNING("SceneManager::removeScene - Scene not found: " << name);
				return false;
			}

			if (_biToNameMap.size() <= 1)
			{
				GESA_WARNING("SceneManager::removeScene - CANNOT REMOVE LAST SCENE, you must have minimum a default");
				return false;
			}

			uint64_t bi = it->second;

			// If loaded, destroy the scene
			std::unordered_map<uint64_t, IScene*>::iterator sceneIt = _scenes.find(bi);
			if (sceneIt != _scenes.end() && sceneIt->second != nullptr)
			{
				unloadScene(sceneIt->second);
			}

			_nameToIdMap.erase(name);
			_biToNameMap.erase(bi);
			_loadedScenes.erase(name);
			_scenePaths.erase(name);

			//now you need to find the next default
			_defaultBuildIndex = _biToNameMap.begin()->first;

			GESA_LOG("SceneManager::removeScene - Scene removed: " << name << " (buildIndex: " << bi << ")");
			GESA_LOG("SceneManager::removeScene - New default build index -> " << _defaultBuildIndex);
			return true;
		}

		bool SceneManager::removeScene(uint64_t bi)
		{
			std::unordered_map<uint64_t, std::string>::iterator it = _biToNameMap.find(bi);
			
			if (it == _biToNameMap.end())
			{
				GESA_WARNING("SceneManager::removeScene - Scene not found: " << bi);
				return false;
			}

			return removeScene(it->second);
		}

		//function that renames a scene from the path, do not call this outside editor
		void SceneManager::renameScene(uint64_t bi, const std::string& newName)
		{
			if (_nameToIdMap.find(newName) != _nameToIdMap.end())
			{
				GESA_WARNING("SceneManager::renameScene - Trying to rename to an already existing scene");
				return;
			}

			std::unordered_map<uint64_t, std::string>::iterator it = _biToNameMap.find(bi);
			
			if (it == _biToNameMap.end())
			{
				GESA_WARNING("SceneManager::renameScene - Scene not found: " << bi);
				return;
			}

			//if the scene is loaded, change its name
			IScene* s = getScene(bi);

			if(s) s->setName(newName);

			//loaded in memory
			_loadedScenes[newName] = _loadedScenes[it->second];
			_loadedScenes.erase(it->second);

			//we erase last name
			_nameToIdMap.erase(it->second);

			//we erase the path
			std::string path = _scenePaths[it->second];
			_scenePaths.erase(it->second);

			//we point the new name
			_biToNameMap[bi] = newName;

			//we change the path
			size_t slash = path.find_last_of('/');
			std::string dir = (slash == std::string::npos) ? "" : path.substr(0, slash);

			std::string newPath = dir.empty() ? (newName + ".scene") : (dir + "/" + newName + ".scene");

			_scenePaths[newName] = newPath;

			_nameToIdMap[newName] = bi;
		}

		//function that moves a scene from the path, do not call this outside editor
		void SceneManager::moveScene(uint64_t bi, const std::string& newPath)
		{
			std::unordered_map<uint64_t, std::string>::iterator it = _biToNameMap.find(bi);
			
			if (it == _biToNameMap.end())
			{
				GESA_WARNING("SceneManager::moveScene - Scene not found: " << bi);
				return;
			}

			for (std::pair<std::string, std::string> pair : _scenePaths)
			{
				if (pair.second == newPath)
				{
					GESA_WARNING("SceneManager::moveScene - Already exsiting path" << bi);
					return;
				}
			}

			//we erase the path
			_scenePaths[it->second] = newPath;
		}

		// Private

		//Registers a scene by name and path without loading it into memory, this is called when laoding and there is no bi assigned for any reason
		void SceneManager::registerScene(const std::string& name, const std::string& path)
		{
			if (_scenePaths.find(name) != _scenePaths.end() || _nameToIdMap.find(name) != _nameToIdMap.end())
			{
				GESA_WARNING("SceneManager::registerScene - Scene already registered: " << name);
				return;
			}

			_scenePaths[name] = path;
			_loadedScenes[name] = false;
			uint64_t bi = _globalSceneBuildingIndex++;
			_biToNameMap[bi] = name;
			_nameToIdMap[name] = bi;

			GESA_LOG("SceneManager::registerScene - Scene registered: " << name << " (path: " << path << ")");
		}

		//Registers a scene by name, path and known buildIndex without loading it into memory
		void SceneManager::registerScene(const std::string& name, const std::string& path, uint64_t bi)
		{
			if (_scenePaths.find(name) != _scenePaths.end() || _nameToIdMap.find(name) != _nameToIdMap.end() || _biToNameMap.find(bi) != _biToNameMap.end())
			{
				GESA_WARNING("SceneManager::registerScene - Scene already registered: " << name);
				return;
			}

			_scenePaths[name] = path;
			_loadedScenes[name] = false;
			_biToNameMap[bi] = name;
			_nameToIdMap[name] = bi;

			GESA_LOG("SceneManager::registerScene - Scene registered with buildIndex: " << name << " (bi: " << bi << ", path: " << path << ")");
		}

		bool SceneManager::ensureLoaded(const std::string& name)
		{
			std::string fName = name;

			// Try by path
			std::unordered_map<std::string, std::string>::iterator pathIt = _scenePaths.find(name);
			if (pathIt == _scenePaths.end())
			{
				for (std::pair<std::string, std::string> pair : _scenePaths)
				{
					if (pair.second == name)
					{
						fName = pair.first;
						break;
					}
				}
			}

			// Check if already loaded in memory
			std::unordered_map<std::string, bool>::iterator loadedIt = _loadedScenes.find(fName);

			if (loadedIt != _loadedScenes.end() && loadedIt->second)
			{
				return true;
			}

			// Check if we have a path registered for this scene
			pathIt = _scenePaths.find(fName);

			if (pathIt == _scenePaths.end())
			{
				GESA_WARNING("SceneManager::ensureLoaded - No path registered for scene: " << fName);
				return false;
			}

			// Read the scene file
			File::FileHandle handle = File::File::open(pathIt->second, File::FileMode::READ);
			File::FileReadResult result = File::File::read(handle);
			File::File::close(handle);

			if (!result.succeeded())
			{
				GESA_ERROR("SceneManager::ensureLoaded - Failed to read scene file: " << pathIt->second << " (" << result.errorMessage << ")");
				return false;
			}

			// Parse JSON from file data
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

			// Deserialize the scene
			Scene* s = new Scene();
			s->onInit();
			SceneSerializer::deserialize(sceneJson, s);

			// This scene was registered and has id and name
			_loadedScenes[fName] = true;
			_scenes[s->getBuildIndex()] = s;

			if (s->getBuildIndex() != _nameToIdMap[fName])
			{
				unloadScene(s);
				GESA_WARNING("SceneManager::ensureLoaded - Scene loaded from file: " << fName << " (buildIndex: " << s->getBuildIndex() << ") DOES NOT AGREE WITH THE config id map!!");
				GESA_WARNING("SceneManager::ensureLoaded - Unloading scene!");
				return false;
			}

			for (IGameObject* go : s->getAllGameObjects())
			{
				Transform* t = static_cast<Transform*>(go->getComponent(typeid(Transform)));
				if (t) t->setup();
			}

			GESA_LOG("SceneManager::ensureLoaded - Scene loaded from file: " << fName << " (buildIndex: " << s->getBuildIndex() << ")");
			return true;
		}

		//Ensures a scene is loaded by buildIndex, looks up name from _biToNameMap and delegates
		bool SceneManager::ensureLoaded(uint64_t bi)
		{
			//If already in memory, nothing to do
			if (_scenes.find(bi) != _scenes.end())
			{
				return true;
			}

			//Look up the name for this buildIndex
			std::unordered_map<uint64_t, std::string>::iterator it = _biToNameMap.find(bi);

			if (it == _biToNameMap.end())
			{
				GESA_WARNING("SceneManager::ensureLoaded - No name registered for buildIndex: " << bi);
				return false;
			}

			return ensureLoaded(it->second);
		}

		// Save
		void SceneManager::saveScene(uint64_t bi)
		{
			IScene* s = getScene(bi);

			if (s == nullptr)
			{
				GESA_WARNING("SceneManager::saveScene - Scene not found with buildIndex: " << bi);
				return;
			}

			saveScene(s->getName());
		}

		void SceneManager::saveScene(const std::string& name)
		{
			IScene* s = getScene(name);

			if (s == nullptr)
			{
				GESA_WARNING("SceneManager::saveScene - Scene not found: " << name);
				return;
			}

			//Check if we have a path registered
			std::unordered_map<std::string, std::string>::iterator pathIt = _scenePaths.find(name);

			if (pathIt == _scenePaths.end())
			{
				GESA_WARNING("SceneManager::saveScene - No path registered for scene: " << name);
				return;
			}

			//Serialize the scene
			nlohmann::json sceneJson = SceneSerializer::serialize(static_cast<Scene*>(s));

			//Convert JSON to bytes
			std::string jsonStr = sceneJson.dump(4);
			std::vector<uint8_t> data(jsonStr.begin(), jsonStr.end());

			//Write to file
			File::FileHandle handle = File::File::open(pathIt->second, File::FileMode::WRITE, true);
			File::FileWriteResult result = File::File::write(handle, data);
			File::File::close(handle);

			if (!result.succeeded())
			{
				GESA_ERROR("SceneManager::saveScene - Failed to write scene file: " << pathIt->second << " (" << result.errorMessage << ")");
				return;
			}

			GESA_LOG("SceneManager::saveScene - Scene saved: " << name << " (path: " << pathIt->second << ")");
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

			_loadedScenes[name] = false;

			GESA_LOG("SceneManager::unloadScene - Scene unloaded from memory: " << name << " (buildIndex: " << bi << ")");
		}
	
		std::vector<IGameObject*> SceneManager::getAllGameObjects(uint64_t scene)
		{
			IScene* s = getScene(scene);
			if (s == nullptr)
			{
				GESA_WARNING("SceneManager::getAllGameObjects - Scene not found: " << scene);
				return {};
			}
			return s->getAllGameObjects();
		}

		std::vector<IGameObject*> SceneManager::getAllGameObjects(const std::string& name)
		{
			return getAllGameObjects(getSceneId(name));
		}

	}
}