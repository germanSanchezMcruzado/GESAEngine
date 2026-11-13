#pragma once

#include "IEditorPanel.h"

namespace GESA
{
	namespace Editor
	{
		class EditorApp;

		class StartPanel : public IEditorPanel
		{
			public:
				StartPanel();
				~StartPanel() override = default;

				void onInit() override;
				void onDraw() override;
				void onDestroy() override;

			private:
				void onOpenProject();
				void onCreateProject();
				void onExit();
		};
	}
}
