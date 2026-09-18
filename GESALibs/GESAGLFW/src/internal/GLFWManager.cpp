#include "GLFWManager.h"

namespace GESA
{
	void GLFWManager::onInit()
	{
		Rendering::GLFWWindowProvider::onInit();
		Input::GLFWInputProvider::onInit();
	}

	void GLFWManager::onUpdate(float dt)
	{
		Rendering::GLFWWindowProvider::onUpdate(dt);
		Input::GLFWInputProvider::onUpdate(dt);
	}

	void GLFWManager::onDestroy()
	{
		Input::GLFWInputProvider::onDestroy();
		Rendering::GLFWWindowProvider::onDestroy();
	}

	Rendering::IWindow* GLFWManager::createWindow(const std::string& name, int width, int height, const std::string& title)
	{
		Rendering::IWindow* window = Rendering::GLFWWindowProvider::createWindow(name, width, height, title);
			
		if (window)
		{
			Input::GLFWInputProvider::attachExternalListener(window->getNativeHandle(), name);
		}

		return window;
	}

	void GLFWManager::removeWindow(const std::string& name)
	{
		Rendering::IWindow* window = Rendering::GLFWWindowProvider::getWindow(name);
			
		if (window)
		{
			Input::GLFWInputProvider::removeExternalListener(window->getNativeHandle());
		}

		Rendering::GLFWWindowProvider::removeWindow(name);
	}
}