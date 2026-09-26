#pragma once
#include "interfaces/IResourceSystem.h"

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
				template<typename T>
				static T* load(const std::string& path);
				
				template<typename T>
				static T* get(const std::string& path);

				template<typename T>
				static void addResourceLoader(const std::string& extension, IResourceLoader* loader);

				template<typename T>
				static void removeResourceLoader(const std::string& extension);

				template<typename T>
				static void addResourcePool(Containers::IPool * pool);

				template<typename T>
				static void removeResourcePool();

			private:

				friend class GESA::Engine;

				template  <typename T>
				friend class ResourceRef;

				static void setInstance(IResourceSystem* manager);

				static void remove(const std::type_index& typeIndex, const std::string& path);

				static IResourceSystem* _resourceSystem;
		};

		template<typename T>
		T* Resources::load(const std::string& path)
		{
			if (_resourceSystem == nullptr) return nullptr;

			return static_cast<T*>(_resourceSystem->loadResource(typeid(T), path));
		}

		template<typename T>
		T* Resources::get(const std::string& path)
		{
			if (_resourceSystem == nullptr) return nullptr;

			return static_cast<T*>(_resourceSystem->getResource(typeid(T), path));
		}

		template<typename T>
		void Resources::addResourceLoader(const std::string& extension, IResourceLoader* loader)
		{
			if (_resourceSystem == nullptr) return;

			_resourceSystem->addResourceLoader(typeid(T), extension, loader);
		}

		template<typename T>
		void Resources::removeResourceLoader(const std::string& extension)
		{
			if (_resourceSystem == nullptr) return;

			_resourceSystem->removeResourceLoader(typeid(T), extension);
		}

		template<typename T>
		void Resources::addResourcePool(Containers::IPool * pool)
		{
			if (_resourceSystem == nullptr) return;

			_resourceSystem->addResourcePool(typeid(T), pool);
		}

		template<typename T>
		void Resources::removeResourcePool()
		{
			if (_resourceSystem == nullptr) return;

			_resourceSystem->removeResourcePool(typeid(T));
		}

	}
}