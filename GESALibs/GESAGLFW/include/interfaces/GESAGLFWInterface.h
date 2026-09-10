#pragma once
#include "interfaces/IInputProvider.h"
#include "interfaces/IWindowProvider.h"

namespace GESA
{
	namespace Input
	{
		namespace GLFW
		{
			IInputProvider* createGLFWInputProvider();
		}
	}
}

namespace GESA
{
	namespace Rendering
	{
		namespace GLFW
		{
			IWindowProvider* createGLFWWindowProvider();
		}
	}
}