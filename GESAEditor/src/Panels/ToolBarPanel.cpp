#include <imgui.h>

#include "interfaces/Log.h"
#include "Panels/ToolBarPanel.h"
#include "interfaces/EventBus.h"
#include "EditorEvents.h"

namespace GESA
{
    namespace Editor
    {
        ToolBarPanel::ToolBarPanel(int h)
        {
            _height = h;
        }

        void ToolBarPanel::onInit()
        {

        }

        void ToolBarPanel::onDraw()
        {
            ImGuiViewport* viewport = ImGui::GetMainViewport();

            ImGui::SetNextWindowPos(viewport->WorkPos);
            ImGui::SetNextWindowSize(ImVec2(viewport->WorkSize.x, (float)_height));

            ImGuiWindowFlags flags = ImGuiWindowFlags_NoResize
                | ImGuiWindowFlags_NoMove
                | ImGuiWindowFlags_NoCollapse
                | ImGuiWindowFlags_NoTitleBar
                | ImGuiWindowFlags_NoDocking
                | ImGuiWindowFlags_NoScrollbar;

            ImGui::Begin("##Toolbar", nullptr, flags);

            drawRoots();
 
            ImGui::End();
        }

        void ToolBarPanel::onDestroy()
        {

        }

        void ToolBarPanel::drawRoots()
        {
            ToolBarMenuNode& root = MenuRegistry<ToolBarPanel>::getRoot();

            for (size_t i = 0; i < root.children.size(); i++)
            {
                ToolBarMenuNode& n = root.children[i];
        
                if (ImGui::Button(n.label.c_str()))
                {
                    if (!n.isLeaf)
                    {
                        ImGui::OpenPopup(n.label.c_str());
                    }
                    else
                    {
                        n.callback();
                    }               
                }

                if (!n.isLeaf && ImGui::BeginPopup(n.label.c_str()))
                {
                    drawPopup(n);
                    ImGui::EndPopup();
                }

                ImGui::SameLine();
            }
        }

        void ToolBarPanel::drawPopup(ToolBarMenuNode& popupNode)
        {
            for (size_t i = 0; i < popupNode.children.size(); i++)
            {
                ToolBarMenuNode& n = popupNode.children[i];
                if (n.isLeaf)
                {
                    if (ImGui::MenuItem(n.label.c_str()))
                    {
                        n.callback();
                    }
                }
                else
                {
                    if (ImGui::BeginMenu(n.label.c_str()))
                    {
                        drawPopup(n);
                        ImGui::EndMenu();
                    }
                }
            }
        }

        //Register options
        REGISTER_TOOLBAR_OPTION("File/Save", []() {
            Event::EventBus::publish<ProjectSavedEvent>({});
            GESA_LOG("Saving project...");
        });

        REGISTER_TOOLBAR_OPTION("Options/Settings", []() {
            {
                Event::EventBus::publish<SettingsOpenedEvent>({});
            }
        });

    }
}