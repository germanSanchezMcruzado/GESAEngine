#pragma once
#include <functional>
#include <unordered_map>
#include<string>
#include<filesystem>

#include "IEditorPanel.h"
#include "Panels/MenuRegistry.h"
#include "PanelsRegistry.h"

namespace GESA
{
	namespace Editor
	{
		class EditorApp;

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
				void copyTemplateAndReplace(const std::filesystem::path& templatePath, const std::filesystem::path& destPath, const std::string& placeholder, const std::string& replacement);
				std::string truncateText(const std::string& name, float width);

				//drawing
				void drawToolBar();
				void drawActualDirectory();
				void drawActualElement(const std::filesystem::path& path,ImVec2 finalSize);
				void drawPreviousDirectory();
				void drawPreviousIcon(std::string& path);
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

		};

		REGISTER_EDITOR_PANEL(FileExplorerPanel)

		//USE THIS FOR GENERIC PANEL ACTIONS
		#define REGISTER_FILE_EXPLORER_OPTION(menuPath, callback) \
			REGISTER_MENU_OPTION(GESA::Editor::FileExplorerPanel::ExplorerMenu,menuPath,callback)

		//USE THIS FOR GENERIC PANEL ACTIONS
		#define REGISTER_FILE_EXPLORER_CREATE_OPTION(menuPath, filename, extension) \
			REGISTER_FILE_EXPLORER_OPTION(menuPath, []() \
			{ \
				GESA::Event::EventBus::publish<GESA::Editor::Event::FileCreateRequestEvent>( \
					{filename, extension}); \
			})

		//USE THIS POR ACTIONS TOUSE ON A SELECTED FILE
		#define REGISTER_FILE_ACTION(menuPath, callback) \
			REGISTER_MENU_OPTION(GESA::Editor::FileExplorerPanel::FileMenu,menuPath,callback)
	}
}