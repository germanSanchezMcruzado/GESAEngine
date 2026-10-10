#pragma once
#include <string>
#include <typeindex>
#include <functional>
#include <unordered_map>

namespace GESA
{
	template <typename T>
	class NameFactory
	{
		public:
			using CreatorFunc = std::function<T*(void*)>;

			static void registerType(const std::string& name, const std::type_index& type, CreatorFunc creator);
			static void registerType(const std::string& name, CreatorFunc creator);
			static T* create(const std::string& name, void* mem = nullptr);
			static T* create(const std::type_index& type, void* mem = nullptr);

		private:
			static std::unordered_map<std::string, CreatorFunc>& getNameMap();
			static std::unordered_map<std::type_index, CreatorFunc>& getTypeMap();
	};

	template <typename T>
	void NameFactory<T>::registerType(const std::string& name, const std::type_index& type, CreatorFunc creator)
	{
		getNameMap()[name] = creator;
		getTypeMap()[type] = creator;
	}

	template <typename T>
	void NameFactory<T>::registerType(const std::string& name, CreatorFunc creator)
	{
		getNameMap()[name] = creator;
	}

	template <typename T>
	T* NameFactory<T>::create(const std::string& name, void* mem)
	{
		auto it = getNameMap().find(name);
		if (it == getNameMap().end()) return nullptr;
		return it->second(mem);
	}

	template <typename T>
	T* NameFactory<T>::create(const std::type_index& type, void* mem)
	{
		auto it = getTypeMap().find(type);
		if (it == getTypeMap().end()) return nullptr;
		return it->second(mem);
	}

	template <typename T>
	std::unordered_map<std::string, typename NameFactory<T>::CreatorFunc>& NameFactory<T>::getNameMap()
	{
		static std::unordered_map<std::string, CreatorFunc> map;
		return map;
	}

	template <typename T>
	std::unordered_map<std::type_index, typename NameFactory<T>::CreatorFunc>& NameFactory<T>::getTypeMap()
	{
		static std::unordered_map<std::type_index, CreatorFunc> map;
		return map;
	}
}