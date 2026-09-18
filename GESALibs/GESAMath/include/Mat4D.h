#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "Vec3D.h"
#include "Vec4D.h"
#include "QuaternionD.h"

namespace GESA
{
	namespace Math
	{
		struct Mat4D
		{
			glm::dmat4 m;

			Mat4D() : m(1.0) {}
			Mat4D(const glm::dmat4& mat) : m(mat) {}

			operator glm::dmat4() const { return m; }

			Mat4D operator*(const Mat4D& o) const { return Mat4D(m * o.m); }
			Vec3D operator*(const Vec3D& v) const { return Vec3D(glm::dvec3(m * glm::dvec4(glm::dvec3(v), 1.0))); }
			Vec4D operator*(const Vec4D& v) const { return Vec4D(m * glm::dvec4(v)); }

			Mat4D inverse() const { return Mat4D(glm::inverse(m)); }
			Mat4D transpose() const { return Mat4D(glm::transpose(m)); }
			double determinant() const { return glm::determinant(m); }

			Vec3D getTranslation() const { return Vec3D(m[3][0], m[3][1], m[3][2]); }
			Vec3D getScale() const
			{
				return Vec3D(
					Vec3D(m[0][0], m[0][1], m[0][2]).length(),
					Vec3D(m[1][0], m[1][1], m[1][2]).length(),
					Vec3D(m[2][0], m[2][1], m[2][2]).length()
				);
			}

			double* data() { return &m[0][0]; }
			const double* data() const { return &m[0][0]; }

			static Mat4D identity() { return Mat4D(); }
			static Mat4D translate(const Vec3D& t) { return Mat4D(glm::translate(glm::dmat4(1.0), glm::dvec3(t))); }
			static Mat4D scale(const Vec3D& s) { return Mat4D(glm::scale(glm::dmat4(1.0), glm::dvec3(s))); }
			static Mat4D rotate(const QuaternionD& q) { return Mat4D(glm::mat4_cast(glm::dquat(q))); }
			static Mat4D trs(const Vec3D& p, const QuaternionD& r, const Vec3D& s) { return translate(p) * rotate(r) * scale(s); }

			static Mat4D perspective(double fovRadians, double aspect, double nearPlane, double farPlane) { return Mat4D(glm::perspective(fovRadians, aspect, nearPlane, farPlane)); }
			static Mat4D orthographic(double left, double right, double bottom, double top, double nearPlane, double farPlane) { return Mat4D(glm::ortho(left, right, bottom, top, nearPlane, farPlane)); }
			static Mat4D lookAt(const Vec3D& eye, const Vec3D& center, const Vec3D& up) { return Mat4D(glm::lookAt(glm::dvec3(eye), glm::dvec3(center), glm::dvec3(up))); }
		};
	}
}