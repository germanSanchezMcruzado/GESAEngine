#pragma once
#include <functional>
#include <unordered_map>
#include<string>

#include "IEditorPanel.h"
#include "Panels/MenuRegistry.h"

namespace GESA
{
	namespace Editor
	{
		class EditorApp;

		using ToolBarMenuNode = MenuNode<>; //receives void

		class ToolBarPanel : public IEditorPanel
		{
			public:
				ToolBarPanel(int h);
				~ToolBarPanel() override = default;

				void onInit() override;
				void onDraw() override;
				void onDestroy() override;

			private:

				void drawRoots();

				void drawPopup(ToolBarMenuNode& popupNode);

				int _height;
		};

		#define REGISTER_TOOLBAR_OPTION(menuPath, callback) \
			REGISTER_MENU_OPTION(GESA::Editor::ToolBarPanel,menuPath,callback)
	}
}