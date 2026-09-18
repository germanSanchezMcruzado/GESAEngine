#include "InputManager.h"
namespace GESA
{
	namespace Input
	{
		void InputManager::onInit()
		{
			for (std::unordered_map<std::string, IInputProvider*>::iterator it = _inputProviders.begin(); it != _inputProviders.end(); ++it)
			{
				it->second->onInit();
			}
		}

		void InputManager::onUpdate(float dt)
		{
			for (std::unordered_map<std::string, IInputProvider*>::iterator it = _inputProviders.begin(); it != _inputProviders.end(); ++it)
			{
				it->second->onUpdate(dt);
			}
		}

		void InputManager::onDestroy()
		{
			for (std::unordered_map<std::string, IInputProvider*>::iterator it = _inputProviders.begin(); it != _inputProviders.end(); ++it)
			{
				it->second->onDestroy();
			}

			_inputProviders.clear();
			_buttonBindings.clear();
			_axisBindings.clear();
			_vec2Bindings.clear();
			_buttonCache.clear();
			_axisCache.clear();
			_vec2Cache.clear();
		}

		void InputManager::registerProvider(const std::string& name, IInputProvider* provider)
		{
			_inputProviders[name] = provider;
			invalidateCachesForProvider(name);

			provider->setListenerAddedCallback([this, name]() {
				this->invalidateCachesForProvider(name);
			});

			provider->setListenerRemovedCallback([this, name]() {
				this->invalidateCachesForProvider(name);
			});
		}

		void InputManager::unregisterProvider(const std::string& name)
		{
			_inputProviders.erase(name);
			invalidateCachesForProvider(name);
		}

		IInputProvider* InputManager::getProvider(const std::string& name) const
		{
			std::unordered_map<std::string, IInputProvider*>::const_iterator it = _inputProviders.find(name);
			if (it == _inputProviders.end())
			{
				return nullptr;
			}
			return it->second;
		}

		void InputManager::invalidateCachesForProvider(const std::string& providerName)
		{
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
		}

		void InputManager::buildAxisCache(const std::string& aliasName)
		{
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
		}

		void InputManager::buildVec2Cache(const std::string& aliasName)
		{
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
	}
}