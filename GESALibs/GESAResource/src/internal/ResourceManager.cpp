#include "ResourceManager.h"
#include "File.h"
#include "interfaces/Log.h"

namespace GESA
{
    namespace Resource
    {
        IResource* ResourceManager::loadResource(const std::type_index& typeIndex, const std::string& path)
        {
            GESA_VERBOSE("Loading resource: " + path + " (type: " + std::string(typeIndex.name()) + ")");

            //first we check the path is valid
            if (!isLocalPath(path))
            {
                GESA_ERROR("Invalid path (not local): " + path);
                return nullptr;
            }

            //check the pool exists for this type
            std::unordered_map<std::type_index, GESA::Containers::IPool*>::iterator poolIt = _resourcePools.find(typeIndex);
            if (poolIt == _resourcePools.end())
            {
                GESA_ERROR("No pool registered for type: " + std::string(typeIndex.name()));
                return nullptr;
            }

            //check a loader exists for this type and extension
            std::string extension = extractExtension(path);
            std::unordered_map<std::type_index, std::unordered_map<std::string, IResourceLoader*>>::iterator loaderTypeIt = _resourceLoaders.find(typeIndex);
            if (loaderTypeIt == _resourceLoaders.end())
            {
                GESA_ERROR("No loaders registered for type: " + std::string(typeIndex.name()));
                return nullptr;
            }
            std::unordered_map<std::string, IResourceLoader*>::iterator loaderIt = loaderTypeIt->second.find(extension);
            if (loaderIt == loaderTypeIt->second.end())
            {
                GESA_ERROR("No loader for extension: " + extension + " (type: " + std::string(typeIndex.name()) + ")");
                return nullptr;
            }

            std::string relativePath = makePathRelative(path);

            //check if this resource was already loaded
            std::unordered_map<std::type_index, std::unordered_map<std::string, IResource*>>::iterator loadedTypeIt = _loadedResources.find(typeIndex);
            if (loadedTypeIt != _loadedResources.end())
            {
                std::unordered_map<std::string, IResource*>::iterator loadedIt = loadedTypeIt->second.find(relativePath);
                if (loadedIt != loadedTypeIt->second.end())
                {
                    GESA_VERBOSE("Resource already loaded, returning cached: " + relativePath);
                    //this resource was already loaded, just return the pointer
                    return loadedIt->second;
                }
            }

            //this resource was not loaded, allocate memory in the pool
            void* mem = poolIt->second->allocate();
            GESA_VERBOSE("Allocated memory in pool for: " + relativePath);

            //load the file from disk
            File::FileHandle file = File::File::open(_resourcesAlias + "://" + relativePath);
            File::FileReadResult result = File::File::read(file);
            File::File::close(file);

            //check if the file was read successfully
            if (!result.succeeded())
            {
                GESA_ERROR("Failed to read file from disk: " + relativePath);
                poolIt->second->free(mem);
                return nullptr;
            }

            GESA_VERBOSE("File read successfully: " + relativePath + " (" + std::to_string(result.data.size()) + " bytes)");

            //pass the raw data to the loader so it builds the resource in the allocated memory
            if (!loaderIt->second->load(result.data, mem))
            {
                GESA_ERROR("Loader failed to build resource: " + relativePath + " (extension: " + extension + ")");
                poolIt->second->free(mem);
                return nullptr;
            }

            //register the resource in the loaded resources map
            _loadedResources[typeIndex][relativePath] = static_cast<IResource*>(mem);

            poolIt->second->markActive(mem);

            GESA_VERBOSE("Resource loaded: " + relativePath + " (type: " + std::string(typeIndex.name()) + ")");
            return _loadedResources[typeIndex][relativePath];
        }

        IResource* ResourceManager::getResource(const std::type_index& typeIndex, const std::string& path)
        {
            if (!isLocalPath(path))
            {
                GESA_WARNING("getResource called with invalid path: " + path);
                return nullptr;
            }

            std::string relativePath = makePathRelative(path);

            std::unordered_map<std::type_index, std::unordered_map<std::string, IResource*>>::iterator loadedTypeIt = _loadedResources.find(typeIndex);
            if (loadedTypeIt != _loadedResources.end())
            {
                std::unordered_map<std::string, IResource*>::iterator loadedIt = loadedTypeIt->second.find(relativePath);
                if (loadedIt != loadedTypeIt->second.end())
                {
                    GESA_VERBOSE("Resource found: " + relativePath);
                    return loadedIt->second;
                }
            }

            GESA_VERBOSE("Resource not found: " + relativePath);
            return nullptr;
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

            std::string relativePath = makePathRelative(path);

            std::unordered_map<std::type_index, std::unordered_map<std::string, IResource*>>::iterator loadedTypeIt = _loadedResources.find(typeIndex);
            if (loadedTypeIt != _loadedResources.end())
            {
                std::unordered_map<std::string, IResource*>::iterator loadedIt = loadedTypeIt->second.find(relativePath);
                if (loadedIt != loadedTypeIt->second.end())
                {
                    poolIt->second->remove(static_cast<void*>(loadedIt->second));
                    loadedTypeIt->second.erase(loadedIt);
                    GESA_VERBOSE("Resource removed: " + relativePath + " (type: " + std::string(typeIndex.name()) + ")");
                    return;
                }
            }

            GESA_WARNING("Resource not found for removal: " + relativePath);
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

        void ResourceManager::setResourcesAlias(const std::string& path)
        {
            GESA_VERBOSE("Resources alias set to: " + path);
            _resourcesAlias = path;
        }

        void ResourceManager::onInit()
        {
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

            _resourcesAlias.clear();

            GESA_VERBOSE("ResourceManager destroyed");
        }

        std::string ResourceManager::makePathRelative(const std::string& path)
        {
            return _resourcesAlias + "://" + path; //example --> assets://myimages/mypng.png  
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

    }
}