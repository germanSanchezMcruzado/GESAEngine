#include <random>
#include <nlohmann/json.hpp>

#include "ResourceManager.h"
#include "File.h"
#include "interfaces/Log.h"
#include "ResourceRegistry.h"

namespace GESA
{
    namespace Resource
    {
        //creates a resource and saves it on disk
        IResource* ResourceManager::createResource(const std::type_index& typeIndex, const std::string& path)
        {
            //check the resource path is not used and the reigstry exists
            if (_registry == nullptr)
            {
                GESA_WARNING("ResourceManager::createResource - Resource registry not initialized!");
                return nullptr;
            }

            if (_registry->getResourceId(path) != UINT64_MAX)
            {
                GESA_WARNING("ResourceManager::createResource - Cannot create resource, path already used: " + path);
                return nullptr;
            }

            //find the loader and pool, allocate the memory and  call create
            GESA::Containers::IPool* rPool = getPoolForResource(typeIndex);
            if (rPool == nullptr)
            {
                GESA_WARNING("ResourceManager::createResource - Pool for this resource type not initialized!");
                return nullptr;
            }

            std::string extension = File::File::getFileExtension(path);
            IResourceLoader* rLoader = getResourceLoaderForResource(typeIndex, extension);
            if (rLoader == nullptr)
            {
                GESA_WARNING("ResourceManager::createResource - Loader for this resource type not initialized!");
                return nullptr;
            }

            void* mem = rPool->allocate();
            if (mem == nullptr)
            {
                GESA_WARNING("ResourceManager::createResource - Pool could not allocate memory for resource");
                return nullptr;
            }

            //build a default resource in RAM
            if (!rLoader->create(mem))
            {
                GESA_ERROR("ResourceManager::createResource - Loader failed to build resource: " + path);
                rPool->free(mem);
                return nullptr;
            }

            //serialize it
            std::vector<uint8_t> data;
            if (!rLoader->save(mem, data))
            {
                GESA_ERROR("ResourceManager::createResource - Loader failed to serialize resource: " + path);
                rPool->remove(mem);
                return nullptr;
            }

            //write the resource file
            File::FileHandle file = File::File::open(path, File::FileMode::WRITE, true);
            File::FileWriteResult result = File::File::write(file, data);
            File::File::close(file);

            if (!result.succeeded())
            {
                GESA_ERROR("ResourceManager::createResource - Failed to write resource file: " + path);
                rPool->remove(mem);
                File::File::remove(path);
                return nullptr;
            }

            //generate a free id
            uint64_t id = getFreeId();

            if (id == UINT64_MAX)
            {
                GESA_WARNING("ResourceManager::createResource - could not find id for resource: " + path);
                rPool->remove(mem);
                File::File::remove(path);
                return nullptr;
            }

            //write the .meta so the id persists
            if (!writeMeta(path, id))
            {
                GESA_ERROR("ResourceManager::createResource - Failed to write .meta for: " + path);
                rPool->remove(mem);
                File::File::remove(path);
                File::File::remove(metaPath(path));
                return nullptr;
            }

            //register and cache
            _registry->registerResource(id, path);
            _loadedResources[id] = static_cast<IResource*>(mem);
            rPool->markActive(mem);

            GESA_VERBOSE("ResourceManager::createResource - Created: " + path + " (type: " + std::string(typeIndex.name()) + ", id: " + std::to_string(id) + ")");
            return _loadedResources[id];
        }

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
                GESA_VERBOSE("ResourceManager::loadResource - Already loaded, returning cached: " + context.path);
                return loadedResourceIt->second;
            }

            //allocate memory in the pool
            void* mem = context.pool->allocate();

            if (mem == nullptr) 
            {
                GESA_ERROR("ResourceManager::loadResource - Cannot allocated memory in pool for: " + context.path);
                return nullptr;
            }

            GESA_VERBOSE("ResourceManager::loadResource - Allocated memory in pool for: " + context.path);

            //load the file from disk
            File::FileHandle file = File::File::open(context.path);
            File::FileReadResult result = File::File::read(file);
            File::File::close(file);

            if (!result.succeeded())
            {
                GESA_ERROR("ResourceManager::loadResource - Failed to read file from disk: " + context.path);
                context.pool->free(mem);
                return nullptr;
            }

            GESA_VERBOSE("ResourceManager::loadResource - File read successfully: " + context.path + " (" + std::to_string(result.data.size()) + " bytes)");

            //pass the raw data to the loader so it builds the resource in the allocated memory
            if (!context.loader->load(result.data, mem))
            {
                GESA_ERROR("ResourceManager::loadResource - Loader failed to build resource: " + context.path);
                context.pool->free(mem);
                return nullptr;
            }

            _loadedResources[id] = static_cast<IResource*>(mem);
            context.pool->markActive(mem);

            GESA_VERBOSE("ResourceManager::loadResource - Resource loaded: " + context.path + " (type: " + std::string(type.name()) + ")");
            return _loadedResources[id];
        }

        void ResourceManager::unloadResource(const std::type_index& type, uint64_t id)
        {
            //check resoruce was loaded and the pool exists
            std::unordered_map<uint64_t, IResource*>::iterator it = _loadedResources.find(id);
            if (it == _loadedResources.end())
            {
                GESA_WARNING("ResourceManager::unloadResource - Resource not loaded, id: " + std::to_string(id));
                return;
            }

            GESA::Containers::IPool* pool = getPoolForResource(type);
            if (pool == nullptr)
            {
                GESA_ERROR("ResourceManager::unloadResource - No pool for type: " + std::string(type.name()));
                return;
            }

            //erase from ram but not registry
            pool->remove(static_cast<void*>(it->second));
            _loadedResources.erase(it);

            GESA_VERBOSE("ResourceManager::unloadResource - Unloaded id: " + std::to_string(id));
        }

        bool ResourceManager::removeResource(const std::type_index& typeIndex, uint64_t id)
        {
            //check registry, loader and pool exists and id is used
            if (_registry == nullptr)
            {
                GESA_WARNING("ResourceManager::removeResource - Registry not initialized");
                return false;
            }

            std::string path = _registry->getResourcePath(id);
            if (path.empty())
            {
                GESA_WARNING("ResourceManager::removeResource - Resource not found, id: " + std::to_string(id));
                return false;
            }

            //free from memory if loaded
            unloadResource(typeIndex, id);

            //delete file + .meta
            File::File::remove(path);
            File::File::remove(metaPath(path));

            //unregister
            _registry->unregisterResource(id);

            GESA_VERBOSE("ResourceManager::removeResource - Removed: " + path + " (id: " + std::to_string(id) + ")");
            return true;
        }

        bool ResourceManager::renameResource(const std::type_index& type, uint64_t id, const std::string& newName)
        {
            //check resource exists and the new name is valid
            if (_registry == nullptr)
            {
                GESA_WARNING("ResourceManager::renameResource - Registry not initialized");
                return false;
            }

            std::string oldPath = _registry->getResourcePath(id);
            if (oldPath.empty())
            {
                GESA_WARNING("ResourceManager::renameResource - Resource not found, id: " + std::to_string(id));
                return false;
            }

            //keep directory and extension, swap the stem
            size_t slash = oldPath.find_last_of('/');
            size_t dot = oldPath.find_last_of('.');
            std::string dir = (slash == std::string::npos) ? "" : oldPath.substr(0, slash + 1);
            std::string ext = (dot == std::string::npos || (slash != std::string::npos && dot < slash)) ? "" : oldPath.substr(dot);
            std::string newPath = dir + newName + ext;

            if (!File::File::rename(oldPath, newPath))
            {
                GESA_ERROR("ResourceManager::renameResource - Failed to rename file: " + oldPath + " -> " + newPath);
                return false;
            }

            File::File::rename(metaPath(oldPath), metaPath(newPath));

            _registry->moveResource(id, newPath); //in the registry it is just a path change

            GESA_VERBOSE("ResourceManager::renameResource - Renamed id " + std::to_string(id) + ": " + oldPath + " -> " + newPath);
            return true;
        }

        bool ResourceManager::moveResource(const std::type_index& type, uint64_t id, const std::string& newPath)
        {
            //check resource exists and the new name is valid
            if (_registry == nullptr)
            {
                GESA_WARNING("ResourceManager::moveResource - Registry not initialized");
                return false;
            }

            std::string oldPath = _registry->getResourcePath(id);
            if (oldPath.empty())
            {
                GESA_WARNING("ResourceManager::moveResource - Resource not found, id: " + std::to_string(id));
                return false;
            }

            if (!File::File::move(oldPath, newPath))
            {
                GESA_ERROR("ResourceManager::moveResource - Failed to move file: " + oldPath + " -> " + newPath);
                return false;
            }

            File::File::move(metaPath(oldPath), metaPath(newPath));

            _registry->moveResource(id, newPath);

            GESA_VERBOSE("ResourceManager::moveResource - Moved id " + std::to_string(id) + ": " + oldPath + " -> " + newPath);
            return true;
        }

        bool ResourceManager::saveResource(const std::type_index& type, uint64_t id)
        {
            //check resource exists
            std::unordered_map<uint64_t, IResource*>::iterator it = _loadedResources.find(id);
            if (it == _loadedResources.end())
            {
                GESA_WARNING("ResourceManager::saveResource - Resource not loaded, id: " + std::to_string(id));
                return false;
            }

            std::string path = _registry->getResourcePath(id);
            if (path.empty())
            {
                GESA_WARNING("ResourceManager::saveResource - Resource not registered, id: " + std::to_string(id));
                return false;
            }

            std::string extension = File::File::getFileExtension(path);
            IResourceLoader* loader = getResourceLoaderForResource(type, extension);
            if (loader == nullptr)
            {
                GESA_ERROR("ResourceManager::saveResource - No loader for: " + path);
                return false;
            }

            std::vector<uint8_t> data;
            if (!loader->save(static_cast<void*>(it->second), data))
            {
                GESA_ERROR("ResourceManager::saveResource - Loader failed to serialize: " + path);
                return false;
            }

            File::FileHandle file = File::File::open(path, File::FileMode::WRITE, true);
            File::FileWriteResult result = File::File::write(file, data);
            File::File::close(file);

            if (!result.succeeded())
            {
                GESA_ERROR("ResourceManager::saveResource - Failed to write file: " + path);
                return false;
            }

            GESA_VERBOSE("ResourceManager::saveResource - Saved: " + path + " (id: " + std::to_string(id) + ")");
            return true;
        }

        uint64_t ResourceManager::getResourceId(const std::type_index& type, const std::string& path)
        {
            if (_registry == nullptr) return UINT64_MAX;
            return _registry->getResourceId(path);
        }

        const std::string ResourceManager::getResourcePath(const std::type_index& type, uint64_t id)
        {
            if (_registry == nullptr) return "";
            return _registry->getResourcePath(id);
        }

        void ResourceManager::addResourceLoader(const std::type_index& typeIndex, const std::string& extension, IResourceLoader* loader)
        {
            GESA_VERBOSE("ResourceManager::addResourceLoader - type: " + std::string(typeIndex.name()) + " extension: " + extension);
            _resourceLoaders[typeIndex][extension] = loader;
        }

        void ResourceManager::removeResourceLoader(const std::type_index& typeIndex, const std::string& extension)
        {
            std::unordered_map<std::type_index, std::unordered_map<std::string, IResourceLoader*>>::iterator loaderTypeIt = _resourceLoaders.find(typeIndex);
            if (loaderTypeIt == _resourceLoaders.end())
            {
                GESA_WARNING("ResourceManager::removeResourceLoader - no loaders for type: " + std::string(typeIndex.name()));
                return;
            }

            std::unordered_map<std::string, IResourceLoader*>::iterator loaderIt = loaderTypeIt->second.find(extension);
            if (loaderIt == loaderTypeIt->second.end())
            {
                GESA_WARNING("ResourceManager::removeResourceLoader - no loader for extension: " + extension);
                return;
            }

            loaderTypeIt->second.erase(extension);
            GESA_VERBOSE("ResourceManager::removeResourceLoader - removed type: " + std::string(typeIndex.name()) + " extension: " + extension);
        }

        void ResourceManager::addResourcePool(const std::type_index& typeIndex, Containers::IPool* pool)
        {
            GESA_VERBOSE("ResourceManager::addResourcePool - type: " + std::string(typeIndex.name()));
            _resourcePools[typeIndex] = pool;
        }

        void ResourceManager::removeResourcePool(const std::type_index& typeIndex)
        {
            GESA_VERBOSE("ResourceManager::removeResourcePool - type: " + std::string(typeIndex.name()));
            _resourcePools.erase(typeIndex);
        }

        void ResourceManager::onInit()
        {
            //First step is to scan all the data dir of the system and to initialize the registry
            _registry = new ResourceRegistry();
            _resourcePools.clear();
            _loadedResources.clear();
            _resourceLoaders.clear();

            Resource::ResourceList::executeAll(); //ADDS ALL pools and loaders

            scanResourceSystem();

            GESA_VERBOSE("ResourceManager initialized");
        }

        void ResourceManager::onUpdate()
        {

        }

        //scans the system in search for new resources
        //starts from local path and so on
        void ResourceManager::scanResourceSystem(const std::string localPath)
        {
            //we start at the localPath, first we check is a dir
            if (!File::File::isDir(localPath))
            {
                GESA_WARNING("ResourceManager::scanResourceSystem - trying to scan a non dir path : " + localPath);
                return;
            }

            //we get all the files recursively until the end
            std::vector<std::string> filesInDir = File::File::getDirectoryFiles(localPath);

            //now we need to list the resources with a meta file assigned vs the ones with no meta file
            std::vector<std::string> assignedMetaFiles;
            std::vector<std::string> unassignedMetaFiles;

            for (std::string& s : filesInDir)
            {
                //foreach file see if its a folder (ignore) or we hace a correct extension loader for it
                std::string extension = File::File::getFileExtension(s);

                if (extension.empty())
                {
                    continue;
                }

                //check loader, here we dont mind the type, we want to check all the dict
                bool found = false;
                for (const std::pair<std::type_index, std::unordered_map<std::string, IResourceLoader*>>& pair : _resourceLoaders)
                {
                    if(pair.second.find(extension) != pair.second.end())
                    {
                        found = true;
                        break;
                    }
                }

                //we did not find the loader, this cannot be loaded
                if (!found)
                {
                    continue;
                }

                if (File::File::exists(metaPath(s)))
                {
                    assignedMetaFiles.push_back(s);
                }
                else
                {
                    unassignedMetaFiles.push_back(s);
                }
            }

            filesInDir.clear();

            //foreach resource with meta file now assigned ID, if anything goes wrong skip it (better to skip and then resolve conflicted than to try random numbers because we can
            //spread collisions)
            for (std::string& s : assignedMetaFiles)
            {
                //Open meta file
                File::FileHandle rH = File::File::open(metaPath(s));
                File::FileReadResult result = File::File::read(rH);
                File::File::close(rH);

                if (result.succeeded())
                {
                    uint64_t id = 0;
                    bool valid = false;

                    //if the json is valid && contains all fields
                    try
                    {
                        nlohmann::json meta = nlohmann::json::parse(result.data.begin(), result.data.end());
                        if (meta.contains("id") && meta.contains("version"))
                        {
                            id = meta["id"].get<uint64_t>();
                            valid = true;
                        }
                    }
                    catch (const std::exception& e)
                    {
                        GESA_WARNING("ResourceManager::scanResourceSystem - meta parse failed for " + s + ": " + e.what());
                    }

                    //register if id does not collide, if not, enqueue and remove file
                    if (valid && !_registry->containsId(id))
                    {
                        _registry->registerResource(id, s);
                    }
                    else
                    {
                        GESA_WARNING("ResourceManager::scanResourceSystem - skipping resource " + s + ", will be fixed later");
                        unassignedMetaFiles.push_back(s);
                        File::File::remove(metaPath(s));
                    }
                }
                else
                {
                    GESA_WARNING("ResourceManager::scanResourceSystem - skipping resource " + s + ", will be fixed later");
                    unassignedMetaFiles.push_back(s);
                    File::File::remove(metaPath(s));
                }
            }

            assignedMetaFiles.clear();

            //foreach non assigned resource or conflicted ones 
            for (std::string& s : unassignedMetaFiles)
            {
                //here we have no meta path (or was not valid)
                uint64_t id = getFreeId();

                if (id == UINT64_MAX)
                {
                    GESA_ERROR("ResourceManager::scanResourceSystem - Cannot find more ids, no more resources will be loaded");
                    break;
                }

                //now we need to create the meta file
                if (!writeMeta(s, id))
                {
                    GESA_WARNING("ResourceManager::scanResourceSystem - Could not create meta file for resource: " + s);
                    continue;
                }

                _registry->registerResource(id, s);
            }

            unassignedMetaFiles.clear();

            GESA_VERBOSE("ResourceManager::scanResourceSystem - Finished scanning resources folder!");
        }

        void ResourceManager::onDestroy()
        {
            GESA_VERBOSE("ResourceManager shutting down");

            GESA_VERBOSE("ResourceManager::onDestroy - clearing " + std::to_string(_loadedResources.size()) + " loaded resources");
            _loadedResources.clear();

            GESA_VERBOSE("ResourceManager::onDestroy - deleting " + std::to_string(_resourcePools.size()) + " pools");
            for (std::unordered_map<std::type_index, GESA::Containers::IPool*>::iterator it = _resourcePools.begin(); it != _resourcePools.end(); ++it)
            {
                GESA_VERBOSE("ResourceManager::onDestroy - deleting pool for type: " + std::string(it->first.name()));
                delete it->second;
            }
            _resourcePools.clear();

            //loaders are not owned, but delete them
            for (std::pair<const std::type_index, std::unordered_map<std::string, IResourceLoader*>>& pair : _resourceLoaders)
            {
                for (std::pair<const std::string, IResourceLoader*>& loaderPair : pair.second)
                {
                    GESA_VERBOSE("ResourceManager::onDestroy - deleting loader for type: " + std::string(pair.first.name()));
                    delete loaderPair.second;
                }
            }

            _resourceLoaders.clear();

            delete _registry;
            _registry = nullptr;

            GESA_VERBOSE("ResourceManager destroyed");
        }

        std::string ResourceManager::metaPath(const std::string& path)
        {
            return path + ".meta";
        }

        uint64_t ResourceManager::getFreeId()
        {
            uint64_t id = getRandomIndex();
            uint64_t tries = 0;
            while (_registry->containsId(id) && tries < 20000)
            {
                id = getRandomIndex();
                tries++;
            }

            if (tries >= 20000)
            {
                return UINT64_MAX;
            }

            return id;
        }

        ResourceManager::ResourceContext ResourceManager::getResourceContextInfo(const std::type_index& type, uint64_t id)
        {
            ResourceContext rContext;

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

            if (!File::File::isLocalPath(rContext.path))
            {
                GESA_ERROR("ResourceManager::getResourceContextInfo - Invalid path (not local): " + rContext.path);
                return rContext;
            }

            rContext.pool = getPoolForResource(type);
            if (rContext.pool == nullptr)
            {
                GESA_ERROR("ResourceManager::getResourceContextInfo - There is no pool assigned for this resource type");
                return rContext;
            }

            std::string extension = File::File::getFileExtension(rContext.path);
            rContext.loader = getResourceLoaderForResource(type, extension);
            if (rContext.loader == nullptr)
            {
                GESA_ERROR("ResourceManager::getResourceContextInfo - There is no loader assigned for this resource type");
                return rContext;
            }

            rContext.valid = true;
            return rContext;
        }

        GESA::Containers::IPool* ResourceManager::getPoolForResource(const std::type_index& type)
        {
            std::unordered_map<std::type_index, GESA::Containers::IPool*>::iterator poolIt = _resourcePools.find(type);
            if (poolIt == _resourcePools.end())
            {
                GESA_ERROR("ResourceManager::getPoolForResource - No pool registered for type: " + std::string(type.name()));
                return nullptr;
            }

            return poolIt->second;
        }

        IResourceLoader* ResourceManager::getResourceLoaderForResource(const std::type_index& type, const std::string& extension)
        {
            std::unordered_map<std::type_index, std::unordered_map<std::string, IResourceLoader*>>::iterator loaderTypeIt = _resourceLoaders.find(type);
            if (loaderTypeIt == _resourceLoaders.end())
            {
                GESA_ERROR("ResourceManager::getResourceLoaderForResource - No loaders registered for type: " + std::string(type.name()));
                return nullptr;
            }

            std::unordered_map<std::string, IResourceLoader*>::iterator loaderIt = loaderTypeIt->second.find(extension);
            if (loaderIt == loaderTypeIt->second.end())
            {
                GESA_ERROR("ResourceManager::getResourceLoaderForResource - No loader for extension: " + extension + " (type: " + std::string(type.name()) + ")");
                return nullptr;
            }

            return loaderIt->second;
        }

        uint64_t ResourceManager::getRandomIndex()
        {
            static std::random_device rd;
            static std::mt19937_64 gen(rd());
            static std::uniform_int_distribution<uint64_t> dis;

            return dis(gen);
        }

        //writes the .meta file for a resource (path is the resource path, .meta is appended)
        bool ResourceManager::writeMeta(const std::string& path, uint64_t id)
        {
            std::string metaFilePath = path + ".meta";

            nlohmann::json meta;
            meta["version"] = 1;
            meta["id"] = id;

            std::string dump = meta.dump(4);
            std::vector<uint8_t> data(dump.begin(), dump.end());

            File::FileHandle file = File::File::open(metaFilePath, File::FileMode::WRITE, true);
            if (file.id == 0)
            {
                GESA_ERROR("ResourceManager::writeMeta - could not open meta file: " + metaFilePath);
                return false;
            }

            File::FileWriteResult result = File::File::write(file, data);
            File::File::close(file);

            if (!result.succeeded())
            {
                GESA_ERROR("ResourceManager::writeMeta - failed to write meta file: " + metaFilePath);
                return false;
            }

            GESA_VERBOSE("ResourceManager::writeMeta - wrote meta: " + metaFilePath + " (id: " + std::to_string(id) + ")");
            return true;
        }

    }
}