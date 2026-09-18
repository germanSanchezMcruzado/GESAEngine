#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include "interfaces/IInputProvider.h"

namespace GESA
{
	namespace Input
	{
		class InputManager : public ISystem
		{
			public:
				void onInit() override;
				void onUpdate(float dt) override;
				void onDestroy() override;

				void registerProvider(const std::string& name, IInputProvider* provider);
				void unregisterProvider(const std::string& name);

				IInputProvider* getProvider(const std::string& name) const;

				void registerAlias(const InputMapID& mapId);

				const ButtonState& getButtonState(const std::string& providerName, const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const;
				const float& getAxisState(const std::string& providerName, const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const;
				const Math::Vec2& getVec2State(const std::string& providerName, const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const;

				ButtonState getButtonByAlias(const std::string& aliasName);
				float getAxisByAlias(const std::string& aliasName);
				Math::Vec2 getVec2ByAlias(const std::string& aliasName);

			private:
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