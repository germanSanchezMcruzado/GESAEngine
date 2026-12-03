#include <imgui.h>

#include "interfaces/NameFactory.h"
#include "Panels/GameObjectInspectorPanel.h"
#include "GameObject.h"
#include "Component.h"
#include "EditorEvents.h"
#include "interfaces/EventBus.h"
#include "PropertyDrawer.h"

namespace GESA
{
	namespace Editor
	{
		GameObjectInspectorPanel::GameObjectInspectorPanel()
		{
			_selectedGO = nullptr;
		}

		void GameObjectInspectorPanel::onInit()
		{
			_selectedGoSuscriptionId = GESA::Event::EventBus::subscribe<GESA::Editor::Event::GameObjectSelectedEvent>(
				[this](const GESA::Editor::Event::GameObjectSelectedEvent& event)
				{
					setSelectedGameObject(event.gO);
				}
			);
		}

		void GameObjectInspectorPanel::onDraw()
		{
			ImGui::Begin("Inspector");

			if (_selectedGO != nullptr)
			{
				drawHeader();
				drawComponents();
				drawAddComponentButton();
			}
			else
			{
				ImGui::TextDisabled("No GameObject selected");
			}

			drawAddComponentPopup();

			ImGui::End();
		}

		void GameObjectInspectorPanel::onDestroy()
		{
			_selectedGO = nullptr;
			GESA::Event::EventBus::unsubscribe<GESA::Editor::Event::GameObjectSelectedEvent>(_selectedGoSuscriptionId);
		}

		void GameObjectInspectorPanel::setSelectedGameObject(Scene::GameObject* go)
		{
			_selectedGO = go;
		}

		void GameObjectInspectorPanel::drawHeader()
		{
			ImGui::Text("%s", _selectedGO->getName().c_str());
			ImGui::Separator();
		}

		void GameObjectInspectorPanel::drawComponents()
		{
			const std::unordered_map<std::type_index, Scene::Component*> components = _selectedGO->getAllComponents();

			for (std::unordered_map<std::type_index, Scene::Component*>::const_iterator it = components.begin(); it != components.end(); ++it)
			{
				drawComponent(it->second);
			}
		}

		void GameObjectInspectorPanel::drawComponent(Scene::Component* comp)
		{
			ImGui::PushID(comp);

			std::string compName = NameFactory<Scene::IComponent>::getName(std::type_index(typeid(*comp)));

			bool open = ImGui::CollapsingHeader(compName.c_str(), ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_AllowOverlap);

			// delete button
			ImGui::SameLine(ImGui::GetWindowWidth() - 30.0f);
			if (ImGui::SmallButton("X"))
			{
				if (_selectedGO)
				{
					_selectedGO->removeComponent(typeid(*comp));
				}
			}

			if (open)
			{
				drawComponentProperties(comp);
			}

			ImGui::PopID();
			ImGui::Spacing();
		}

		void GameObjectInspectorPanel::drawComponentProperties(Scene::Component* comp)
		{
			// Use BeginTable with 2 columns: property name | value input
			if (ImGui::BeginTable("##props", 2, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_Resizable))
			{
				ImGui::TableSetupColumn("Property", ImGuiTableColumnFlags_WidthFixed, 120.0f);
				ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);

				const std::unordered_map<std::string, Serializable::PropertyInfo>* registryMap = Serializable::SerializableRegistry::getProperties(typeid(*comp));

				if (!registryMap) return;

				for (std::pair<std::string, Serializable::PropertyInfo> pair : *registryMap)
				{
					if (!pair.second.exposed) continue;
					drawComponentProperty(pair.second,pair.second.getter(comp));
				}

				ImGui::EndTable();
			}
		}

		void GameObjectInspectorPanel::drawComponentProperty(Serializable::PropertyInfo& info,void *obj)
		{
			//if its leaf node we just draw it
			const std::unordered_map<std::string, Serializable::PropertyInfo>* registryMap = Serializable::SerializableRegistry::getProperties(info.type);

			ImGui::TableNextRow();
			ImGui::TableNextColumn();

			if (!registryMap)
			{
				ImGui::Text(info.name.c_str());
				ImGui::TableNextColumn();
				
				PropertyDrawer::DrawFunc func =  PropertyDrawer::getDrawFunc(info.type);

				if (func && info.exposed)
				{
					func(info.name,info.getter(obj));
				}

				return;
			}

			//its not leaf node

			bool posOpen = ImGui::TreeNodeEx(info.name.c_str(), ImGuiTreeNodeFlags_SpanAvailWidth);
			ImGui::TableNextColumn();
			
			if (posOpen)
			{
				for (std::pair<std::string, Serializable::PropertyInfo> pair : *registryMap)
				{
					if (!pair.second.exposed) continue;
					drawComponentProperty(pair.second, pair.second.getter(obj));
				}
				ImGui::TreePop();
			}
			
		}

		void GameObjectInspectorPanel::drawAddComponentButton()
		{
			ImGui::Spacing();
			ImGui::Separator();
			ImGui::Spacing();

			float buttonWidth = ImGui::GetContentRegionAvail().x * 0.6f;
			ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (ImGui::GetContentRegionAvail().x - buttonWidth) * 0.5f);
			if (ImGui::Button("Add Component", ImVec2(buttonWidth, 30.0f)))
			{
				ImGui::OpenPopup("##AddComponentMenu");
			}
		}

		void GameObjectInspectorPanel::drawAddComponentPopup()
		{
			if (ImGui::BeginPopup("##AddComponentMenu"))
			{
				std::unordered_map<std::type_index, std::function<Containers::IPool*()>>& compsMap = Scene::ComponentRegistry::getLoaderMap();

				ImGui::BeginChild("##scroll", ImVec2(200.0f, 150.0f));

				for (std::unordered_map<std::type_index, std::function<Containers::IPool*()>>::iterator it = compsMap.begin(); it != compsMap.end(); ++it)
				{
					std::string compMapName = NameFactory<Scene::IComponent>::getName(it->first);
					if (ImGui::MenuItem(compMapName.c_str()))
					{
						if (_selectedGO)
						{
							_selectedGO->addComponent(it->first);
						}
					}
				}

				ImGui::EndChild();
				ImGui::EndPopup();
			}
		}
	}
}