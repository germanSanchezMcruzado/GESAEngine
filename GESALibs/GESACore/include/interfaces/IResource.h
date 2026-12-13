// IResource.h
#pragma once
#include <string>
#include <typeindex>
#include <vector>
#include <functional>
#include <unordered_map>

#include "ISystem.h"

namespace GESA
{
    class Engine;
    class EngineConfigurator;

    namespace Containers
    {
        class IPool;
    }

    namespace Resource
    {
        class IResource
        {
            public:
                virtual ~IResource() = default;
                virtual const std::string& getPath() const = 0;
                virtual const std::string& getName() const = 0;
                virtual const std::string& getExtension() const = 0;
                virtual uint64_t getID() const = 0;
                virtual uint32_t getRefCount() const = 0;
        };

        /// <summary>
        /// Class that handles the resources memory structure and DATA, DOES NOT PERFORM FILE OPERATIONS, only ask permissions and perform internal
        /// resource operations
        /// </summary>
        class IResourceLoader
        {
            public:
                virtual ~IResourceLoader() = default;
                virtual bool load(const std::vector<uint8_t>& data, void * memory) = 0;
                virtual bool save(void* memory, std::vector<uint8_t>& outData) = 0;
                virtual bool rename(void* memory, const std::string& newName) = 0;
                virtual bool move(void* memory, const std::string& newPath) = 0;
                virtual bool remove(void* memory) = 0;
                virtual bool create(void* memory) = 0;
        };

        class Resources;

        /// <summary>
        /// Class that manages resource loading, and handle file operations using the added loaders
        /// </summary>
        class IResourceSystem : public ISystem
        {
            friend class GESA::EngineConfigurator;
            friend class GESA::Engine;
            friend class Resources;

            public:
                virtual IResource* createResource(const std::type_index& typeIndex,const std::string& path) = 0; //creates a resource and saves it on disk

                virtual IResource* loadResource(const std::type_index& type, uint64_t id) = 0; //gets from disc does not create
                virtual void unloadResource(const std::type_index& type, uint64_t id) = 0; //frees memory does not touch disc
                virtual bool removeResource(const std::type_index& type, uint64_t id) = 0; //frees memory and removes from disk
                virtual bool renameResource(const std::type_index& type, uint64_t id, const std::string& newName) = 0;
                virtual bool moveResource(const std::type_index& type, uint64_t id, const std::string& newPath) = 0;
                virtual bool saveResource(const std::type_index& type, uint64_t id) = 0;

                virtual void scanResourceSystem(const std::string localPath = "data") = 0; //scans the system in search for new resources

                virtual uint64_t getResourceId(const std::type_index& type, const std::string& path) = 0;
                virtual const std::string getResourcePath(const std::type_index& type, uint64_t id) = 0;

            protected:
                virtual void addResourceLoader(const std::type_index& typeIndex, const std::string& extension, IResourceLoader* loader) = 0;
                virtual void removeResourceLoader(const std::type_index& typeIndex, const std::string& extension) = 0;

                virtual void addResourcePool(const std::type_index& typeIndex, Containers::IPool* pool) = 0;
                virtual void removeResourcePool(const std::type_index& typeIndex) = 0;
        };

        /// <summary>
		/// Class that recolects all the functions that create the Resource loaders and the resources
		/// the resource loaders register the loaded type per extension REGISTER_LOADER(Type,extension,LoaderClass)
		/// and REGISTER_RESOURCE_POOL(Type, ChunkSize)
		/// </summary>
        class ResourceList
        {
            public:

                static std::unordered_map<std::string, std::function<void()>>& getLoaderMap()
                {
                    static std::unordered_map<std::string, std::function<void()>> map;
                    return map;
                }

                static std::unordered_map<std::string, std::function<void()>>& getResourceMap()
                {
                    static std::unordered_map<std::string, std::function<void()>> map;
                    return map;
                }

                //function that creates all resource pools on the manager, this should be replaced to a manual creation in the manager to simplyf
                static void executeAll()
                {
                    for (std::pair<const std::string, std::function<void()>>& entry : getResourceMap())
                    {
                        entry.second();
                    }

                    for (std::pair<const std::string, std::function<void()>>& entry : getLoaderMap())
                    {
                        entry.second();
                    }
                }
        };

        #define REGISTER_LOADER(Type, ext, LoaderClass) \
            static inline bool _regLoader_##LoaderClass = []() { \
                ResourceList::getLoaderMap()[std::string(#Type) + ext] = []() { \
                    Resources::addResourceLoader<Type>(ext, new LoaderClass()); \
                }; \
                return true; \
            }();

        #define REGISTER_RESOURCE_POOL(Type, ChunkSize) \
            static inline bool _regPool_##Type = []() { \
                ResourceList::getResourceMap()[#Type] = []() { \
                    Resources::addResourcePool<Type>(new GESA::Containers::Pool<Type, ChunkSize>()); \
                }; \
                return true; \
            }();
    }
}
