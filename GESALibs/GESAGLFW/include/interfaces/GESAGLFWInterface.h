#pragma once
#include "interfaces/IInputProvider.h"
#include "interfaces/IWindowProvider.h"

namespace GESA
{
	class Engine;
	class GLFWManager;  

	namespace GLFW
	{
		class GESAGLFWInterface
		{
			public:
				static GESA::Rendering::IWindowProvider* getWindowProvider();
				static GESA::Input::IInputProvider* getInputProvider();

			private:
				static GLFWManager* getInstance();

				friend class GESA::Engine;
		};
	}
}