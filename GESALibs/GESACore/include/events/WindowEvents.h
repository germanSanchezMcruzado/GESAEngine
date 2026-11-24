#pragma once
#include <string>

namespace GESA
{
	namespace Event
	{
		namespace Windowing
		{
			struct WindowCreateEvent
			{
				std::string name;
				void* handle;
			};

			struct WindowRemovedEvent
			{
				std::string name;
				void* handle;
			};
		}
	}
}