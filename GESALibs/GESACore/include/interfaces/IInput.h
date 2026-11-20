#pragma once
#include "ISystem.h"
#include "types/InputVec2.h"
#include "NameFactory.h"

namespace GESA
{
	class Engine;
	class EngineConfigurator;

	namespace Input
	{
		using IInputProviderListenerAddedCallback = std::function<void()>;
		using IInputProviderListenerRemovedCallback = std::function<void()>;

		class Input;

		struct InputConfig
		{
			std::vector<std::string> inputProviders;
		};
		
		enum class ButtonState
		{
			UP, DOWN, JUST_UP, JUST_DOWN
		};

		struct Button
		{
			ButtonState state;

			Button& operator|=(const Button& right)
			{
				if (right.state == ButtonState::JUST_DOWN || right.state == ButtonState::DOWN)
					state = right.state;
				return *this;
			}

			bool operator ==(ButtonState state)
			{
				return this->state == state;
			}
		};


		struct Axis
		{
			float min;
			float max;
			float state;//the actual value of the axis read

			Axis& operator|=(const Axis& right)
			{
				state += right.state;
				state = std::max(min,std::min(max, state));
				return *this;
			}
		};

		/// <summary>
		/// Struct that serves as an identifier of an actual input state.
		/// Note that the manager will OR all the same input alias that has the same name (inside the provder can be repeated if the device and input name and listener are NOT equal)
		/// </summary>
		struct InputMapState
		{
			std::string providerName; //"provider name ej: "glfw"
			std::string deviceName; //name of the device
			std::string inputName; //input name
			std::string listenerName;  //the port
			void* cachedState = nullptr; //for the input cache
		};

		struct ProviderInputEntry
		{
			std::string aliasName; //the alias of the input ej: "Jump"
			std::string deviceName; //name of the device
			std::string inputName; //input name
			std::string listenerName;  //the port
		};

		class IInputProvider : public ISystem
		{
			public:
				virtual const void* getState(const std::type_index& type,const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const = 0;
				
				virtual void attachExternalListener(void* listener, const std::string& listenerName) {}
				virtual void removeExternalListener(void* listener) {}

				virtual void setListenerAddedCallback(IInputProviderListenerAddedCallback callback) {};
				virtual void setListenerRemovedCallback(IInputProviderListenerRemovedCallback callback) {};

				virtual const std::unordered_map<std::type_index, std::vector<ProviderInputEntry>>& getInputEntries() = 0;
		};

		class IInputSystem : public ISystem
		{
			friend class GESA::Engine;
			friend class GESA::EngineConfigurator;
			friend class Input;

			public:

				virtual IInputProvider* getProvider(const std::string& name) const = 0;

				virtual const std::vector<const void*> getState(const std::type_index& type, const std::string& providerName, const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const = 0;

				virtual const std::vector<const void*> getStateByAlias(const std::type_index& type,const std::string& aliasName) = 0;

				virtual std::vector<std::string> getRegisteredProvidersNames() = 0;

			protected:

				virtual void registerProvider(const std::string& name, IInputProvider* provider) = 0;
				virtual void unregisterProvider(const std::string& name) = 0;

				virtual void registerAlias(const InputMapState& mapId, const std::string& aliasName, const std::type_index& type) = 0;
		};

		class InputRegistry
		{
			public:

				static void registerInputProvider(const std::string& name,std::type_index& tp)
				{			
					std::unordered_map<std::string, std::type_index>& map = getInputProvidersMap();

					std::unordered_map<std::string, std::type_index>::iterator it = map.find(name);

					if (it == map.end())
					{
						map.emplace(name, tp);
					}
				}

				static std::vector<std::string> getAllProvidersNames()
				{
					std::vector<std::string> r;
					for (std::pair<std::string, std::type_index> pair : getInputProvidersMap())
					{
						r.push_back(pair.first);
					}

					return r;
				}

				static std::type_index getType(const std::string & name)
				{
					std::unordered_map<std::string, std::type_index> map = getInputProvidersMap();
					std::unordered_map<std::string, std::type_index>::iterator it = map.find(name);

					if (it == map.end()) return std::type_index(typeid(void));

					return it->second;
				}

			private:

				static std::unordered_map<std::string, std::type_index>& getInputProvidersMap()
				{
					static std::unordered_map<std::string, std::type_index> providersMap;
					return providersMap;
				}

		};

		#define REGISTER_INPUT_PROVIDER(ClassName) \
			static inline bool _regInput_##ClassName = []() { \
				GESA::Input::InputRegistry::registerInputProvider(#ClassName, std::type_index(typeid(ClassName))); \
				GESA::NameFactory<GESA::Input::IInputProvider>::registerType(#ClassName, std::type_index(typeid(ClassName)), [](void* mem) -> GESA::Input::IInputProvider* { \
					if (mem) return new (mem) ClassName(); \
					return new ClassName(); \
				}); \
				return true; \
			}();
	}
}
