#pragma once
#include <GLFW/glfw3.h>
#include <unordered_map>
#include <string>
#include <array>

#include "interfaces/IInput.h"
#include "interfaces/EventBus.h"

namespace GESA
{

	namespace Input
	{
		class GLFWInputProvider : public IInputProvider
		{
			public:

				GLFWInputProvider();
				~GLFWInputProvider();

				// System
				void onInit() override;
				void onUpdate() override;
				void onDestroy() override;

				//InputProvider
				const ButtonState& getButtonState(const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const override;
				const float& getAxisState(const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const override;
				const Math::Vec2& getVec2State(const std::string& listenerName, const std::string& deviceName,const std::string& inputName) const override;
				
				void setListenerAddedCallback(IInputProviderListenerAddedCallback callback) override;
				void setListenerRemovedCallback(IInputProviderListenerRemovedCallback callback) override;

				void attachExternalListener(void* listener, const std::string& listenerName) override;
				void removeExternalListener(void* listener) override;

			private:

				int resolveKeyName(const std::string& inputName) const;
				int resolveMouseButtonName(const std::string& inputName) const;

				void onScroll(GLFWwindow* w, double xoffset, double yoffset);

				//ordering
				std::unordered_map<std::string, GLFWwindow*> _nameToWindowMap;
				std::unordered_map<GLFWwindow*, std::string> _windowToNameMap;

				//keyboard
				std::unordered_map<GLFWwindow*, std::array<ButtonState, GLFW_KEY_LAST + 1>> _keyboardStates;

				//mouse
				std::unordered_map<GLFWwindow* , Math::Vec2> _mousePositions;
				std::unordered_map<GLFWwindow* , Math::Vec2> _mouseDeltas;
				std::unordered_map<GLFWwindow* , Math::Vec2> _mouseScrollAccumulator;
				std::unordered_map<GLFWwindow* , Math::Vec2> _mouseScroll;
				std::unordered_map<GLFWwindow*, std::array<ButtonState, GLFW_MOUSE_BUTTON_LAST + 1>> _mouseButtonStates;

				//Events
				IInputProviderListenerAddedCallback _addedCallback;
				IInputProviderListenerRemovedCallback _removedCallback;

				Event::EventBus::SubscriptionID _windowCreatedSub;
				Event::EventBus::SubscriptionID _windowRemovedSub;
		};

		REGISTER_INPUT_PROVIDER(GLFWInputProvider, "glfw");
	}

}