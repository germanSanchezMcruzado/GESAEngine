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
				static uint64_t getSceneIdByName(const std::string& name);
				static uint64_t getSceneIdByPath(const std::string& path);
				static const std::string& getSceneNameById(uint64_t bi);
				static const std::string& getSceneNameByPath(const std::string& path);
				static const std::string& getScenePathById(uint64_t bi);
				static const std::string& getScenePathByName(const std::string& name);

				static Scene* getSceneById(uint64_t bi);
				static Scene* getSceneByName(const std::string& name);
				static Scene* getSceneByPath(const std::string& path);

				static bool isSceneLoadedById(uint64_t bi);
				static uint64_t getDefaultSceneIndex();

				//Scene loading
				static void loadById(uint64_t bi);
				static void loadByName(const std::string& name);
				static void loadByPath(const std::string& path);
				static void loadAdditiveById(uint64_t bi);
				static void loadAdditiveByName(const std::string& name);
				static void loadAdditiveByPath(const std::string& path);
				static void unloadAdditiveById(uint64_t bi);
				static void unloadAdditiveByName(const std::string& name);
				static void unloadAdditiveByPath(const std::string& path);
				static void unload();

				//config
				static ScenesConfig dumpConfig();
				static void setDefaultScene(uint64_t bi);

				//Save
				static void saveSceneById(uint64_t bi);
				static void saveSceneByName(const std::string& name);
				static void saveSceneByPath(const std::string& path);

				static Scene* createScene(const std::string& name, const std::string& dir);

				//removing
				static bool removeSceneById(uint64_t bi);
				static bool removeSceneByName(const std::string& name);
				static bool removeSceneByPath(const std::string& path);

				//renaming / moving
				static bool renameSceneById(uint64_t bi, const std::string& newName);
				static bool moveSceneById(uint64_t bi, const std::string& newPath);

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
				static GameObject* getGameObjectOfTypeBySceneId(const std::type_index& type, uint64_t scene);
				static GameObject* getGameObjectBySceneId(const uint64_t goId, uint64_t scene);
				static std::vector<GameObject*> getGameObjectsOfTypeBySceneId(const std::type_index& type, uint64_t scene);
				
				static std::vector<GameObject*> getAllGameObjectsBySceneId(uint64_t scene);
				static std::vector<GameObject*> getAllGameObjectsBySceneName(const std::string& name);
				static std::vector<GameObject*> getAllGameObjectsByScenePath(const std::string& path);

				template<typename T>
				static GameObject* getGameObjectOfTypeBySceneId(uint64_t scene);

				template<typename T>
				static std::vector<GameObject*> getGameObjectsOfTypeBySceneId(uint64_t scene);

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
		GameObject* Scenes::getGameObjectOfTypeBySceneId(uint64_t scene)
		{
			return getGameObjectOfTypeBySceneId(std::type_index(typeid(T)), scene);
		}

		template<typename T>
		std::vector<GameObject*> Scenes::getGameObjectsOfTypeBySceneId(uint64_t scene)
		{
			return getGameObjectsOfTypeBySceneId(std::type_index(typeid(T)), scene);
		}
	}
}