#pragma once
#include "ISystem.h"
#include "GESAMath.h"
#include "NameFactory.h"

namespace GESA
{
	class Engine;

	namespace Input
	{
		using IInputProviderListenerAddedCallback = std::function<void()>;
		using IInputProviderListenerRemovedCallback = std::function<void()>;

		enum class InputType
		{
			BUTTON, AXIS, VEC2,NONE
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

		class IInputSystem : public ISystem
		{
			friend class GESA::Engine;

			public:

				virtual IInputProvider* getProvider(const std::string& name) const = 0;

				virtual const ButtonState& getButtonState(const std::string& providerName, const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const = 0;
				virtual const float& getAxisState(const std::string& providerName, const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const = 0;
				virtual const Math::Vec2& getVec2State(const std::string& providerName, const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const = 0;

				virtual ButtonState getButtonByAlias(const std::string& aliasName) = 0;
				virtual float getAxisByAlias(const std::string& aliasName) = 0;
				virtual Math::Vec2 getVec2ByAlias(const std::string& aliasName) = 0;

				virtual InputType stringToInputType(const std::string& name) = 0;

			protected:

				virtual void registerProvider(const std::string& name, IInputProvider* provider) = 0;
				virtual void unregisterProvider(const std::string& name) = 0;

				virtual void registerAlias(const InputMapID& mapId) = 0;
		};

		#define REGISTER_INPUT_PROVIDER(ClassName, name) \
			static inline bool _regInput_##ClassName = []() { \
				GESA::NameFactory<GESA::Input::IInputProvider>::registerType(name, [](void * mem) { \
						if (mem) return new (mem) ClassName();\
						return new ClassName();\
				}); \
				return true; \
			}();

	}
}
