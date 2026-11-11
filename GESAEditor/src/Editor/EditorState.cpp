#include "Editor/EditorState.h"

namespace GESA
{
	namespace Editor
	{
		GLFWwindow* EditorState::_editorAppWindow = nullptr;
		EditorProject* EditorState::_openedProject = nullptr;
		std::string EditorState::_enginePath = "";
		bool EditorState::_error = false;
		bool EditorState::_running = false;

		GLFWwindow* EditorState::getWindow() { return _editorAppWindow; }
		EditorProject* EditorState::getOpenedProject() { return _openedProject; }
		const std::string& EditorState::getEnginePath() { return _enginePath; }
		bool EditorState::getRunning() { return _running; }
		bool EditorState::getError() { return _error; }

		void EditorState::setWindow(GLFWwindow* window) { _editorAppWindow = window; }
		void EditorState::setRunning(bool running) { _running = running; }
		void EditorState::setError(bool error) { _error = error; }
		void EditorState::setOpenedProject(EditorProject* project) { _openedProject = project; }
		void EditorState::setEnginePath(const std::string& path) { _enginePath = path; }
	}
}
