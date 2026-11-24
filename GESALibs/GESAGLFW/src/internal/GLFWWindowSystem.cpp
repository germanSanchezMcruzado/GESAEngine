#include "GLFWWindowSystem.h"
#include "events/WindowEvents.h"
#include "interfaces/EventBus.h"

namespace GESA
{
	namespace Windowing
	{
		GLFWWindowSystem::GLFWWindowSystem()
		{
			if (!glfwInit())
			{
				_error = true;
			}
		}

		GLFWWindowSystem::~GLFWWindowSystem()
		{
			glfwTerminate();
		}

		void GLFWWindowSystem::onInit()
		{

		}

		void GLFWWindowSystem::onUpdate()
		{
			glfwPollEvents();

			for (std::vector<GESAGLFWWindow*>::iterator it = _windows.begin(); it != _windows.end(); )
			{
				if ((*it)->shouldClose())
				{
					Event::Windowing::WindowRemovedEvent event;
					event.name = (*it)->getName();
					event.handle = (*it)->getNativeHandle();
					Event::EventBus::publish<Event::Windowing::WindowRemovedEvent>(event);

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

		void GLFWWindowSystem::onDestroy()
		{
			// Window provider is closing, the context is uncertain, can be window context switching, engine shutting down...
			// Every window should close
			for (GESAGLFWWindow* window : _windows)
			{
				Event::Windowing::WindowRemovedEvent event;
				event.name = window->getName();
				event.handle = window->getNativeHandle();
				Event::EventBus::publish<Event::Windowing::WindowRemovedEvent>(event);

				glfwDestroyWindow((GLFWwindow*)window->getNativeHandle());
				delete window;
			}
			_windows.clear();

		}

		IWindow* GLFWWindowSystem::createWindow(const WindowConfig& config)
		{
			if (_error) return nullptr;

			glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
			glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

			GLFWwindow* window = glfwCreateWindow(config.width, config.height, config.title.c_str(), nullptr, nullptr);
			if (!window) return nullptr;

			GESAGLFWWindow* iWindow = new GESAGLFWWindow(config.name, window);
			_windows.push_back(iWindow);

			Event::Windowing::WindowCreateEvent event;
			event.name = config.name;
			event.handle = window;

			Event::EventBus::publish<Event::Windowing::WindowCreateEvent>(event);

			return iWindow;
		}

		IWindow* GLFWWindowSystem::getWindow(const std::string& name) const
		{
			for (GESAGLFWWindow* window : _windows)
			{
				if (window->getName() == name) return window;
			}
			return nullptr;
		}

		size_t GLFWWindowSystem::getNumberOfWindows() const
		{
			return _windows.size();
		}

		void GLFWWindowSystem::removeWindow(const std::string& name)
		{
			for (std::vector<GESAGLFWWindow*>::iterator it = _windows.begin(); it != _windows.end(); ++it)
			{
				if ((*it)->getName() == name)
				{
					Event::Windowing::WindowRemovedEvent event;
					event.name = name;
					event.handle = (*it)->getNativeHandle();

					Event::EventBus::publish<Event::Windowing::WindowRemovedEvent>(event);

					glfwDestroyWindow((GLFWwindow*)(*it)->getNativeHandle());
					delete *it;
					_windows.erase(it);
					return;
				}
			}
		}
	}
}