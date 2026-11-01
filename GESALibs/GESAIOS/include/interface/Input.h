#pragma once
#include <string>

#include "interfaces/IInput.h"

namespace GESA
{
	class Engine;

	namespace Input
	{
		class IInputSystem;

		class Input
		{
			public:
				template<typename T>
				static T getInput(const std::string& alias);

			private:
				static void setInstance(IInputSystem* system);

				static IInputSystem* s_instance;

				friend class GESA::Engine;
		};

		template<typename T>
		T Input::getInput(const std::string& alias) 
		{
			static T defaultValue{};
			if (!s_instance) return defaultValue;

			std::vector<const void*> states = s_instance->getStateByAlias(typeid(T), alias);
			if (states.empty()) return defaultValue;

			T result = *(static_cast<const T*>(states[0]));
			for (size_t i = 1; i < states.size(); ++i)
			{
				result |= *static_cast<const T*>(states[i]);
			}

			return result;
		}
	}
}
