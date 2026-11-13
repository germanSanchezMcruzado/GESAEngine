#pragma once
#include <imgui.h>
#include <string>
#include <typeindex>
#include <functional>
#include <unordered_map>

namespace GESA
{
	namespace Editor
	{
		class PropertyDrawer
		{
			public:
				using DrawFunc = std::function<bool(const std::string& label, void* data)>;

				static void registerDrawFunc(const std::type_index& type, DrawFunc func);
				static DrawFunc getDrawFunc(const std::type_index& type);
				static bool hasDrawFunc(const std::type_index& type);

			private:
				static std::unordered_map<std::type_index, DrawFunc>& getMap();
		};
	}
}