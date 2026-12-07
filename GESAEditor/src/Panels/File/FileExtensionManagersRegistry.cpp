#include "Panels/File/FileExtensionManagersRegistry.h"

namespace GESA
{
	namespace Editor
	{
		std::unordered_map<std::string, std::function<IFileExtensionManager*()>>& FileExtensionManagersRegistry::factories()
		{
			static std::unordered_map<std::string, std::function<IFileExtensionManager*()>> map;
			return map;
		}

		std::unordered_map<std::string, IFileExtensionManager*>& FileExtensionManagersRegistry::instances()
		{
			static std::unordered_map<std::string, IFileExtensionManager*> map;
			return map;
		}

		IFileExtensionManager*& FileExtensionManagersRegistry::defaultInstance()
		{
			static IFileExtensionManager* inst = nullptr;
			return inst;
		}

		void FileExtensionManagersRegistry::addFileExtensionManager(const std::string& extension, std::function<IFileExtensionManager*()> factory)
		{
			factories()[extension] = factory;
		}

		const std::unordered_map<std::string, std::function<IFileExtensionManager*()>>& FileExtensionManagersRegistry::getFileExtensionManagersRegisty()
		{
			return factories();
		}

		void FileExtensionManagersRegistry::registerInstance(const std::string& extension, IFileExtensionManager* instance)
		{
			instances()[extension] = instance;
		}

		void FileExtensionManagersRegistry::setDefaultInstance(IFileExtensionManager* instance)
		{
			defaultInstance() = instance;
		}

		void FileExtensionManagersRegistry::clearInstances()
		{
			instances().clear();
			defaultInstance() = nullptr;
		}

		IFileExtensionManager* FileExtensionManagersRegistry::getManagerFor(const std::string& extension)
		{
			std::unordered_map<std::string, IFileExtensionManager*>::iterator it = instances().find(extension);
			if (it != instances().end()) return it->second;
			return defaultInstance();
		}

		IFileExtensionManager* FileExtensionManagersRegistry::getDefaultManager()
		{
			return defaultInstance();
		}
	}
}