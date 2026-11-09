#include <imgui.h>
#include <filesystem>

#include "Elements/FileOptionsMenu.h"
#include "Editor/EditorState.h"
#include "Editor/EditorEvents.h"
#include "interfaces/EventBus.h"
#include "interfaces/Log.h"

namespace GESA
{
    namespace Editor
    {
        //Static registry

        std::unordered_map<std::string, FileOptionsMenu::FileOptionsMenuFunction>& FileOptionsMenu::getFunctionsMap()
        {
            static std::unordered_map<std::string, FileOptionsMenuFunction> map;
            return map;
        }
    
        void FileOptionsMenu::registerFunction(const std::string& path, FileOptionsMenuFunction function)
        {
            FileOptionsMenu::getFunctionsMap()[path] = function;
        }

        //Register basic options

        REGISTER_MENU_ITEM_FUNCTION("/Create/Folder", []() {
            Event::EventBus::publish<CreateFolderEvent>({});
        })

        REGISTER_MENU_ITEM_FUNCTION("/Create/Scene", []() {
            Event::EventBus::publish<CreateSceneEvent>({});
        })

        REGISTER_MENU_ITEM_FUNCTION("/Refresh", []() {
            Event::EventBus::publish<RefreshExplorerEvent>({});
        })

        //Constructor

        FileOptionsMenu::FileOptionsMenu()
        {

        }

        //Lifecycle

        void FileOptionsMenu::onInit()
        {
            //Create root submenu
            _root = {"/"};       
            buildOptionsTree();
        }

        void FileOptionsMenu::onDraw()
        {
            if (ImGui::BeginPopup("FileOptionsMenu"))
            {
                drawSubMenu(_root);
                ImGui::EndPopup();
            }
        }

        void FileOptionsMenu::drawSubMenu(const SubMenu& menu)
        {
            for (const std::pair<const std::string, SubMenu>& pair : menu.childrenSubMenus)
            {
                if (pair.second.childrenSubMenus.empty())
                {
                    if (ImGui::MenuItem(pair.first.c_str()))
                    {
                        if (pair.second.function)
                        {
                            pair.second.function();
                        }
                    }
                }
                else
                {
                    if (ImGui::BeginMenu(pair.first.c_str()))
                    {
                        drawSubMenu(pair.second);
                        ImGui::EndMenu();
                    }
                }
            }
        }

        void FileOptionsMenu::onDestroy()
        {

        }

        void FileOptionsMenu::buildOptionsTree()
        {
            // Build tree from flat map
            std::unordered_map<std::string, FileOptionsMenuFunction>& registry = FileOptionsMenu::getFunctionsMap();

            for (const std::pair<const std::string, FileOptionsMenuFunction>& pair : registry)
            {
                //we get the string
                std::string path = pair.first;
                if (path[0] != '/')
                {
                    GESA_WARNING("FileOptionsMenu::buildOptionsTree - Ignoring submenu entry with path " << path << " it does not start with /");
                    continue;
                }

                //now we navigate through the root and create submenus and options
                path = path.substr(1, path.size() - 1);
                std::string actualPath = "/";
                SubMenu* actual = &_root;

                while (path.size() > 0)
                {
                    //first we find the first / and go to it
                    std::size_t slashPos = path.find_first_of("/");
                    if (slashPos == std::string::npos)
                    {
                        //leaf directory, end here
                        std::string optionName = path;
                        actualPath += optionName;
                        if (actual->childrenSubMenus.find(optionName) == actual->childrenSubMenus.end())
                        {
                            actual->childrenSubMenus[optionName] = { actualPath, pair.second};
                        }
                        path = "";
                        break;
                    }
                    else
                    {
                        //directory, we create it if not present
                        std::string dirName = path.substr(0, slashPos);

                        if (dirName.size() <= 0)
                        {
                            GESA_WARNING("FileOptionsMenu::buildOptionsTree - Ignoring submenu entry with path " << pair.first << " path not valid");
                            break;
                        }

                        actualPath += dirName+"/";
                        if (actual->childrenSubMenus.find(dirName) == actual->childrenSubMenus.end())
                        {
                            actual->childrenSubMenus[dirName] = { actualPath };
                        }

                        actual = &actual->childrenSubMenus[dirName];
                        path = path.substr(slashPos + 1, path.size() - slashPos - 1);
                    }

                }
            }
        }
    }
}