#pragma once
#include "Resource.h"
#include "Resources.h"

namespace GESA
{
    namespace Resource
    {
        template <typename T>
        class ResourceRef
        {
            static_assert(std::is_base_of<Resource, T>::value, "RESOURCE REF MUST BE CHILD FROM RESOURCE");

            public:
                ResourceRef();
                ResourceRef(T* resource);
                ~ResourceRef();

                ResourceRef(const ResourceRef& other);
                ResourceRef& operator=(const ResourceRef& other);

                ResourceRef(ResourceRef&& other) noexcept;
                ResourceRef& operator=(ResourceRef&& other) noexcept;

                T* operator->() const;
                T& operator*() const;
                operator bool() const;

                T* get() const;

            private:
                void acquire();
                void dispose();

                T* _resource = nullptr;
        };

        template<typename T>
        ResourceRef<T>::ResourceRef() : _resource(nullptr)
        {

        }

        template<typename T>
        ResourceRef<T>::ResourceRef(T* resource) : _resource(resource) 
        { 
            acquire(); 
        }

        template<typename T>
        ResourceRef<T>::~ResourceRef()
        {
            dispose();
        }

        template<typename T>
        ResourceRef<T>::ResourceRef(const ResourceRef& other) : _resource(other._resource) 
        { 
            acquire();
        }

        template<typename T>
        ResourceRef<T>& ResourceRef<T>::operator=(const ResourceRef& other)
        {
            if (this != &other)
            {
                dispose();
                _resource = other._resource;
                acquire();
            }
            return *this;
        }

        template<typename T>
        ResourceRef<T>::ResourceRef(ResourceRef&& other) noexcept : _resource(other._resource)
        {
            other._resource = nullptr;
        }

        template<typename T>
        ResourceRef<T>& ResourceRef<T>::operator=(ResourceRef&& other) noexcept
        {
            if (this != &other)
            {
                dispose();
                _resource = other._resource;
                other._resource = nullptr;
            }
            return *this;
        }

        template<typename T>
        void ResourceRef<T>::acquire()
        {
            if (_resource)
            {
                _resource->addRef();
            }
        }

        template<typename T>
        void ResourceRef<T>::dispose()
        {
            if (!_resource) return;

            if (_resource->release() == 0)
            {
                Resources::remove(typeid(T), _resource->getPath());
            }
            _resource = nullptr;
        }

        template<typename T>
        T* ResourceRef<T>::operator->() const 
        { 
            return _resource;
        }

        template<typename T>
        T& ResourceRef<T>::operator*() const 
        { 
            return *_resource; 
        }

        template<typename T>
        ResourceRef<T>::operator bool() const 
        { 
            return _resource != nullptr;
        }

        template<typename T>
        T* ResourceRef<T>::get() const 
        { 
            return _resource;
        }

        template<typename T>
        bool operator==(const ResourceRef<T>& a, const ResourceRef<T>& b) 
        { 
            return a.get() == b.get();
        }

        template<typename T>
        bool operator!=(const ResourceRef<T>& a, const ResourceRef<T>& b) 
        { 
            return a.get() != b.get();
        }

    }
}