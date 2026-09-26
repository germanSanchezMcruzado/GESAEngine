#pragma once
#include <string>
#include <functional>

namespace GESA
{
	namespace Resource
	{
		class ILoader;

		/// <summary>
		/// Class that recolects all the functions that create the Resource loaders and the resources
		/// the resource loaders register the loaded type per extension REGISTER_LOADER(Type,extension,LoaderClass)
		/// and REGISTER_RESOURCE_POOL(Type, ChunkSize)
		/// </summary>
        class RegisterList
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
                    for (std::pair<const std::string, std::function<void()>>& entry : getResourceMap()) entry.second();
                    for (std::pair<const std::string, std::function<void()>>& entry : getLoaderMap()) entry.second();
                }
        };

        #define REGISTER_LOADER(Type, ext, LoaderClass) \
            static inline  bool _regLoader_##LoaderClass = []() { \
                RegisterList::getLoaderMap()[std::string(typeid(Type).name()) + ext] = []() { \
                    Resources::addResourceLoader<Type>(ext, new LoaderClass()); \
                }; \
                return true; \
            }();

        #define REGISTER_RESOURCE_POOL(Type, ChunkSize) \
            static inline  bool _regPool_##Type = []() { \
                RegisterList::getResourceMap()[typeid(Type).name()] = []() { \
                    Resources::addResourcePool<Type>(new GESA::Containers::Pool<Type, ChunkSize>()); \
                }; \
                return true; \
            }();

	}
}