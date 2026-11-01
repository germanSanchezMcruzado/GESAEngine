#pragma once

namespace GESA
{
	namespace Input
	{
		struct InputVec2
		{
			float x, y;

			InputVec2() : x(0.0f), y(0.0f) {}
			InputVec2(float x, float y) : x(x), y(y) {}

			InputVec2 operator+(const InputVec2& o) const { return InputVec2(x + o.x, y + o.y); }
			InputVec2 operator-(const InputVec2& o) const { return InputVec2(x - o.x, y - o.y); }

			InputVec2& operator+=(const InputVec2& o) { x += o.x; y += o.y; return *this; }
			InputVec2& operator-=(const InputVec2& o) { x -= o.x; y -= o.y; return *this; }

			InputVec2& operator|=(const InputVec2& o) { return *this += o; }

			bool operator==(const InputVec2& o) const { return x == o.x && y == o.y; }
			bool operator!=(const InputVec2& o) const { return !(*this == o); }

			static InputVec2 zero() { return InputVec2(0.0f, 0.0f); }
		};
	}
}
