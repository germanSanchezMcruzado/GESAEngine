#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include "interfaces/IInput.h"

namespace GESA
{
	class Engine;

	namespace Input
	{
		/// <summary>
		/// Class that handles and caches inputs from input providers. 
		/// IMPORTANT:
		/// Inputs maps cannot collide in the same class type
		/// you can only search all or 1 for each alias.
		/// </summary>
		class InputManager : public IInputSystem
		{
			public:

				//ISystem
				void onInit() override;
				void onUpdate() override;
				void onDestroy() override;

				//IInputSystem
				void registerProvider(const std::string& name, IInputProvider* provider) override;
				void unregisterProvider(const std::string& name) override;

				IInputProvider* getProvider(const std::string& name) const override;

				void registerAlias(const InputMapID& mapId) override;

				const ButtonState& getButtonState(const std::string& providerName, const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const override;
				const float& getAxisState(const std::string& providerName, const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const override;
				const Math::Vec2& getVec2State(const std::string& providerName, const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const override;
				
				ButtonState getButtonByAlias(const std::string& aliasName) override;

				float getAxisByAlias(const std::string& aliasName) override;

				Math::Vec2 getVec2ByAlias(const std::string& aliasName) override;

				InputType stringToInputType(const std::string& name) override;

			private:

				friend class GESA::Engine;

				InputManager() = default;
				~InputManager() = default;
				InputManager(const InputManager&) = delete;
				InputManager& operator=(const InputManager&) = delete;

				void invalidateCachesForProvider(const std::string& providerName);

				void buildButtonCache(const std::string& aliasName);
				void buildAxisCache(const std::string& aliasName);
				void buildVec2Cache(const std::string& aliasName);

				std::unordered_map<std::string, IInputProvider*> _inputProviders;

				std::unordered_map<std::string, std::vector<InputMapID>> _buttonBindings;
				std::unordered_map<std::string, std::vector<InputMapID>> _axisBindings;
				std::unordered_map<std::string, std::vector<InputMapID>> _vec2Bindings;

				std::unordered_map<std::string, CachedInput<ButtonState>> _buttonCache;
				std::unordered_map<std::string, CachedInput<float>> _axisCache;
				std::unordered_map<std::string, CachedInput<Math::Vec2>> _vec2Cache;
		};
	}
}