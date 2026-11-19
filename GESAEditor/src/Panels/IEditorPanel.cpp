#include "Panels/IEditorPanel.h"

namespace GESA
{
	namespace Editor
	{
		void IEditorPanel::setActive(bool a)
		{
			_active = a;
		}

		bool IEditorPanel::getActive()
		{
			return _active;
		}

		void IEditorPanel::setProject(EditorProject* project)
		{ 
			_project = project;
		}
	}
}
