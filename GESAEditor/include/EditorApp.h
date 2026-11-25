#pragma once

#include <vector>
#include <cstdint>

struct GLFWwindow;

namespace GESA
{
	namespace Editor
	{
		class IEditorPanel;
		class EditorProject;

		class EditorApp
		{
			public:
				EditorApp();
				~EditorApp() = default;

				bool init();
				void run();
				void shutdown();

				void addPanel(IEditorPanel* panel);

				EditorProject* getProject() const;

			private:
				GLFWwindow* _window;
				std::vector<IEditorPanel*> _panels;

				IEditorPanel* _startPanel;

				EditorProject* _project;

				uint64_t _subProjectCreated;
				uint64_t _subProjectOpened;
				uint64_t _subProjectExit;

				bool initGLFW();
				bool initImGui();

				void initEditor();
				void setupDockingLayout(unsigned int dockspaceId);

				bool _started;
				bool _dockingLayoutReady;
		};
	}
}
