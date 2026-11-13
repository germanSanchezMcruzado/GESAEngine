#pragma once
#include "Component.h"
#include "interfaces/Serializable.h"
#include "GESAMath.h"
#include "containers/Pool.h"
#include "interfaces/NameFactory.h"
#include "interfaces/IScene.h"

namespace GESA
{
	namespace Scene
	{
		class Transform : public Component
		{
			SERIALIZABLE(Transform)

			public:

				Transform() = default;
				~Transform() override = default;

				// Local getters
				const Math::Vec3& getLocalPosition() const;
				const Math::Quaternion& getLocalRotation() const;
				const Math::Vec3& getLocalScale() const;

				// Local setters
				void setLocalPosition(const Math::Vec3& position);
				void setLocalRotation(const Math::Quaternion& rotation);
				void setLocalScale(const Math::Vec3& scale);

				// World getters
				Math::Vec3 getPosition() const;
				Math::Quaternion getRotation() const;
				Math::Vec3 getLossyScale() const;

				// World setters
				void setPosition(const Math::Vec3& position);
				void setRotation(const Math::Quaternion& rotation);

				// Local direction vectors
				Math::Vec3 forward() const;
				Math::Vec3 right() const;
				Math::Vec3 up() const;

				// Hierarchy
				Transform* getParent() const;
				void setParent(Transform* parent);

				size_t getChildCount() const;
				Transform* getChild(size_t index) const;

				void setup(); //resolves parent from _parentId after deserialization

			private:

				void addChild(Transform* child);
				void removeChild(Transform* child);

				void updateWorldFromLocal();
				void propagateToChildren();

				// Serializable properties (local space)
				PROPERTY(Math::Vec3, _localPosition, Math::Vec3(0.0f, 0.0f, 0.0f))
				PROPERTY(Math::Quaternion, _localRotation, Math::Quaternion())
				PROPERTY(Math::Vec3, _localScale, Math::Vec3(1.0f, 1.0f, 1.0f))

				// Cached world space (not serialized)
				Math::Vec3 _worldPosition;
				Math::Quaternion _worldRotation;
				Math::Vec3 _worldScale = Math::Vec3(1.0f, 1.0f, 1.0f);

				// Hierarchy
				Transform* _parent = nullptr;
				std::vector<Transform*> _children;
				PROPERTY(uint64_t, _parentId, UINT64_MAX, false) //for loading unloading
		};
		
		REGISTER_COMPONENT(Transform, 512)
		REGISTER_SERIALIZABLE(Transform)
	}
}