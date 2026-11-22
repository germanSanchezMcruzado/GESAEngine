#include <algorithm>

#include "Transform.h"
#include "interfaces/Log.h"
#include "Scenes.h"


namespace GESA
{
	namespace Scene
	{

		// IBehaviour
		void Transform::setup()
		{
			//this is called after deserializing

			if (_parentId != UINT64_MAX)
			{
				GameObject* g = Scenes::getGameObjectBySceneId(_parentId, getGameObject()->getSceneId());
				if (g != nullptr)
				{
					Transform* pT = g->getComponent<Transform>();
					if (pT != nullptr)
					{
						setParent(pT);
					}
				}
			}

			updateWorldFromLocal();
		}

		// Local getters
		const Math::Vec3& Transform::getLocalPosition() const
		{
			return _localPosition;
		}

		const Math::Quaternion& Transform::getLocalRotation() const
		{
			return _localRotation;
		}

		const Math::Vec3& Transform::getLocalScale() const
		{
			return _localScale;
		}

		// Local setters
		void Transform::setLocalPosition(const Math::Vec3& position)
		{
			_localPosition = position;
			updateWorldFromLocal();
			propagateToChildren();
		}

		void Transform::setLocalRotation(const Math::Quaternion& rotation)
		{
			_localRotation = rotation;
			updateWorldFromLocal();
			propagateToChildren();
		}

		void Transform::setLocalScale(const Math::Vec3& scale)
		{
			_localScale = scale;
			updateWorldFromLocal();
			propagateToChildren();
		}

		// World getters
		Math::Vec3 Transform::getPosition() const
		{
			return _worldPosition;
		}

		Math::Quaternion Transform::getRotation() const
		{
			return _worldRotation;
		}

		Math::Vec3 Transform::getLossyScale() const
		{
			return _worldScale;
		}

		// World setters
		void Transform::setPosition(const Math::Vec3& position)
		{
			if (_parent != nullptr)
			{
				Math::Quaternion parentInvRot = _parent->_worldRotation.inverse();
				Math::Vec3 diff = position - _parent->_worldPosition;
				Math::Vec3 unscaled = parentInvRot * diff;

				_localPosition = Math::Vec3(
					unscaled.x / _parent->_worldScale.x,
					unscaled.y / _parent->_worldScale.y,
					unscaled.z / _parent->_worldScale.z
				);
			}
			else
			{
				_localPosition = position;
			}

			updateWorldFromLocal();
			propagateToChildren();
		}

		void Transform::setRotation(const Math::Quaternion& rotation)
		{
			if (_parent != nullptr)
			{
				_localRotation = (_parent->_worldRotation.inverse() * rotation).normalized();
			}
			else
			{
				_localRotation = rotation;
			}

			updateWorldFromLocal();
			propagateToChildren();
		}

		// Local direction vectors (from world rotation)
		Math::Vec3 Transform::forward() const
		{
			return _worldRotation.forward();
		}

		Math::Vec3 Transform::right() const
		{
			return _worldRotation.right();
		}

		Math::Vec3 Transform::up() const
		{
			return _worldRotation.up();
		}

		// Hierarchy
		Transform* Transform::getParent() const
		{
			return _parent;
		}

		void Transform::setParent(Transform* parent)
		{
			if (parent == this)
			{
				GESA_WARNING("Transform::setParent - cannot parent to itself");
				return;
			}

			// Check circular dependency
			Transform* check = parent;
			while (check != nullptr)
			{
				if (check == this)
				{
					GESA_WARNING("Transform::setParent - circular parent detected");
					return;
				}
				check = check->_parent;
			}

			// Cache current world transform
			Math::Vec3 currentWorldPos = _worldPosition;
			Math::Quaternion currentWorldRot = _worldRotation;

			// Remove from old parent
			if (_parent != nullptr)
			{
				_parent->removeChild(this);
			}

			_parent = parent;

			// Track parent id for serialization
			if (_parent != nullptr)
			{
				_parentId = _parent->getGameObject()->getId();
			}
			else
			{
				_parentId = UINT64_MAX;
			}

			// Add to new parent
			if (_parent != nullptr)
			{
				_parent->addChild(this);
			}

			// Recompute local so world stays the same
			setPosition(currentWorldPos);
			setRotation(currentWorldRot);
		}

		size_t Transform::getChildCount() const
		{
			return _children.size();
		}

		Transform* Transform::getChild(size_t index) const
		{
			if (index >= _children.size())
			{
				GESA_WARNING("Transform::getChild - index out of bounds");
				return nullptr;
			}
			return _children[index];
		}

		// Private
		void Transform::addChild(Transform* child)
		{
			_children.push_back(child);
		}

		void Transform::removeChild(Transform* child)
		{
			std::vector<Transform*>::iterator it = std::find(_children.begin(), _children.end(), child);
			if (it != _children.end())
			{
				_children.erase(it);
			}
		}

		void Transform::updateWorldFromLocal()
		{
			if (_parent != nullptr)
			{
				_worldRotation = (_parent->_worldRotation * _localRotation).normalized();

				Math::Vec3 scaledLocal = Math::Vec3(
					_localPosition.x * _parent->_worldScale.x,
					_localPosition.y * _parent->_worldScale.y,
					_localPosition.z * _parent->_worldScale.z
				);

				_worldPosition = _parent->_worldPosition + (_parent->_worldRotation * scaledLocal);

				_worldScale = Math::Vec3(
					_parent->_worldScale.x * _localScale.x,
					_parent->_worldScale.y * _localScale.y,
					_parent->_worldScale.z * _localScale.z
				);
			}
			else
			{
				_worldPosition = _localPosition;
				_worldRotation = _localRotation;
				_worldScale = _localScale;
			}
		}

		void Transform::propagateToChildren()
		{
			for (size_t i = 0; i < _children.size(); ++i)
			{
				_children[i]->updateWorldFromLocal();
				_children[i]->propagateToChildren();
			}
		}
	}
}