#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include "interfaces/IInput.h"

namespace GESA
{
	class Engine;
	class EngineConfigurator;

	namespace Input
	{
		/// <summary>
		/// Class that handles and caches inputs from input providers. 
		/// IMPORTANT:
		/// Inputs maps cannot collide in the same class type
		/// In case they collide the input will or the result as more than one state will collide in the same space
		/// </summary>
		class InputManager : public IInputSystem
		{
			public:

				//ISystem
				void onInit() override;
				void onUpdate() override;
				void onDestroy() override;

				const std::vector<const void*> getState(const std::type_index& type, const std::string& providerName, const InputInternalAddress& address) const override;

				const std::vector<const void*> getStateByAlias(const std::type_index& type,const std::string& aliasName) override;

				IInputProvider* getProvider(const std::string& name) const override;

				std::vector<std::string> getRegisteredProvidersNames() override;

			protected:

				//IInputSystem
				void registerProvider(const std::string& name, IInputProvider* provider) override;
				void unregisterProvider(const std::string& name) override;
				
				void registerAlias(const InputMapState& mapId,const std::string& aliasName,const std::type_index& type) override;

			private:

				friend class GESA::Engine;
				friend class GESA::EngineConfigurator;

				InputManager() = default;
				~InputManager() = default;
				InputManager(const InputManager&) = delete;
				InputManager& operator=(const InputManager&) = delete;

				void providerChanged(const std::string& name);

				void deleteInputsForProvider(const std::string& name);

				std::unordered_map<std::string, IInputProvider*> _inputProviders;

				std::unordered_map<std::type_index, std::unordered_map<std::string,std::vector<InputMapState>>> _inputMapsStates; //organized by types and aliases, in case the alias is the same they add to the same vector

				bool _inited = false;

				//suscriptions for providers
				uint64_t _providerAddedSID;
				uint64_t _providerRemovedSID;
		};
	}
}
