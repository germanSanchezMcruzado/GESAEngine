#pragma once
#include "interfaces/IScene.h"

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

                 uint64_t getSceneId(const std::string& name) override;
                 const std::string& getSceneName(uint64_t bi) override;

                 void loadAdditive(uint64_t bi) override;
                 void loadAdditive(const std::string& name) override;

                 void unloadAdditive(uint64_t bi) override;
                 void unloadAdditive(const std::string& name) override;

                 void load(uint64_t bi) override;
                 void load(const std::string& name) override;
                 void unload() override;

                 IGameObject* instantiate(const std::string& name, uint64_t scene) override;
                 void remove(IGameObject* go) override;

                 IComponent* addComponent(IGameObject* g, const std::type_index& type) override;
                 void removeComponent(IGameObject* g, const std::type_index& type) override;

                 IGameObject* getGameObjectOfType(const std::type_index& type, uint64_t scene) override;
                 IGameObject* getGameObject(const uint64_t goId, uint64_t scene) override;
                 std::vector<IGameObject*> getGameObjectsOfType(const std::type_index& type, uint64_t scene) override;
                 std::vector<IGameObject*> getAllGameObjects(uint64_t scene) override;
                 std::vector<IGameObject*> getAllGameObjects(const std::string& name) override;

                 IScene* getScene(uint64_t bi) override;
                 IScene* getScene(const std::string& name) override;
                               
                 ScenesConfig SceneManager::dumpConfig() override;

                 void setDefaultScene(uint64_t bi) override;

                //Save
				void saveScene(uint64_t bi) override;
				void saveScene(const std::string& name) override;

				//removing
				bool removeScene(uint64_t bi) override;
				bool removeScene(const std::string& name) override;

				//renaming
				void renameScene(uint64_t bi, const std::string& newName) override;
				void moveScene(uint64_t b1, const std::string& newPath) override;

            protected:

                void setExecutionMode(ExecutionMode mode) override;

                bool configure(ScenesConfig& config) override;

                //creates new scenes
                IScene* createScene(const std::string& name, const std::string& dir, uint64_t bi) override;
                IScene* createScene(const std::string& name, const std::string& dir) override;

            private:

				friend class GESA::Engine;
                friend class Scenes;

                static uint64_t _globalSceneBuildingIndex;
                static uint64_t _defaultBuildIndex;

				SceneManager() = default;
				~SceneManager() = default;
				SceneManager(const SceneManager&) = delete;
				SceneManager& operator=(const SceneManager&) = delete;

                //Registers a scene by name and path without loading it, called by Engine from config
                void registerScene(const std::string& name, const std::string& path);
                void registerScene(const std::string& name, const std::string& path, uint64_t bi);

                //Ensures a scene is loaded in memory, deserializes from file if needed
                bool ensureLoaded(const std::string& name);
                bool ensureLoaded(uint64_t bi);

                //Unloads a scene from memory, calls destroy, frees memory, marks as not loaded
                void unloadScene(IScene* s);

                //playing
                std::unordered_map<uint64_t, IScene*> _scenes;                  //all LOADED or created scenes, the rest are registry
                std::unordered_map<std::string, bool> _loadedScenes;            // name -> is loaded in memory?
                std::vector<IScene*> _activeScenes;                             //active scenes

                //registering
                std::unordered_map<std::string, uint64_t> _nameToIdMap;         
                std::unordered_map<std::string, std::string> _scenePaths;       // name -> file path
                std::unordered_map<uint64_t, std::string> _biToNameMap;         // buildIndex -> name (for pre-load bi lookups)

		};
	}
}
