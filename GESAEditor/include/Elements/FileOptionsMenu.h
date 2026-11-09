#pragma once
#include <functional>

#include "Elements/EditorElement.h"

namespace GESA
{
	namespace Editor
	{
		//Class that handles all the file and assets creation menu
		//The end user can also modify this menu to support more options and custom functions
		//the end user registers the path with REGISTER_MENU_ITEM_FUNCTION(path,function)
		class FileOptionsMenu : public EditorElement
		{
			public:
				using FileOptionsMenuFunction = std::function<void()>;

				FileOptionsMenu();
				virtual ~FileOptionsMenu() = default;

				void onInit() override;
				void onDraw() override;
				void onDestroy() override;

				static void registerFunction(const std::string& path, FileOptionsMenuFunction function);

			private:

				struct SubMenu
				{
					std::string path; //path absolute e.j -> /Assets/Create
					FileOptionsMenuFunction function; //if is leaf
					std::unordered_map<std::string,SubMenu> childrenSubMenus; //relative path to child e.j Create
				};

				static std::unordered_map<std::string, FileOptionsMenuFunction>& getFunctionsMap();

				void buildOptionsTree();
				void drawSubMenu(const SubMenu& menu);

				SubMenu _root; //root is /

		};

		#define _REGISTER_MENU_ITEM_CONCAT(a, b) a##b
		#define _REGISTER_MENU_ITEM_NAME(prefix, counter) _REGISTER_MENU_ITEM_CONCAT(prefix, counter)

		#define REGISTER_MENU_ITEM_FUNCTION(path, function) \
			static bool _REGISTER_MENU_ITEM_NAME(_reg_menu_item_function_, __COUNTER__) = []() { \
				FileOptionsMenu::registerFunction(path, function); \
				return true; \
			}();
	}
}
