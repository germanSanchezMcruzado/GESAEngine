#pragma once
#include "interfaces/IScene.h"

namespace GESA
{
	namespace Scene
	{
		class SceneRegistry
		{
			public:

				SceneRegistry() = default;

				~SceneRegistry();

				//Scene registering
				bool registerScene(const std::string& name, const std::string& path, uint64_t bi);
				uint64_t registerScene(const std::string& name, const std::string& path);

				//Scene modifying
				bool renameScene(uint64_t bi, const std::string& newName);
				bool moveScene(uint64_t bi, const std::string& newPath);
				bool removeScene(uint64_t bi);	

				//scene attaching
				bool attachScene(uint64_t bi, IScene* instance);
				bool detachScene(uint64_t bi);

				//Scene queries
				IScene* getSceneById(uint64_t bi) const;
				IScene* getSceneByName(const std::string& name) const;
				IScene* getSceneByPath(const std::string& path) const;

				//Scene info queries
				uint64_t getSceneIdByName(const std::string& name) const;
				uint64_t getSceneIdByPath(const std::string& path) const;
				const std::string& getSceneNameById(uint64_t bi) const;
				const std::string& getScenePathById(uint64_t bi) const;
				const std::string& getSceneNameByPath(const std::string& path) const;
				const std::string& getScenePathByName(const std::string& name) const;

				//Scene loading checking
				bool isSceneLoaded(uint64_t bi) const;

				//configurations
				ScenesConfig dumpConfig();
				bool configure(ScenesConfig& config);

			private:

				uint64_t _globalSceneBuildingIndex = 1;

				//playing
                std::unordered_map<uint64_t, IScene*> _scenes;                  //all LOADED or created scenes, the rest are registry, if not here not loaded in memory

                //registering
                std::unordered_map<std::string, uint64_t> _nameToIdMap;         //name -> id
                std::unordered_map<std::string, std::string> _nameToPathMap;    // name -> file path
                std::unordered_map<uint64_t, std::string> _biToNameMap;         // buildIndex -> name
				std::unordered_map<uint64_t, std::string> _biToPathMap;			//buildIndex -> path
				std::unordered_map<std::string, std::string> _pathToNameMap;	//path->name
				std::unordered_map<std::string, uint64_t> _pathToIdMap;			//path->id
		};
	}
}