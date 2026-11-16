#pragma once
#include <functional>

#include "IEditorPanel.h"
#include "EditorIcons.h"
#include "FileExplorerCommands.h"
#include "Commands/CommandExecutioner.h"

namespace GESA
{
	namespace Editor
	{

		// TODO: command does not publish events on execute/undo/redo. External systems
		// (SceneManager, code system, etc.) that track state by path may become
		// inconsistent when the user undoes or redoes an action. Fix by adding
		// optional onExecute / onUndo callbacks to the command, invoked by the panel
		// at construction time.

		/// <summary>
		/// Simple file explorer class, navigates and manages folder and file deleting, creation, renaming and moving
		/// </summary>
		class FileExplorerPanel : public IEditorPanel
		{
			public:
				FileExplorerPanel(const std::string& projectRoot);
				~FileExplorerPanel() override = default;

				void onInit() override;
				void onDraw() override;
				void onDestroy() override;

				static void registerMenuOption(const std::string& menuPath, std::function<void(const std::string&)> callback);

			private:

				struct FileEntry
				{
					std::string name;
					std::string fullPath;
					bool isDirectory;
				};

				struct FileMenuOption
				{
					std::string path;
					std::function<void(const std::string&)> callback;
				};
				
				static std::vector<FileMenuOption>& getMenuOptions();

				void refreshEntries();
				void navigateTo(const std::string& directory);
				void navigateBack();

				void onDoubleClick(const FileEntry& entry);
				void onDelete(const FileEntry& entry);
				void onRename(const FileEntry& entry);

				void handleShortcuts();

				void drawToolbar();
				void drawEntries();
				void drawItemContextMenu();
				void drawBackgroundContextMenu();
				void drawNameModal();

				void openFileWithOS(const std::string& filePath);
				bool isSceneFile(const std::string& filePath) const;
				bool isCodeFile(const std::string& filePath) const;
				bool isInsideRoot(const std::string& path) const;

				std::string getIconsPath() const;
				unsigned int getIconForEntry(const FileEntry& entry) const;

				std::string _projectRoot;
				std::string _currentDir;
				std::vector<FileEntry> _entries;

				int _selectedIndex;
				float _iconZoom;

				bool _showNameModal;
				std::string _modalTitle;
				std::string _modalExtension;
				char _modalNameBuffer[256];
				bool _modalFocusInput;
				std::function<void(const std::string&)> _modalCallback;

				std::string _dragSourcePath;

				CommandExecutioner* _fileCommandExecutioner;
		};

		// Indirection macro for token pasting
		#define FILE_MENU_CONCAT_IMPL(a, b) a##b
		#define FILE_MENU_CONCAT(a, b) FILE_MENU_CONCAT_IMPL(a, b)

		#define REGISTER_FILE_MENU_OPTION(menuPath, callback) \
			static bool FILE_MENU_CONCAT(_fileMenuReg_, __LINE__) = []() { \
				GESA::Editor::FileExplorerPanel::registerMenuOption(menuPath, callback); \
				return true; \
			}()
	}
}
