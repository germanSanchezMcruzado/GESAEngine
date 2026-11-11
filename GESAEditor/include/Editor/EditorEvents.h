#pragma once
#include <string>

namespace GESA
{
	namespace Editor
	{

		// ---- Introduction ----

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

		// ---- Project lifecycle ----

		struct SaveProjectEvent
		{
		};

		struct ProjectStructureChangedEvent
		{
		};

		// ---- File explorer ----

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

		struct SceneOpenedEvent
		{
			std::string path;
		};

		struct CreateFolderEvent
		{
		};

		struct CreateSceneEvent
		{
		};

		struct RefreshExplorerEvent
		{
		};

		struct ShowInExplorerEvent
		{
		};

		struct CopyPathEvent
		{
		};

		// ---- Scene hierarchy ----

		struct ObjectCreateEvent
		{
			uint64_t sceneIndex;
			uint64_t parentGoId; // UINT64_MAX if no parent
		};

		struct ObjectDeleteEvent
		{
			uint64_t sceneIndex;
			uint64_t goId;
		};

		struct ObjectRenameEvent
		{
			uint64_t sceneIndex;
			uint64_t goId;
			std::string newName;
		};

		struct ObjectReparentEvent
		{
			uint64_t sceneIndex;
			uint64_t goId;
			uint64_t newParentGoId; // UINT64_MAX if unparent to root
		};

		struct ObjectSelectedEvent
		{
			uint64_t sceneIndex;
			uint64_t goId;
		};

	}
}
