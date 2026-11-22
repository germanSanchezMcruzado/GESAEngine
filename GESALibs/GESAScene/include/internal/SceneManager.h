#pragma once
#include "interfaces/IScene.h"
#include "SceneRegistry.h"

namespace GESA
{
	namespace Scene
	{
        class Scenes;

		/// <summary>
		/// Class that handles and manages scenes, a scene is a collections of objects and components
        /// each scene has a name and a build index, also each scene handles the pipeline for all of its objects and components, as also uses local pools for GOs and components
        /// The scene manager is able to load multiple scene, as well as deactivate them, and call their systems methods.
        /// An object will spawn in the callers scene, also other methods like searches
		/// </summary>
		class SceneManager : public ISceneSystem
		{
			public:

                //ISystem
                void onInit() override;
                void onUpdate() override;
                void onDestroy() override;

                //Scene queries  
                uint64_t getSceneIdByName(const std::string& name) override;
                uint64_t getSceneIdByPath(const std::string& path) override;
                const std::string& getSceneNameById(uint64_t bi) override;
                const std::string& getSceneNameByPath(const std::string& path) override;
                const std::string& getScenePathById(uint64_t bi) override;
                const std::string& getScenePathByName(const std::string& name) override;

                IScene* getSceneById(uint64_t bi) override;
                IScene* getSceneByName(const std::string& name) override;
                IScene* getSceneByPath(const std::string& path) override;

                bool isSceneLoaded(uint64_t bi) override;

                //Scene lifecycle
                void loadAdditive(uint64_t bi) override;
                void unloadAdditive(uint64_t bi) override;
                void load(uint64_t bi) override;
                void unload() override;

                //Scene modifying 
                bool renameScene(uint64_t bi, const std::string& newName) override;
                bool moveScene(uint64_t bi, const std::string& newPath) override;
                bool removeScene(uint64_t bi) override;

                //Save
                void saveScene(uint64_t bi) override;

                //GameObjects & Components
                IGameObject* instantiate(const std::string& name, uint64_t scene) override;
                void remove(IGameObject* go) override;

                IComponent* addComponent(IGameObject* g, const std::type_index& type) override;
                void removeComponent(IGameObject* g, const std::type_index& type) override;

                IGameObject* getGameObjectOfType(const std::type_index& type, uint64_t scene) override;
                IGameObject* getGameObject(const uint64_t goId, uint64_t scene) override;
                std::vector<IGameObject*> getGameObjectsOfType(const std::type_index& type, uint64_t scene) override;
                std::vector<IGameObject*> getAllGameObjects(uint64_t scene) override;

                //Config
                ScenesConfig dumpConfig() override;
                void setDefaultScene(uint64_t bi) override;

            protected:

                void setExecutionMode(ExecutionMode mode) override;

                bool configure(ScenesConfig& config) override;

                //creates new scenes
                IScene* createScene(const std::string& name, const std::string& dir, uint64_t bi) override;
                IScene* createScene(const std::string& name, const std::string& dir) override;

            private:

                friend class GESA::Engine;
                friend class Scenes;

                SceneManager() = default;
                ~SceneManager() = default;
                SceneManager(const SceneManager&) = delete;
                SceneManager& operator=(const SceneManager&) = delete;

                //Ensures a scene is loaded in memory, deserializes from file if needed
                bool ensureLoaded(uint64_t bi);

                static uint64_t _defaultBuildIndex;

                SceneRegistry _registry;
                std::vector<IScene*> _activeScenes;              
		};
	}
}