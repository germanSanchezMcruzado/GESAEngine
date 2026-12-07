#pragma once
#include <filesystem>

namespace GESA
{
	namespace Editor
	{
		/// <summary>
		/// Interface class that handles the logic to create, rename and move permissions.
		/// This class does create, modify and rename files.
		/// So they serve as proxys between the explorer and the systems.
		/// They are the "arms" of the file explorer
		/// </summary>
		class IFileExtensionManager
		{
			public:
				IFileExtensionManager() = default;
				virtual ~IFileExtensionManager() = default;

				//permission methods
				virtual bool create(const std::filesystem::path& fileLocalPath) = 0;
				virtual bool rename(const std::filesystem::path& oldPath, const std::filesystem::path& newPath) = 0;
				virtual bool move(const std::filesystem::path& oldPath, const std::filesystem::path& newPath) = 0;
				virtual bool open(const std::filesystem::path& fileLocalPath) = 0;
				virtual bool remove(const std::filesystem::path& fileLocalPath) = 0;
		};
	}
}