#pragma once
#include <string>
#include "ISystem.h"

namespace GESA
{
	namespace Input
	{
		enum class ButtonState
		{
			UP, DOWN, JUST_UP, JUST_DOWN
		};

		struct Button
		{
			ButtonState state;
		};

		struct Axis
		{
			float min;
			float max;
			float state;
		};

		struct Vec2D
		{
			float x;
			float y;
		};

		struct InputMapID
		{
			std::string aliasName;
			std::string providerName;
			std::string deviceName;
			std::string inputName;
			std::string listenerName;  
		};

		class IInputProvider : public ISystem
		{
			public:
				virtual ButtonState getButtonState(const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const = 0;
				virtual float getAxisState(const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const = 0;
				virtual Vec2D getMousePosition(const std::string& listenerName, const std::string& deviceName) const = 0;
				virtual Vec2D getMouseDelta(const std::string& listenerName, const std::string& deviceName) const = 0;
		};
	}
}