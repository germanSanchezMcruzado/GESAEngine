#include "GESAGLFWInterface.h"
#include "GLFWManager.h"

namespace GESA
{
	namespace GLFW
	{
		static GLFWManager* s_instance = nullptr;  

		GESA::GLFWManager* GESAGLFWInterface::getInstance()
		{
			if (!s_instance)
			{
				s_instance = new GESA::GLFWManager();
			}
			return s_instance;
		}

		GESA::Rendering::IWindowProvider* GESAGLFWInterface::getWindowProvider()
		{
			return static_cast<GESA::Rendering::IWindowProvider*>(getInstance());
		}

		GESA::Input::IInputProvider* GESAGLFWInterface::getInputProvider()
		{
			return static_cast<GESA::Input::IInputProvider*>(getInstance());
		}
	}
}