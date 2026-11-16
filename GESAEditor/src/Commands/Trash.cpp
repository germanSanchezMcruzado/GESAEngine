#include <filesystem>

#include "Commands/Trash.h"
#include "interfaces/Log.h"

namespace GESA
{
	namespace Editor
	{
		std::string Trash::_trashRoot = "";
		uint64_t    Trash::_counter   = 0;

		void Trash::setRoot(const std::string& projectRoot)
		{
			std::filesystem::path root = std::filesystem::path(projectRoot) / ".gesa_trash";
			_trashRoot = root.string();

			std::error_code ec;
			std::filesystem::create_directories(_trashRoot, ec);
			if (ec)
			{
				GESA_WARNING("Trash::setRoot - failed to create trash root: " + ec.message());
			}
		}

		const std::string& Trash::getRoot()
		{
			return _trashRoot;
		}

		std::string Trash::moveToTrash(const std::string& originalPath)
		{
			if (_trashRoot.empty())
			{
				GESA_WARNING("Trash::moveToTrash - trash root not set");
				return std::string();
			}

			if (!std::filesystem::exists(originalPath))
			{
				GESA_WARNING("Trash::moveToTrash - source does not exist: " + originalPath);
				return std::string();
			}

			_counter++;

			std::filesystem::path bucket = std::filesystem::path(_trashRoot) / std::to_string(_counter);

			std::error_code ec;
			std::filesystem::create_directories(bucket, ec);
			if (ec)
			{
				GESA_WARNING("Trash::moveToTrash - failed to create bucket: " + ec.message());
				return std::string();
			}

			std::string name = std::filesystem::path(originalPath).filename().string();
			std::filesystem::path trashPath = bucket / name;

			std::filesystem::rename(originalPath, trashPath, ec);
			if (ec)
			{
				GESA_WARNING("Trash::moveToTrash - rename failed: " + ec.message());
				std::filesystem::remove_all(bucket, ec);
				return std::string();
			}

			return trashPath.string();
		}

		bool Trash::restoreFromTrash(const std::string& trashPath, const std::string& originalPath)
		{
			if (trashPath.empty())
			{
				GESA_WARNING("Trash::restoreFromTrash - empty trash path");
				return false;
			}

			if (!std::filesystem::exists(trashPath))
			{
				GESA_WARNING("Trash::restoreFromTrash - trash entry not found: " + trashPath);
				return false;
			}

			if (std::filesystem::exists(originalPath))
			{
				GESA_WARNING("Trash::restoreFromTrash - destination already exists: " + originalPath);
				return false;
			}

			std::error_code ec;
			std::filesystem::rename(trashPath, originalPath, ec);
			if (ec)
			{
				GESA_WARNING("Trash::restoreFromTrash - rename failed: " + ec.message());
				return false;
			}

			// Clean up the empty bucket directory
			std::filesystem::path bucket = std::filesystem::path(trashPath).parent_path();
			std::filesystem::remove(bucket, ec);

			return true;
		}
	}
}