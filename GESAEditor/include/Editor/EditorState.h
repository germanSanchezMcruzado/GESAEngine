#pragma once
#include <string>

struct GLFWwindow;

namespace GESA
{
	namespace Editor
	{
		class EditorProject;

		/// <summary>
		/// Central state of the editor. Holds the window, project and runtime flags.
		/// Setters are public so EditorApp can manage them without friend hacks.
		/// </summary>
		class EditorState
		{
			public:
				static GLFWwindow* getWindow();
				static bool getRunning();
				static bool getError();
				static EditorProject* getOpenedProject();
				static const std::string& getEnginePath();

				static void setWindow(GLFWwindow* window);
				static void setRunning(bool running);
				static void setError(bool error);
				static void setOpenedProject(EditorProject* project);
				static void setEnginePath(const std::string& path);

			private:
				static EditorProject* _openedProject;
				static std::string _enginePath;
				static GLFWwindow* _editorAppWindow;
				static bool _running;
				static bool _error;
		};
	}
}
