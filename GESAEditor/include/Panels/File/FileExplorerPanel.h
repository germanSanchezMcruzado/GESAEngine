#pragma once
#include <functional>
#include <unordered_map>
#include<string>
#include<filesystem>

#include "../IEditorPanel.h"
#include "..//MenuRegistry.h"
#include "../PanelsRegistry.h"
#include "FileExtensionManagersRegistry.h"

namespace GESA
{
	namespace Editor
	{
		class EditorApp;

		/// <summary>
		/// Panel that navigates through the file system and handles the ui logic. The fs logic is handled by the managers
		/// </summary>
		class FileExplorerPanel : public IEditorPanel
		{

			public:

				struct FileMenu
				{

				};

				struct ExplorerMenu
				{

				};

				FileExplorerPanel();
				~FileExplorerPanel() override = default;

				void onInit() override;
				void onDraw() override;
				void onDestroy() override;

			private:

				//helpers
				bool canGoBack();
				unsigned int getFileIconForName(const std::string& extension);
				std::string truncateText(const std::string& name, float width);

				//drawing
				void drawToolBar();
				void drawActualDirectory();
				void drawActualElement(const std::filesystem::path& path,ImVec2 finalSize);
				void drawPreviousDirectory();
				void drawFileExplorerMenuOptions();
				void drawFileOptions();
				void drawSubMenu(MenuNode<>* subRoot);
				void drawCreateField();

				//actions
				void goToDir(const std::filesystem::path& newPath);
				void openFile(const std::filesystem::path& filePath);
				void openScene(const std::filesystem::path& path);
				void openFileInOS(const std::filesystem::path& path);
				void createFile(); //file name with extension will be created in the current dir
				void removeFile();
				void renameFile();
				void moveFile(const std::filesystem::path& destiny);

				//appearance
				float _zoom;
				ImVec2 _baseIconSize;
				ImVec2 _toolBarSize = ImVec2(0, 40);
				ImVec2 _toolBarIconSize = ImVec2(80, 20);
				ImVec2 _previousChildSize = ImVec2(150, 0);
				ImVec2 _previousChildIconSize = ImVec2(32, 32);
				ImVec2 _actualChildSize = ImVec2(400, 0);
				ImVec2 _actualChildIconSize = ImVec2(64, 64);
				ImVec2 _actualChildIconTextSize = ImVec2(100, 32);
				unsigned int _fileIcon;
				unsigned int _folderIcon;
				unsigned int _sceneIcon;
				unsigned int _sourceIcon;
				unsigned int _headerIcon;

				//navigation
				std::filesystem::path _actualFolder;
				std::filesystem::path _previousFolder;
				std::filesystem::path _actualSelectedPath;

				//moving
				std::filesystem::path _movingPath; //from actual dir to actual OR previous

				//creation
				bool _creating;
				std::string _creatingExtension;
				std::string _creatingDefaultName;
				unsigned int _fileCreateRequestSID;

				//modifying
				bool _renaming;
				unsigned int _fileRenameRequestSID;

				//destruction
				unsigned int _fileRemoveRequestSID;

				//aux
				char _inputNameBuffer[255];

				//managers 
				std::unordered_map<std::string, IFileExtensionManager*> _extensionManagers;
				IFileExtensionManager* _defaultExtensionManager;

		};

		REGISTER_EDITOR_PANEL(FileExplorerPanel)

		//USE THIS FOR GENERIC PANEL ACTIONS
		#define REGISTER_FILE_EXPLORER_OPTION(menuPath, callback) \
			REGISTER_MENU_OPTION(GESA::Editor::FileExplorerPanel::ExplorerMenu,menuPath,callback)

		//USE THIS FOR GENERIC PANEL ACTIONS
		#define REGISTER_FILE_EXPLORER_CREATE_OPTION(menuPath, filename, extension) \
			REGISTER_FILE_EXPLORER_OPTION(menuPath, []() \
			{ \
				GESA::Event::EventBus::publish<GESA::Editor::Event::FileCreateRequestEvent>({filename, extension}); \
			})

		//USE THIS POR ACTIONS TOUSE ON A SELECTED FILE
		#define REGISTER_FILE_ACTION(menuPath, callback) \
			REGISTER_MENU_OPTION(GESA::Editor::FileExplorerPanel::FileMenu,menuPath,callback)

		//USE THIS TO REGISTER A MANAGER FOREACH FILE EXTENSION
		#define REGISTER_FILE_EXTENSION_MANAGER(extension, ClassName) \
			static bool _reg_file_ext_mgr_##ClassName = []() { \
				GESA::Editor::FileExtensionManagersRegistry::addFileExtensionManager( \
					extension, []() -> GESA::Editor::IFileExtensionManager* { return new ClassName(); } \
				); \
				return true; \
			}()
	}
}