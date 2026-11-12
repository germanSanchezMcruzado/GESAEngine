#pragma once
#include "Panels/IEditorPanel.h"

namespace GESA
{
	namespace Editor
	{
		class SceneHierarchyPanel : public IEditorPanel
		{
			public:
				SceneHierarchyPanel(const std::string& projectRoot);
				~SceneHierarchyPanel() override = default;

				void onInit() override;
				void onDraw() override;
				void onDestroy() override;

			private:
		};
	}
}