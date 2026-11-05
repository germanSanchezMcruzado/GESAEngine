#pragma once
#include "Panels/EditorPanel.h"
#include "Elements/FileExplorerButton.h"
#include "Panels/PanelsRegistry.h"

namespace GESA
{
	namespace Editor
	{

		class FileExplorerPanel : public EditorPanel
		{
			REGISTER_EDITOR_PANEL(FileExplorerPanel)
			public:
				FileExplorerPanel();
				~FileExplorerPanel() = default;

				void onInit() override;
				void onDraw() override;
				void onDestroy() override;

			private:

				void refreshFolder();
				
				struct FileExplorerState
				{
					std::string actualFolder = "";
					std::vector<FileExplorerButton> buttons;
				};

				FileExplorerState _state;
		};
	}
}