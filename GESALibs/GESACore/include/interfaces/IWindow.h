#pragma once
#include <string>

#include "ISystem.h"
#include "NameFactory.h"

namespace GESA
{
	class Engine;

	namespace Windowing
	{

		struct WindowConfig
		{
			std::string name;
			int width;
			int height;
			std::string title;
		};

		struct WindowingConfig
		{
			std::string windowSystemName;
			std::vector<WindowConfig> windowsConfigurations;
		};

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
		class IWindowSystem : public ISystem
		{
			friend class GESA::Engine;

			public:
				virtual IWindow* createWindow(const WindowConfig& config) = 0;
				virtual void removeWindow(const std::string& name) = 0;
				virtual IWindow* getWindow(const std::string& name) const = 0;
				virtual size_t  getNumberOfWindows() const = 0;
		};

		#define REGISTER_WINDOW_SYSTEM(ClassName) \
			static inline bool _regWindow_##ClassName = []() { \
				GESA::NameFactory<GESA::Windowing::IWindowSystem>::registerType(#ClassName, std::type_index(typeid(ClassName)), [](void * mem) -> GESA::Windowing::IWindowSystem* { \
					if (mem) return new (mem) ClassName();\
					return new ClassName();\
				}); \
				return true; \
			}();

	}
}
