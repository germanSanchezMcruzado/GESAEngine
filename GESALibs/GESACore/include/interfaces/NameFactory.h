#pragma once
#include <string>
#include <functional>
#include <unordered_map>

namespace GESA
{
	template <typename T>
	class NameFactory
	{
		public:
			using CreatorFunc = std::function<T*(void*)>;

			static void registerType(const std::string& name, CreatorFunc creator);
			static T* create(const std::string& name, void * mem = nullptr);

		private:
			static std::unordered_map<std::string, CreatorFunc>& getMap();
	};

	template <typename T>
	void NameFactory<T>::registerType(const std::string& name, CreatorFunc creator)
	{
		getMap()[name] = creator;
	}

	template <typename T>
	T* NameFactory<T>::create(const std::string& name, void * mem)
	{
		typename std::unordered_map<std::string, CreatorFunc>::iterator it = getMap().find(name);
		if (it == getMap().end()) return nullptr;
		return it->second(mem);
	}

	template <typename T>
	std::unordered_map<std::string, typename NameFactory<T>::CreatorFunc>& NameFactory<T>::getMap()
	{
		static std::unordered_map<std::string, CreatorFunc> map;
		return map;
	}
}