#pragma once
#include <string>
#include <functional>
#include "ISystem.h"
#include "GESAMath.h"

namespace GESA
{
	namespace Input
	{
		using IInputProviderListenerAddedCallback = std::function<void()>;
		using IInputProviderListenerRemovedCallback = std::function<void()>;

		enum class InputType
		{
			BUTTON, AXIS, VEC2
		};
		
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

		struct InputMapID
		{
			std::string aliasName;
			std::string providerName;
			std::string deviceName;
			std::string inputName;
			std::string listenerName;  
			InputType type;
		};

		template<typename T>
		struct CachedInput
		{
			std::string aliasName;
			std::vector<const T*> inputState;
		};

		class IInputProvider : public ISystem
		{
			public:
				virtual const ButtonState& getButtonState(const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const = 0;
				virtual const float& getAxisState(const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const = 0;
				virtual const Math::Vec2& getVec2State(const std::string& listenerName, const std::string& deviceName,const std::string& inputName) const = 0;
				
				virtual void attachExternalListener(void* listener, const std::string& listenerName) {}
				virtual void removeExternalListener(void* listener) {}

				virtual void setListenerAddedCallback(IInputProviderListenerAddedCallback callback) {};
				virtual void setListenerRemovedCallback(IInputProviderListenerRemovedCallback callback) {};
		};
	}
}