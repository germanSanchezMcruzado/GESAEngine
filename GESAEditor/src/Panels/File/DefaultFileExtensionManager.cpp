#include <fstream>
#include <vector>
#include <utility>

#include "Panels/File/DefaultFileExtensionManager.h"
#include "Panels/File/FileExtensionManagersRegistry.h"
#include "interfaces/Log.h"
#include "File.h"

namespace GESA
{
	namespace Editor
	{
		bool DefaultFileExtensionManager::create(const std::filesystem::path& fileLocalPath)
		{
			std::string m = File::File::getMountedPath();
			std::filesystem::path fullPath = std::filesystem::path(m) / fileLocalPath;

			if (std::filesystem::exists(fullPath))
			{
				GESA_ERROR("Cannot create, already exists: " + fullPath.string());
				return false;
			}

			if (fullPath.extension().empty())
			{
				std::error_code ec;
				if (!std::filesystem::create_directory(fullPath, ec))
				{
					GESA_ERROR("Cannot create directory: " + (ec ? ec.message() : std::string("unknown error")));
					return false;
				}
				return true;
			}

			std::ofstream file(fullPath);
			if (!file.is_open())
			{
				GESA_ERROR("Cannot create file: " + fullPath.string());
				return false;
			}
			return true;
		}

		bool DefaultFileExtensionManager::rename(const std::filesystem::path& oldLocalPath, const std::filesystem::path& newLocalPath)
		{
			std::filesystem::path mount = File::File::getMountedPath();
			std::filesystem::path oldFull = mount / oldLocalPath;
			std::filesystem::path newFull = mount / newLocalPath;

			if (!std::filesystem::exists(oldFull))
			{
				GESA_ERROR("Cannot rename, source does not exist: " + oldFull.string());
				return false;
			}

			if (std::filesystem::exists(newFull))
			{
				GESA_ERROR("Cannot rename, destination already exists: " + newFull.string());
				return false;
			}

			std::error_code ec;

			if (std::filesystem::is_directory(oldFull, ec))
			{
				std::vector<std::pair<std::filesystem::path, std::filesystem::path>> childRenames;

				for (const std::filesystem::directory_entry& entry : std::filesystem::recursive_directory_iterator(oldFull, ec))
				{
					if (ec) 
					{ 
						GESA_ERROR("Iteration failed: " + ec.message()); 
						return false;
					}

					if (entry.is_directory()) continue;

					std::filesystem::path oldChildLocal = std::filesystem::relative(entry.path(), mount).lexically_normal();
					std::filesystem::path relativeToFolder = std::filesystem::relative(entry.path(), oldFull);
					std::filesystem::path newChildLocal = (newLocalPath / relativeToFolder).lexically_normal();

					childRenames.emplace_back(oldChildLocal, newChildLocal);
				}

				std::filesystem::rename(oldFull, newFull, ec);
				if (ec) 
				{ 
					GESA_ERROR("Folder rename failed: " + ec.message()); 
					return false;
				}

				for (const std::pair<std::filesystem::path, std::filesystem::path>& pair : childRenames)
				{
					std::string ext = pair.first.extension().string();
					IFileExtensionManager* mgr = FileExtensionManagersRegistry::getManagerFor(ext);

					if (mgr && mgr != this)
					{
						mgr->rename(pair.first, pair.second);
					}
				}
			}
			else
			{
				std::filesystem::rename(oldFull, newFull, ec);
				if (ec) 
				{ 
					GESA_ERROR("Rename failed: " + ec.message()); 
					return false;
				}
			}

			return true;
		}

		bool DefaultFileExtensionManager::move(const std::filesystem::path& oldLocalPath, const std::filesystem::path& newLocalPath)
		{
			std::filesystem::path mount = File::File::getMountedPath();
			std::filesystem::path oldFull = mount / oldLocalPath;
			std::filesystem::path newFull = mount / newLocalPath;

			if (!std::filesystem::exists(oldFull))
			{
				GESA_ERROR("Cannot move, source does not exist: " + oldFull.string());
				return false;
			}

			if (std::filesystem::exists(newFull))
			{
				GESA_ERROR("Cannot move, destination already exists: " + newFull.string());
				return false;
			}

			std::error_code ec;

			if (std::filesystem::is_directory(oldFull, ec))
			{
				std::vector<std::pair<std::filesystem::path, std::filesystem::path>> childMoves;

				for (const std::filesystem::directory_entry& entry : std::filesystem::recursive_directory_iterator(oldFull, ec))
				{
					if (ec) 
					{ 
						GESA_ERROR("Iteration failed: " + ec.message());
						return false; 
					}

					if (entry.is_directory()) continue;

					std::filesystem::path oldChildLocal = std::filesystem::relative(entry.path(), mount).lexically_normal();
					std::filesystem::path relativeToFolder = std::filesystem::relative(entry.path(), oldFull);
					std::filesystem::path newChildLocal = (newLocalPath / relativeToFolder).lexically_normal();

					childMoves.emplace_back(oldChildLocal, newChildLocal);
				}

				std::filesystem::rename(oldFull, newFull, ec);
				if (ec) 
				{ 
					GESA_ERROR("Folder move failed: " + ec.message());
					return false;
				}

				for (const std::pair<std::filesystem::path, std::filesystem::path>& pair : childMoves)
				{
					std::string ext = pair.first.extension().string();
					IFileExtensionManager* mgr = FileExtensionManagersRegistry::getManagerFor(ext);

					if (mgr && mgr != this)
					{
						mgr->move(pair.first, pair.second);
					}
				}
			}
			else
			{
				std::filesystem::rename(oldFull, newFull, ec);
				if (ec) 
				{ 
					GESA_ERROR("Move failed: " + ec.message());
					return false;
				}
			}

			return true;
		}

		bool DefaultFileExtensionManager::open(const std::filesystem::path& fileLocalPath)
		{
			std::filesystem::path fullPath = std::filesystem::path(File::File::getMountedPath()) / fileLocalPath;

			if (!std::filesystem::exists(fullPath))
			{
				GESA_ERROR("Cannot open, file does not exist: " + fullPath.string());
				return false;
			}

			#ifdef _WIN32
				system(("start \"\" \"" + fullPath.string() + "\"").c_str());
			#elif __linux__
				system(("xdg-open \"" + fullPath.string() + "\"").c_str());
			#elif __APPLE__
				system(("open \"" + fullPath.string() + "\"").c_str());
			#endif

			return true;
		}

		bool DefaultFileExtensionManager::remove(const std::filesystem::path& fileLocalPath)
		{
			std::filesystem::path mount = File::File::getMountedPath();
			std::filesystem::path fullPath = mount / fileLocalPath;

			if (!std::filesystem::exists(fullPath))
			{
				GESA_ERROR("Cannot remove, does not exist: " + fullPath.string());
				return false;
			}

			std::error_code ec;

			if (std::filesystem::is_directory(fullPath, ec))
			{
				for (const std::filesystem::directory_entry& entry : std::filesystem::recursive_directory_iterator(fullPath, ec))
				{
					if (ec) 
					{ 
						GESA_ERROR("Iteration failed: " + ec.message());
						return false;
					}

					if (entry.is_directory()) continue;

					std::filesystem::path childLocal = std::filesystem::relative(entry.path(), mount).lexically_normal();

					std::string ext = childLocal.extension().string();
					IFileExtensionManager* mgr = FileExtensionManagersRegistry::getManagerFor(ext);

					if (mgr && mgr != this)
					{
						mgr->remove(childLocal);
					}
				}

				std::filesystem::remove_all(fullPath, ec);
			}
			else
			{
				std::filesystem::remove(fullPath, ec);
			}

			if (ec)
			{
				GESA_ERROR("Remove failed: " + ec.message());
				return false;
			}

			return true;
		}
	}
}