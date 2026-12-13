#pragma once
#include <unordered_map>

#include "interfaces/IResource.h"
#include "containers/Pool.h"

namespace GESA
{
	class Engine;
	class EngineConfigurator;

	namespace Resource
	{
		class ResourceRegistry;

		class ResourceManager : public IResourceSystem
		{
			public:

				//ISystem
				void onInit() override; //sets up the system
				void onUpdate() override; // update internal state each frame
				void onDestroy() override; // release resources 

				//IResourceSystem
			    IResource* createResource(const std::type_index& typeIndex,const std::string& path) override; //creates a resource and saves it on disk
                IResource* loadResource(const std::type_index& type, uint64_t id) override; //gets from disc does not create
                void unloadResource(const std::type_index& type, uint64_t id) override; //frees memory does not touch disc
                bool removeResource(const std::type_index& type, uint64_t id) override; //frees memory and removes from disk
                bool renameResource(const std::type_index& type, uint64_t id, const std::string& newName) override;
                bool moveResource(const std::type_index& type, uint64_t id, const std::string& newPath) override;
                bool saveResource(const std::type_index& type, uint64_t id) override;

				void scanResourceSystem(const std::string localPath = "data") override; //scans the system in search for new resources

                uint64_t getResourceId(const std::type_index& type, const std::string& path) override;
                const std::string getResourcePath(const std::type_index& type, uint64_t id) override;

			protected:

				void addResourceLoader(const std::type_index& typeIndex, const std::string& extension, IResourceLoader* loader) override;
                void removeResourceLoader(const std::type_index& typeIndex, const std::string& extension) override;

                void addResourcePool(const std::type_index& typeIndex, Containers::IPool* pool) override;
                void removeResourcePool(const std::type_index& typeIndex) override;

			private:

				struct ResourceContext
				{
					std::string path;
					IResourceLoader* loader = nullptr;
					GESA::Containers::IPool* pool = nullptr;
					bool valid = false;
				};


				friend class GESA::Engine;
				friend class GESA::EngineConfigurator;

				ResourceManager() = default;
				~ResourceManager() = default;
				ResourceManager(const ResourceManager&) = delete;
				ResourceManager& operator=(const ResourceManager&) = delete;

				ResourceContext getResourceContextInfo(const std::type_index& type, uint64_t id);
				GESA::Containers::IPool* getPoolForResource(const std::type_index& type);
				IResourceLoader* getResourceLoaderForResource(const std::type_index& type, const std::string& extension);
				uint64_t getRandomIndex();
				bool writeMeta(const std::string& path, uint64_t id);
				std::string metaPath(const std::string& path);
				uint64_t getFreeId();

				//Registry management
				ResourceRegistry* _registry;

				std::unordered_map<std::type_index, GESA::Containers::IPool*> _resourcePools; //map of resource type to pool of resources
				std::unordered_map<uint64_t, IResource*> _loadedResources; //map from resource ID to resource
				std::unordered_map<std::type_index, std::unordered_map<std::string, IResourceLoader*>> _resourceLoaders; //map from type to extension and loader
		};
	}
}