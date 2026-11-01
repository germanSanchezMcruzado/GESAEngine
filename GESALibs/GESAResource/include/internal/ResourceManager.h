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
		class ResourceManager : public IResourceSystem
		{
			public:

				//ISystem
				void onInit() override;       //sets up the system
				void onUpdate() override; // update internal state each frame
				void onDestroy() override;    // release resources 

				//IResourceSystem
                IResource* loadResource(const std::type_index& typeIndex, const std::string& path) override;
                IResource* getResource(const std::type_index& typeIndex, const std::string& path) override;                
                void removeResource(const std::type_index& typeIndex, const std::string& path) override;
				void addResourceLoader(const std::type_index& typeIndex, const std::string& extension, IResourceLoader* loader) override;
                void removeResourceLoader(const std::type_index& typeIndex, const std::string& extension) override;
				void setResourcesAlias(const std::string& path) override;
				void addResourcePool(const std::type_index& typeIndex, Containers::IPool* pool) override;
                void removeResourcePool(const std::type_index& typeIndex) override;

			private:

				friend class GESA::Engine;
				friend class GESA::EngineConfigurator;

				ResourceManager() = default;
				~ResourceManager() = default;
				ResourceManager(const ResourceManager&) = delete;
				ResourceManager& operator=(const ResourceManager&) = delete;

				std::string makePathRelative(const std::string& path);

				bool isLocalPath(const std::string& path);
				std::string extractExtension(const std::string& path);

				std::unordered_map<std::type_index, GESA::Containers::IPool*> _resourcePools; //map of resource type to pool of resources
				std::unordered_map<std::type_index, std::unordered_map<std::string, IResource*>> _loadedResources; //map from the resource type and string to resource pointer (the one in the pool)
				std::unordered_map<std::type_index, std::unordered_map<std::string, IResourceLoader*>> _resourceLoaders; //map from type to extension and loader

				std::string _resourcesAlias; //alias of resources folder
		};
	}
}