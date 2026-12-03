#include <filesystem>

#include "Commands/Trash.h"
#include "interfaces/Log.h"

namespace GESA
{
	namespace Editor
	{
		std::filesystem::path Trash::_trashRoot;
		uint64_t              Trash::_counter = 0;

		void Trash::setRoot(const std::filesystem::path& projectRoot)
		{
			_trashRoot = projectRoot / ".gesa_trash";

			std::error_code ec;
			std::filesystem::create_directories(_trashRoot, ec);
			if (ec)
			{
				GESA_WARNING("Trash::setRoot - failed to create trash root: " + ec.message());
			}
		}

		const std::filesystem::path& Trash::getRoot()
		{
			return _trashRoot;
		}

		std::filesystem::path Trash::moveToTrash(const std::filesystem::path& originalPath)
		{
			if (_trashRoot.empty())
			{
				GESA_WARNING("Trash::moveToTrash - trash root not set");
				return {};
			}

			if (!std::filesystem::exists(originalPath))
			{
				GESA_WARNING("Trash::moveToTrash - source does not exist: " + originalPath.string());
				return {};
			}

			_counter++;

			std::filesystem::path bucket = _trashRoot / std::to_string(_counter);

			std::error_code ec;
			std::filesystem::create_directories(bucket, ec);
			if (ec)
			{
				GESA_WARNING("Trash::moveToTrash - failed to create bucket: " + ec.message());
				return {};
			}

			std::filesystem::path trashPath = bucket / originalPath.filename();

			std::filesystem::rename(originalPath, trashPath, ec);
			if (ec)
			{
				GESA_WARNING("Trash::moveToTrash - rename failed: " + ec.message());
				std::filesystem::remove_all(bucket, ec);
				return {};
			}

			return trashPath;
		}

		bool Trash::restoreFromTrash(const std::filesystem::path& trashPath, const std::filesystem::path& originalPath)
		{
			if (trashPath.empty())
			{
				GESA_WARNING("Trash::restoreFromTrash - empty trash path");
				return false;
			}

			if (!std::filesystem::exists(trashPath))
			{
				GESA_WARNING("Trash::restoreFromTrash - trash entry not found: " + trashPath.string());
				return false;
			}

			if (std::filesystem::exists(originalPath))
			{
				GESA_WARNING("Trash::restoreFromTrash - destination already exists: " + originalPath.string());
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
			std::filesystem::path bucket = trashPath.parent_path();
			std::filesystem::remove(bucket, ec);

			return true;
		}
	}
}