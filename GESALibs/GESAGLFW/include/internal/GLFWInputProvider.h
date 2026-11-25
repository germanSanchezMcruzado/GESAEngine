#pragma once
#include <GLFW/glfw3.h>
#include <unordered_map>
#include <string>
#include <array>

#include "interfaces/IInput.h"
#include "types/InputVec2.h"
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
				const void* getState(const std::type_index& type, const InputInternalAddress& address) const;

				const std::unordered_map<std::type_index, std::vector<ProviderInputEntry>>& getInputEntries() override;

			private:
		
				void attachExternalListener(void* listener, const std::string& listenerName);
				void removeExternalListener(void* listener);

				int resolveKeyName(const std::string& inputName) const;
				int resolveMouseButtonName(const std::string& inputName) const;

				void onScroll(GLFWwindow* w, double xoffset, double yoffset);

				//ordering
				std::unordered_map<std::string, GLFWwindow*> _nameToWindowMap;
				std::unordered_map<GLFWwindow*, std::string> _windowToNameMap;

				//keyboard
				std::unordered_map<GLFWwindow*, std::array<ButtonState, GLFW_KEY_LAST + 1>> _keyboardStates;

				//mouse
				std::unordered_map<GLFWwindow* , InputVec2> _mousePositions;
				std::unordered_map<GLFWwindow* , InputVec2> _mouseDeltas;
				std::unordered_map<GLFWwindow* , InputVec2> _mouseScrollAccumulator;
				std::unordered_map<GLFWwindow* , InputVec2> _mouseScroll;
				std::unordered_map<GLFWwindow*, std::array<ButtonState, GLFW_MOUSE_BUTTON_LAST + 1>> _mouseButtonStates;

				Event::EventBus::SubscriptionID _windowCreatedSub;
				Event::EventBus::SubscriptionID _windowRemovedSub;

				std::unordered_map<std::type_index, std::vector<ProviderInputEntry>> _inputEntries;
		};

		REGISTER_INPUT_PROVIDER(GLFWInputProvider)
	}

}