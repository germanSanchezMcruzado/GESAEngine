#include "GESAGLFWInterface.h"
#include "GLFWInputProvider.h"
#include "GLFWWindowProvider.h"

using namespace GESA::Input;
using namespace GESA::Rendering;

IInputProvider* GESA::Input::GLFW::createGLFWInputProvider()
{
	IInputProvider* provider = new GLFWInputProvider();
	return provider;
}

IWindowProvider* GESA::Rendering::GLFW::createGLFWWindowProvider()
{
	IWindowProvider* provider = new GLFWWindowProvider();
	return provider;
}