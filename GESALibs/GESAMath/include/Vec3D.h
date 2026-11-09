#pragma once
#include <glm/glm.hpp>

#include "interfaces/Serializable.h"

namespace GESA
{
	namespace Math
	{
		struct Vec3D
		{
			SERIALIZABLE(Vec3D)

			PROPERTY(double, x, 0)
			PROPERTY(double, y, 0)
			PROPERTY(double, z, 0)

			Vec3D() : x(0.0), y(0.0), z(0.0) {}
			Vec3D(double x, double y, double z) : x(x), y(y), z(z) {}
			Vec3D(const glm::dvec3& v) : x(v.x), y(v.y), z(v.z) {}

			operator glm::dvec3() const { return glm::dvec3(x, y, z); }

			Vec3D operator+(const Vec3D& o) const { return Vec3D(glm::dvec3(*this) + glm::dvec3(o)); }
			Vec3D operator-(const Vec3D& o) const { return Vec3D(glm::dvec3(*this) - glm::dvec3(o)); }
			Vec3D operator*(double s) const { return Vec3D(glm::dvec3(*this) * s); }
			Vec3D operator/(double s) const { return Vec3D(glm::dvec3(*this) / s); }
			Vec3D operator-() const { return Vec3D(-x, -y, -z); }

			Vec3D& operator+=(const Vec3D& o) { *this = *this + o; return *this; }
			Vec3D& operator-=(const Vec3D& o) { *this = *this - o; return *this; }
			Vec3D& operator*=(double s) { *this = *this * s; return *this; }
			Vec3D& operator/=(double s) { *this = *this / s; return *this; }

			bool operator==(const Vec3D& o) const { return x == o.x && y == o.y && z == o.z; }
			bool operator!=(const Vec3D& o) const { return !(*this == o); }

			double& operator[](int i) { return (&x)[i]; }
			const double& operator[](int i) const { return (&x)[i]; }

			double length() const { return glm::length(glm::dvec3(*this)); }
			double lengthSquared() const { return glm::dot(glm::dvec3(*this), glm::dvec3(*this)); }
			double distance(const Vec3D& o) const { return glm::distance(glm::dvec3(*this), glm::dvec3(o)); }
			Vec3D normalized() const { return Vec3D(glm::normalize(glm::dvec3(*this))); }
			Vec3D reflect(const Vec3D& normal) const { return Vec3D(glm::reflect(glm::dvec3(*this), glm::dvec3(normal))); }
			Vec3D abs() const { return Vec3D(glm::abs(x), glm::abs(y), glm::abs(z)); }
			Vec3D clamp(const Vec3D& minV, const Vec3D& maxV) const { return Vec3D(glm::clamp(glm::dvec3(*this), glm::dvec3(minV), glm::dvec3(maxV))); }

			static double dot(const Vec3D& a, const Vec3D& b) { return glm::dot(glm::dvec3(a), glm::dvec3(b)); }
			static Vec3D cross(const Vec3D& a, const Vec3D& b) { return Vec3D(glm::cross(glm::dvec3(a), glm::dvec3(b))); }
			static Vec3D lerp(const Vec3D& a, const Vec3D& b, double t) { return Vec3D(glm::mix(glm::dvec3(a), glm::dvec3(b), t)); }
			static Vec3D min(const Vec3D& a, const Vec3D& b) { return Vec3D(glm::min(glm::dvec3(a), glm::dvec3(b))); }
			static Vec3D max(const Vec3D& a, const Vec3D& b) { return Vec3D(glm::max(glm::dvec3(a), glm::dvec3(b))); }
			static Vec3D zero() { return Vec3D(0.0, 0.0, 0.0); }
			static Vec3D one() { return Vec3D(1.0, 1.0, 1.0); }
			static Vec3D up() { return Vec3D(0.0, 1.0, 0.0); }
			static Vec3D right() { return Vec3D(1.0, 0.0, 0.0); }
			static Vec3D forward() { return Vec3D(0.0, 0.0, -1.0); }
		};

		REGISTER_SERIALIZABLE(Vec3D)
	}
}