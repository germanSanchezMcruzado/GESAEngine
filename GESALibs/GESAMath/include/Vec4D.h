#pragma once
#include <glm/glm.hpp>

namespace GESA
{
	namespace Math
	{
		struct Vec4D
		{
			SERIALIZABLE(Vec4D)

			PROPERTY(double, x, 0)
			PROPERTY(double, y, 0)
			PROPERTY(double, z, 0)
			PROPERTY(double,w,0)

			Vec4D() : x(0.0), y(0.0), z(0.0), w(0.0) {}
			Vec4D(double x, double y, double z, double w) : x(x), y(y), z(z), w(w) {}
			Vec4D(const glm::dvec4& v) : x(v.x), y(v.y), z(v.z), w(v.w) {}

			operator glm::dvec4() const { return glm::dvec4(x, y, z, w); }

			Vec4D operator+(const Vec4D& o) const { return Vec4D(glm::dvec4(*this) + glm::dvec4(o)); }
			Vec4D operator-(const Vec4D& o) const { return Vec4D(glm::dvec4(*this) - glm::dvec4(o)); }
			Vec4D operator*(double s) const { return Vec4D(glm::dvec4(*this) * s); }
			Vec4D operator/(double s) const { return Vec4D(glm::dvec4(*this) / s); }
			Vec4D operator-() const { return Vec4D(-x, -y, -z, -w); }

			Vec4D& operator+=(const Vec4D& o) { *this = *this + o; return *this; }
			Vec4D& operator-=(const Vec4D& o) { *this = *this - o; return *this; }
			Vec4D& operator*=(double s) { *this = *this * s; return *this; }
			Vec4D& operator/=(double s) { *this = *this / s; return *this; }

			bool operator==(const Vec4D& o) const { return x == o.x && y == o.y && z == o.z && w == o.w; }
			bool operator!=(const Vec4D& o) const { return !(*this == o); }

			double& operator[](int i) { return (&x)[i]; }
			const double& operator[](int i) const { return (&x)[i]; }

			double length() const { return glm::length(glm::dvec4(*this)); }
			double lengthSquared() const { return glm::dot(glm::dvec4(*this), glm::dvec4(*this)); }
			double distance(const Vec4D& o) const { return glm::distance(glm::dvec4(*this), glm::dvec4(o)); }
			Vec4D normalized() const { return Vec4D(glm::normalize(glm::dvec4(*this))); }
			Vec4D abs() const { return Vec4D(glm::abs(x), glm::abs(y), glm::abs(z), glm::abs(w)); }
			Vec4D clamp(const Vec4D& minV, const Vec4D& maxV) const { return Vec4D(glm::clamp(glm::dvec4(*this), glm::dvec4(minV), glm::dvec4(maxV))); }

			static double dot(const Vec4D& a, const Vec4D& b) { return glm::dot(glm::dvec4(a), glm::dvec4(b)); }
			static Vec4D lerp(const Vec4D& a, const Vec4D& b, double t) { return Vec4D(glm::mix(glm::dvec4(a), glm::dvec4(b), t)); }
			static Vec4D min(const Vec4D& a, const Vec4D& b) { return Vec4D(glm::min(glm::dvec4(a), glm::dvec4(b))); }
			static Vec4D max(const Vec4D& a, const Vec4D& b) { return Vec4D(glm::max(glm::dvec4(a), glm::dvec4(b))); }
			static Vec4D zero() { return Vec4D(0.0, 0.0, 0.0, 0.0); }
			static Vec4D one() { return Vec4D(1.0, 1.0, 1.0, 1.0); }
		};

		REGISTER_SERIALIZABLE(Vec4D)
	}
}