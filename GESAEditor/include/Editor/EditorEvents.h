#pragma once
#include <string>

namespace GESA
{
	namespace Editor
	{

		//Introduction
		struct CreateProjectEvent
		{
			std::string projectPath;
			std::string projectName;
		};

		struct OpenProjectEvent
		{
			std::string projectPath;
		};

		struct ExitEditorEvent
		{

		};

		//File inspector
		struct FileDoubleClickedEvent
		{
			std::string filePath;
		};

		struct FileSelectedEvent
		{
			std::string filePath;
		};

		struct FileDeletedEvent
		{
			std::string filePath;
		};

		struct FileRenamedEvent
		{
			std::string path;
			std::string newName;
		};

	}
}
