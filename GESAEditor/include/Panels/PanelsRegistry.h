#pragma once
#include <string>
#include <typeindex>
#include <unordered_map>
#include <vector>

#include "interfaces/NameFactory.h"

namespace GESA
{
	namespace Editor
	{
		class PanelsRegistry
		{
			public:

				static void registerEditorPanel(const std::string& name, std::type_index& tp)
				{
					std::unordered_map<std::string, std::type_index>& map = getEditorPanelsMap();

					std::unordered_map<std::string, std::type_index>::iterator it = map.find(name);

					if (it == map.end())
					{
						map.emplace(name, tp);
					}
				}

				static std::vector<std::string> getAllPanelsNames()
				{
					std::vector<std::string> r;
					for (std::pair<std::string, std::type_index> pair : getEditorPanelsMap())
					{
						r.push_back(pair.first);
					}

					return r;
				}

				static std::type_index getType(const std::string& name)
				{
					std::unordered_map<std::string, std::type_index>& map = getEditorPanelsMap();
					std::unordered_map<std::string, std::type_index>::iterator it = map.find(name);

					if (it == map.end()) return std::type_index(typeid(void));

					return it->second;
				}

				static std::string getName(const std::type_index& type)
				{
					std::unordered_map<std::string, std::type_index>& map = getEditorPanelsMap();

					for (std::pair<std::string, std::type_index> pair : map)
					{
						if (pair.second == type)
						{
							return pair.first;
						}
					}

					return "";
				}

			private:

				static std::unordered_map<std::string, std::type_index>& getEditorPanelsMap()
				{
					static std::unordered_map<std::string, std::type_index> panelsMap;
					return panelsMap;
				}
		};

		#define REGISTER_EDITOR_PANEL(ClassName) \
			static inline bool _reg_editor_##ClassName = []() { \
				GESA::Editor::PanelsRegistry::registerEditorPanel(#ClassName, std::type_index(typeid(ClassName))); \
				GESA::NameFactory<GESA::Editor::IEditorPanel>::registerType(#ClassName, std::type_index(typeid(ClassName)), \
					[](void* mem) -> GESA::Editor::IEditorPanel* { \
						if (mem) return new (mem) ClassName(); \
						return new ClassName(); \
					} \
				); \
				return true; \
			}();
	}
}