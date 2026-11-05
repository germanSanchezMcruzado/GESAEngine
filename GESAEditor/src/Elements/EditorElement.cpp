#include "Elements/EditorElement.h"

namespace GESA
{
	namespace Editor
	{
		EditorElement::EditorElement(const std::string& name) : IEditorSystem(name)
		{
		}

		void EditorElement::onInit()
		{
		}

		void EditorElement::onDraw()
		{
		}

		void EditorElement::onDestroy()
		{
		}

		void EditorElement::addChild(IEditorSystem* child)
		{
			if (!child)
			{
				return;
			}

			// Only accepts other EditorElement or derived
			EditorElement* element = dynamic_cast<EditorElement*>(child);
			if (!element)
			{
				return;
			}

			IEditorSystem::addChild(child);
		}

		void EditorElement::removeChild(IEditorSystem* child)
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
