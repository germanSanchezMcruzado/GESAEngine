#include "SceneRegistry.h"
#include "interfaces/Log.h"

namespace GESA
{
	namespace Scene
	{
		SceneRegistry::~SceneRegistry()
		{
			//destroy all loaded instances
			for (std::pair<const uint64_t, IScene*>& pair : _scenes)
			{
				if (pair.second != nullptr)
				{
					pair.second->onDestroy();
					delete pair.second;
				}
			}

			_scenes.clear();
			_nameToIdMap.clear();
			_nameToPathMap.clear();
			_biToNameMap.clear();
			_biToPathMap.clear();
			_pathToNameMap.clear();
			_pathToIdMap.clear();
		}

		//Scene registering
		bool SceneRegistry::registerScene(const std::string& name, const std::string& path, uint64_t bi)
		{
			//validate inputs
			if (name.empty() || path.empty())
			{
				GESA_WARNING("SceneRegistry::registerScene - Name or path empty");
				return false;
			}

			if (bi == UINT64_MAX)
			{
				GESA_WARNING("SceneRegistry::registerScene - Invalid bi: " << bi);
				return false;
			}

			//check no collisions
			if (_nameToIdMap.find(name) != _nameToIdMap.end())
			{
				GESA_WARNING("SceneRegistry::registerScene - Name already registered: " << name);
				return false;
			}

			if (_pathToIdMap.find(path) != _pathToIdMap.end())
			{
				GESA_WARNING("SceneRegistry::registerScene - Path already registered: " << path);
				return false;
			}

			if (_biToNameMap.find(bi) != _biToNameMap.end())
			{
				GESA_WARNING("SceneRegistry::registerScene - BuildIndex already registered: " << bi);
				return false;
			}

			//insert in all maps
			_nameToIdMap[name] = bi;
			_nameToPathMap[name] = path;
			_biToNameMap[bi] = name;
			_biToPathMap[bi] = path;
			_pathToNameMap[path] = name;
			_pathToIdMap[path] = bi;

			//keep counter ahead
			if (bi >= _globalSceneBuildingIndex)
			{
				_globalSceneBuildingIndex = bi + 1;
			}

			GESA_LOG("SceneRegistry::registerScene - Scene registered: " << name << " (bi: " << bi << ", path: " << path << ")");
			return true;
		}

		uint64_t SceneRegistry::registerScene(const std::string& name, const std::string& path)
		{
			uint64_t bi = _globalSceneBuildingIndex;

			if (!registerScene(name, path, bi))
			{
				return UINT64_MAX;
			}

			return bi;
		}

		//Scene modifying
		bool SceneRegistry::renameScene(uint64_t bi, const std::string& newName)
		{
			if (newName.empty())
			{
				GESA_WARNING("SceneRegistry::renameScene - Scene new name not valid : " << newName);
				return false;
			}

			//To rename scene we must check it exists, and check the name is not occupied
			if (getSceneNameById(bi) == "" || getScenePathById(bi) == "")
			{
				GESA_WARNING("SceneRegistry::renameScene - Scene not found with buildIndex: " << bi);
				return false;
			}

			if (getSceneIdByName(newName) != UINT64_MAX || getScenePathByName(newName) != "")
			{
				GESA_WARNING("SceneRegistry::renameScene - Scene new name already used, new name " << newName);
				return false;
			}

			//now we must change the Scene pointer if loaded
			if (isSceneLoaded(bi))
			{
				IScene* s = getSceneById(bi);
				if (s != nullptr)
				{
					s->setName(newName);
				}
			}

			//finally change the dictionaries
			
			//we first get the new path
			std::string oldPath = getScenePathById(bi);
			size_t slash = oldPath.find_last_of('/');
			std::string dir = (slash == std::string::npos) ? "" : oldPath.substr(0, slash);
			std::string newPath = dir.empty() ? (newName + ".scene") : (dir + "/" + newName + ".scene");

			//now we erase the old stuff
			std::string oldName = getSceneNameById(bi);
			_nameToIdMap.erase(oldName);
			_nameToPathMap.erase(oldName);

			//the old path does not serve now
			_pathToNameMap.erase(oldPath);
			_pathToIdMap.erase(oldPath);

			//now we repointer
			_biToNameMap[bi] = newName;
			_biToPathMap[bi] = newPath;

			//and we add the new data
			_pathToNameMap[newPath] = newName;
			_pathToIdMap[newPath] = bi;
			_nameToIdMap[newName] = bi;
			_nameToPathMap[newName] = newPath;

			return true;
		}

		bool SceneRegistry::moveScene(uint64_t bi, const std::string& newPath)
		{
			//To move a scene first check bi exists, new path is valid (empty or unvalid) and the fileName is valid
			if (newPath.empty())
			{
				GESA_WARNING("SceneRegistry::moveScene - Scene new path not valid : " << newPath);
				return false;
			}
			else
			{
				std::string name = getSceneNameById(bi);
				
				if (name == "")
				{
					GESA_WARNING("SceneRegistry::moveScene - Scene bi have no name assigned: " << bi);
					return false;
				}

				//now check filename is the same
				size_t slashPos = newPath.find_last_of("/");
				size_t pointPos = newPath.find_last_of(".");

				if (pointPos == std::string::npos || (slashPos != std::string::npos && pointPos < slashPos))
				{
					GESA_WARNING("SceneRegistry::moveScene - newPath has no valid extension");
					return false;
				}

				std::string filename = newPath.substr(slashPos + 1, pointPos - slashPos - 1);

				if (name != filename)
				{
					GESA_WARNING("SceneRegistry::moveScene - newPath filename must match scene name '" << name << "', use renameScene to rename");
					return false;
				}

				std::string ext = newPath.substr(pointPos + 1);

				if (ext != "scene")
				{
					GESA_WARNING("SceneRegistry::moveScene - Filename not valid");
					return false;
				}
			}

			std::string oldPath = getScenePathById(bi);

			//if old path is the same skip
			if (oldPath == newPath) return true;


			if (getSceneIdByPath(newPath) != UINT64_MAX || getSceneNameByPath(newPath) != "")
			{
				GESA_WARNING("SceneRegistry::moveScene - Scene new path already in use : " << newPath);
				return false;
			}

			//now we can move the scene

			//first remove the oldpath maps
			_pathToIdMap.erase(oldPath);
			_pathToNameMap.erase(oldPath);

			//now we repointer
			std::string name = getSceneNameById(bi);
			_biToPathMap[bi] = newPath;
			_nameToPathMap[name] = newPath;

			//finally we add the new path
			_pathToIdMap[newPath] = bi;
			_pathToNameMap[newPath] = name;

			return true;
		}

		bool SceneRegistry::removeScene(uint64_t bi)
		{
			std::unordered_map<uint64_t, std::string>::const_iterator nameIt = _biToNameMap.find(bi);

			if (nameIt == _biToNameMap.end())
			{
				GESA_WARNING("SceneRegistry::removeScene - Scene not found with buildIndex: " << bi);
				return false;
			}

			//if loaded, destroy the instance first
			std::unordered_map<uint64_t, IScene*>::iterator sceneIt = _scenes.find(bi);

			if (sceneIt != _scenes.end())
			{
				if (sceneIt->second != nullptr)
				{
					sceneIt->second->onDestroy();
					delete sceneIt->second;
				}
				_scenes.erase(sceneIt);
			}

			//copy keys before erasing
			std::string name = nameIt->second;
			std::string path = _biToPathMap[bi];

			_nameToIdMap.erase(name);
			_nameToPathMap.erase(name);
			_biToNameMap.erase(bi);
			_biToPathMap.erase(bi);
			_pathToNameMap.erase(path);
			_pathToIdMap.erase(path);

			GESA_LOG("SceneRegistry::removeScene - Scene removed: " << name << " (bi: " << bi << ")");
			return true;
		}

		bool SceneRegistry::attachScene(uint64_t bi, IScene* instance)
		{
			if (_biToNameMap.find(bi) == _biToNameMap.end())
			{
				GESA_WARNING("SceneRegistry::attachScene - Scene not registered with buildIndex: " << bi);
				return false;
			}

			if (instance == nullptr)
			{
				GESA_WARNING("SceneRegistry::attachScene - Tried to attach null for bi: " << bi);
				return false;
			}

			if (_scenes.find(bi) != _scenes.end())
			{
				GESA_WARNING("SceneRegistry::attachScene - Scene already loaded with bi: " << bi);
				return false;
			}

			_scenes[bi] = instance;
			GESA_LOG("SceneRegistry::attachScene - Scene attached: " << bi);
			return true;
		}

		bool SceneRegistry::detachScene(uint64_t bi)
		{
			std::unordered_map<uint64_t, IScene*>::iterator it = _scenes.find(bi);

			if (it == _scenes.end())
			{
				GESA_WARNING("SceneRegistry::detachScene - Scene not loaded with bi: " << bi);
				return false;
			}

			if (it->second != nullptr)
			{
				it->second->onDestroy();
				delete it->second;
			}

			_scenes.erase(it);
			GESA_LOG("SceneRegistry::detachScene - Scene detached: " << bi);
			return true;
		}

		//Scene queries
		IScene* SceneRegistry::getSceneById(uint64_t bi) const
		{
			std::unordered_map<uint64_t, IScene*>::const_iterator it = _scenes.find(bi);

			if (it == _scenes.end())
			{
				GESA_WARNING("SceneRegistry::getSceneById - Scene not loaded with buildIndex: " << bi);
				return nullptr;
			}

			return it->second;
		}

		IScene* SceneRegistry::getSceneByName(const std::string& name) const
		{
			std::unordered_map<std::string, uint64_t>::const_iterator it = _nameToIdMap.find(name);

			if (it == _nameToIdMap.end())
			{
				GESA_WARNING("SceneRegistry::getSceneByName - Scene not found: " << name);
				return nullptr;
			}

			return getSceneById(it->second);
		}

		IScene* SceneRegistry::getSceneByPath(const std::string& path) const
		{
			std::unordered_map<std::string, uint64_t>::const_iterator it = _pathToIdMap.find(path);

			if (it == _pathToIdMap.end())
			{
				GESA_WARNING("SceneRegistry::getSceneByPath - Scene not found with path: " << path);
				return nullptr;
			}

			return getSceneById(it->second);
		}

		//Scene info queries
		uint64_t SceneRegistry::getSceneIdByName(const std::string& name) const
		{
			std::unordered_map<std::string, uint64_t>::const_iterator it = _nameToIdMap.find(name);

			if (it == _nameToIdMap.end())
			{
				GESA_WARNING("SceneRegistry::getSceneIdByName - Scene not found: " << name);
				return UINT64_MAX;
			}

			return it->second;
		}

		uint64_t SceneRegistry::getSceneIdByPath(const std::string& path) const
		{
			std::unordered_map<std::string, uint64_t>::const_iterator it = _pathToIdMap.find(path);

			if (it == _pathToIdMap.end())
			{
				GESA_WARNING("SceneRegistry::getSceneIdByPath - Scene not found with path: " << path);
				return UINT64_MAX;
			}

			return it->second;
		}

		const std::string& SceneRegistry::getSceneNameById(uint64_t bi) const
		{
			static const std::string empty = "";

			std::unordered_map<uint64_t, std::string>::const_iterator it = _biToNameMap.find(bi);

			if (it == _biToNameMap.end())
			{
				GESA_WARNING("SceneRegistry::getSceneNameById - Scene not found with buildIndex: " << bi);
				return empty;
			}

			return it->second;
		}

		const std::string& SceneRegistry::getScenePathById(uint64_t bi) const
		{
			static const std::string empty = "";

			std::unordered_map<uint64_t, std::string>::const_iterator it = _biToPathMap.find(bi);

			if (it == _biToPathMap.end())
			{
				GESA_WARNING("SceneRegistry::getScenePathById - Scene not found with buildIndex: " << bi);
				return empty;
			}

			return it->second;
		}

		const std::string& SceneRegistry::getScenePathByName(const std::string& name) const
		{
			static const std::string empty = "";

			std::unordered_map<std::string, std::string>::const_iterator it = _nameToPathMap.find(name);

			if (it == _nameToPathMap.end())
			{
				GESA_WARNING("SceneRegistry::getScenePathByName - Scene not found: " << name);
				return empty;
			}

			return it->second;
		}

		const std::string& SceneRegistry::getSceneNameByPath(const std::string& path) const
		{
			static const std::string empty = "";

			std::unordered_map<std::string, std::string>::const_iterator it = _pathToNameMap.find(path);

			if (it == _pathToNameMap.end())
			{
				GESA_WARNING("SceneRegistry::getSceneNameByPath - Scene not found with path: " << path);
				return empty;
			}

			return it->second;
		}

		//Scene loading checking
		bool SceneRegistry::isSceneLoaded(uint64_t bi) const
		{
			//we check if there is a scene in our dict
			std::unordered_map<uint64_t, IScene*>::const_iterator it = _scenes.find(bi);

			return it != _scenes.end();
		}

		bool SceneRegistry::configure(ScenesConfig& config)
		{
			if (config.scenes.empty())
			{
				GESA_ERROR("SceneRegistry::configure - No scenes in config");
				return false;
			}

			for (const SceneEntry& entry : config.scenes)
			{
				if (entry.name.empty() || entry.path.empty())
				{
					GESA_WARNING("SceneRegistry::configure - Entry missing name or path, skipping");
					continue;
				}

				if (entry.buildIndex != UINT64_MAX)
				{
					registerScene(entry.name, entry.path, entry.buildIndex);
				}
				else
				{
					registerScene(entry.name, entry.path);
				}
			}

			GESA_LOG("SceneRegistry::configure - Configured " << _biToNameMap.size() << " scenes");
			return true;
		}

		ScenesConfig SceneRegistry::dumpConfig()
		{
			ScenesConfig config;

			for (const std::pair<const std::string, uint64_t>& entry : _nameToIdMap)
			{
				SceneEntry se;
				se.name = entry.first;
				se.buildIndex = entry.second;
				se.path = _nameToPathMap[entry.first];
				config.scenes.push_back(se);
			}

			return config;
		}
	}
}