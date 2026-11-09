#pragma once
#include <glm/glm.hpp>
#include "interfaces/Serializable.h"

namespace GESA
{
	namespace Math
	{
		struct Vec4
		{
			SERIALIZABLE(Vec4)

			PROPERTY(float, x, 0)
			PROPERTY(float, y, 0)
			PROPERTY(float, z, 0)
			PROPERTY(float,w,0)


			Vec4() : x(0.0f), y(0.0f), z(0.0f), w(0.0f) {}
			Vec4(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}
			Vec4(const glm::vec4& v) : x(v.x), y(v.y), z(v.z), w(v.w) {}

			operator glm::vec4() const { return glm::vec4(x, y, z, w); }

			Vec4 operator+(const Vec4& o) const { return Vec4(glm::vec4(*this) + glm::vec4(o)); }
			Vec4 operator-(const Vec4& o) const { return Vec4(glm::vec4(*this) - glm::vec4(o)); }
			Vec4 operator*(float s) const { return Vec4(glm::vec4(*this) * s); }
			Vec4 operator/(float s) const { return Vec4(glm::vec4(*this) / s); }
			Vec4 operator-() const { return Vec4(-x, -y, -z, -w); }

			Vec4& operator+=(const Vec4& o) { *this = *this + o; return *this; }
			Vec4& operator-=(const Vec4& o) { *this = *this - o; return *this; }
			Vec4& operator*=(float s) { *this = *this * s; return *this; }
			Vec4& operator/=(float s) { *this = *this / s; return *this; }

			bool operator==(const Vec4& o) const { return x == o.x && y == o.y && z == o.z && w == o.w; }
			bool operator!=(const Vec4& o) const { return !(*this == o); }

			float& operator[](int i) { return (&x)[i]; }
			const float& operator[](int i) const { return (&x)[i]; }

			float length() const { return glm::length(glm::vec4(*this)); }
			float lengthSquared() const { return glm::dot(glm::vec4(*this), glm::vec4(*this)); }
			float distance(const Vec4& o) const { return glm::distance(glm::vec4(*this), glm::vec4(o)); }
			Vec4 normalized() const { return Vec4(glm::normalize(glm::vec4(*this))); }
			Vec4 abs() const { return Vec4(glm::abs(x), glm::abs(y), glm::abs(z), glm::abs(w)); }
			Vec4 clamp(const Vec4& minV, const Vec4& maxV) const { return Vec4(glm::clamp(glm::vec4(*this), glm::vec4(minV), glm::vec4(maxV))); }

			static float dot(const Vec4& a, const Vec4& b) { return glm::dot(glm::vec4(a), glm::vec4(b)); }
			static Vec4 lerp(const Vec4& a, const Vec4& b, float t) { return Vec4(glm::mix(glm::vec4(a), glm::vec4(b), t)); }
			static Vec4 min(const Vec4& a, const Vec4& b) { return Vec4(glm::min(glm::vec4(a), glm::vec4(b))); }
			static Vec4 max(const Vec4& a, const Vec4& b) { return Vec4(glm::max(glm::vec4(a), glm::vec4(b))); }
			static Vec4 zero() { return Vec4(0.0f, 0.0f, 0.0f, 0.0f); }
			static Vec4 one() { return Vec4(1.0f, 1.0f, 1.0f, 1.0f); }
		};

		REGISTER_SERIALIZABLE(Vec4)
	}
}