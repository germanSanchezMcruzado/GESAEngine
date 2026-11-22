#include "Scenes.h"
#include "Scene.h"
#include "SceneManager.h"
#include "GameObject.h"
#include "Component.h"

#include "interfaces/Log.h"

namespace GESA
{
	namespace Scene
	{
		static ISceneSystem* s_instance = nullptr;

		void Scenes::setInstance(ISceneSystem* system)
		{
			s_instance = system;
		}

		// Scene queries
		uint64_t Scenes::getSceneIdByName(const std::string& name)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::getSceneIdByName - Scene system not initialized");
				return UINT64_MAX;
			}

			return s_instance->getSceneIdByName(name);
		}

		uint64_t Scenes::getSceneIdByPath(const std::string& path)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::getSceneIdByPath - Scene system not initialized");
				return UINT64_MAX;
			}

			return s_instance->getSceneIdByPath(path);
		}

		const std::string& Scenes::getSceneNameById(uint64_t bi)
		{
			static const std::string empty = "";

			if (!s_instance)
			{
				GESA_ERROR("Scenes::getSceneNameById - Scene system not initialized");
				return empty;
			}

			return s_instance->getSceneNameById(bi);
		}

		const std::string& Scenes::getSceneNameByPath(const std::string& path)
		{
			static const std::string empty = "";

			if (!s_instance)
			{
				GESA_ERROR("Scenes::getSceneNameByPath - Scene system not initialized");
				return empty;
			}

			return s_instance->getSceneNameByPath(path);
		}

		const std::string& Scenes::getScenePathById(uint64_t bi)
		{
			static const std::string empty = "";

			if (!s_instance)
			{
				GESA_ERROR("Scenes::getScenePathById - Scene system not initialized");
				return empty;
			}

			return s_instance->getScenePathById(bi);
		}

		const std::string& Scenes::getScenePathByName(const std::string& name)
		{
			static const std::string empty = "";

			if (!s_instance)
			{
				GESA_ERROR("Scenes::getScenePathByName - Scene system not initialized");
				return empty;
			}

			return s_instance->getScenePathByName(name);
		}

		Scene* Scenes::getSceneById(uint64_t bi)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::getSceneById - Scene system not initialized");
				return nullptr;
			}

			return static_cast<Scene*>(s_instance->getSceneById(bi));
		}

		Scene* Scenes::getSceneByName(const std::string& name)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::getSceneByName - Scene system not initialized");
				return nullptr;
			}

			return static_cast<Scene*>(s_instance->getSceneByName(name));
		}

		Scene* Scenes::getSceneByPath(const std::string& path)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::getSceneByPath - Scene system not initialized");
				return nullptr;
			}

			return static_cast<Scene*>(s_instance->getSceneByPath(path));
		}

		bool Scenes::isSceneLoadedById(uint64_t bi)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::isSceneLoadedById - Scene system not initialized");
				return false;
			}

			return s_instance->isSceneLoaded(bi);
		}

		uint64_t Scenes::getDefaultSceneIndex()
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::getDefaultSceneIndex - Scene system not initialized");
				return UINT64_MAX;
			}

			return SceneManager::_defaultBuildIndex;
		}

		// Scene loading
		void Scenes::loadById(uint64_t bi)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::loadById - Scene system not initialized");
				return;
			}

			s_instance->load(bi);
		}

		void Scenes::loadByName(const std::string& name)
		{
			uint64_t bi = getSceneIdByName(name);

			if (bi == UINT64_MAX)
			{
				GESA_WARNING("Scenes::loadByName - Scene not found: " << name);
				return;
			}

			loadById(bi);
		}

		void Scenes::loadByPath(const std::string& path)
		{
			uint64_t bi = getSceneIdByPath(path);

			if (bi == UINT64_MAX)
			{
				GESA_WARNING("Scenes::loadByPath - Scene not found with path: " << path);
				return;
			}

			loadById(bi);
		}

		void Scenes::loadAdditiveById(uint64_t bi)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::loadAdditiveById - Scene system not initialized");
				return;
			}

			s_instance->loadAdditive(bi);
		}

		void Scenes::loadAdditiveByName(const std::string& name)
		{
			uint64_t bi = getSceneIdByName(name);

			if (bi == UINT64_MAX)
			{
				GESA_WARNING("Scenes::loadAdditiveByName - Scene not found: " << name);
				return;
			}

			loadAdditiveById(bi);
		}

		void Scenes::loadAdditiveByPath(const std::string& path)
		{
			uint64_t bi = getSceneIdByPath(path);

			if (bi == UINT64_MAX)
			{
				GESA_WARNING("Scenes::loadAdditiveByPath - Scene not found with path: " << path);
				return;
			}

			loadAdditiveById(bi);
		}

		void Scenes::unloadAdditiveById(uint64_t bi)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::unloadAdditiveById - Scene system not initialized");
				return;
			}

			s_instance->unloadAdditive(bi);
		}

		void Scenes::unloadAdditiveByName(const std::string& name)
		{
			uint64_t bi = getSceneIdByName(name);

			if (bi == UINT64_MAX)
			{
				GESA_WARNING("Scenes::unloadAdditiveByName - Scene not found: " << name);
				return;
			}

			unloadAdditiveById(bi);
		}

		void Scenes::unloadAdditiveByPath(const std::string& path)
		{
			uint64_t bi = getSceneIdByPath(path);

			if (bi == UINT64_MAX)
			{
				GESA_WARNING("Scenes::unloadAdditiveByPath - Scene not found with path: " << path);
				return;
			}

			unloadAdditiveById(bi);
		}

		void Scenes::unload()
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::unload - Scene system not initialized");
				return;
			}

			s_instance->unload();
		}

		ScenesConfig Scenes::dumpConfig()
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::dumpConfig - Scene system not initialized");
				return {};
			}

			return s_instance->dumpConfig();
		}

		void Scenes::setDefaultScene(uint64_t bi)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::setDefaultSceneById - Scene system not initialized");
				return;
			}

			s_instance->setDefaultScene(bi);
		}

		// Save
		void Scenes::saveSceneById(uint64_t bi)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::saveSceneById - Scene system not initialized");
				return;
			}

			s_instance->saveScene(bi);
		}

		void Scenes::saveSceneByName(const std::string& name)
		{
			uint64_t bi = getSceneIdByName(name);

			if (bi == UINT64_MAX)
			{
				GESA_WARNING("Scenes::saveSceneByName - Scene not found: " << name);
				return;
			}

			saveSceneById(bi);
		}

		void Scenes::saveSceneByPath(const std::string& path)
		{
			uint64_t bi = getSceneIdByPath(path);

			if (bi == UINT64_MAX)
			{
				GESA_WARNING("Scenes::saveSceneByPath - Scene not found with path: " << path);
				return;
			}

			saveSceneById(bi);
		}

		Scene* Scenes::createScene(const std::string& name, const std::string& dir)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::createScene - Scene system not initialized");
				return nullptr;
			}

			return static_cast<Scene*>(s_instance->createScene(name, dir));
		}

		bool Scenes::removeSceneById(uint64_t bi)
		{
			if (!s_instance)
			{
				GESA_WARNING("Scenes::removeSceneById - Scene system not initialized");
				return false;
			}

			return s_instance->removeScene(bi);
		}

		bool Scenes::removeSceneByName(const std::string& name)
		{
			uint64_t bi = getSceneIdByName(name);

			if (bi == UINT64_MAX)
			{
				GESA_WARNING("Scenes::removeSceneByName - Scene not found: " << name);
				return false;
			}

			return removeSceneById(bi);
		}

		bool Scenes::removeSceneByPath(const std::string& path)
		{
			uint64_t bi = getSceneIdByPath(path);

			if (bi == UINT64_MAX)
			{
				GESA_WARNING("Scenes::removeSceneByPath - Scene not found with path: " << path);
				return false;
			}

			return removeSceneById(bi);
		}

		bool Scenes::renameSceneById(uint64_t bi, const std::string& newName)
		{
			if (!s_instance)
			{
				GESA_WARNING("Scenes::renameSceneById - Scene system not initialized");
				return false;
			}

			return s_instance->renameScene(bi, newName);
		}

		bool Scenes::moveSceneById(uint64_t bi, const std::string& newPath)
		{
			if (!s_instance)
			{
				GESA_WARNING("Scenes::moveSceneById - Scene system not initialized");
				return false;
			}

			return s_instance->moveScene(bi, newPath);
		}

		// GameObjects
		GameObject* Scenes::instantiate(const std::string& name, uint64_t scene)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::instantiate - Scene system not initialized");
				return nullptr;
			}

			return static_cast<GameObject*>(s_instance->instantiate(name, scene));
		}

		void Scenes::remove(GameObject* go)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::remove - Scene system not initialized");
				return;
			}

			s_instance->remove(go);
		}

		// Components
		Component* Scenes::addComponent(GameObject* go, const std::type_index& type)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::addComponent - Scene system not initialized");
				return nullptr;
			}

			return static_cast<Component*>(s_instance->addComponent(go, type));
		}

		void Scenes::removeComponent(GameObject* go, const std::type_index& type)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::removeComponent - Scene system not initialized");
				return;
			}

			s_instance->removeComponent(go, type);
		}

		// Searches
		GameObject* Scenes::getGameObjectOfTypeBySceneId(const std::type_index& type, uint64_t scene)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::getGameObjectOfTypeById - Scene system not initialized");
				return nullptr;
			}

			return static_cast<GameObject*>(s_instance->getGameObjectOfType(type, scene));
		}

		GameObject* Scenes::getGameObjectBySceneId(const uint64_t goId, uint64_t scene)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::getGameObjectById - Scene system not initialized");
				return nullptr;
			}

			return static_cast<GameObject*>(s_instance->getGameObject(goId, scene));
		}

		std::vector<GameObject*> Scenes::getGameObjectsOfTypeBySceneId(const std::type_index& type, uint64_t scene)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::getGameObjectsOfTypeById - Scene system not initialized");
				return {};
			}

			std::vector<IGameObject*> raw = s_instance->getGameObjectsOfType(type, scene);
			std::vector<GameObject*> result;
			result.reserve(raw.size());

			for (IGameObject* obj : raw)
			{
				result.push_back(static_cast<GameObject*>(obj));
			}

			return result;
		}

		std::vector<GameObject*> Scenes::getAllGameObjectsBySceneId(uint64_t scene)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::getAllGameObjectsById - Scene system not initialized");
				return {};
			}

			std::vector<IGameObject*> iObjects = s_instance->getAllGameObjects(scene);
			std::vector<GameObject*> result;
			result.reserve(iObjects.size());

			for (IGameObject* obj : iObjects)
			{
				result.push_back(static_cast<GameObject*>(obj));
			}

			return result;
		}

		std::vector<GameObject*> Scenes::getAllGameObjectsBySceneName(const std::string& name)
		{
			uint64_t bi = getSceneIdByName(name);

			if (bi == UINT64_MAX)
			{
				GESA_WARNING("Scenes::getAllGameObjectsByName - Scene not found: " << name);
				return {};
			}

			return getAllGameObjectsBySceneId(bi);
		}

		std::vector<GameObject*> Scenes::getAllGameObjectsByScenePath(const std::string& path)
		{
			uint64_t bi = getSceneIdByPath(path);

			if (bi == UINT64_MAX)
			{
				GESA_WARNING("Scenes::getAllGameObjectsByPath - Scene not found with path: " << path);
				return {};
			}

			return getAllGameObjectsBySceneId(bi);
		}
	}
}