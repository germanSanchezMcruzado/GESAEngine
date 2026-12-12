#include "ResourceManager.h"
#include "File.h"
#include "interfaces/Log.h"
#include "ResourceRegistry.h"

namespace GESA
{
    namespace Resource
    {
        //loads the resource, assuming local from file system NOT absolute
        IResource* ResourceManager::loadResource(const std::type_index& type, uint64_t id)
        {
            //get the context info
            ResourceContext context = getResourceContextInfo(type, id);

            if (!context.valid)
            {
                GESA_WARNING("ResourceManager::loadResource - Resource context error!");
                return nullptr;
            }

            //check if this resource was already loaded
            std::unordered_map<uint64_t, IResource*>::iterator loadedResourceIt = _loadedResources.find(id);
            if (loadedResourceIt != _loadedResources.end())
            {
                GESA_VERBOSE("Resource already loaded, returning cached: " + context.path);
                //this resource was already loaded, just return the pointer
                return loadedResourceIt->second;
            }

            //this resource was not loaded, allocate memory in the pool
            void* mem = context.pool->allocate();
            GESA_VERBOSE("Allocated memory in pool for: " + context.path);

            //load the file from disk
            File::FileHandle file = File::File::open(context.path);
            File::FileReadResult result = File::File::read(file);
            File::File::close(file);

            //check if the file was read successfully
            if (!result.succeeded())
            {
                GESA_ERROR("Failed to read file from disk: " + context.path);
                context.pool->free(mem);
                return nullptr;
            }

            GESA_VERBOSE("File read successfully: " + context.path + " (" + std::to_string(result.data.size()) + " bytes)");

            //pass the raw data to the loader so it builds the resource in the allocated memory
            if (!context.loader->load(result.data, mem))
            {
                GESA_ERROR("Loader failed to build resource: " + context.path);
                context.pool->free(mem);
                return nullptr;
            }

            //register the resource in the loaded resources map
            _loadedResources[id] = static_cast<IResource*>(mem);

            context.pool->markActive(mem);

            GESA_VERBOSE("Resource loaded: " + context.path + " (type: " + std::string(type.name()) + ")");
            return _loadedResources[id];
        }

        void ResourceManager::removeResource(const std::type_index& typeIndex, const std::string& path)
        {
            if (!isLocalPath(path))
            {
                GESA_WARNING("removeResource called with invalid path: " + path);
                return;
            }

            std::unordered_map<std::type_index, GESA::Containers::IPool*>::iterator poolIt = _resourcePools.find(typeIndex);
            if (poolIt == _resourcePools.end())
            {
                GESA_WARNING("removeResource: no pool for type: " + std::string(typeIndex.name()));
                return;
            }

            std::unordered_map<std::type_index, std::unordered_map<std::string, IResource*>>::iterator loadedTypeIt = _loadedResources.find(typeIndex);
            if (loadedTypeIt != _loadedResources.end())
            {
                std::unordered_map<std::string, IResource*>::iterator loadedIt = loadedTypeIt->second.find(path);
                if (loadedIt != loadedTypeIt->second.end())
                {
                    poolIt->second->remove(static_cast<void*>(loadedIt->second));
                    loadedTypeIt->second.erase(loadedIt);
                    GESA_VERBOSE("Resource removed: " + path + " (type: " + std::string(typeIndex.name()) + ")");
                    return;
                }
            }

            GESA_WARNING("Resource not found for removal: " + path);
        }

        void ResourceManager::addResourceLoader(const std::type_index& typeIndex, const std::string& extension, IResourceLoader* loader)
        {
            GESA_VERBOSE("Registering loader for type: " + std::string(typeIndex.name()) + " extension: " + extension);
            _resourceLoaders[typeIndex][extension] = loader;
        }

        void ResourceManager::removeResourceLoader(const std::type_index& typeIndex, const std::string& extension)
        {
            //we check whether we already had a loader for the extension
            std::unordered_map<std::type_index, std::unordered_map<std::string, IResourceLoader*>>::iterator loaderTypeIt = _resourceLoaders.find(typeIndex);
            if (loaderTypeIt == _resourceLoaders.end())
            {
                GESA_WARNING("removeResourceLoader: no loaders for type: " + std::string(typeIndex.name()));
                return;
            }
            
            std::unordered_map<std::string, IResourceLoader*>::iterator loaderIt = loaderTypeIt->second.find(extension);
            if (loaderIt == loaderTypeIt->second.end())
            {
                GESA_WARNING("removeResourceLoader: no loader for extension: " + extension);
                return;
            }

            loaderTypeIt->second.erase(extension);
            GESA_VERBOSE("Removed loader for type: " + std::string(typeIndex.name()) + " extension: " + extension);
        }

        void ResourceManager::addResourcePool(const std::type_index& typeIndex, Containers::IPool* pool)
        {
            GESA_VERBOSE("Registering pool for type: " + std::string(typeIndex.name()));
            _resourcePools[typeIndex] = pool;
        }

        void ResourceManager::removeResourcePool(const std::type_index& typeIndex)
        {
            GESA_VERBOSE("Removing pool for type: " + std::string(typeIndex.name()));
            _resourcePools.erase(typeIndex);
        }

        void ResourceManager::onInit()
        {
            //First step is to scan all the data dir of the system and to initialize the registry
            _registry = new ResourceRegistry();
            _resourcePools.clear();
            _loadedResources.clear();
            _resourceLoaders.clear();

            Resource::ResourceList::executeAll(); //ADDS ALL pools

            scanResourceSystem();

            GESA_VERBOSE("ResourceManager initialized");
        }

        void ResourceManager::onUpdate()
        {

        }

        void ResourceManager::onDestroy()
        {
            GESA_VERBOSE("ResourceManager shutting down");

            GESA_VERBOSE("Clearing " + std::to_string(_loadedResources.size()) + " resource type groups");
            //clear all loaded resources
            _loadedResources.clear();

            GESA_VERBOSE("Deleting " + std::to_string(_resourcePools.size()) + " pools");
            //delete all pools
            for (std::unordered_map<std::type_index, GESA::Containers::IPool*>::iterator it = _resourcePools.begin(); it != _resourcePools.end(); ++it)
            {
                GESA_VERBOSE("Deleting pool for type: " + std::string(it->first.name()));
                delete it->second;
            }
            _resourcePools.clear();

            //clear loaders (not owned, don't delete)
            _resourceLoaders.clear();

            GESA_VERBOSE("ResourceManager destroyed");
        }

        bool ResourceManager::isLocalPath(const std::string& path)
        {
            if (path.empty()) return false;
            if (path[0] == '/') return false;        // absolute unix
            if (path[0] == '\\') return false;       // red windows
            if (path[0] == '~') return false;        // home
            if (path[0] == '.') return false;        // relativa 
            if (path.size() > 1 && path[1] == ':') return false; // C:\ windows
            return true;
        }

        std::string ResourceManager::extractExtension(const std::string& path)
        {
            size_t pos = path.rfind('.');
            if (pos == std::string::npos) return "";
            return path.substr(pos);
        }

        ResourceManager::ResourceContext ResourceManager::getResourceContextInfo(const std::type_index& type, uint64_t id)
        {
            ResourceContext rContext;

            //we check the registry exists AND the path is found for that id (it has a path assigned)
            if (_registry == nullptr)
            {
                GESA_WARNING("ResourceManager::getResourceContextInfo - registry not initialized");
                return rContext;
            }

            rContext.path = _registry->getResourcePath(id);

            if (rContext.path.empty())
            {
                GESA_WARNING("ResourceManager::getResourceContextInfo - resource with id " + std::to_string(id) + " not found!");
                return rContext;
            }

            GESA_VERBOSE("ResourceManager::getResourceContextInfo - Resolving context for: " + rContext.path + " (type: " + std::string(type.name()) + ")");

            //first we check the path is valid
            if (!isLocalPath(rContext.path))
            {
                GESA_ERROR("ResourceManager::getResourceContextInfo - Invalid path (not local): " + rContext.path);
                return rContext;
            }

            //check the pool exists for this type
            std::unordered_map<std::type_index, GESA::Containers::IPool*>::iterator poolIt = _resourcePools.find(type);
            if (poolIt == _resourcePools.end())
            {
                GESA_ERROR("ResourceManager::getResourceContextInfo - No pool registered for type: " + std::string(type.name()));
                return rContext;
            }

            rContext.pool = poolIt->second;

            //check a loader exists for this type and extension
            std::string extension = extractExtension(rContext.path);
            std::unordered_map<std::type_index, std::unordered_map<std::string, IResourceLoader*>>::iterator loaderTypeIt = _resourceLoaders.find(type);
            if (loaderTypeIt == _resourceLoaders.end())
            {
                GESA_ERROR("ResourceManager::getResourceContextInfo - No loaders registered for type: " + std::string(type.name()));
                return rContext;
            }

            std::unordered_map<std::string, IResourceLoader*>::iterator loaderIt = loaderTypeIt->second.find(extension);
            if (loaderIt == loaderTypeIt->second.end())
            {
                GESA_ERROR("ResourceManager::getResourceContextInfo - No loader for extension: " + extension + " (type: " + std::string(type.name()) + ")");
                return rContext;
            }

            rContext.loader = loaderIt->second;

            rContext.valid = true;
            return rContext;

        }

    }
}