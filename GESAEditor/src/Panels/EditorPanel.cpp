#include "Panels/EditorPanel.h"
#include "Elements/EditorElement.h"

namespace GESA
{
	namespace Editor
	{
		EditorPanel::EditorPanel(const std::string& name) : IEditorSystem(name)
		{
		}

		void EditorPanel::onInit()
		{
		}

		void EditorPanel::onDraw()
		{
		}

		void EditorPanel::onDestroy()
		{
		}

		void EditorPanel::addChild(IEditorSystem* child)
		{
			if (!child)
			{
				return;
			}

			// Only accepts EditorElement or derived
			EditorElement* element = dynamic_cast<EditorElement*>(child);
			if (!element)
			{
				return;
			}

			IEditorSystem::addChild(child);
		}

		void EditorPanel::removeChild(IEditorSystem* child)
		{
			if (!child)
			{
				return;
			}

			EditorElement* element = dynamic_cast<EditorElement*>(child);
			if (!element)
			{
				return;
			}

			IEditorSystem::removeChild(child);
		}
	}
}
