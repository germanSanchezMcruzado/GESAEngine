#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "Vec3.h"
#include "Vec4.h"
#include "Quaternion.h"

namespace GESA
{
	namespace Math
	{
		struct Mat4
		{
			glm::mat4 m;

			Mat4() : m(1.0f) {}
			Mat4(const glm::mat4& mat) : m(mat) {}

			operator glm::mat4() const { return m; }

			Mat4 operator*(const Mat4& o) const { return Mat4(m * o.m); }
			Vec3 operator*(const Vec3& v) const { return Vec3(glm::vec3(m * glm::vec4(glm::vec3(v), 1.0f))); }
			Vec4 operator*(const Vec4& v) const { return Vec4(m * glm::vec4(v)); }

			Mat4 inverse() const { return Mat4(glm::inverse(m)); }
			Mat4 transpose() const { return Mat4(glm::transpose(m)); }
			float determinant() const { return glm::determinant(m); }

			Vec3 getTranslation() const { return Vec3(m[3][0], m[3][1], m[3][2]); }
			Vec3 getScale() const
			{
				return Vec3(
					Vec3(m[0][0], m[0][1], m[0][2]).length(),
					Vec3(m[1][0], m[1][1], m[1][2]).length(),
					Vec3(m[2][0], m[2][1], m[2][2]).length()
				);
			}

			float* data() { return &m[0][0]; }
			const float* data() const { return &m[0][0]; }

			static Mat4 identity() { return Mat4(); }
			static Mat4 translate(const Vec3& t) { return Mat4(glm::translate(glm::mat4(1.0f), glm::vec3(t))); }
			static Mat4 scale(const Vec3& s) { return Mat4(glm::scale(glm::mat4(1.0f), glm::vec3(s))); }
			static Mat4 rotate(const Quaternion& q) { return Mat4(glm::mat4_cast(glm::quat(q))); }
			static Mat4 trs(const Vec3& p, const Quaternion& r, const Vec3& s) { return translate(p) * rotate(r) * scale(s); }

			static Mat4 perspective(float fovRadians, float aspect, float nearPlane, float farPlane) { return Mat4(glm::perspective(fovRadians, aspect, nearPlane, farPlane)); }
			static Mat4 orthographic(float left, float right, float bottom, float top, float nearPlane, float farPlane) { return Mat4(glm::ortho(left, right, bottom, top, nearPlane, farPlane)); }
			static Mat4 lookAt(const Vec3& eye, const Vec3& center, const Vec3& up) { return Mat4(glm::lookAt(glm::vec3(eye), glm::vec3(center), glm::vec3(up))); }
		};
	}
}