#pragma once
#include <cmath>
#include "Vec3.h"
#include "Vec4.h"
#include "Quaternion.h"

namespace GESA
{
	namespace Math
	{
		// Column-major, igual que Vulkan/GLSL espera
		struct Mat4
		{
			float m[16];

			Mat4()
			{
				for (int i = 0; i < 16; ++i) m[i] = 0.0f;
				m[0] = m[5] = m[10] = m[15] = 1.0f;
			}

			float& operator()(int col, int row) { return m[col * 4 + row]; }
			float operator()(int col, int row) const { return m[col * 4 + row]; }

			Mat4 operator*(const Mat4& o) const
			{
				Mat4 result;
				for (int col = 0; col < 4; ++col)
				{
					for (int row = 0; row < 4; ++row)
					{
						float sum = 0.0f;
						for (int k = 0; k < 4; ++k)
						{
							sum += (*this)(k, row) * o(col, k);
						}
						result(col, row) = sum;
					}
				}
				return result;
			}

			Vec4 operator*(const Vec4& v) const
			{
				return Vec4(
					m[0] * v.x + m[4] * v.y + m[8] * v.z + m[12] * v.w,
					m[1] * v.x + m[5] * v.y + m[9] * v.z + m[13] * v.w,
					m[2] * v.x + m[6] * v.y + m[10] * v.z + m[14] * v.w,
					m[3] * v.x + m[7] * v.y + m[11] * v.z + m[15] * v.w
				);
			}

			Vec3 operator*(const Vec3& v) const
			{
				Vec4 r = (*this) * Vec4(v.x, v.y, v.z, 1.0f);
				return Vec3(r.x, r.y, r.z);
			}

			float* data() { return m; }
			const float* data() const { return m; }

			static Mat4 identity() { return Mat4(); }

			static Mat4 translate(const Vec3& t)
			{
				Mat4 r;
				r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z;
				return r;
			}

			static Mat4 scale(const Vec3& s)
			{
				Mat4 r;
				r.m[0] = s.x; r.m[5] = s.y; r.m[10] = s.z;
				return r;
			}

			static Mat4 rotate(const Quaternion& q)
			{
				Mat4 r;
				float x = q.x, y = q.y, z = q.z, w = q.w;
				float x2 = x + x, y2 = y + y, z2 = z + z;
				float xx = x * x2, xy = x * y2, xz = x * z2;
				float yy = y * y2, yz = y * z2, zz = z * z2;
				float wx = w * x2, wy = w * y2, wz = w * z2;

				r.m[0] = 1.0f - (yy + zz); r.m[4] = xy - wz;         r.m[8] = xz + wy;
				r.m[1] = xy + wz;          r.m[5] = 1.0f - (xx + zz); r.m[9] = yz - wx;
				r.m[2] = xz - wy;          r.m[6] = yz + wx;         r.m[10] = 1.0f - (xx + yy);
				return r;
			}

			static Mat4 trs(const Vec3& position, const Quaternion& rotation, const Vec3& scaleVec)
			{
				return translate(position) * rotate(rotation) * scale(scaleVec);
			}

			// USE_ZERO_TO_ONE_DEPTH: convención de profundidad de Vulkan [0,1]
			static Mat4 perspective(float fovRadians, float aspect, float nearPlane, float farPlane)
			{
				Mat4 r;
				for (int i = 0; i < 16; ++i) r.m[i] = 0.0f;

				float tanHalfFov = std::tan(fovRadians * 0.5f);
				r.m[0] = 1.0f / (aspect * tanHalfFov);
				r.m[5] = 1.0f / tanHalfFov;
				r.m[10] = farPlane / (nearPlane - farPlane);
				r.m[11] = -1.0f;
				r.m[14] = -(farPlane * nearPlane) / (farPlane - nearPlane);
				return r;
			}

			static Mat4 orthographic(float left, float right, float bottom, float top, float nearPlane, float farPlane)
			{
				Mat4 r;
				r.m[0] = 2.0f / (right - left);
				r.m[5] = 2.0f / (top - bottom);
				r.m[10] = -1.0f / (farPlane - nearPlane);
				r.m[12] = -(right + left) / (right - left);
				r.m[13] = -(top + bottom) / (top - bottom);
				r.m[14] = -nearPlane / (farPlane - nearPlane);
				return r;
			}

			static Mat4 lookAt(const Vec3&