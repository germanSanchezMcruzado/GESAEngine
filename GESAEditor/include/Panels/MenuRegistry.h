#pragma once
#include <string>
#include <vector>
#include <functional>

namespace GESA
{
    namespace Editor
    {
        template<typename... Args>
        struct MenuNode
        {
            std::string label;
            std::vector<MenuNode<Args...>> children;
            std::function<void(Args...)> callback;
            bool isLeaf = false;
        };

        template<typename Domain, typename... Args>
        class MenuRegistry
        {
            public:
                static void registerOption(const std::string& path, std::function<void(Args...)> callback);
                static MenuNode<Args...>& getRoot();

            private:
                static void insertNode(MenuNode<Args...>& node, const std::string& path, std::function<void(Args...)> cb);
        };

        // --- Implementation ---

        template<typename Domain, typename... Args>
        void MenuRegistry<Domain, Args...>::registerOption(const std::string& path, std::function<void(Args...)> callback)
        {
            insertNode(getRoot(), path, callback);
        }

        template<typename Domain, typename... Args>
        MenuNode<Args...>& MenuRegistry<Domain, Args...>::getRoot()
        {
            static MenuNode<Args...> root;
            return root;
        }

        template<typename Domain, typename... Args>
        void MenuRegistry<Domain, Args...>::insertNode(MenuNode<Args...>& node, const std::string& path, std::function<void(Args...)> cb)
        {
            size_t slash = path.find('/');
            if (slash == std::string::npos)
            {
                MenuNode<Args...> leaf;
                leaf.label = path;
                leaf.callback = cb;
                leaf.isLeaf = true;
                node.children.push_back(leaf);
                return;
            }

            std::string segment = path.substr(0, slash);
            std::string rest = path.substr(slash + 1);

            for (size_t i = 0; i < node.children.size(); i++)
            {
                if (node.children[i].label == segment && !node.children[i].isLeaf)
                {
                    insertNode(node.children[i], rest, cb);
                    return;
                }
            }

            MenuNode<Args...> child;
            child.label = segment;
            node.children.push_back(child);
            insertNode(node.children.back(), rest, cb);
        }

        #define _MENU_REG_CONCAT_IMPL(a, b) a##b
        #define _MENU_REG_CONCAT(a, b) _MENU_REG_CONCAT_IMPL(a, b)

        #define REGISTER_MENU_OPTION(DomainClass, menuPath, cb) \
            static bool _MENU_REG_CONCAT(_menuReg_, __LINE__) = []() { \
                GESA::Editor::MenuRegistry<DomainClass>::registerOption(menuPath, cb); \
                return true; \
            }()

        #define REGISTER_MENU_OPTION_ARGS(DomainClass, ArgsType, menuPath, cb) \
            static bool _MENU_REG_CONCAT(_menuReg_, __LINE__) = []() { \
                GESA::Editor::MenuRegistry<DomainClass, ArgsType>::registerOption(menuPath, cb); \
                return true; \
            }()
    }
}