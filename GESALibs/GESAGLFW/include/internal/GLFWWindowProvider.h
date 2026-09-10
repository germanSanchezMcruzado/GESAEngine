#pragma once
#include <GLFW/glfw3.h>
#include <vector>
#include <string>

#include "interfaces/IWindowProvider.h"

namespace GESA
{
	namespace Rendering
	{
		// Class that encapsulates a glfw window into a gesa iwindow
		class GESAGLFWWindow : public IWindow
		{
			public:
				GESAGLFWWindow(const std::string& name, GLFWwindow* window) : _name(name), _glfwWindow(window) {}

				~GESAGLFWWindow() override = default;

				const std::string& getName() const { return _name; }

				void* getNativeHandle() const override
				{
					return (void*)_glfwWindow;
				}

				void getFrameBufferSize(int& w, int& h) const override
				{
					glfwGetFramebufferSize(_glfwWindow, &w, &h);
				}

				bool shouldClose() const override
				{
					return glfwWindowShouldClose(_glfwWindow);
				}

			private:
				std::string _name;
				GLFWwindow* _glfwWindow;
		};

		// Class that manages glfw windows and events
		class GLFWWindowProvider : public IWindowProvider
		{
			public:
				GLFWWindowProvider();
				~GLFWWindowProvider();

				bool getError() const { return _error; }

				// System
				void onInit() override;
				void onUpdate(float dt) override;
				void onDestroy() override;

				// Window provider
				IWindow* createWindow(const std::string& name, int width, int height, const std::string& title) override;
				void removeWindow(const std::string& name) override;
				IWindow* getWindow(const std::string& name) const override;
				size_t  getNumberOfWindows() const override;

			private:
				bool _error = false;
				std::vector<GESAGLFWWindow*> _windows;
		};
	}
}