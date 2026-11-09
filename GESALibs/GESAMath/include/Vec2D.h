#pragma once
#include <glm/glm.hpp>

#include "interfaces/Serializable.h"

namespace GESA
{
	namespace Math
	{
		struct Vec2D
		{
			SERIALIZABLE(Vec2D)

			PROPERTY(double, x, 0)
			PROPERTY(double, y, 0)


			Vec2D() : x(0.0), y(0.0) {}
			Vec2D(double x, double y) : x(x), y(y) {}
			Vec2D(const glm::dvec2& v) : x(v.x), y(v.y) {}

			operator glm::dvec2() const { return glm::dvec2(x, y); }

			Vec2D operator+(const Vec2D& o) const { return Vec2D(glm::dvec2(*this) + glm::dvec2(o)); }
			Vec2D operator-(const Vec2D& o) const { return Vec2D(glm::dvec2(*this) - glm::dvec2(o)); }
			Vec2D operator*(double s) const { return Vec2D(glm::dvec2(*this) * s); }
			Vec2D operator/(double s) const { return Vec2D(glm::dvec2(*this) / s); }
			Vec2D operator-() const { return Vec2D(-x, -y); }

			Vec2D& operator+=(const Vec2D& o) { *this = *this + o; return *this; }
			Vec2D& operator-=(const Vec2D& o) { *this = *this - o; return *this; }
			Vec2D& operator*=(double s) { *this = *this * s; return *this; }
			Vec2D& operator/=(double s) { *this = *this / s; return *this; }

			bool operator==(const Vec2D& o) const { return x == o.x && y == o.y; }
			bool operator!=(const Vec2D& o) const { return !(*this == o); }

			double& operator[](int i) { return (&x)[i]; }
			const double& operator[](int i) const { return (&x)[i]; }

			double length() const { return glm::length(glm::dvec2(*this)); }
			double lengthSquared() const { return glm::dot(glm::dvec2(*this), glm::dvec2(*this)); }
			double distance(const Vec2D& o) const { return glm::distance(glm::dvec2(*this), glm::dvec2(o)); }
			Vec2D normalized() const { return Vec2D(glm::normalize(glm::dvec2(*this))); }
			Vec2D reflect(const Vec2D& normal) const { return Vec2D(glm::reflect(glm::dvec2(*this), glm::dvec2(normal))); }
			Vec2D abs() const { return Vec2D(glm::abs(x), glm::abs(y)); }
			Vec2D clamp(const Vec2D& minV, const Vec2D& maxV) const { return Vec2D(glm::clamp(glm::dvec2(*this), glm::dvec2(minV), glm::dvec2(maxV))); }

			static double dot(const Vec2D& a, const Vec2D& b) { return glm::dot(glm::dvec2(a), glm::dvec2(b)); }
			static Vec2D lerp(const Vec2D& a, const Vec2D& b, double t) { return Vec2D(glm::mix(glm::dvec2(a), glm::dvec2(b), t)); }
			static Vec2D min(const Vec2D& a, const Vec2D& b) { return Vec2D(glm::min(glm::dvec2(a), glm::dvec2(b))); }
			static Vec2D max(const Vec2D& a, const Vec2D& b) { return Vec2D(glm::max(glm::dvec2(a), glm::dvec2(b))); }
			static Vec2D zero() { return Vec2D(0.0, 0.0); }
			static Vec2D one() { return Vec2D(1.0, 1.0); }
		};

		REGISTER_SERIALIZABLE(Vec2D)
	}
}