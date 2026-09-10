#pragma once
#include <math.h>

namespace GESA
{
	namespace Math
	{
		struct Vec4
		{
			float x, y, z, w;

			Vec4() : x(0.0f), y(0.0f), z(0.0f), w(0.0f) {}
			Vec4(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}

			Vec4 operator+(const Vec4& other) const { return Vec4(x + other.x, y + other.y, z + other.z, w + other.w); }
			Vec4 operator-(const Vec4& other) const { return Vec4(x - other.x, y - other.y, z - other.z, w - other.w); }
			Vec4 operator*(float scalar) const { return Vec4(x * scalar, y * scalar, z * scalar, w * scalar); }
			Vec4 operator/(float scalar) const { return Vec4(x / scalar, y / scalar, z / scalar, w / scalar); }

			Vec4& operator+=(const Vec4& other) { x += other.x; y += other.y; z += other.z; w += other.w; return *this; }
			Vec4& operator-=(const Vec4& other) { x -= other.x; y -= other.y; z -= other.z; w -= other.w; return *this; }

			bool operator==(const Vec4& other) const { return x == other.x && y == other.y && z == other.z && w == other.w; }
			bool operator!=(const Vec4& other) const { return !(*this == other); }

			float& operator[](int index) { return (&x)[index]; }
			const float& operator[](int index) const { return (&x)[index]; }

			float length() const { return sqrtf(x * x + y * y + z * z + w * w); }
			Vec4 normalized() const { float l = length(); return (l > 0.0f) ? Vec4(x / l, y / l, z / l, w / l) : Vec4(); }

			static float dot(const Vec4& a, const Vec4& b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }
			static Vec4 lerp(const Vec4& a, const Vec4& b, float t) { return a + (b - a) * t; }
		};
	}
}