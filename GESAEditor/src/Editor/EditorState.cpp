#pragma once
#include <GLFW/glfw3.h>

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

		GLFWwindow* EditorState::getWindow()
		{
			return _editorAppWindow;
		}

		EditorProject* EditorState::getOpenedProject()
		{
			return _openedProject;
		}

		const std::string& EditorState::getEnginePath()
		{
			return _enginePath;
		}

		bool EditorState::getRunning()
		{
			return _running;
		}

		bool EditorState::getError()
		{
			return _error;
		}
	}
}
