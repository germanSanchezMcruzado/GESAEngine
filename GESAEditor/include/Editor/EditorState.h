#pragma once
#include <string>

#include "EditorProject.h"

struct GLFWwindow;
namespace GESA
{
	namespace Editor
	{
		class EditorApp;

		class EditorState
		{
			public:
				static GLFWwindow* getWindow();
				static bool getRunning();
				static bool getError();
				static EditorProject* getOpenedProject();
				static const std::string& getEnginePath();

			private:

				friend class EditorApp;

				static EditorProject* _openedProject;
				static std::string _enginePath;
				static GLFWwindow* _editorAppWindow;
				static bool _running;
				static bool _error;
		};
	}
}
