#pragma once
#include <string>
#include <typeindex>
#include <functional>
#include <unordered_map>

namespace GESA
{
	/// <summary>
	/// Class that handles a registry for name to type conversion (although other specific clases like Input registry have this feature)
	/// This class serves as both a name to type (and viceversa) registry AND as a factory from name or type to new obj(void*) with custom memory
	/// allocation
	/// </summary>
	/// <typeparam name="T">Domain of the registry, f.e Scene::IComponent(for all components to be grouped)</typeparam>
	template <typename T>
	class NameFactory
	{
		public:
			using CreatorFunc = std::function<T*(void*)>;

			static void registerType(const std::string& name, const std::type_index& type, CreatorFunc creator);
			static void registerType(const std::string& name, CreatorFunc creator);
			static T* create(const std::string& name, void* mem = nullptr);
			static T* create(const std::type_index& type, void* mem = nullptr);
			static const std::type_index* getTypeIndex(const std::string& name);
			static const std::string getName(const std::type_index& type);

		private:
			static std::unordered_map<std::string, CreatorFunc>& getNameMap();
			static std::unordered_map<std::type_index, CreatorFunc>& getTypeMap();
			static std::unordered_map<std::string, std::type_index>& getNameToTypeMap();
	};

	template <typename T>
	void NameFactory<T>::registerType(const std::string& name, const std::type_index& type, CreatorFunc creator)
	{
		getNameMap()[name] = creator;
		getTypeMap()[type] = creator;
		getNameToTypeMap().insert({name, type});
	}

	template <typename T>
	void NameFactory<T>::registerType(const std::string& name, CreatorFunc creator)
	{
		getNameMap()[name] = creator;
	}

	template <typename T>
	T* NameFactory<T>::create(const std::string& name, void* mem)
	{
		typename std::unordered_map<std::string, CreatorFunc>::iterator it = getNameMap().find(name);
		if (it == getNameMap().end()) return nullptr;
		return it->second(mem);
	}

	template <typename T>
	T* NameFactory<T>::create(const std::type_index& type, void* mem)
	{
		typename std::unordered_map<std::type_index, CreatorFunc>::iterator it = getTypeMap().find(type);
		if (it == getTypeMap().end()) return nullptr;
		return it->second(mem);
	}

	template <typename T>
	const std::type_index* NameFactory<T>::getTypeIndex(const std::string& name)
	{
		typename std::unordered_map<std::string, std::type_index>::iterator it = getNameToTypeMap().find(name);
		if (it == getNameToTypeMap().end()) return nullptr;
		return &it->second;
	}

	template <typename T>
	const std::string NameFactory<T>::getName(const  std::type_index& type)
	{
		std::string ret = "unknown";

		std::unordered_map<std::string, std::type_index>& tMap = getNameToTypeMap();

		for (std::pair<std::string, std::type_index> pair : tMap)
		{
			if (pair.second == type)
			{
				ret = pair.first;
			}
		}

		return ret;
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

	template <typename T>
	std::unordered_map<std::string, std::type_index>& NameFactory<T>::getNameToTypeMap()
	{
		static std::unordered_map<std::string, std::type_index> map;
		return map;
	}
}