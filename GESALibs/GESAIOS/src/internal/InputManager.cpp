#include "InputManager.h"
#include "interfaces/Log.h"
#include "interfaces/EventBus.h"
#include "events/InputEvents.h"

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

			_providerAddedSID = Event::EventBus::subscribe<Event::Input::ProviderListenerAdded>([this](const Event::Input::ProviderListenerAdded& event) 
			{
				providerChanged(event.providerName);
			});

			_providerRemovedSID = Event::EventBus::subscribe<Event::Input::ProviderListenerRemoved>([this](const Event::Input::ProviderListenerRemoved& event) 
			{
				providerChanged(event.providerName);
			});

			_inited = true;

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
			_inputMapsStates.clear();

			Event::EventBus::unsubscribe<Event::Input::ProviderListenerAdded>(_providerAddedSID);
			Event::EventBus::unsubscribe<Event::Input::ProviderListenerRemoved>(_providerRemovedSID);

			GESA_VERBOSE("InputManager destroyed");
		}

		const std::vector<const void*> InputManager::getState(const std::type_index& type, const std::string& providerName, const InputInternalAddress& address) const
		{
			std::vector<const void*> results;

			std::unordered_map<std::string, IInputProvider*>::const_iterator provIt = _inputProviders.find(providerName);
			if (provIt == _inputProviders.end())
			{
				GESA_WARNING("InputManager::getState - Provider not found: " + providerName);
				return results;
			}

			const void* state = provIt->second->getState(type, address);
			if (state == nullptr)
			{
				GESA_VERBOSE("InputManager::getState - No state for [" + providerName + ":" + address.deviceName + ":" + address.inputName + ":" + address.listenerName + "]");
			}
			else
			{
				results.push_back(state);
			}

			return results;
		}

		const std::vector<const void*> InputManager::getStateByAlias(const std::type_index& type, const std::string& aliasName)
		{
			std::vector<const void*> results;

			std::unordered_map<std::type_index, std::unordered_map<std::string, std::vector<InputMapState>>>::iterator typeIt = _inputMapsStates.find(type);
			if (typeIt == _inputMapsStates.end())
			{
				GESA_WARNING("InputManager::getStateByAlias - No entries for type: " + std::string(type.name()));
				return results;
			}

			std::unordered_map<std::string, std::vector<InputMapState>>::iterator aliasIt = typeIt->second.find(aliasName);
			if (aliasIt == typeIt->second.end())
			{
				GESA_WARNING("InputManager::getStateByAlias - Alias not found: " + aliasName);
				return results;
			}

			std::vector<InputMapState>& maps = aliasIt->second;

			for (size_t i = 0; i < maps.size(); ++i)
			{
				if (maps[i].cachedState == nullptr)
				{
					std::unordered_map<std::string, IInputProvider*>::iterator provIt = _inputProviders.find(maps[i].providerName);
					if (provIt == _inputProviders.end())
					{
						GESA_WARNING("InputManager::getStateByAlias - Provider not found for alias " + aliasName + ": " + maps[i].providerName);
						continue;
					}

					maps[i].cachedState = const_cast<void*>(provIt->second->getState(type, maps[i].address));
				}

				if (maps[i].cachedState != nullptr)
				{
					results.push_back(maps[i].cachedState);
				}
			}

			if (results.empty())
			{
				GESA_VERBOSE("InputManager::getStateByAlias - No valid states for alias: " + aliasName);
			}

			return results;
		}

		void InputManager::providerChanged(const std::string& providerName)
		{
			//We erase all the maps of that input
			deleteInputsForProvider(providerName);

			// 2. Then we register again the final map
			std::unordered_map<std::string, IInputProvider*>::iterator provIt = _inputProviders.find(providerName);
			if (provIt == _inputProviders.end()) return;

			const std::unordered_map<std::type_index, std::vector<ProviderInputEntry>>& entries = provIt->second->getInputEntries();

			for (std::unordered_map<std::type_index, std::vector<ProviderInputEntry>>::const_iterator entryTypeIt = entries.begin(); entryTypeIt != entries.end(); ++entryTypeIt)
			{
				for (size_t i = 0; i < entryTypeIt->second.size(); ++i)
				{
					const ProviderInputEntry& entry = entryTypeIt->second[i];

					InputMapState mapState;
					mapState.providerName = providerName;
					mapState.address = entry.address;
					mapState.cachedState = nullptr;

					registerAlias(mapState, entry.aliasName, entryTypeIt->first);
				}
			}
		}

		void InputManager::deleteInputsForProvider(const std::string& name)
		{
			for (std::unordered_map<std::type_index, std::unordered_map<std::string, std::vector<InputMapState>>>::iterator typeIt = _inputMapsStates.begin(); typeIt != _inputMapsStates.end(); ++typeIt)
			{
				for (std::unordered_map<std::string, std::vector<InputMapState>>::iterator aliasIt = typeIt->second.begin(); aliasIt != typeIt->second.end(); ++aliasIt)
				{
					std::vector<InputMapState>& maps = aliasIt->second;
					size_t writeIdx = 0;
					for (size_t i = 0; i < maps.size(); ++i)
					{
						if (maps[i].providerName != name)
						{
							maps[writeIdx] = maps[i];
							++writeIdx;
						}
					}
					maps.resize(writeIdx);
				}
			}
		}

		void InputManager::registerProvider(const std::string& name, IInputProvider* provider)
		{
			if (_inputProviders.find(name) != _inputProviders.end())
			{
				GESA_WARNING("InputManager::registerProvider - Provider already registered");
			}

			GESA_VERBOSE("Registering input provider: " + name);
			_inputProviders[name] = provider;

			if(_inited) provider->onInit();

			providerChanged(name);
		}

		void InputManager::unregisterProvider(const std::string& name)
		{
			GESA_VERBOSE("Unregistering input provider: " + name);

			std::unordered_map<std::string, IInputProvider*>::iterator it = _inputProviders.find(name);

			if (it == _inputProviders.end())
			{
				GESA_WARNING("Trying to erase non existing input provider");
				return;
			}

			it->second->onDestroy();
			
			//DELETE 
			deleteInputsForProvider(name);

			_inputProviders.erase(it);
			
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

		void InputManager::registerAlias(const InputMapState& mapId, const std::string& aliasName, const std::type_index& type)
		{
			GESA_VERBOSE("Registering alias: " + aliasName + " (provider: " + mapId.providerName + ", device: " + mapId.address.deviceName + ", input: " + mapId.address.inputName + ")");

			_inputMapsStates[type][aliasName].push_back(mapId);
		}

		
		std::vector<std::string> InputManager::getRegisteredProvidersNames()
		{
			std::vector<std::string> r;
			for (std::pair<std::string, IInputProvider* > pair : _inputProviders)
			{
				r.push_back(pair.first);
			}

			return r;
		}
	}
}
