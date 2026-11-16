#pragma once
#include <string>
#include "Commands/ICommand.h"

namespace GESA
{
	namespace Editor
	{
		class CreateFileCommand : public ICommand
		{
			public:
				CreateFileCommand(const std::string& folder, const std::string& fileName, const std::string& content = "");
				bool execute() override;
				bool undo() override;
			private:
				std::string _folderPath;
				std::string _fileName;
				std::string _content;
		};

		class CreateDirectoryCommand : public ICommand
		{
			public:
				CreateDirectoryCommand(const std::string& folder, const std::string& dirName);
				bool execute() override;
				bool undo() override;
			private:
				std::string _folderPath;
				std::string _dirName;
		};

		class FileRemoveCommand : public ICommand
		{
			public:
				FileRemoveCommand(const std::string& folder, const std::string& file);
				bool execute() override;
				bool undo() override;
			private:
				std::string _folderPath;
				std::string _fileName;
				std::string _trashPath;
		};

		class FileRenameCommand : public ICommand
		{
			public:
				FileRenameCommand(const std::string& folder, const std::string& oldName, const std::string& newName);
				bool execute() override;
				bool undo() override;
			private:
				std::string _folderPath;
				std::string _oldName;
				std::string _newName;
		};

		class FileMoveCommand : public ICommand
		{
			public:
				FileMoveCommand(const std::string& srcDir, const std::string& file, const std::string& destDir);
				bool execute() override;
				bool undo() override;
			private:
				std::string _srcDir;
				std::string _fileName;
				std::string _destDir;
		};
	}
}