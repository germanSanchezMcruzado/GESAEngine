#include "PropertyDrawer.h"
#include <cstring>
#include <cstdint>
#include <vector>
#include <string>

namespace GESA
{
	namespace Editor
	{
		static bool _registered = []()
		{
			// int types
			PropertyDrawer::registerDrawFunc(typeid(int8_t), [](const std::string& label, void* data) -> bool {
				int temp = static_cast<int>(*static_cast<int8_t*>(data));
				bool changed = ImGui::DragInt(("##" + label).c_str(), &temp, 1.0f, -128, 127);
				if (changed) *static_cast<int8_t*>(data) = static_cast<int8_t>(temp);
				return changed;
			});

			PropertyDrawer::registerDrawFunc(typeid(int16_t), [](const std::string& label, void* data) -> bool {
				int temp = static_cast<int>(*static_cast<int16_t*>(data));
				bool changed = ImGui::DragInt(("##" + label).c_str(), &temp, 1.0f, -32768, 32767);
				if (changed) *static_cast<int16_t*>(data) = static_cast<int16_t>(temp);
				return changed;
			});

			PropertyDrawer::registerDrawFunc(typeid(int32_t), [](const std::string& label, void* data) -> bool {
				return ImGui::DragInt(("##" + label).c_str(), static_cast<int32_t*>(data));
			});

			PropertyDrawer::registerDrawFunc(typeid(int64_t), [](const std::string& label, void* data) -> bool {
				int temp = static_cast<int>(*static_cast<int64_t*>(data));
				bool changed = ImGui::DragInt(("##" + label).c_str(), &temp);
				if (changed) *static_cast<int64_t*>(data) = static_cast<int64_t>(temp);
				return changed;
			});

			PropertyDrawer::registerDrawFunc(typeid(uint8_t), [](const std::string& label, void* data) -> bool {
				int temp = static_cast<int>(*static_cast<uint8_t*>(data));
				bool changed = ImGui::DragInt(("##" + label).c_str(), &temp, 1.0f, 0, 255);
				if (changed) *static_cast<uint8_t*>(data) = static_cast<uint8_t>(temp);
				return changed;
			});

			PropertyDrawer::registerDrawFunc(typeid(uint16_t), [](const std::string& label, void* data) -> bool {
				int temp = static_cast<int>(*static_cast<uint16_t*>(data));
				bool changed = ImGui::DragInt(("##" + label).c_str(), &temp, 1.0f, 0, 65535);
				if (changed) *static_cast<uint16_t*>(data) = static_cast<uint16_t>(temp);
				return changed;
			});

			PropertyDrawer::registerDrawFunc(typeid(uint32_t), [](const std::string& label, void* data) -> bool {
				int temp = static_cast<int>(*static_cast<uint32_t*>(data));
				bool changed = ImGui::DragInt(("##" + label).c_str(), &temp, 1.0f, 0, INT_MAX);
				if (changed) *static_cast<uint32_t*>(data) = static_cast<uint32_t>(temp);
				return changed;
			});

			PropertyDrawer::registerDrawFunc(typeid(uint64_t), [](const std::string& label, void* data) -> bool {
				int temp = static_cast<int>(*static_cast<uint64_t*>(data));
				bool changed = ImGui::DragInt(("##" + label).c_str(), &temp, 1.0f, 0, INT_MAX);
				if (changed) *static_cast<uint64_t*>(data) = static_cast<uint64_t>(temp);
				return changed;
			});

			// int (platform-dependent)
			PropertyDrawer::registerDrawFunc(typeid(int), [](const std::string& label, void* data) -> bool {
				return ImGui::DragInt(("##" + label).c_str(), static_cast<int*>(data));
			});

			PropertyDrawer::registerDrawFunc(typeid(unsigned int), [](const std::string& label, void* data) -> bool {
				int temp = static_cast<int>(*static_cast<unsigned int*>(data));
				bool changed = ImGui::DragInt(("##" + label).c_str(), &temp, 1.0f, 0, INT_MAX);
				if (changed) *static_cast<unsigned int*>(data) = static_cast<unsigned int>(temp);
				return changed;
			});

			PropertyDrawer::registerDrawFunc(typeid(long), [](const std::string& label, void* data) -> bool {
				int temp = static_cast<int>(*static_cast<long*>(data));
				bool changed = ImGui::DragInt(("##" + label).c_str(), &temp);
				if (changed) *static_cast<long*>(data) = static_cast<long>(temp);
				return changed;
			});

			PropertyDrawer::registerDrawFunc(typeid(unsigned long), [](const std::string& label, void* data) -> bool {
				int temp = static_cast<int>(*static_cast<unsigned long*>(data));
				bool changed = ImGui::DragInt(("##" + label).c_str(), &temp, 1.0f, 0, INT_MAX);
				if (changed) *static_cast<unsigned long*>(data) = static_cast<unsigned long>(temp);
				return changed;
			});

			PropertyDrawer::registerDrawFunc(typeid(long long), [](const std::string& label, void* data) -> bool {
				int temp = static_cast<int>(*static_cast<long long*>(data));
				bool changed = ImGui::DragInt(("##" + label).c_str(), &temp);
				if (changed) *static_cast<long long*>(data) = static_cast<long long>(temp);
				return changed;
			});

			PropertyDrawer::registerDrawFunc(typeid(unsigned long long), [](const std::string& label, void* data) -> bool {
				int temp = static_cast<int>(*static_cast<unsigned long long*>(data));
				bool changed = ImGui::DragInt(("##" + label).c_str(), &temp, 1.0f, 0, INT_MAX);
				if (changed) *static_cast<unsigned long long*>(data) = static_cast<unsigned long long>(temp);
				return changed;
			});

			// Float types
			PropertyDrawer::registerDrawFunc(typeid(float), [](const std::string& label, void* data) -> bool {
				return ImGui::DragFloat(("##" + label).c_str(), static_cast<float*>(data), 0.1f);
			});
			PropertyDrawer::registerDrawFunc(typeid(double), [](const std::string& label, void* data) -> bool {
				float temp = static_cast<float>(*static_cast<double*>(data));
				bool changed = ImGui::DragFloat(("##" + label).c_str(), &temp, 0.1f);
				if (changed) *static_cast<double*>(data) = static_cast<double>(temp);
				return changed;
			});
			PropertyDrawer::registerDrawFunc(typeid(long double), [](const std::string& label, void* data) -> bool {
				float temp = static_cast<float>(*static_cast<long double*>(data));
				bool changed = ImGui::DragFloat(("##" + label).c_str(), &temp, 0.1f);
				if (changed) *static_cast<long double*>(data) = static_cast<long double>(temp);
				return changed;
			});

			// Bool & String & Char
			PropertyDrawer::registerDrawFunc(typeid(bool), [](const std::string& label, void* data) -> bool {
				return ImGui::Checkbox(("##" + label).c_str(), static_cast<bool*>(data));
			});
			PropertyDrawer::registerDrawFunc(typeid(char), [](const std::string& label, void* data) -> bool {
				char buf[2] = { *static_cast<char*>(data), '\0' };
				bool changed = ImGui::InputText(("##" + label).c_str(), buf, sizeof(buf));
				if (changed) *static_cast<char*>(data) = buf[0];
				return changed;
			});
			PropertyDrawer::registerDrawFunc(typeid(std::string), [](const std::string& label, void* data) -> bool {
				std::string* str = static_cast<std::string*>(data);
				char buf[256];
				strncpy(buf, str->c_str(), sizeof(buf) - 1);
				buf[sizeof(buf) - 1] = '\0';
				bool changed = ImGui::InputText(("##" + label).c_str(), buf, sizeof(buf));
				if (changed) *str = buf;
				return changed;
			});

			return true;
		}();

		void PropertyDrawer::registerDrawFunc(const std::type_index& type, DrawFunc func)
		{
			getMap()[type] = func;
		}

		PropertyDrawer::DrawFunc PropertyDrawer::getDrawFunc(const std::type_index& type)
		{
			std::unordered_map<std::type_index, DrawFunc>::iterator it = getMap().find(type);
			if (it == getMap().end()) return nullptr;
			return it->second;
		}

		bool PropertyDrawer::hasDrawFunc(const std::type_index& type)
		{
			return getMap().find(type) != getMap().end();
		}

		std::unordered_map<std::type_index, PropertyDrawer::DrawFunc>& PropertyDrawer::getMap()
		{
			static std::unordered_map<std::type_index, DrawFunc> map;
			return map;
		}
	}
}