#pragma once
#include <string>
#include <vector>

#include "IEditorPanel.h"
#include "PanelsRegistry.h"
#include "MenuRegistry.h"

namespace GESA
{
	namespace Editor
	{
		struct FileExplorerBgDomain {};
		struct FileExplorerItemDomain {};

		/// <summary>
		/// File explorer panel: navigates the project tree and manages creating,
		/// deleting, renaming and moving files and folders. Operations are applied
		/// directly to disk. Scene and code file operations notify the rest of the
		/// editor through the EventBus. Context menus are built via MenuRegistry.
		/// </summary>
		class FileExplorerPanel : public IEditorPanel
		{
			public:

				struct FileEntry
				{
					std::string name;
					std::string fullPath;
					bool isDirectory = false;
				};

				enum class PendingAction
				{
					None,
					CreateFolder,
					CreateHeader,
					CreateSource,
					CreateComponent,
					CreateScene,
					CreateGeneric,
					Rename
				};

				FileExplorerPanel();
				~FileExplorerPanel() override = default;

				void onInit() override;
				void onDraw() override;
				void onDestroy() override;

				// --- Public API (MenuRegistry callbacks use these) ---

				const std::string& getCurrentDir() const;
				const FileEntry* getSelectedEntry() const;

				void beginCreateModal(PendingAction action, const std::string& title, const std::string& extension);
				void beginRenameModal(const FileEntry& entry);
				void deleteSelected();
				void openSelected();
				void openInOS(const std::string& path);
				void refreshEntries();

			private:

				void navigateTo(const std::string& directory);
				void navigateBack();

				void onDoubleClick(const FileEntry& entry);
				void onDelete(const FileEntry& entry);
				void onMove(const std::string& sourcePath, const std::string& destDir);

				void confirmNameModal(const std::string& finalName);

				void createFolder(const std::string& dir, const std::string& name);
				void createFile(const std::string& dir, const std::string& name, const std::string& content);
				void createComponent(const std::string& dir, const std::string& baseName);
				void createScene(const std::string& dir, const std::string& name);
				void renameEntry(const std::string& finalName);

				std::string getRelativePath(const std::string& absolutePath) const;

				void drawToolbar();
				void drawEntries();
				void drawParentPreview();
				void drawEntryLabel(float cellX, float textTop, float cellWidth, const std::string& name);
				void drawItemContextMenu();
				void drawBackgroundContextMenu();
				void drawNameModal();

				unsigned int getIconForEntry(const FileEntry& entry) const;

				bool isSceneFile(const std::string& name) const;
				bool isCodeFile(const std::string& name) const;
				bool isInsideRoot(const std::string& path) const;
				std::string stripSceneExtension(const std::string& name) const;

				std::string _currentDir;
				std::vector<FileEntry> _entries;
				std::vector<FileEntry> _parentEntries;

				int _selectedIndex;
				float _iconZoom;

				bool _showNameModal;
				bool _modalFocusInput;
				std::string _modalTitle;
				std::string _modalExtension;
				char _modalNameBuffer[256];

				PendingAction _pendingAction;
				std::string _renameSourcePath;
		};

		REGISTER_EDITOR_PANEL(FileExplorerPanel)

		#define REGISTER_FILE_EXPLORER_BG_OPTION(menuPath, callback) \
			REGISTER_MENU_OPTION_ARGS(GESA::Editor::FileExplorerBgDomain, \
				GESA::Editor::FileExplorerPanel&, menuPath, callback)

		#define REGISTER_FILE_EXPLORER_ITEM_OPTION(menuPath, callback) \
			REGISTER_MENU_OPTION_ARGS(GESA::Editor::FileExplorerItemDomain, \
				GESA::Editor::FileExplorerPanel&, menuPath, callback)
	}
}