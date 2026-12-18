#pragma once
#include "interfaces/IResource.h"
#include "interfaces/Log.h"

namespace GESA
{
	class Engine;

	namespace Resource
	{
		template <typename T>
		class ResourceRef;

		/// <summary>
		/// class that serves as a proxy between the resource system it is assigned and the user
		/// </summary>
		class Resources
		{
			public:
				//creates a new resource on disk and returns it loaded
				template<typename T>
				static T* create(const std::string& path);

				//loads a resource by its path (resolves the id internally)
				template<typename T>
				static T* load(const std::string& path);

				//loads a resource directly by its id
				template<typename T>
				static T* load(uint64_t id);

				//serializes a loaded resource back to its file
				template<typename T>
				static bool save(uint64_t id);

				//deletes the resource from disk (file + meta) and unregisters it
				template<typename T>
				static bool remove(uint64_t id);

				//renames the resource file keeping the same id
				template<typename T>
				static bool rename(uint64_t id, const std::string& newName);

				//moves the resource file keeping the same id
				template<typename T>
				static bool move(uint64_t id, const std::string& newPath);

				//returns the id registered for a path, UINT64_MAX if none
				template<typename T>
				static uint64_t getResourceId(const std::string& path);

				//returns the path registered for an id, empty if none
				template<typename T>
				static std::string getResourcePath(uint64_t id);

				//registers a loader for a type and extension
				template<typename T>
				static void addResourceLoader(const std::string& extension, IResourceLoader* loader);

				//removes the loader registered for a type and extension
				template<typename T>
				static void removeResourceLoader(const std::string& extension);

				//registers the pool that stores a resource type
				template<typename T>
				static void addResourcePool(Containers::IPool * pool);

				//removes the pool registered for a resource type
				template<typename T>
				static void removeResourcePool();

			private:

				friend class GESA::Engine;

				template  <typename T>
				friend class ResourceRef;

				//binds the proxy to a concrete system, only the engine does this
				static void setInstance(IResourceSystem* manager);

				//evicts a resource from ram without touching disk, called when refcount hits 0
				static void unload(const std::type_index& typeIndex, uint64_t id);

				static IResourceSystem* _resourceSystem;
		};

		template<typename T>
		T* Resources::create(const std::string& path)
		{
			if (_resourceSystem == nullptr) return nullptr;

			return static_cast<T*>((void*)_resourceSystem->createResource(typeid(T), path));
		}

		template<typename T>
		T* Resources::load(const std::string& path)
		{
			if (_resourceSystem == nullptr) return nullptr;

			//the system loads by id, so resolve the path first
			uint64_t id = _resourceSystem->getResourceId(typeid(T), path);
			if (id == UINT64_MAX)
			{
				GESA_WARNING("Resources::load - no resource registered for path: " + path);
				return nullptr;
			}

			return static_cast<T*>((void*)_resourceSystem->loadResource(typeid(T), id));
		}

		template<typename T>
		T* Resources::load(uint64_t id)
		{
			if (_resourceSystem == nullptr) return nullptr;

			return static_cast<T*>((void*)_resourceSystem->loadResource(typeid(T), id));
		}

		template<typename T>
		bool Resources::save(uint64_t id)
		{
			if (_resourceSystem == nullptr) return false;

			return _resourceSystem->saveResource(typeid(T), id);
		}

		template<typename T>
		bool Resources::remove(uint64_t id)
		{
			if (_resourceSystem == nullptr) return false;

			return _resourceSystem->removeResource(typeid(T), id);
		}

		template<typename T>
		bool Resources::rename(uint64_t id, const std::string& newName)
		{
			if (_resourceSystem == nullptr) return false;

			return _resourceSystem->renameResource(typeid(T), id, newName);
		}

		template<typename T>
		bool Resources::move(uint64_t id, const std::string& newPath)
		{
			if (_resourceSystem == nullptr) return false;

			return _resourceSystem->moveResource(typeid(T), id, newPath);
		}

		template<typename T>
		uint64_t Resources::getResourceId(const std::string& path)
		{
			if (_resourceSystem == nullptr) return UINT64_MAX;

			return _resourceSystem->getResourceId(typeid(T), path);
		}

		template<typename T>
		std::string Resources::getResourcePath(uint64_t id)
		{
			if (_resourceSystem == nullptr) return "";

			return _resourceSystem->getResourcePath(typeid(T), id);
		}

		template<typename T>
		void Resources::addResourceLoader(const std::string& extension, IResourceLoader* loader)
		{
			if (_resourceSystem == nullptr) return;

			_resourceSystem->addResourceLoader(typeid(T), extension, loader);

			GESA_VERBOSE("REGISTERING RESOURCE LOADER WITH EXTENSION " + extension + " TYPE " + std::string(typeid(T).name()));
		}

		template<typename T>
		void Resources::removeResourceLoader(const std::string& extension)
		{
			if (_resourceSystem == nullptr) return;

			_resourceSystem->removeResourceLoader(typeid(T), extension);

			GESA_VERBOSE("REMOVING RESOURCE LOADER WITH EXTENSION " + extension + " TYPE " + std::string(typeid(T).name()));
		}

		template<typename T>
		void Resources::addResourcePool(Containers::IPool * pool)
		{
			if (_resourceSystem == nullptr) return;

			_resourceSystem->addResourcePool(typeid(T), pool);

			GESA_VERBOSE("REGISTERING RESOURCE POOL WITH TYPE " + std::string(typeid(T).name()));
		}

		template<typename T>
		void Resources::removeResourcePool()
		{
			if (_resourceSystem == nullptr) return;

			_resourceSystem->removeResourcePool(typeid(T));

			GESA_VERBOSE("REMOVING RESOURCE POOL WITH TYPE " + std::string(typeid(T).name()));
		}

	}
}