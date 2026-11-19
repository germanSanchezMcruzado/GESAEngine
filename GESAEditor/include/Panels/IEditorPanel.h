#pragma once

namespace GESA
{
	namespace Editor
	{
		class EditorProject;

		class IEditorPanel
		{
			public:
				virtual ~IEditorPanel() = default;

				virtual void onInit() = 0;
				virtual void onDraw() = 0;
				virtual void onDestroy() = 0;

				virtual void setActive(bool active);

				bool getActive();

				void setProject(EditorProject* project);

			protected:
				bool _active;
				EditorProject* _project = nullptr;
		};
	}
}
