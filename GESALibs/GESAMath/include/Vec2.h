#pragma once
#include <math.h> 

namespace GESA
{
	namespace Math
	{
		struct Vec3
		{
			float x, y, z;

			Vec3() : x(0.0f), y(0.0f), z(0.0f) {}
			Vec3(float x, float y, float z) : x(x), y(y), z(z) {}

			Vec3 operator+(const Vec3& other) const { return Vec3(x + other.x, y + other.y, z + other.z); }
			Vec3 operator-(const Vec3& other) const { return Vec3(x - other.x, y - other.y, z - other.z); }
			Vec3 operator*(float scalar) const { return Vec3(x * scalar, y * scalar, z * scalar); }
			Vec3 operator/(float scalar) const { return Vec3(x / scalar, y / scalar, z / scalar); }

			Vec3& operator+=(const Vec3& other) { x += other.x; y += other.y; z += other.z; return *this; }
			Vec3& operator-=(const Vec3& other) { x -= other.x; y -= other.y; z -= other.z; return *this; }

			bool operator==(const Vec3& other) const { return x == other.x && y == other.y && z == other.z; }
			bool operator!=(const Vec3& other) const { return !(*this == other); }

			float& operator[](int index) { return (&x)[index]; }
			const float& operator[](int index) const { return (&x)[index]; }

			float length() const { return sqrtf(x * x + y * y + z * z); }
			float lengthSquared() const { return x * x + y * y + z * z; }
			Vec3 normalized() const { float l = length(); return (l > 0.0f) ? Vec3(x / l, y / l, z / l) : Vec3(); }

			static float dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
			static Vec3 cross(const Vec3& a, const Vec3& b)
			{
				return Vec3(
					a.y * b.z - a.z * b.y,
					a.z * b.x - a.x * b.z,
					a.x * b.y - a.y * b.x
				);
			}
			static Vec3 lerp(const Vec3& a, const Vec3& b, float t) { return a + (b - a) * t; }
		};
	}
}