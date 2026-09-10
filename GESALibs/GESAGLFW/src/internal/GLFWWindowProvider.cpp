#include "GLFWWindowProvider.h"

namespace GESA
{
	namespace Rendering
	{
		GLFWWindowProvider::GLFWWindowProvider()
		{
		}

		GLFWWindowProvider::~GLFWWindowProvider()
		{
			//call on destroy in case we did not
			onDestroy();
		}

		void GLFWWindowProvider::onInit()
		{
			if (!glfwInit())
			{
				_error = true;
			}
		}

		void GLFWWindowProvider::onUpdate(float dt)
		{
			glfwPollEvents();

			 for (auto it = _windows.begin(); it != _windows.end(); ) 
			 {
				if ((*it)->shouldClose())
				{
					glfwDestroyWindow((GLFWwindow*)(*it)->getNativeHandle());
					delete *it;
					it = _windows.erase(it);
				} 
				else 
				{
					++it;
				}
			}

		}

		void GLFWWindowProvider::onDestroy()
		{
			// Window provider is closing, the context is uncertain, can be window context switching, engine shutting down...
			// Every window should close
			for (GESAGLFWWindow* window : _windows)
			{
				glfwDestroyWindow((GLFWwindow*)window->getNativeHandle());
				delete window;
			}
			_windows.clear();

			glfwTerminate();
		}

		IWindow* GLFWWindowProvider::createWindow(const std::string& name, int width, int height, const std::string& title)
		{
			if (_error) return nullptr;

			glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
			glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

			GLFWwindow* window = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
			if (!window) return nullptr;

			GESAGLFWWindow* iWindow = new GESAGLFWWindow(name, window);
			_windows.push_back(iWindow);

			return iWindow;
		}

		IWindow* GLFWWindowProvider::getWindow(const std::string& name) const
		{
			for (GESAGLFWWindow* window : _windows)
			{
				if (window->getName() == name) return window;
			}
			return nullptr;
		}

		size_t  GLFWWindowProvider::getNumberOfWindows() const
		{
			return _windows.size();
		}

		void GLFWWindowProvider::removeWindow(const std::string& name)
		{
			for (auto it = _windows.begin(); it != _windows.end(); ++it)
			{
				if ((*it)->getName() == name)
				{
					glfwDestroyWindow((GLFWwindow*)(*it)->getNativeHandle());
					delete *it;
					_windows.erase(it);
					return;
				}
			}
		}
	}
}