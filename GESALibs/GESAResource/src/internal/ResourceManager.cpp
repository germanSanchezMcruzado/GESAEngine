#include "ResourceManager.h"
#include "File.h"

namespace GESA
{
    namespace Resource
    {
        IResource* ResourceManager::loadResource(const std::type_index& typeIndex, const std::string& path)
        {
            //first we check the path is valid
            if (!isLocalPath(path)) return nullptr;

            //check the pool exists for this type
            std::unordered_map<std::type_index, GESA::Containers::IPool*>::iterator poolIt = _resourcePools.find(typeIndex);
            if (poolIt == _resourcePools.end()) return nullptr;

            //check a loader exists for this type and extension
            std::string extension = extractExtension(path);
            std::unordered_map<std::type_index, std::unordered_map<std::string, IResourceLoader*>>::iterator loaderTypeIt = _resourceLoaders.find(typeIndex);
            if (loaderTypeIt == _resourceLoaders.end()) return nullptr;
            std::unordered_map<std::string, IResourceLoader*>::iterator loaderIt = loaderTypeIt->second.find(extension);
            if (loaderIt == loaderTypeIt->second.end()) return nullptr;

            std::string relativePath = makePathRelative(path);

            //check if this resource was already loaded
            std::unordered_map<std::type_index, std::unordered_map<std::string, IResource*>>::iterator loadedTypeIt = _loadedResources.find(typeIndex);
            if (loadedTypeIt != _loadedResources.end())
            {
                std::unordered_map<std::string, IResource*>::iterator loadedIt = loadedTypeIt->second.find(relativePath);
                if (loadedIt != loadedTypeIt->second.end())
                {
                    //this resource was already loaded, just return the pointer
                    return loadedIt->second;
                }
            }

            //this resource was not loaded, allocate memory in the pool
            void* mem = poolIt->second->allocate();

            //load the file from disk
            File::FileHandle file = File::File::open(_resourcesAlias + "://" + relativePath);
            File::FileReadResult result = File::File::read(file);
            File::File::close(file);

            //check if the file was read successfully
            if (!result.succeeded())
            {
                poolIt->second->remove(mem);
                return nullptr;
            }

            //pass the raw data to the loader so it builds the resource in the allocated memory
            if (!loaderIt->second->load(result.data, mem))
            {
                poolIt->second->remove(mem);
                return nullptr;
            }

            //register the resource in the loaded resources map
            _loadedResources[typeIndex][relativePath] = static_cast<IResource*>(mem);
            return _loadedResources[typeIndex][relativePath];
        }

        IResource* ResourceManager::getResource(const std::type_index& typeIndex, const std::string& path)
        {
            if (!isLocalPath(path)) return nullptr;

            std::string relativePath = makePathRelative(path);

            std::unordered_map<std::type_index, std::unordered_map<std::string, IResource*>>::iterator loadedTypeIt = _loadedResources.find(typeIndex);
            if (loadedTypeIt != _loadedResources.end())
            {
                std::unordered_map<std::string, IResource*>::iterator loadedIt = loadedTypeIt->second.find(relativePath);
                if (loadedIt != loadedTypeIt->second.end())
                {
                    return loadedIt->second;
                }
            }

            return nullptr;
        }

        void ResourceManager::removeResource(const std::type_index& typeIndex, const std::string& path)
        {
            if (!isLocalPath(path)) return;

            std::unordered_map<std::type_index, GESA::Containers::IPool*>::iterator poolIt = _resourcePools.find(typeIndex);
            if (poolIt == _resourcePools.end()) return;

            std::string relativePath = makePathRelative(path);

            std::unordered_map<std::type_index, std::unordered_map<std::string, IResource*>>::iterator loadedTypeIt = _loadedResources.find(typeIndex);
            if (loadedTypeIt != _loadedResources.end())
            {
                std::unordered_map<std::string, IResource*>::iterator loadedIt = loadedTypeIt->second.find(relativePath);
                if (loadedIt != loadedTypeIt->second.end())
                {
                    poolIt->second->remove(static_cast<void*>(loadedIt->second));
                    loadedTypeIt->second.erase(loadedIt);
                }
            }
        }

        void ResourceManager::addResourceLoader(const std::type_index& typeIndex, const std::string& extension, IResourceLoader* loader)
        {
            _resourceLoaders[typeIndex][extension] = loader;
        }

        void ResourceManager::removeResourceLoader(const std::type_index& typeIndex, const std::string& extension)
        {
            //we check whether we already had a loader for the extension
            std::unordered_map<std::type_index, std::unordered_map<std::string, IResourceLoader*>>::iterator loaderTypeIt = _resourceLoaders.find(typeIndex);
            if (loaderTypeIt == _resourceLoaders.end()) return;
            
            std::unordered_map<std::string, IResourceLoader*>::iterator loaderIt = loaderTypeIt->second.find(extension);
            if (loaderIt == loaderTypeIt->second.end()) return;

            loaderTypeIt->second.erase(extension);
        }

        void ResourceManager::addResourcePool(const std::type_index& typeIndex, Containers::IPool* pool)
        {
            _resourcePools[typeIndex] = pool;
        }

        void ResourceManager::removeResourcePool(const std::type_index& typeIndex)
        {
            _resourcePools.erase(typeIndex);
        }

        void ResourceManager::setResourcesAlias(const std::string& path)
        {
            _resourcesAlias = path;
        }

        void ResourceManager::onInit()
        {

        }

        void ResourceManager::onUpdate(float dt)
        {

        }

        void ResourceManager::onDestroy()
        {
            //clear all loaded resources
            _loadedResources.clear();

            //delete all pools
            for (std::unordered_map<std::type_index, GESA::Containers::IPool*>::iterator it = _resourcePools.begin(); it != _resourcePools.end(); ++it)
            {
                delete it->second;
            }
            _resourcePools.clear();

            //clear loaders (not owned, don't delete)
            _resourceLoaders.clear();

            _resourcesAlias.clear();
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