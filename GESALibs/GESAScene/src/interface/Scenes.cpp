#include "Scenes.h"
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
		uint64_t Scenes::getSceneId(const std::string& name)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::getSceneId - Scene system not initialized");
				return 0;
			}

			return s_instance->getSceneId(name);
		}

		const std::string& Scenes::getSceneName(uint64_t bi)
		{
			static const std::string empty = "";

			if (!s_instance)
			{
				GESA_ERROR("Scenes::getSceneName - Scene system not initialized");
				return empty;
			}

			return s_instance->getSceneName(bi);
		}

		Scene* Scenes::getScene(uint64_t bi)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::getScene - Scene system not initialized");
				return nullptr;
			}

			return (Scene*)s_instance->getScene(bi);
		}

		Scene* Scenes::getScene(const std::string& name)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::getScene - Scene system not initialized");
				return nullptr;
			}

			return (Scene*)s_instance->getScene(name);
		}

		// Scene loading
		void Scenes::load(uint64_t bi)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::load - Scene system not initialized");
				return;
			}

			s_instance->load(bi);
		}

		void Scenes::load(const std::string& name)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::load - Scene system not initialized");
				return;
			}

			s_instance->load(name);
		}

		void Scenes::loadAdditive(uint64_t bi)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::loadAdditive - Scene system not initialized");
				return;
			}

			s_instance->loadAdditive(bi);
		}

		void Scenes::loadAdditive(const std::string& name)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::loadAdditive - Scene system not initialized");
				return;
			}

			s_instance->loadAdditive(name);
		}

		void Scenes::unloadAdditive(uint64_t bi)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::unloadAdditive - Scene system not initialized");
				return;
			}

			s_instance->unloadAdditive(bi);
		}

		void Scenes::unloadAdditive(const std::string& name)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::unloadAdditive - Scene system not initialized");
				return;
			}

			s_instance->unloadAdditive(name);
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

		ScenesConfig dumpConfig()
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::unload - Scene system not initialized");
				return {};
			}

			return s_instance->dumpConfig();
		}

		// Save
		void Scenes::saveScene(uint64_t bi)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::saveScene - Scene system not initialized");
				return;
			}

			s_instance->saveScene(bi);
		}

		void Scenes::saveScene(const std::string& name)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::saveScene - Scene system not initialized");
				return;
			}

			s_instance->saveScene(name);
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
		GameObject* Scenes::getGameObjectOfType(const std::type_index& type, uint64_t scene)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::getGameObjectOfType - Scene system not initialized");
				return nullptr;
			}

			return static_cast<GameObject*>(s_instance->getGameObjectOfType(type, scene));
		}

		GameObject* Scenes::getGameObject(const uint64_t goId, uint64_t scene)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::getGameObject - Scene system not initialized");
				return nullptr;
			}

			GameObject* g = static_cast<GameObject*>(s_instance->getGameObject(goId, scene));
			return g;
		}

		std::vector<GameObject*> Scenes::getGameObjectsOfType(const std::type_index& type, uint64_t scene)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::getGameObjectsOfType - Scene system not initialized");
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
	
		std::vector<GameObject*> Scenes::getAllGameObjects(uint64_t scene)
		{
			std::vector<IGameObject*> iObjects = s_instance->getAllGameObjects(scene);
			std::vector<GameObject*> result;
			result.reserve(iObjects.size());
			for (IGameObject* obj : iObjects)
				result.push_back(static_cast<GameObject*>(obj));
			return result;
		}

	}
}