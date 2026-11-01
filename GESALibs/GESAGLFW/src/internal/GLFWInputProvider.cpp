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
				InputVec2 newMousePos((float)dx, (float)dy);

				InputVec2& actualPos = _mousePositions[window];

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

		const void* GLFWInputProvider::getState(const std::type_index& type, const std::string& listenerName, const std::string& deviceName, const std::string& inputName) const
		{
			static ButtonState defaultButton = ButtonState::UP;
			static float defaultFloat = 0.0f;
			static InputVec2 defaultVec2;

			std::unordered_map<std::string, GLFWwindow*>::const_iterator  windowIt = _nameToWindowMap.find(listenerName);
			if (windowIt == _nameToWindowMap.end()) 
			{
				if (type == typeid(ButtonState)) return &defaultButton;
				if (type == typeid(float)) return &defaultFloat;
				if (type == typeid(InputVec2)) return &defaultVec2;
				return nullptr;
			}

			GLFWwindow* window = windowIt->second;

			// ButtonState
			if (type == typeid(Button))
			{
				if (deviceName == "keyboard")
				{
					std::unordered_map<GLFWwindow*, std::array<ButtonState, GLFW_KEY_LAST + 1>>::const_iterator  statesIt = _keyboardStates.find(window);
					if (statesIt == _keyboardStates.end()) return &defaultButton;
					int glfwKey = resolveKeyName(inputName);
					if (glfwKey == GLFW_KEY_UNKNOWN || glfwKey < 0 || glfwKey > GLFW_KEY_LAST) return &defaultButton;
					return &statesIt->second[glfwKey];
				}
				if (deviceName == "mouse")
				{
					std::unordered_map<GLFWwindow*, std::array<ButtonState, GLFW_MOUSE_BUTTON_LAST + 1>>::const_iterator  statesIt = _mouseButtonStates.find(window);
					if (statesIt == _mouseButtonStates.end()) return &defaultButton;
					int btn = resolveMouseButtonName(inputName);
					if (btn < 0 || btn > GLFW_MOUSE_BUTTON_LAST) return &defaultButton;
					return &statesIt->second[btn];
				}
				return &defaultButton;
			}

			// InputVec2
			if (type == typeid(InputVec2))
			{
				if (deviceName != "mouse") return &defaultVec2;
				if (inputName == "position") return &_mousePositions.at(window);
				if (inputName == "delta") return &_mouseDeltas.at(window);
				if (inputName == "scroll")
				{
					std::unordered_map<GLFWwindow* , InputVec2>::const_iterator  scrollIt = _mouseScroll.find(window);
					if (scrollIt == _mouseScroll.end()) return &defaultVec2;
					return &scrollIt->second;
				}
				return &defaultVec2;
			}

			// float
			if (type == typeid(float))
			{
				return &defaultFloat;
			}

			return nullptr;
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

			std::unordered_map<std::string, int>::const_iterator it = keyMap.find(inputName);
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

		const std::unordered_map<std::type_index, std::vector<ProviderInputEntry>>& GLFWInputProvider::getInputEntries()
		{
			_inputEntries.clear();

			for (std::unordered_map<std::string, GLFWwindow*>::iterator it = _nameToWindowMap.begin(); it != _nameToWindowMap.end(); ++it)
			{
				const std::string& listenerName = it->first;

				std::vector<ProviderInputEntry>& buttonEntries = _inputEntries[typeid(Button)];

				// Letters
				buttonEntries.push_back({"A", "keyboard", "A", listenerName});
				buttonEntries.push_back({"B", "keyboard", "B", listenerName});
				buttonEntries.push_back({"C", "keyboard", "C", listenerName});
				buttonEntries.push_back({"D", "keyboard", "D", listenerName});
				buttonEntries.push_back({"E", "keyboard", "E", listenerName});
				buttonEntries.push_back({"F", "keyboard", "F", listenerName});
				buttonEntries.push_back({"G", "keyboard", "G", listenerName});
				buttonEntries.push_back({"H", "keyboard", "H", listenerName});
				buttonEntries.push_back({"I", "keyboard", "I", listenerName});
				buttonEntries.push_back({"J", "keyboard", "J", listenerName});
				buttonEntries.push_back({"K", "keyboard", "K", listenerName});
				buttonEntries.push_back({"L", "keyboard", "L", listenerName});
				buttonEntries.push_back({"M", "keyboard", "M", listenerName});
				buttonEntries.push_back({"N", "keyboard", "N", listenerName});
				buttonEntries.push_back({"O", "keyboard", "O", listenerName});
				buttonEntries.push_back({"P", "keyboard", "P", listenerName});
				buttonEntries.push_back({"Q", "keyboard", "Q", listenerName});
				buttonEntries.push_back({"R", "keyboard", "R", listenerName});
				buttonEntries.push_back({"S", "keyboard", "S", listenerName});
				buttonEntries.push_back({"T", "keyboard", "T", listenerName});
				buttonEntries.push_back({"U", "keyboard", "U", listenerName});
				buttonEntries.push_back({"V", "keyboard", "V", listenerName});
				buttonEntries.push_back({"W", "keyboard", "W", listenerName});
				buttonEntries.push_back({"X", "keyboard", "X", listenerName});
				buttonEntries.push_back({"Y", "keyboard", "Y", listenerName});
				buttonEntries.push_back({"Z", "keyboard", "Z", listenerName});

				// Numbers
				buttonEntries.push_back({"0", "keyboard", "0", listenerName});
				buttonEntries.push_back({"1", "keyboard", "1", listenerName});
				buttonEntries.push_back({"2", "keyboard", "2", listenerName});
				buttonEntries.push_back({"3", "keyboard", "3", listenerName});
				buttonEntries.push_back({"4", "keyboard", "4", listenerName});
				buttonEntries.push_back({"5", "keyboard", "5", listenerName});
				buttonEntries.push_back({"6", "keyboard", "6", listenerName});
				buttonEntries.push_back({"7", "keyboard", "7", listenerName});
				buttonEntries.push_back({"8", "keyboard", "8", listenerName});
				buttonEntries.push_back({"9", "keyboard", "9", listenerName});

				// Special keys
				buttonEntries.push_back({"Space", "keyboard", "Space", listenerName});
				buttonEntries.push_back({"Enter", "keyboard", "Enter", listenerName});
				buttonEntries.push_back({"Escape", "keyboard", "Escape", listenerName});
				buttonEntries.push_back({"Tab", "keyboard", "Tab", listenerName});
				buttonEntries.push_back({"Backspace", "keyboard", "Backspace", listenerName});
				buttonEntries.push_back({"LeftShift", "keyboard", "LeftShift", listenerName});
				buttonEntries.push_back({"RightShift", "keyboard", "RightShift", listenerName});
				buttonEntries.push_back({"LeftControl", "keyboard", "LeftControl", listenerName});
				buttonEntries.push_back({"RightControl", "keyboard", "RightControl", listenerName});
				buttonEntries.push_back({"LeftAlt", "keyboard", "LeftAlt", listenerName});
				buttonEntries.push_back({"RightAlt", "keyboard", "RightAlt", listenerName});

				// Arrows
				buttonEntries.push_back({"Up", "keyboard", "Up", listenerName});
				buttonEntries.push_back({"Down", "keyboard", "Down", listenerName});
				buttonEntries.push_back({"Left", "keyboard", "Left", listenerName});
				buttonEntries.push_back({"Right", "keyboard", "Right", listenerName});

				// Function keys
				buttonEntries.push_back({"F1", "keyboard", "F1", listenerName});
				buttonEntries.push_back({"F2", "keyboard", "F2", listenerName});
				buttonEntries.push_back({"F3", "keyboard", "F3", listenerName});
				buttonEntries.push_back({"F4", "keyboard", "F4", listenerName});
				buttonEntries.push_back({"F5", "keyboard", "F5", listenerName});
				buttonEntries.push_back({"F6", "keyboard", "F6", listenerName});
				buttonEntries.push_back({"F7", "keyboard", "F7", listenerName});
				buttonEntries.push_back({"F8", "keyboard", "F8", listenerName});
				buttonEntries.push_back({"F9", "keyboard", "F9", listenerName});
				buttonEntries.push_back({"F10", "keyboard", "F10", listenerName});
				buttonEntries.push_back({"F11", "keyboard", "F11", listenerName});
				buttonEntries.push_back({"F12", "keyboard", "F12", listenerName});

				// Mouse buttons
				buttonEntries.push_back({"MouseLeft", "mouse", "Left", listenerName});
				buttonEntries.push_back({"MouseRight", "mouse", "Right", listenerName});
				buttonEntries.push_back({"MouseMiddle", "mouse", "Middle", listenerName});
				buttonEntries.push_back({"MouseButton4", "mouse", "Button4", listenerName});
				buttonEntries.push_back({"MouseButton5", "mouse", "Button5", listenerName});
				buttonEntries.push_back({"MouseButton6", "mouse", "Button6", listenerName});
				buttonEntries.push_back({"MouseButton7", "mouse", "Button7", listenerName});
				buttonEntries.push_back({"MouseButton8", "mouse", "Button8", listenerName});

				// Vec2
				std::vector<ProviderInputEntry>& vec2Entries = _inputEntries[typeid(InputVec2)];
				vec2Entries.push_back({"MousePosition", "mouse", "position", listenerName});
				vec2Entries.push_back({"MouseDelta", "mouse", "delta", listenerName});
				vec2Entries.push_back({"MouseScroll", "mouse", "scroll", listenerName});
			}

			return _inputEntries;
		}

	}
}

