#pragma once
#include "GLFWWindowProvider.h"
#include "GLFWInputProvider.h"

namespace GESA
{
	class GLFWManager : public Rendering::GLFWWindowProvider, public Input::GLFWInputProvider
	{
		public:
			void onInit() override;
			void onUpdate(float dt) override;
			void onDestroy() override;

			Rendering::IWindow* createWindow(const std::string& name, int width, int height, const std::string& title) override;
			void removeWindow(const std::string& name) override;
	};
}