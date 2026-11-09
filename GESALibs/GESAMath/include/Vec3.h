#pragma once
#include <glm/glm.hpp>
#include "interfaces/Serializable.h"

namespace GESA
{
	namespace Math
	{
		struct Vec3
		{
			SERIALIZABLE(Vec3)

			PROPERTY(float, x, 0)
			PROPERTY(float, y, 0)
			PROPERTY(float, z, 0)

			Vec3() : x(0.0f), y(0.0f), z(0.0f) {}
			Vec3(float x, float y, float z) : x(x), y(y), z(z) {}
			Vec3(const glm::vec3& v) : x(v.x), y(v.y), z(v.z) {}

			operator glm::vec3() const { return glm::vec3(x, y, z); }

			Vec3 operator+(const Vec3& o) const { return Vec3(glm::vec3(*this) + glm::vec3(o)); }
			Vec3 operator-(const Vec3& o) const { return Vec3(glm::vec3(*this) - glm::vec3(o)); }
			Vec3 operator*(float s) const { return Vec3(glm::vec3(*this) * s); }
			Vec3 operator/(float s) const { return Vec3(glm::vec3(*this) / s); }
			Vec3 operator-() const { return Vec3(-x, -y, -z); }

			Vec3& operator+=(const Vec3& o) { *this = *this + o; return *this; }
			Vec3& operator-=(const Vec3& o) { *this = *this - o; return *this; }
			Vec3& operator*=(float s) { *this = *this * s; return *this; }
			Vec3& operator/=(float s) { *this = *this / s; return *this; }

			bool operator==(const Vec3& o) const { return x == o.x && y == o.y && z == o.z; }
			bool operator!=(const Vec3& o) const { return !(*this == o); }

			float& operator[](int i) { return (&x)[i]; }
			const float& operator[](int i) const { return (&x)[i]; }

			float length() const { return glm::length(glm::vec3(*this)); }
			float lengthSquared() const { return glm::dot(glm::vec3(*this), glm::vec3(*this)); }
			float distance(const Vec3& o) const { return glm::distance(glm::vec3(*this), glm::vec3(o)); }
			Vec3 normalized() const { return Vec3(glm::normalize(glm::vec3(*this))); }
			Vec3 reflect(const Vec3& normal) const { return Vec3(glm::reflect(glm::vec3(*this), glm::vec3(normal))); }
			Vec3 abs() const { return Vec3(glm::abs(x), glm::abs(y), glm::abs(z)); }
			Vec3 clamp(const Vec3& minV, const Vec3& maxV) const { return Vec3(glm::clamp(glm::vec3(*this), glm::vec3(minV), glm::vec3(maxV))); }

			static float dot(const Vec3& a, const Vec3& b) { return glm::dot(glm::vec3(a), glm::vec3(b)); }
			static Vec3 cross(const Vec3& a, const Vec3& b) { return Vec3(glm::cross(glm::vec3(a), glm::vec3(b))); }
			static Vec3 lerp(const Vec3& a, const Vec3& b, float t) { return Vec3(glm::mix(glm::vec3(a), glm::vec3(b), t)); }
			static Vec3 min(const Vec3& a, const Vec3& b) { return Vec3(glm::min(glm::vec3(a), glm::vec3(b))); }
			static Vec3 max(const Vec3& a, const Vec3& b) { return Vec3(glm::max(glm::vec3(a), glm::vec3(b))); }
			static Vec3 zero() { return Vec3(0.0f, 0.0f, 0.0f); }
			static Vec3 one() { return Vec3(1.0f, 1.0f, 1.0f); }
			static Vec3 up() { return Vec3(0.0f, 1.0f, 0.0f); }
			static Vec3 right() { return Vec3(1.0f, 0.0f, 0.0f); }
			static Vec3 forward() { return Vec3(0.0f, 0.0f, -1.0f); }
		};

		REGISTER_SERIALIZABLE(Vec3)
		
	}
}