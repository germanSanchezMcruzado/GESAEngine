#pragma once 
#include "IFileExtensionManager.h"

namespace GESA
{
	namespace Editor
	{
		/// <summary>
		/// Class that handles the managing and permissions of scene files
		/// </summary>
		class SceneFileExtensionManager : public IFileExtensionManager
		{
			public:
				SceneFileExtensionManager() = default;
				~SceneFileExtensionManager() = default;

				//permission methods
				bool create(const std::filesystem::path& fileLocalPath) override;
				bool rename(const std::filesystem::path& oldLocalPath, const std::filesystem::path& newLocalPath) override;
				bool move(const std::filesystem::path& oldLocalPath, const std::filesystem::path& newLocalPath) override;
				bool open(const std::filesystem::path& fileLocalPath) override;
				bool remove(const std::filesystem::path& fileLocalPath) override;
		};
	}
}