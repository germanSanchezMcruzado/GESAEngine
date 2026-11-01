#pragma once
#include <string>
#include <vector>
#include <typeindex>

#include "interfaces/IScene.h"

namespace GESA
{
	class Engine;

	namespace Scene
	{
		class ISceneSystem;

		/// <summary>
		/// Facade class for the scene system, provides static access to scene management
		/// </summary>
		class Scenes
		{
			public:

				//Scene queries
				static uint64_t getSceneId(const std::string& name);
				static const std::string& getSceneName(uint64_t bi);
				static IScene* getScene(uint64_t bi);
				static IScene* getScene(const std::string& name);

				//Scene loading
				static void load(uint64_t bi);
				static void load(const std::string& name);
				static void loadAdditive(uint64_t bi);
				static void loadAdditive(const std::string& name);
				static void unloadAdditive(uint64_t bi);
				static void unloadAdditive(const std::string& name);
				static void unload();

				//Save
				static void saveScene(uint64_t bi);
				static void saveScene(const std::string& name);

				//GameObjects
				static IGameObject* instantiate(const std::string& name, uint64_t scene);
				static void remove(IGameObject* go);

				//Components
				static IComponent* addComponent(IGameObject* go, const std::type_index& type);
				static void removeComponent(IGameObject* go, const std::type_index& type);

				template<typename T>
				static T* addComponent(IGameObject* go);

				template<typename T>
				static void removeComponent(IGameObject* go);

				//Searches
				static IGameObject* getGameObjectOfType(const std::type_index& type, uint64_t scene);
				static std::vector<IGameObject*> getGameObjectsOfType(const std::type_index& type, uint64_t scene);

				template<typename T>
				static IGameObject* getGameObjectOfType(uint64_t scene);

				template<typename T>
				static std::vector<IGameObject*> getGameObjectsOfType(uint64_t scene);

			private:
				static void setInstance(ISceneSystem* system);

				friend class GESA::Engine;
		};

		template<typename T>
		T* Scenes::addComponent(IGameObject* go)
		{
			return static_cast<T*>(addComponent(go, std::type_index(typeid(T))));
		}

		template<typename T>
		void Scenes::removeComponent(IGameObject* go)
		{
			removeComponent(go, std::type_index(typeid(T)));
		}

		template<typename T>
		IGameObject* Scenes::getGameObjectOfType(uint64_t scene)
		{
			return getGameObjectOfType(std::type_index(typeid(T)), scene);
		}

		template<typename T>
		std::vector<IGameObject*> Scenes::getGameObjectsOfType(uint64_t scene)
		{
			return getGameObjectsOfType(std::type_index(typeid(T)), scene);
		}
	}
}
