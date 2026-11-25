#pragma once
#include <typeindex>

#include "Panels/IEditorPanel.h"
#include "interfaces/Serializable.h"
#include "PanelsRegistry.h"

namespace GESA
{
	namespace Scene
	{
		class GameObject;
		class Component;
	}

	namespace Editor
	{
		/// <summary>
		/// Class that holds the logic of object data visualization, modifies object data , visualizes it and 
		/// manages the events to communicate with other panels.
		/// It draws recursively all properties (public) fomr each component to set and get them
		/// </summary>
		class GameObjectInspectorPanel : public IEditorPanel
		{
			public:
				GameObjectInspectorPanel();
				~GameObjectInspectorPanel() override = default;

				void onInit() override;
				void onDraw() override;
				void onDestroy() override;

				void setSelectedGameObject(Scene::GameObject* go);

			private:
				void drawHeader();
				void drawComponents();
				void drawComponent(Scene::Component* comp);
				void drawComponentProperties(Scene::Component* comp);
				void drawComponentProperty(Serializable::PropertyInfo& info, void *obj);
				void drawAddComponentButton();
				void drawAddComponentPopup();

				Scene::GameObject* _selectedGO;
				uint64_t _selectedGoSuscriptionId;
		};

		REGISTER_EDITOR_PANEL(GameObjectInspectorPanel)
	}
}