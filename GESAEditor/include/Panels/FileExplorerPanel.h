#pragma once
#include "Panels/EditorPanel.h"
#include "Elements/FileExplorerButton.h"
#include "Elements/FileOptionsMenu.h"
#include "Panels/PanelsRegistry.h"
#include "interfaces/EventBus.h"

namespace GESA
{
	namespace Editor
	{

		class FileExplorerPanel : public EditorPanel
		{
			REGISTER_EDITOR_PANEL(FileExplorerPanel)
			public:
				using FileOpenedFunction = std::function<void(const std::string&)>;

				FileExplorerPanel();
				~FileExplorerPanel() = default;

				void onInit() override;
				void onDraw() override;
				void onDestroy() override;

				static void registerFileOpenFunction(const std::string& extension, FileOpenedFunction function);

			private:

				static std::unordered_map<std::string, FileOpenedFunction>& getFileOpenedFunctionRegistry();

				void refreshFolder();
				
				struct FileExplorerState
				{
					std::string actualFolder = "";
					std::vector<FileExplorerButton> buttons;
				};

				FileExplorerState _state;

				FileOptionsMenu _optionsMenu;

				// Create modal state
				bool _showCreateModal = false;
				bool _creatingFolder = false; // true = folder, false = scene
				char _createNameBuffer[256] = "";

				Event::EventBus::SubscriptionID _fileDeletedSId;
				Event::EventBus::SubscriptionID _fileRenamedSId;
				Event::EventBus::SubscriptionID _fileSelectedSId;
				Event::EventBus::SubscriptionID _fileDoubleClickedSId;
				Event::EventBus::SubscriptionID _createFolderSId;
				Event::EventBus::SubscriptionID _createSceneSId;
				Event::EventBus::SubscriptionID _refreshSId;
				Event::EventBus::SubscriptionID _showInExplorerSId;
				Event::EventBus::SubscriptionID _copyPathSId;
		};

		#define _REGISTER_EDITOR_FILE_OPEN_IMPL(id, extension, function, line) \
			static bool _fileOpenRegister_##id##_##line = []() { \
				FileExplorerPanel::registerFileOpenFunction(extension, function); \
				return true; \
			}();

		#define REGISTER_EDITOR_FILE_OPEN_FUNCTION(id, extension, function) \
			_REGISTER_EDITOR_FILE_OPEN_IMPL(id, extension, function, __LINE__)
	}
}