#pragma once
#include <string>

namespace GESA
{
	namespace Event
	{
		namespace Input
		{
			struct ProviderListenerAdded
			{
				std::string providerName;
			};

			struct ProviderListenerRemoved
			{
				std::string providerName;
			};
		}
	}

}