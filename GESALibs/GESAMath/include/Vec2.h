#pragma once
#include <glm/glm.hpp>

#include "types/InputVec2.h"
#include "interfaces/Serializable.h"

namespace GESA
{
	namespace Math
	{
		struct Vec2
		{
			SERIALIZABLE(Vec2)
			PROPERTY(float, x, 0)
			PROPERTY(float, y, 0)

			Vec2() : x(0.0f), y(0.0f) {}
			Vec2(float x, float y) : x(x), y(y) {}
			Vec2(const glm::vec2& v) : x(v.x), y(v.y) {}
			Vec2(const Input::InputVec2& v) : x(v.x), y(v.y) {}

			operator glm::vec2() const { return glm::vec2(x, y); }
			operator Input::InputVec2() const { return Input::InputVec2(x, y); }

			Vec2 operator+(const Vec2& o) const { return Vec2(glm::vec2(*this) + glm::vec2(o)); }
			Vec2 operator-(const Vec2& o) const { return Vec2(glm::vec2(*this) - glm::vec2(o)); }
			Vec2 operator*(float s) const { return Vec2(glm::vec2(*this) * s); }
			Vec2 operator/(float s) const { return Vec2(glm::vec2(*this) / s); }
			Vec2 operator-() const { return Vec2(-x, -y); }

			Vec2& operator+=(const Vec2& o) { *this = *this + o; return *this; }
			Vec2& operator-=(const Vec2& o) { *this = *this - o; return *this; }
			Vec2& operator*=(float s) { *this = *this * s; return *this; }
			Vec2& operator/=(float s) { *this = *this / s; return *this; }

			bool operator==(const Vec2& o) const { return x == o.x && y == o.y; }
			bool operator!=(const Vec2& o) const { return !(*this == o); }

			float& operator[](int i) { return (&x)[i]; }
			const float& operator[](int i) const { return (&x)[i]; }

			float length() const { return glm::length(glm::vec2(*this)); }
			float lengthSquared() const { return glm::dot(glm::vec2(*this), glm::vec2(*this)); }
			float distance(const Vec2& o) const { return glm::distance(glm::vec2(*this), glm::vec2(o)); }
			Vec2 normalized() const { return Vec2(glm::normalize(glm::vec2(*this))); }
			Vec2 reflect(const Vec2& normal) const { return Vec2(glm::reflect(glm::vec2(*this), glm::vec2(normal))); }
			Vec2 abs() const { return Vec2(glm::abs(x), glm::abs(y)); }
			Vec2 clamp(const Vec2& minV, const Vec2& maxV) const { return Vec2(glm::clamp(glm::vec2(*this), glm::vec2(minV), glm::vec2(maxV))); }

			static float dot(const Vec2& a, const Vec2& b) { return glm::dot(glm::vec2(a), glm::vec2(b)); }
			static Vec2 lerp(const Vec2& a, const Vec2& b, float t) { return Vec2(glm::mix(glm::vec2(a), glm::vec2(b), t)); }
			static Vec2 min(const Vec2& a, const Vec2& b) { return Vec2(glm::min(glm::vec2(a), glm::vec2(b))); }
			static Vec2 max(const Vec2& a, const Vec2& b) { return Vec2(glm::max(glm::vec2(a), glm::vec2(b))); }
			static Vec2 zero() { return Vec2(0.0f, 0.0f); }
			static Vec2 one() { return Vec2(1.0f, 1.0f); }
		};

		REGISTER_SERIALIZABLE(Vec2)
	}
}