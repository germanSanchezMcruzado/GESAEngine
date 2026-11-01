#include "Scenes.h"
#include "SceneManager.h"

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

		IScene* Scenes::getScene(uint64_t bi)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::getScene - Scene system not initialized");
				return nullptr;
			}

			return s_instance->getScene(bi);
		}

		IScene* Scenes::getScene(const std::string& name)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::getScene - Scene system not initialized");
				return nullptr;
			}

			return s_instance->getScene(name);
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
		IGameObject* Scenes::instantiate(const std::string& name, uint64_t scene)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::instantiate - Scene system not initialized");
				return nullptr;
			}

			return s_instance->instantiate(name, scene);
		}

		void Scenes::remove(IGameObject* go)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::remove - Scene system not initialized");
				return;
			}

			s_instance->remove(go);
		}

		// Components
		IComponent* Scenes::addComponent(IGameObject* go, const std::type_index& type)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::addComponent - Scene system not initialized");
				return nullptr;
			}

			return s_instance->addComponent(go, type);
		}

		void Scenes::removeComponent(IGameObject* go, const std::type_index& type)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::removeComponent - Scene system not initialized");
				return;
			}

			s_instance->removeComponent(go, type);
		}

		// Searches
		IGameObject* Scenes::getGameObjectOfType(const std::type_index& type, uint64_t scene)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::getGameObjectOfType - Scene system not initialized");
				return nullptr;
			}

			return s_instance->getGameObjectOfType(type, scene);
		}

		std::vector<IGameObject*> Scenes::getGameObjectsOfType(const std::type_index& type, uint64_t scene)
		{
			if (!s_instance)
			{
				GESA_ERROR("Scenes::getGameObjectsOfType - Scene system not initialized");
				return {};
			}

			return s_instance->getGameObjectsOfType(type, scene);
		}
	}
}
