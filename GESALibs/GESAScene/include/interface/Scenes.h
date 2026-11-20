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
		class GameObject;
		class Component;


		/// <summary>
		/// Facade class for the scene system, provides static access to scene management
		/// </summary>
		class Scenes
		{
			public:

				//Scene queries
				static uint64_t getSceneId(const std::string& name);
				static const std::string& getSceneName(uint64_t bi);
				static Scene* getScene(uint64_t bi);
				static Scene* getScene(const std::string& name);
				static uint64_t getDefaultSceneIndex();

				//Scene loading
				static void load(uint64_t bi);
				static void load(const std::string& name);
				static void loadAdditive(uint64_t bi);
				static void loadAdditive(const std::string& name);
				static void unloadAdditive(uint64_t bi);
				static void unloadAdditive(const std::string& name);
				static void unload();

				//config
				static ScenesConfig dumpConfig();

				static void setDefaultScene(uint64_t bi);

				//Save
				static void saveScene(uint64_t bi);
				static void saveScene(const std::string& name);

                static Scene* createScene(const std::string& name, const std::string& dir);

				//removing
				static bool removeScene(uint64_t bi);
				static bool removeScene(const std::string& name);

				//renaming
				static void renameScene(uint64_t bi, const std::string& newName);
				static void moveScene(uint64_t b1, const std::string& newPath);

				//GameObjects
				static GameObject* instantiate(const std::string& name, uint64_t scene);
				static void remove(GameObject* go);

				//Components
				static Component* addComponent(GameObject* go, const std::type_index& type);
				static void removeComponent(GameObject* go, const std::type_index& type);

				template<typename T>
				static T* addComponent(GameObject* go);

				template<typename T>
				static void removeComponent(GameObject* go);

				//Searches
				static GameObject* getGameObjectOfType(const std::type_index& type, uint64_t scene);
				static GameObject* getGameObject(const uint64_t goId, uint64_t scene);
				static std::vector<GameObject*> getGameObjectsOfType(const std::type_index& type, uint64_t scene);
				static std::vector<GameObject*> getAllGameObjects(uint64_t scene);
				static std::vector<GameObject*> getAllGameObjects(const std::string& name);

				template<typename T>
				static GameObject* getGameObjectOfType(uint64_t scene);

				template<typename T>
				static std::vector<GameObject*> getGameObjectsOfType(uint64_t scene);

			private:
				static void setInstance(ISceneSystem* system);

				friend class GESA::Engine;
		};

		template<typename T>
		T* Scenes::addComponent(GameObject* go)
		{
			return static_cast<T*>(addComponent(go, std::type_index(typeid(T))));
		}

		template<typename T>
		void Scenes::removeComponent(GameObject* go)
		{
			removeComponent(go, std::type_index(typeid(T)));
		}

		template<typename T>
		GameObject* Scenes::getGameObjectOfType(uint64_t scene)
		{
			return getGameObjectOfType(std::type_index(typeid(T)), scene);
		}

		template<typename T>
		std::vector<GameObject*> Scenes::getGameObjectsOfType(uint64_t scene)
		{
			return getGameObjectsOfType(std::type_index(typeid(T)), scene);
		}
	}
}
