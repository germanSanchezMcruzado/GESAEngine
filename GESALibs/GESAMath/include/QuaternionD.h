#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include "Vec3D.h"

namespace GESA
{
	namespace Math
	{
		struct QuaternionD
		{
			SERIALIZABLE(QuaternionD)

			PROPERTY(double, x, 0)
			PROPERTY(double, y, 0)
			PROPERTY(double, z, 0)
			PROPERTY(double,w,0)


			QuaternionD() : x(0.0), y(0.0), z(0.0), w(1.0) {}
			QuaternionD(double x, double y, double z, double w) : x(x), y(y), z(z), w(w) {}
			QuaternionD(const glm::dquat& q) : x(q.x), y(q.y), z(q.z), w(q.w) {}

			operator glm::dquat() const { return glm::dquat(w, x, y, z); }

			QuaternionD operator*(const QuaternionD& o) const { return QuaternionD(glm::dquat(*this) * glm::dquat(o)); }
			Vec3D operator*(const Vec3D& v) const { return Vec3D(glm::dquat(*this) * glm::dvec3(v)); }

			double length() const { return glm::length(glm::dquat(*this)); }
			QuaternionD normalized() const { return QuaternionD(glm::normalize(glm::dquat(*this))); }
			QuaternionD inverse() const { return QuaternionD(glm::inverse(glm::dquat(*this))); }
			QuaternionD conjugate() const { return QuaternionD(glm::conjugate(glm::dquat(*this))); }
			Vec3D eulerAngles() const { return Vec3D(glm::eulerAngles(glm::dquat(*this))); }
			Vec3D forward() const { return (*this) * Vec3D(0.0, 0.0, -1.0); }
			Vec3D up() const { return (*this) * Vec3D(0.0, 1.0, 0.0); }
			Vec3D right() const { return (*this) * Vec3D(1.0, 0.0, 0.0); }

			static QuaternionD identity() { return QuaternionD(); }
			static double dot(const QuaternionD& a, const QuaternionD& b) { return glm::dot(glm::dquat(a), glm::dquat(b)); }
			static QuaternionD fromEuler(double pitch, double yaw, double roll) { return QuaternionD(glm::dquat(glm::dvec3(pitch, yaw, roll))); }
			static QuaternionD fromAxisAngle(const Vec3D& axis, double angleRadians) { return QuaternionD(glm::angleAxis(angleRadians, glm::dvec3(axis))); }
			static QuaternionD lookAt(const Vec3D& forward, const Vec3D& up) { return QuaternionD(glm::quatLookAt(glm::dvec3(forward), glm::dvec3(up))); }
			static QuaternionD slerp(const QuaternionD& a, const QuaternionD& b, double t) { return QuaternionD(glm::slerp(glm::dquat(a), glm::dquat(b), t)); }
			static QuaternionD lerp(const QuaternionD& a, const QuaternionD& b, double t) { return QuaternionD(glm::lerp(glm::dquat(a), glm::dquat(b), t)); }
		};

		REGISTER_SERIALIZABLE(QuaternionD)
	}
}