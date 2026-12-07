#pragma once
#include "IFileExtensionManager.h"

namespace GESA
{
    namespace Editor
    {
        /// <summary>
        /// Default file extension manager. Handles files that don't have any special
        /// logic associated: generic files and folders. Operations are plain filesystem
        /// operations and "open" delegates to the OS.
        /// </summary>
        class DefaultFileExtensionManager : public IFileExtensionManager
		{
			public:
				DefaultFileExtensionManager() = default;
				~DefaultFileExtensionManager() = default;

				bool create(const std::filesystem::path& fileLocalPath) override;
				bool rename(const std::filesystem::path& oldLocalPath, const std::filesystem::path& newLocalPath) override;
				bool move(const std::filesystem::path& oldLocalPath, const std::filesystem::path& newLocalPath) override;
				bool open(const std::filesystem::path& fileLocalPath) override;
				bool remove(const std::filesystem::path& fileLocalPath) override;
		};
    }
}