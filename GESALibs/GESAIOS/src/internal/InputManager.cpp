#include "InputManager.h"
#include "interfaces/Log.h"

namespace GESA
{
	namespace Input
	{
		void InputManager::onInit()
		{
			GESA_VERBOSE("InputManager initializing " + std::to_string(_inputProviders.size()) + " providers");

			for (std::unordered_map<std::string, IInputProvider*>::iterator it = _inputProviders.begin(); it != _inputProviders.end(); ++it)
			{
				GESA_VERBOSE("Initializing input provider: " + it->first);
				it->second->onInit();
			}

			GESA_VERBOSE("InputManager initialized");
		}

		void InputManager::onUpdate()
		{
			for (std::unordered_map<std::string, IInputProvider*>::iterator it = _inputProviders.begin(); it != _inputProviders.end(); ++it)
			{
				it->second->onUpdate();
			}
		}

		void InputManager::onDestroy()
		{
			GESA_VERBOSE("InputManager shutting down");

			for (std::unordered_map<std::string, IInputProvider*>::iterator it = _inputProviders.begin(); it != _inputProviders.end(); ++it)
			{
				GESA_VERBOSE("Destroying input provider: " + it->first);
				it->second->onDestroy();
			}

			_inputProviders.clear();
			_buttonBindings.clear();
			_axisBindings.clear();
			_vec2Bindings.clear();
			_buttonCache.clear();
			_axisCache.clear();
			_vec2Cache.clear();

			GESA_VERBOSE("InputManager destroyed");
		}

		void InputManager::registerProvider(const std::string& name, IInputProvider* provider)
		{
			GESA_VERBOSE("Registering input provider: " + name);
			_inputProviders[name] = provider;
			invalidateCachesForProvider(name);

			provider->setListenerAddedCallback([this, name]() {
				GESA_VERBOSE("Listener added on provider: " + name + ", invalidating caches");
				this->invalidateCachesForProvider(name);
			});

			provider->setListenerRemovedCallback([this, name]() {
				GESA_VERBOSE("Listener removed on provider: " + name + ", invalidating caches");
				this->invalidateCachesForProvider(name);
			});
		}

		void InputManager::unregisterProvider(const std::string& name)
		{
			GESA_VERBOSE("Unregistering input provider: " + name);
			_inputProviders.erase(name);
			invalidateCachesForProvider(name);
		}

		IInputProvider* InputManager::getProvider(const std::string& name) const
		{
			std::unordered_map<std::string, IInputProvider*>::const_iterator it = _inputProviders.find(name);
			if (it == _inputProviders.end())
			{
				GESA_VERBOSE("Input provider not found: " + name);
				return nullptr;
			}
			return it->second;
		}

		void InputManager::invalidateCachesForProvider(const std::string& providerName)
		{
			GESA_VERBOSE("Invalidating caches for provider: " + providerName);

			for (std::unordered_map<std::string, std::vector<InputMapID>>::const_iterator it = _buttonBindings.begin(); it != _buttonBindings.end(); ++it)
			{
				for (std::vector<InputMapID>::const_iterator mapIt = it->second.begin(); mapIt != it->second.end(); ++mapIt)
				{
					if (mapIt->providerName == "all" || mapIt->providerName == providerName)
					{
						_buttonCache.erase(it->first);
						break;
					}
				}
			}

			for (std::unordered_map<std::string, std::vector<InputMapID>>::const_iterator it = _axisBindings.begin(); it != _axisBindings.end(); ++it)
			{
				for (std::vector<InputMapID>::const_iterator mapIt = it->second.begin(); mapIt != it->second.end(); ++mapIt)
				{
					if (mapIt->providerName == "all" || mapIt->providerName == providerName)
					{
						_axisCache.erase(it->first);
						break;
					}
				}
			}

			for (std::unordered_map<std::string, std::vector<InputMapID>>::const_iterator it = _vec2Bindings.begin(); it != _vec2Bindings.end(); ++it)
			{
				for (std::vector<InputMapID>::const_iterator mapIt = it->second.begin(); mapIt != it->second.end(); ++mapIt)
				{
					if (mapIt->providerName == "all" || mapIt->providerName == providerName)
					{
						_vec2Cache.erase(it->first);
						break;
					}
				}
			}
		}

		void InputManager::registerAlias(const InputMapID& mapId)
		{
			GESA_VERBOSE("Registering alias: " + mapId.aliasName + " (provider: " + mapId.providerName + ", device: " + mapId.deviceName + ", input: " + mapId.inputName + ")");

			switch (mapId.type)
			{
				case InputType::BUTTON:
					_buttonBindings[mapId.aliasName].push_back(mapId);
					_buttonCache.erase(mapId.aliasName);
					break;
				case InputType::AXIS:
					_axisBindings[mapId.aliasName].push_back(mapId);
					_axisCache.erase(mapId.aliasName);
					break;
				case InputType::VEC2:
					_vec2Bindings[mapId.aliasName].push_back(mapId);
					_vec2Cache.erase(mapId.aliasName);
					break;
			}
		}

		const ButtonState& InputManager::getButtonState(const std::string& providerName, const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const
		{
			static ButtonState defaultState = ButtonState::UP;
			IInputProvider* provider = getProvider(providerName);
			
			if (!provider)
			{
				return defaultState;
			}

			return provider->getButtonState(listenerName, deviceName, inputName);
		}

		const float& InputManager::getAxisState(const std::string& providerName, const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const
		{
			static float defaultAxis = 0.0f;
			
			IInputProvider* provider = getProvider(providerName);
			if (!provider)
			{
				return defaultAxis;
			}

			return provider->getAxisState(listenerName, deviceName, inputName);
		}

		const Math::Vec2& InputManager::getVec2State(const std::string& providerName, const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const
		{
			static Math::Vec2 defaultVec2 = Math::Vec2::zero();
			IInputProvider* provider = getProvider(providerName);
			
			if (!provider)
			{
				return defaultVec2;
			}

			return provider->getVec2State(listenerName, deviceName, inputName);
		}

		void InputManager::buildButtonCache(const std::string& aliasName)
		{
			GESA_VERBOSE("Building button cache for alias: " + aliasName);

			const std::vector<InputMapID>& maps = _buttonBindings.at(aliasName);
			CachedInput<ButtonState> cached;
			cached.aliasName = aliasName;
			
			for (std::vector<InputMapID>::const_iterator mapIt = maps.begin(); mapIt != maps.end(); ++mapIt)
			{
				if (mapIt->providerName == "all")
				{
					for (std::unordered_map<std::string, IInputProvider*>::iterator it = _inputProviders.begin(); it != _inputProviders.end(); ++it)
					{
						const ButtonState& state = it->second->getButtonState(mapIt->listenerName, mapIt->deviceName, mapIt->inputName);
						cached.inputState.push_back(&state);
					}
				}
				else
				{
					IInputProvider* provider = getProvider(mapIt->providerName);
					if (provider)
					{
						const ButtonState& state = provider->getButtonState(mapIt->listenerName, mapIt->deviceName, mapIt->inputName);
						cached.inputState.push_back(&state);
					}
				}
			}
			_buttonCache[aliasName] = cached;

			GESA_VERBOSE("Button cache built for alias: " + aliasName + " (" + std::to_string(cached.inputState.size()) + " states)");
		}

		void InputManager::buildAxisCache(const std::string& aliasName)
		{
			GESA_VERBOSE("Building axis cache for alias: " + aliasName);

			const std::vector<InputMapID>& maps = _axisBindings.at(aliasName);
			CachedInput<float> cached;
			cached.aliasName = aliasName;
			
			for (std::vector<InputMapID>::const_iterator mapIt = maps.begin(); mapIt != maps.end(); ++mapIt)
			{
				if (mapIt->providerName == "all")
				{
					for (std::unordered_map<std::string, IInputProvider*>::iterator it = _inputProviders.begin(); it != _inputProviders.end(); ++it)
					{
						const float& state = it->second->getAxisState(mapIt->listenerName, mapIt->deviceName, mapIt->inputName);
						cached.inputState.push_back(&state);
					}
				}
				else
				{
					IInputProvider* provider = getProvider(mapIt->providerName);
					if (provider)
					{
						const float& state = provider->getAxisState(mapIt->listenerName, mapIt->deviceName, mapIt->inputName);
						cached.inputState.push_back(&state);
					}
				}
			}

			_axisCache[aliasName] = cached;

			GESA_VERBOSE("Axis cache built for alias: " + aliasName + " (" + std::to_string(cached.inputState.size()) + " states)");
		}

		void InputManager::buildVec2Cache(const std::string& aliasName)
		{
			GESA_VERBOSE("Building vec2 cache for alias: " + aliasName);

			const std::vector<InputMapID>& maps = _vec2Bindings.at(aliasName);
			CachedInput<Math::Vec2> cached;
			cached.aliasName = aliasName;
			
			for (std::vector<InputMapID>::const_iterator mapIt = maps.begin(); mapIt != maps.end(); ++mapIt)
			{
				if (mapIt->providerName == "all")
				{
					for (std::unordered_map<std::string, IInputProvider*>::iterator it = _inputProviders.begin(); it != _inputProviders.end(); ++it)
					{
						const Math::Vec2& state = it->second->getVec2State(mapIt->listenerName, mapIt->deviceName, mapIt->inputName);
						cached.inputState.push_back(&state);
					}
				}
				else
				{
					IInputProvider* provider = getProvider(mapIt->providerName);
					if (provider)
					{
						const Math::Vec2& state = provider->getVec2State(mapIt->listenerName, mapIt->deviceName, mapIt->inputName);
						cached.inputState.push_back(&state);
					}
				}
			}

			_vec2Cache[aliasName] = cached;

			GESA_VERBOSE("Vec2 cache built for alias: " + aliasName + " (" + std::to_string(cached.inputState.size()) + " states)");
		}

		ButtonState InputManager::getButtonByAlias(const std::string& aliasName)
		{
			std::unordered_map<std::string, CachedInput<ButtonState>>::const_iterator it = _buttonCache.find(aliasName);
			
			if (it == _buttonCache.end())
			{
				buildButtonCache(aliasName);
				it = _buttonCache.find(aliasName);
			}

			const CachedInput<ButtonState>& cached = it->second;
			
			for (size_t i = 0; i < cached.inputState.size(); ++i)
			{
				const ButtonState* state = cached.inputState[i];
				if (*state == ButtonState::JUST_DOWN || *state == ButtonState::DOWN)
				{
					return *state;
				}
			}

			return ButtonState::UP;
		}

		float InputManager::getAxisByAlias(const std::string& aliasName)
		{
			std::unordered_map<std::string, CachedInput<float>>::const_iterator it = _axisCache.find(aliasName);
			
			if (it == _axisCache.end())
			{
				buildAxisCache(aliasName);
				it = _axisCache.find(aliasName);
			}

			const CachedInput<float>& cached = it->second;
			float total = 0.0f;
			
			for (size_t i = 0; i < cached.inputState.size(); ++i)
			{
				total += *cached.inputState[i];
			}

			return total;
		}

		Math::Vec2 InputManager::getVec2ByAlias(const std::string& aliasName)
		{
			std::unordered_map<std::string, CachedInput<Math::Vec2>>::const_iterator it = _vec2Cache.find(aliasName);
			
			if (it == _vec2Cache.end())
			{
				buildVec2Cache(aliasName);
				it = _vec2Cache.find(aliasName);
			}

			const CachedInput<Math::Vec2>& cached = it->second;
			
			Math::Vec2 result = Math::Vec2::zero();
			
			for (size_t i = 0; i < cached.inputState.size(); ++i)
			{
				result += *cached.inputState[i];
			}

			return result;
		}

		InputType InputManager::stringToInputType(const std::string& name)
		{
			if (name == "vec2") return InputType::VEC2;
			if (name == "button") return InputType::BUTTON;
			if (name == "axis") return InputType::AXIS;
			return InputType::NONE;
		};
	}
}