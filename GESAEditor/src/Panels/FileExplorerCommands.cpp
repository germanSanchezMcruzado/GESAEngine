#include "Panels/FileExplorerCommands.h"
#include "Commands/Trash.h"
#include "interfaces/Log.h"

#include <filesystem>
#include <fstream>

namespace GESA
{
	namespace Editor
	{
		namespace
		{
			std::string joinPath(const std::string& dir, const std::string& name)
			{
				return (std::filesystem::path(dir) / name).string();
			}
		}

		CreateFileCommand::CreateFileCommand(const std::string& folder, const std::string& fileName, const std::string& content)
		{
			_folderPath = folder;
			_fileName = fileName;
			_content = content;
		}

		bool CreateFileCommand::execute()
		{
			std::string path = joinPath(_folderPath, _fileName);

			if (std::filesystem::exists(path))
			{
				GESA_WARNING("CreateFileCommand - file already exists: " + path);
				return false;
			}

			std::ofstream f(path);
			if (!f)
			{
				GESA_WARNING("CreateFileCommand - failed to create file: " + path);
				return false;
			}

			if (!_content.empty())
			{
				f << _content;
			}

			return true;
		}

		bool CreateFileCommand::undo()
		{
			std::string path = joinPath(_folderPath, _fileName);

			if (!std::filesystem::exists(path))
			{
				GESA_WARNING("CreateFileCommand::undo - file no longer exists: " + path);
				return false;
			}

			std::error_code ec;
			std::filesystem::remove(path, ec);
			if (ec)
			{
				GESA_WARNING("CreateFileCommand::undo - remove failed: " + ec.message());
				return false;
			}

			return true;
		}

		CreateDirectoryCommand::CreateDirectoryCommand(const std::string& folder, const std::string& dirName)
		{
			_folderPath = folder;
			_dirName = dirName;
		}

		bool CreateDirectoryCommand::execute()
		{
			std::string path = joinPath(_folderPath, _dirName);

			if (std::filesystem::exists(path))
			{
				GESA_WARNING("CreateDirectoryCommand - directory already exists: " + path);
				return false;
			}

			std::error_code ec;
			std::filesystem::create_directory(path, ec);
			if (ec)
			{
				GESA_WARNING("CreateDirectoryCommand - failed to create: " + ec.message());
				return false;
			}

			return true;
		}

		bool CreateDirectoryCommand::undo()
		{
			std::string path = joinPath(_folderPath, _dirName);

			if (!std::filesystem::exists(path))
			{
				GESA_WARNING("CreateDirectoryCommand::undo - directory no longer exists: " + path);
				return false;
			}

			std::error_code ec;
			std::filesystem::remove(path, ec);
			if (ec)
			{
				GESA_WARNING("CreateDirectoryCommand::undo - remove failed (directory not empty?): " + ec.message());
				return false;
			}

			return true;
		}

		FileRemoveCommand::FileRemoveCommand(const std::string& folder, const std::string& file)
		{
			_folderPath = folder;
			_fileName = file;
			_trashPath = "";
		}

		bool FileRemoveCommand::execute()
		{
			std::string path = joinPath(_folderPath, _fileName);

			_trashPath = Trash::moveToTrash(path);
			if (_trashPath.empty())
			{
				GESA_WARNING("FileRemoveCommand - move to trash failed: " + path);
				return false;
			}

			return true;
		}

		bool FileRemoveCommand::undo()
		{
			std::string path = joinPath(_folderPath, _fileName);
			return Trash::restoreFromTrash(_trashPath, path);
		}

		FileRenameCommand::FileRenameCommand(const std::string& folder, const std::string& oldName, const std::string& newName)
		{
			_folderPath = folder;
			_oldName = oldName;
			_newName = newName;
		}

		bool FileRenameCommand::execute()
		{
			std::string src = joinPath(_folderPath, _oldName);
			std::string dst = joinPath(_folderPath, _newName);

			if (!std::filesystem::exists(src))
			{
				GESA_WARNING("FileRenameCommand - source not found: " + src);
				return false;
			}

			if (std::filesystem::exists(dst))
			{
				GESA_WARNING("FileRenameCommand - destination already exists: " + dst);
				return false;
			}

			std::error_code ec;
			std::filesystem::rename(src, dst, ec);
			if (ec)
			{
				GESA_WARNING("FileRenameCommand - rename failed: " + ec.message());
				return false;
			}

			return true;
		}

		bool FileRenameCommand::undo()
		{
			std::string src = joinPath(_folderPath, _newName);
			std::string dst = joinPath(_folderPath, _oldName);

			if (!std::filesystem::exists(src))
			{
				GESA_WARNING("FileRenameCommand::undo - source not found: " + src);
				return false;
			}

			if (std::filesystem::exists(dst))
			{
				GESA_WARNING("FileRenameCommand::undo - destination already exists: " + dst);
				return false;
			}

			std::error_code ec;
			std::filesystem::rename(src, dst, ec);
			if (ec)
			{
				GESA_WARNING("FileRenameCommand::undo - rename failed: " + ec.message());
				return false;
			}

			return true;
		}

		FileMoveCommand::FileMoveCommand(const std::string& srcDir, const std::string& file, const std::string& destDir)
		{
			_srcDir = srcDir;
			_fileName = file;
			_destDir = destDir;
		}

		bool FileMoveCommand::execute()
		{
			std::string src = joinPath(_srcDir, _fileName);
			std::string dst = joinPath(_destDir, _fileName);

			if (!std::filesystem::exists(src))
			{
				GESA_WARNING("FileMoveCommand - source not found: " + src);
				return false;
			}

			if (std::filesystem::exists(dst))
			{
				GESA_WARNING("FileMoveCommand - destination already exists: " + dst);
				return false;
			}

			std::error_code ec;
			std::filesystem::rename(src, dst, ec);
			if (ec)
			{
				GESA_WARNING("FileMoveCommand - move failed: " + ec.message());
				return false;
			}

			return true;
		}

		bool FileMoveCommand::undo()
		{
			std::string src = joinPath(_destDir, _fileName);
			std::string dst = joinPath(_srcDir, _fileName);

			if (!std::filesystem::exists(src))
			{
				GESA_WARNING("FileMoveCommand::undo - source not found: " + src);
				return false;
			}

			if (std::filesystem::exists(dst))
			{
				GESA_WARNING("FileMoveCommand::undo - destination already exists: " + dst);
				return false;
			}

			std::error_code ec;
			std::filesystem::rename(src, dst, ec);
			if (ec)
			{
				GESA_WARNING("FileMoveCommand::undo - move failed: " + ec.message());
				return false;
			}

			return true;
		}
	}
}