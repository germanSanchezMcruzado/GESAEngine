#pragma once
#include <GLFW/glfw3.h>
#include <unordered_map>
#include <string>
#include <array>

#include "interfaces/IInputProvider.h"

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
				void onUpdate(float dt) override;
				void onDestroy() override;

				//InputProvider
				ButtonState getButtonState(const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const override;
				float getAxisState(const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const override;
				Vec2D getVec2State(const std::string& listenerName, const std::string& deviceName,const std::string& inputName) const override;
				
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
				std::unordered_map<GLFWwindow* , Vec2D> _mousePositions;
				std::unordered_map<GLFWwindow* , Vec2D> _mouseDeltas;
				std::unordered_map<GLFWwindow* , Vec2D> _mouseScrollAccumulator;
				std::unordered_map<GLFWwindow* , Vec2D> _mouseScroll;
				std::unordered_map<GLFWwindow*, std::array<ButtonState, GLFW_MOUSE_BUTTON_LAST + 1>> _mouseButtonStates;

		};
	}

}