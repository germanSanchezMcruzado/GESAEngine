#pragma once
#include <string>
#include <unordered_map>
#include <functional>

#include "IFileExtensionManager.h"

namespace GESA
{
	namespace Editor
	{
		class FileExtensionManagersRegistry
		{
			public:
				static void addFileExtensionManager(const std::string& extension, std::function<IFileExtensionManager*()> factory);
				static const std::unordered_map<std::string, std::function<IFileExtensionManager*()>>& getFileExtensionManagersRegisty();

				static void registerInstance(const std::string& extension, IFileExtensionManager* instance);
				static void setDefaultInstance(IFileExtensionManager* instance);
				static void clearInstances();

				static IFileExtensionManager* getManagerFor(const std::string& extension);
				static IFileExtensionManager* getDefaultManager();

			private:
				static std::unordered_map<std::string, std::function<IFileExtensionManager*()>>& factories();
				static std::unordered_map<std::string, IFileExtensionManager*>& instances();
				static IFileExtensionManager*& defaultInstance();
		};

		#define REGISTER_FILE_EXTENSION_MANAGER_IMPL(extension, ClassName, counter) \
			static bool _reg_file_ext_mgr_##counter = [](){ \
				GESA::Editor::FileExtensionManagersRegistry::addFileExtensionManager(extension, []() -> GESA::Editor::IFileExtensionManager* { return new ClassName(); }); \
				return true; \
			}()

		#define REGISTER_FILE_EXTENSION_MANAGER(extension, ClassName) \
			REGISTER_FILE_EXTENSION_MANAGER_IMPL(extension, ClassName, __COUNTER__)
	}
}