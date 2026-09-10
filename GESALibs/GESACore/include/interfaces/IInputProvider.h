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
			double x;
			double y;
		};

		struct InputMapID
		{
			std::string aliasName;
			std::string providerName;
			std::string deviceName;
			std::string inputName;
			std::string listenerName;  
		};

		template<typename T>
		struct CachedInput
		{
			std::string aliasName;
			T* inputState;
		};

		class IInputProvider : public ISystem
		{
			public:
				virtual ButtonState getButtonState(const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const = 0;
				virtual float getAxisState(const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const = 0;
				virtual Vec2D getVec2State(const std::string& listenerName, const std::string& deviceName,const std::string& inputName) const = 0;
				
				virtual void attachExternalListener(void* listener, const std::string& listenerName) {}
				virtual void removeExternalListener(void* listener) {}
		};
	}
}