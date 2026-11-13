#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include "Vec3.h"

namespace GESA
{
	namespace Math
	{
		struct Quaternion
		{
			SERIALIZABLE(Quaternion)

			PROPERTY(float, x, 0)
			PROPERTY(float, y, 0)
			PROPERTY(float, z, 0)
			PROPERTY(float, w ,0)

			Quaternion() : x(0.0f), y(0.0f), z(0.0f), w(1.0f) {}
			Quaternion(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}
			Quaternion(const glm::quat& q) : x(q.x), y(q.y), z(q.z), w(q.w) {}

			operator glm::quat() const { return glm::quat(w, x, y, z); }

			Quaternion operator*(const Quaternion& o) const { return Quaternion(glm::quat(*this) * glm::quat(o)); }
			Vec3 operator*(const Vec3& v) const { return Vec3(glm::quat(*this) * glm::vec3(v)); }

			float length() const { return glm::length(glm::quat(*this)); }
			Quaternion normalized() const { return Quaternion(glm::normalize(glm::quat(*this))); }
			Quaternion inverse() const { return Quaternion(glm::inverse(glm::quat(*this))); }
			Quaternion conjugate() const { return Quaternion(glm::conjugate(glm::quat(*this))); }
			Vec3 eulerAngles() const { return Vec3(glm::eulerAngles(glm::quat(*this))); }
			Vec3 forward() const { return (*this) * Vec3(0.0f, 0.0f, -1.0f); }
			Vec3 up() const { return (*this) * Vec3(0.0f, 1.0f, 0.0f); }
			Vec3 right() const { return (*this) * Vec3(1.0f, 0.0f, 0.0f); }

			static Quaternion identity() { return Quaternion(); }
			static float dot(const Quaternion& a, const Quaternion& b) { return glm::dot(glm::quat(a), glm::quat(b)); }
			static Quaternion fromEuler(float pitch, float yaw, float roll) { return Quaternion(glm::quat(glm::vec3(pitch, yaw, roll))); }
			static Quaternion fromAxisAngle(const Vec3& axis, float angleRadians) { return Quaternion(glm::angleAxis(angleRadians, glm::vec3(axis))); }
			static Quaternion lookAt(const Vec3& forward, const Vec3& up) { return Quaternion(glm::quatLookAt(glm::vec3(forward), glm::vec3(up))); }
			static Quaternion slerp(const Quaternion& a, const Quaternion& b, float t) { return Quaternion(glm::slerp(glm::quat(a), glm::quat(b), t)); }
			static Quaternion lerp(const Quaternion& a, const Quaternion& b, float t) { return Quaternion(glm::lerp(glm::quat(a), glm::quat(b), t)); }
		};

		REGISTER_SERIALIZABLE(Quaternion)
	}
}