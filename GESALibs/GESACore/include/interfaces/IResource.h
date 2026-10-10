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
                virtual uint32_t getRefCount() const = 0;
        };

        class IResourceLoader
        {
            public:
                virtual ~IResourceLoader() = default;
                virtual bool load(const std::vector<uint8_t>& data, void * memory) = 0;
        };

        class Resources;

        class IResourceSystem : public ISystem
        {
            friend class GESA::Engine;
            friend class Resources;

            public:
                virtual IResource* loadResource(const std::type_index& typeIndex, const std::string& path) = 0;
                virtual IResource* getResource(const std::type_index& typeIndex, const std::string& path) = 0;          
                virtual void removeResource(const std::type_index& typeIndex, const std::string& path) = 0;

            protected:
                virtual void addResourceLoader(const std::type_index& typeIndex, const std::string& extension, IResourceLoader* loader) = 0;
                virtual void removeResourceLoader(const std::type_index& typeIndex, const std::string& extension) = 0;

                virtual void addResourcePool(const std::type_index& typeIndex, Containers::IPool* pool) = 0;
                virtual void removeResourcePool(const std::type_index& typeIndex) = 0;

                virtual void setResourcesAlias(const std::string& path) = 0;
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
                ResourceList::getLoaderMap()[std::string(typeid(Type).name()) + ext] = []() { \
                    Resources::addResourceLoader<Type>(ext, new LoaderClass()); \
                }; \
                return true; \
            }();

        #define REGISTER_RESOURCE_POOL(Type,ChunkSize) \
            static inline  bool _regPool_##Type = []() { \
                ResourceList::getResourceMap()[typeid(Type).name()] = []() { \
                    Resources::addResourcePool<Type>(new GESA::Containers::Pool<Type, ChunkSize>()); \
                }; \
                return true; \
            }();
    }
}
