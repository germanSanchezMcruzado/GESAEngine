#include "IEditorSystem.h"
#include <algorithm>

namespace GESA
{
	namespace Editor
	{
		IEditorSystem::IEditorSystem(const std::string& name) : _name(name)
		{
		}

		void IEditorSystem::addChild(IEditorSystem* child)
		{
			if (!child)
			{
				return;
			}

			if (child == this)
			{
				return;
			}

			std::vector<IEditorSystem*>::iterator it = std::find(_children.begin(), _children.end(), child);
			if (it != _children.end())
			{
				return;
			}

			child->_parent = this;
			_children.push_back(child);
		}

		void IEditorSystem::removeChild(IEditorSystem* child)
		{
			if (!child)
			{
				return;
			}

			std::vector<IEditorSystem*>::iterator it = std::find(_children.begin(), _children.end(), child);
			if (it == _children.end())
			{
				return;
			}

			(*it)->_parent = nullptr;
			_children.erase(it);
		}

		const std::string& IEditorSystem::getName() const
		{
			return _name;
		}

		bool IEditorSystem::isVisible() const
		{
			return _visible;
		}

		void IEditorSystem::setVisible(bool visible)
		{
			_visible = visible;
		}

		IEditorSystem* IEditorSystem::getParent() const
		{
			return _parent;
		}

		const std::vector<IEditorSystem*>& IEditorSystem::getChildren() const
		{
			return _children;
		}
	}
}
