#include "GLFWInputProvider.h"
#include "events/WindowEvents.h"

namespace GESA
{
	namespace Input
	{
		GLFWInputProvider::GLFWInputProvider()
		{

		}

		GLFWInputProvider::~GLFWInputProvider()
		{

		}

		void GLFWInputProvider::onInit()
		{
			_windowCreatedSub = Event::EventBus::subscribe<Event::WindowCreateEvent>([this](const Event::WindowCreateEvent& e) {
				attachExternalListener(e.handle, e.name);
			});

			_windowRemovedSub = Event::EventBus::subscribe<Event::WindowRemovedEvent>([this](const Event::WindowRemovedEvent& e) {
				removeExternalListener(e.handle);
			});

		}

		void GLFWInputProvider::onUpdate()
		{

			for (std::unordered_map<GLFWwindow*, std::array<ButtonState, GLFW_KEY_LAST + 1>>::iterator it = _keyboardStates.begin(); it != _keyboardStates.end(); ++it)
			{
				GLFWwindow* window = it->first;


				_mouseScroll[window] = _mouseScrollAccumulator[window]; 
				_mouseScrollAccumulator[window] = { 0.0f, 0.0f };    

				double dx, dy;
				glfwGetCursorPos(window, &dx, &dy);
				Math::Vec2 newMousePos((float)dx, (float)dy);

				Math::Vec2& actualPos = _mousePositions[window];

				bool hasFocus = glfwGetWindowAttrib(window, GLFW_FOCUSED);
				if (hasFocus)
				{
					_mouseDeltas[window] = { newMousePos.x - actualPos.x, newMousePos.y - actualPos.y };
				}
				else
				{
					_mouseDeltas[window] = { 0.0f, 0.0f };
				}

				actualPos = newMousePos;

				std::array<ButtonState, GLFW_KEY_LAST + 1>& states = it->second;

				for (int key = GLFW_KEY_SPACE; key <= GLFW_KEY_LAST; ++key)
				{
					bool isDown = (glfwGetKey(window, key) == GLFW_PRESS);
					ButtonState current = states[key];
					bool wasDown = (current == ButtonState::DOWN || current == ButtonState::JUST_DOWN);

					if (isDown && !wasDown)
					{
						states[key] = ButtonState::JUST_DOWN;
					}
					else if (!isDown && wasDown)
					{
						states[key] = ButtonState::JUST_UP;
					}
					else
					{
						states[key] = isDown ? ButtonState::DOWN : ButtonState::UP;
					}
				}

				for (int btn = 0; btn <= GLFW_MOUSE_BUTTON_LAST; ++btn)
				{
					bool isDown = (glfwGetMouseButton(window, btn) == GLFW_PRESS);
					ButtonState current = _mouseButtonStates[window][btn];
					bool wasDown = (current == ButtonState::DOWN || current == ButtonState::JUST_DOWN);

					if (isDown && !wasDown)
					{
						_mouseButtonStates[window][btn] = ButtonState::JUST_DOWN;
					}
					else if (!isDown && wasDown)
					{
						_mouseButtonStates[window][btn] = ButtonState::JUST_UP;
					}
					else
					{
						_mouseButtonStates[window][btn] = isDown ? ButtonState::DOWN : ButtonState::UP;
					}
				}
			}
		}

		void GLFWInputProvider::onDestroy()
		{
			_keyboardStates.clear();
			_nameToWindowMap.clear();
			_windowToNameMap.clear();
			_mouseButtonStates.clear();

			_mousePositions.clear();
			_mouseDeltas.clear();
			_mouseScroll.clear();
			_mouseScrollAccumulator.clear();

			Event::EventBus::unsubscribe<Event::WindowCreateEvent>(_windowCreatedSub);
			Event::EventBus::unsubscribe<Event::WindowRemovedEvent>(_windowRemovedSub);
		}

		void GLFWInputProvider::attachExternalListener(void* listener, const std::string& listenerName)
		{
			GLFWwindow* window = (GLFWwindow*)listener;

			_nameToWindowMap[listenerName] = window;
			_windowToNameMap[window] = listenerName;

			glfwSetWindowUserPointer(window, this);

			glfwSetScrollCallback(window, [](GLFWwindow* w, double xoffset, double yoffset)
				{
					GLFWInputProvider* provider = (GLFWInputProvider*)glfwGetWindowUserPointer(w);
					provider->onScroll(w, xoffset, yoffset);
				}
			);

			std::array<ButtonState, GLFW_KEY_LAST + 1> initialKeyStates;
			for (int key = 0; key <= GLFW_KEY_LAST; ++key)
			{
				initialKeyStates[key] = ButtonState::UP;
			}
			_keyboardStates[window] = initialKeyStates;

			std::array<ButtonState, GLFW_MOUSE_BUTTON_LAST + 1> initialMouseStates;
			for (int btn = 0; btn <= GLFW_MOUSE_BUTTON_LAST; ++btn)
			{
				initialMouseStates[btn] = ButtonState::UP;
			}
			_mouseButtonStates[window] = initialMouseStates;

			_mousePositions[window] = { 0, 0 };
			_mouseDeltas[window] = { 0, 0 };

			if (_addedCallback) _addedCallback();
		}

		void GLFWInputProvider::removeExternalListener(void* listener)
		{
			GLFWwindow* window = (GLFWwindow*)listener;

			_keyboardStates.erase(window);
			_nameToWindowMap.erase(_windowToNameMap.find(window)->second);
			_windowToNameMap.erase(window);
			_mouseButtonStates.erase(window); 
			_mousePositions.erase(window);  
			_mouseDeltas.erase(window); 
			_mouseScroll.erase(window);  
			_mouseScrollAccumulator.erase(window); 

			if (_removedCallback) _removedCallback();
		}

		const ButtonState& GLFWInputProvider::getButtonState(const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const
		{
			static ButtonState defaultState = ButtonState::UP;

			std::unordered_map<std::string, GLFWwindow*>::const_iterator windowIt = _nameToWindowMap.find(listenerName);
			if (windowIt == _nameToWindowMap.end())
			{
				return defaultState;
			}
			GLFWwindow* window = windowIt->second;

			if (deviceName == "keyboard")
			{
				std::unordered_map<GLFWwindow*, std::array<ButtonState, GLFW_KEY_LAST + 1>>::const_iterator statesIt = _keyboardStates.find(window);
				if (statesIt == _keyboardStates.end()) return defaultState;

				int glfwKey = resolveKeyName(inputName);
				if (glfwKey == GLFW_KEY_UNKNOWN || glfwKey < 0 || glfwKey > GLFW_KEY_LAST) return defaultState;

				return statesIt->second[glfwKey];
			}

			if (deviceName == "mouse")
			{
				std::unordered_map<GLFWwindow*, std::array<ButtonState, GLFW_MOUSE_BUTTON_LAST + 1>>::const_iterator statesIt = _mouseButtonStates.find(window);
				if (statesIt == _mouseButtonStates.end()) return defaultState;

				int glfwButton = resolveMouseButtonName(inputName);
				if (glfwButton < 0 || glfwButton > GLFW_MOUSE_BUTTON_LAST) return defaultState;

				return statesIt->second[glfwButton];
			}

			return defaultState;
		}

		const float& GLFWInputProvider::getAxisState(const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const
		{
			static float defaultState = 0.0f;
			return defaultState;
		}

		const Math::Vec2& GLFWInputProvider::getVec2State(const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const
		{
			static Math::Vec2 defaultState;

			if (deviceName != "mouse")
			{
				return defaultState;
			}

			std::unordered_map<std::string, GLFWwindow*>::const_iterator windowIt = _nameToWindowMap.find(listenerName);
			if (windowIt == _nameToWindowMap.end())
			{
				return defaultState;
			}
			GLFWwindow* window = windowIt->second;

			if (inputName == "position")
			{
				return _mousePositions.at(window);
			}

			if (inputName == "delta")
			{
				return _mouseDeltas.at(window);
			}

			if (inputName == "scroll")
			{
				std::unordered_map<GLFWwindow*, Math::Vec2>::const_iterator scrollIt = _mouseScroll.find(window);
				if (scrollIt == _mouseScroll.end())
				{
					return defaultState;
				}
				return scrollIt->second;
			}

			return defaultState;
		}

		void GLFWInputProvider::setListenerAddedCallback(IInputProviderListenerAddedCallback callback)
		{
			_addedCallback = callback;
		}

		void GLFWInputProvider::setListenerRemovedCallback(IInputProviderListenerRemovedCallback callback)
		{
			_removedCallback = callback;
		}

		void GLFWInputProvider::onScroll(GLFWwindow* w, double xoffset, double yoffset)
		{
			_mouseScrollAccumulator[w].x += (float)xoffset;
			_mouseScrollAccumulator[w].y += (float)yoffset;
		}

		int GLFWInputProvider::resolveKeyName(const std::string& inputName) const
		{
			static const std::unordered_map<std::string, int> keyMap = {
				// Letters
				{"A", GLFW_KEY_A}, {"B", GLFW_KEY_B}, {"C", GLFW_KEY_C}, {"D", GLFW_KEY_D},
				{"E", GLFW_KEY_E}, {"F", GLFW_KEY_F}, {"G", GLFW_KEY_G}, {"H", GLFW_KEY_H},
				{"I", GLFW_KEY_I}, {"J", GLFW_KEY_J}, {"K", GLFW_KEY_K}, {"L", GLFW_KEY_L},
				{"M", GLFW_KEY_M}, {"N", GLFW_KEY_N}, {"O", GLFW_KEY_O}, {"P", GLFW_KEY_P},
				{"Q", GLFW_KEY_Q}, {"R", GLFW_KEY_R}, {"S", GLFW_KEY_S}, {"T", GLFW_KEY_T},
				{"U", GLFW_KEY_U}, {"V", GLFW_KEY_V}, {"W", GLFW_KEY_W}, {"X", GLFW_KEY_X},
				{"Y", GLFW_KEY_Y}, {"Z", GLFW_KEY_Z},

				// Nums
				{"0", GLFW_KEY_0}, {"1", GLFW_KEY_1}, {"2", GLFW_KEY_2}, {"3", GLFW_KEY_3},
				{"4", GLFW_KEY_4}, {"5", GLFW_KEY_5}, {"6", GLFW_KEY_6}, {"7", GLFW_KEY_7},
				{"8", GLFW_KEY_8}, {"9", GLFW_KEY_9},

				// Special keys
				{"Space", GLFW_KEY_SPACE},
				{"Enter", GLFW_KEY_ENTER},
				{"Escape", GLFW_KEY_ESCAPE},
				{"Tab", GLFW_KEY_TAB},
				{"Backspace", GLFW_KEY_BACKSPACE},
				{"LeftShift", GLFW_KEY_LEFT_SHIFT},
				{"RightShift", GLFW_KEY_RIGHT_SHIFT},
				{"LeftControl", GLFW_KEY_LEFT_CONTROL},
				{"RightControl", GLFW_KEY_RIGHT_CONTROL},
				{"LeftAlt", GLFW_KEY_LEFT_ALT},
				{"RightAlt", GLFW_KEY_RIGHT_ALT},

				// arrows
				{"Up", GLFW_KEY_UP},
				{"Down", GLFW_KEY_DOWN},
				{"Left", GLFW_KEY_LEFT},
				{"Right", GLFW_KEY_RIGHT},

				// func
				{"F1", GLFW_KEY_F1}, {"F2", GLFW_KEY_F2}, {"F3", GLFW_KEY_F3}, {"F4", GLFW_KEY_F4},
				{"F5", GLFW_KEY_F5}, {"F6", GLFW_KEY_F6}, {"F7", GLFW_KEY_F7}, {"F8", GLFW_KEY_F8},
				{"F9", GLFW_KEY_F9}, {"F10", GLFW_KEY_F10}, {"F11", GLFW_KEY_F11}, {"F12", GLFW_KEY_F12},
			};

			auto it = keyMap.find(inputName);
			if (it == keyMap.end())
			{
				return GLFW_KEY_UNKNOWN; 
			}
			return it->second;
		}

		int GLFWInputProvider::resolveMouseButtonName(const std::string& inputName) const
		{
			static const std::unordered_map<std::string, int> mouseButtonMap = {
				{"Left", GLFW_MOUSE_BUTTON_LEFT},
				{"Right", GLFW_MOUSE_BUTTON_RIGHT},
				{"Middle", GLFW_MOUSE_BUTTON_MIDDLE},
				{"Button4", GLFW_MOUSE_BUTTON_4},
				{"Button5", GLFW_MOUSE_BUTTON_5},
				{"Button6", GLFW_MOUSE_BUTTON_6},
				{"Button7", GLFW_MOUSE_BUTTON_7},
				{"Button8", GLFW_MOUSE_BUTTON_8},
			};

			std::unordered_map<std::string, int>::const_iterator it = mouseButtonMap.find(inputName);
			if (it == mouseButtonMap.end())
			{
				return -1;
			}
			return it->second;
		}

	}
}

