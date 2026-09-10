#pragma once
#include <string>
#include "ISystem.h"

namespace GESA
{
	namespace Rendering
	{
		// Interface that serves to define the main functions of windows
		class IWindow
		{
			public:
				virtual ~IWindow() = default;
				virtual void* getNativeHandle() const = 0;
				virtual void getFrameBufferSize(int& w, int& h) const = 0;
				virtual bool shouldClose() const = 0;
		};

		// Class that manages and provides windows for the engine. These windows will be used for different classes and purposes
		class IWindowProvider : public ISystem
		{
			public:
				virtual IWindow* createWindow(const std::string& name, int width, int height, const std::string& title) = 0;
				virtual void removeWindow(const std::string& name) = 0;
				virtual IWindow* getWindow(const std::string& name) const = 0;
				virtual size_t  getNumberOfWindows() const = 0;
		};
	}
}