#pragma once
#include <math.h>
#include "Vec3.h"

namespace GESA
{
	namespace Math
	{
		struct Quaternion
		{
			float x, y, z, w;

			Quaternion() : x(0.0f), y(0.0f), z(0.0f), w(1.0f) {}
			Quaternion(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}

			Quaternion operator*(const Quaternion& o) const
			{
				return Quaternion(
					w * o.x + x * o.w + y * o.z - z * o.y,
					w * o.y - x * o.z + y * o.w + z * o.x,
					w * o.z + x * o.y - y * o.x + z * o.w,
					w * o.w - x * o.x - y * o.y - z * o.z
				);
			}

			Vec3 operator*(const Vec3& v) const
			{
				Vec3 qv(x, y, z);
				Vec3 uv = Vec3::cross(qv, v);
				Vec3 uuv = Vec3::cross(qv, uv);
				return v + (uv * w + uuv) * 2.0f;
			}

			float length() const { return sqrtf(x * x + y * y + z * z + w * w); }
			Quaternion normalized() const
			{
				float l = length();
				return (l > 0.0f) ? Quaternion(x / l, y / l, z / l, w / l) : Quaternion();
			}
			Quaternion inverse() const
			{
				float lenSq = x * x + y * y + z * z + w * w;
				if (lenSq <= 0.0f) return Quaternion();
				return Quaternion(-x / lenSq, -y / lenSq, -z / lenSq, w / lenSq);
			}

			static Quaternion identity() { return Quaternion(); }

			static Quaternion fromAxisAngle(const Vec3& axis, float angleRadians)
			{
				Vec3 a = axis.normalized();
				float halfAngle = angleRadians * 0.5f;
				float s = sinf(halfAngle);
				return Quaternion(a.x * s, a.y * s, a.z * s, cosf(halfAngle));
			}

			static Quaternion fromEuler(float pitch, float yaw, float roll)
			{
				float cy = cosf(yaw * 0.5f);
				float sy = sinf(yaw * 0.5f);
				float cp = cosf(pitch * 0.5f);
				float sp = sinf(pitch * 0.5f);
				float cr = cosf(roll * 0.5f);
				float sr = sinf(roll * 0.5f);

				Quaternion q;
				q.w = cr * cp * cy + sr * sp * sy;
				q.x = sr * cp * cy - cr * sp * sy;
				q.y = cr * sp * cy + sr * cp * sy;
				q.z = cr * cp * sy - sr * sp * cy;
				return q;
			}

			static Quaternion slerp(const Quaternion& a, const Quaternion& b, float t)
			{
				float dot = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
				Quaternion bb = b;
				if (dot < 0.0f) { bb = Quaternion(-b.x, -b.y, -b.z, -b.w); dot = -dot; }

				if (dot > 0.9995f)
				{
					Quaternion result(
						a.x + (bb.x - a.x) * t,
						a.y + (bb.y - a.y) * t,
						a.z + (bb.z - a.z) * t,
						a.w + (bb.w - a.w) * t
					);
					return result.normalized();
				}

				float theta0 = acosf(dot);
				float theta = theta0 * t;
				float sinTheta = sinf(theta);
				float sinTheta0 = sinf(theta0);

				float s0 = cosf(theta) - dot * sinTheta / sinTheta0;
				float s1 = sinTheta / sinTheta0;

				return Quaternion(
					a.x * s0 + bb.x * s1,
					a.y * s0 + bb.y * s1,
					a.z * s0 + bb.z * s1,
					a.w * s0 + bb.w * s1
				);
			}
		};
	}
}