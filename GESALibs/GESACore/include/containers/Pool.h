#pragma once
#include <vector>
#include <utility>

namespace GESA
{
	namespace Containers
	{
		class IPool
		{
			public:
				virtual ~IPool() = default;
				virtual void* allocate() = 0;
				virtual void remove(void* element) = 0;
				virtual void markActive(void* element) = 0;
				virtual void free(void* element) = 0;
				virtual size_t chunkCount() const = 0;
				virtual size_t activeCount() const = 0;

				// Iterating
				virtual void* first() = 0;
				virtual void* next() = 0;
		};


		/// <summary>
		/// class that handles the allocation, free and managing of a pool of contiguous objects
		/// this class does not free items if not specified. The pool works using chuncks of same elements. When one element is destroyed the chunk frees from memory if is not used
		/// if everything is full, a new chunk is created
		/// IMPORTANT: allocation of object does not create it, you must create it and set it active, otherwise, destructor wont be called. This is to prevent
		/// memory corruption and undefined behaviour
		/// </summary>
		template <typename T, size_t CHUNK_SIZE> class Pool : public IPool
		{
			private:

				struct Chunk
				{
					alignas(T) uint8_t data[sizeof(T) * CHUNK_SIZE];
					bool active[CHUNK_SIZE] = {};
				};

				T* _it;
				std::pair<uint32_t, uint32_t> _itPos;

			public:

				Pool();
				~Pool();

				template <typename... Args>
				T* insert(Args&&... args);

				T* allocateClass();

				void* allocate() override;

				void removeClass(T* element);

				void remove(void* element) override;

				void markActiveClass(T* element);

				void markActive(void* element) override;

				void freeClass(T* element);

				void free(void* element) override;

				// Iterating
				T* firstClass();
				T* nextClass();
				void* next() override;
				void* first() override;

				size_t chunkCount() const override;
				size_t activeCount() const override;

			private:

				void emptyChunk(Chunk* c);

				bool findSlot(T* element, std::pair<uint32_t, uint32_t>& pair) const;

				std::vector<Chunk*> _chunks;
				std::vector<std::pair<uint32_t,uint32_t>> _freeIndices;

		};

		//function to retrieve the first element and place it there
		template <typename T, size_t CHUNK_SIZE>
		void* Pool<T, CHUNK_SIZE>::first() 
		{
			return (void*)firstClass();
		}

		//function to retrieve the first element and place it there
		template <typename T, size_t CHUNK_SIZE>
		T* Pool<T, CHUNK_SIZE>::firstClass()
		{
			if (_chunks.size() <= 0) return nullptr;

			//we need to iterate for all chunks in case EVERY val in a chunk is allocated but not active, we want to retrieve the first active element
			for (int j = 0; j < _chunks.size(); j++)
			{
				for (int i = 0; i < CHUNK_SIZE; i++)
				{
					if (_chunks[j]->active[i])
					{
						_it = reinterpret_cast<T*> ( _chunks[j]->data + i * sizeof(T) );
						_itPos = std::pair<uint32_t, uint32_t>(j, i);
						return _it;
					}
				}
			}

			//no active element found
			_it = nullptr;
			_itPos = std::pair<uint32_t, uint32_t>(0, 0);
			return _it;
		}

		//function to retrieve the next element and place it theree the first element and place it there
		template <typename T, size_t CHUNK_SIZE>
		void* Pool<T, CHUNK_SIZE>::next() 
		{
			return (void*)nextClass();
		}

		//function to retrieve the next element and place it there
		template <typename T, size_t CHUNK_SIZE>
		T* Pool<T, CHUNK_SIZE>::nextClass()
		{
			//We look the saved it pos

			if (_it == nullptr)
			{
				//no saved it pos
				return firstClass();
			}

			//we need to iterate for all chunks in case EVERY val in a chunk is allocated but not active, we want to retrieve the first active element
			for (int j = _itPos.first; j < _chunks.size(); j++)
			{
				int startI = (j == _itPos.first) ? _itPos.second + 1 : 0;
				for (int i = startI; i < CHUNK_SIZE; i++)
				{
					if (_chunks[j]->active[i])
					{
						_it = reinterpret_cast<T*> ( _chunks[j]->data + i * sizeof(T) );
						_itPos = std::pair<uint32_t, uint32_t>(j, i);
						return _it;
					}
				}
			}

			//no active element found
			_it = nullptr;
			_itPos = std::pair<uint32_t, uint32_t>(0, 0);
			return _it;
		}

		template <typename T, size_t CHUNK_SIZE>
		Pool<T, CHUNK_SIZE>::Pool()
		{
			_chunks.clear(); 
			_freeIndices.clear();
			_it = nullptr;
		}

		template <typename T, size_t CHUNK_SIZE>
		Pool<T, CHUNK_SIZE>::~Pool()
		{
			for (Chunk* c : _chunks)
			{
				emptyChunk(c);

				delete c;
			}

			_chunks.clear(); 
			_freeIndices.clear();
			_it = nullptr;
		}

		template <typename T, size_t CHUNK_SIZE>
		void Pool<T, CHUNK_SIZE>::emptyChunk(Chunk* c)
		{
			//remove chunk deleting memory
			for (int i = 0; i < CHUNK_SIZE; i++)
			{
				if (!c->active[i]) continue;
						
				T* obj = reinterpret_cast<T*>(c->data + (sizeof(T) * i));
				obj->~T();
			}
		}

		template<typename T, size_t CHUNK_SIZE>
		void* Pool<T, CHUNK_SIZE>::allocate()
		{
			return (void*) allocateClass();
		}

		template<typename T, size_t CHUNK_SIZE>
		T* Pool<T, CHUNK_SIZE>::allocateClass()
		{
			//We check if we have free indices
			if (_freeIndices.size() > 0)
			{
				std::pair<uint32_t, uint32_t> pair = _freeIndices[_freeIndices.size() - 1];
				//we allocate the element memory
				T* obj = reinterpret_cast<T*>(_chunks[pair.first]->data + (pair.second * sizeof(T)));

				//we remove the free index
				_freeIndices.pop_back();

				return obj;
			}
			else
			{
				//there is no free chunk, create one and allocate the free indices
				uint32_t chunkIndex = _chunks.size();
				_chunks.push_back(new Chunk());
				//insert all free indices except the first
				for (int i = 1; i < CHUNK_SIZE; i++)
				{
					_freeIndices.push_back(std::pair<uint32_t,uint32_t>(chunkIndex,i));
				}

				//create in slot 0 the obj
				T* obj = reinterpret_cast<T*>(_chunks[chunkIndex]->data);

				return obj;
			}

			return nullptr;
		}

		template <typename T, size_t CHUNK_SIZE>
		void Pool<T, CHUNK_SIZE>::markActive(void* obj)
		{
			markActiveClass(static_cast<T*>(obj));
		}

		template <typename T, size_t CHUNK_SIZE>
		void Pool<T, CHUNK_SIZE>::markActiveClass(T* element)
		{
			std::pair<uint32_t, uint32_t> slot;
			if (!findSlot(element, slot)) return;
			_chunks[slot.first]->active[slot.second] = true;
		}

		template <typename T, size_t CHUNK_SIZE>
		void Pool<T, CHUNK_SIZE>::free(void* obj)
		{
			freeClass(static_cast<T*>(obj));
		}

		template <typename T, size_t CHUNK_SIZE>
		void Pool<T, CHUNK_SIZE>::freeClass(T* element)
		{
			std::pair<uint32_t, uint32_t> slot;
			if (!findSlot(element, slot)) return;
			_chunks[slot.first]->active[slot.second] = false;
			_freeIndices.push_back(slot);
		}

		template <typename T, size_t CHUNK_SIZE>
		void Pool<T, CHUNK_SIZE>::remove(void* obj)
		{
			removeClass(static_cast<T*>(obj));
		}

		template <typename T, size_t CHUNK_SIZE>
		void Pool<T, CHUNK_SIZE>::removeClass(T* element)
		{
			std::pair<uint32_t, uint32_t> slot;
			if (!findSlot(element, slot)) return;

			element->~T();
			_chunks[slot.first]->active[slot.second] = false;
			_freeIndices.push_back(slot);

			// if the chunk is empty delete it
			for (int j = 0; j < CHUNK_SIZE; j++)
			{
				if (_chunks[slot.first]->active[j]) return;
			}

			for (std::vector<std::pair<uint32_t,uint32_t>>::iterator it = _freeIndices.begin(); it != _freeIndices.end(); )
			{
				if (it->first == slot.first)
				{
					it = _freeIndices.erase(it);
				}
				else
				{
					if (it->first > slot.first)
					{
						it->first -= 1;
					}
					++it;
				}
			}

			delete _chunks[slot.first];
			_chunks.erase(_chunks.begin() + slot.first);
		}

		template <typename T, size_t CHUNK_SIZE>
		template<typename ...Args>
		T* Pool<T, CHUNK_SIZE>::insert(Args&&... args)
		{
			static_assert(std::is_constructible_v<T, Args...>, "Cant build class T with Args args");
			//We check if we have free indices
			if (_freeIndices.size() > 0)
			{
				std::pair<uint32_t, uint32_t> pair = _freeIndices[_freeIndices.size() - 1];
				//we place the element
				T* obj = new (_chunks[pair.first]->data + (pair.second * sizeof(T))) T(std::forward<Args>(args)...);
				_chunks[pair.first]->active[pair.second] = true;

				//we remove the free index
				_freeIndices.pop_back();

				return obj;
			}
			else
			{
				//there is no free chunk, create one and allocate the free indices
				uint32_t chunkIndex = _chunks.size();
				_chunks.push_back(new Chunk());
				//insert all free indices except the first
				for (int i = 1; i < CHUNK_SIZE; i++)
				{
					_freeIndices.push_back(std::pair<uint32_t,uint32_t>(chunkIndex,i));
				}

				//create in slot 0 the obj
				T* obj = new (_chunks[chunkIndex]->data + (0 * sizeof(T))) T(std::forward<Args>(args)...);
				_chunks[chunkIndex]->active[0] = true;

				return obj;
			}

		}

		template <typename T, size_t CHUNK_SIZE>
		size_t Pool<T, CHUNK_SIZE>::chunkCount() const
		{
			return _chunks.size();
		}

		template <typename T, size_t CHUNK_SIZE>
		size_t Pool<T, CHUNK_SIZE>::activeCount() const
		{
			size_t count = 0;

			for (Chunk* c : _chunks)
			{
				for (size_t i = 0; i < CHUNK_SIZE; i++)
				{
					if (c->active[i]) count++;
				}
			}

			return count;
		}

		template <typename T, size_t CHUNK_SIZE>
		bool Pool<T, CHUNK_SIZE>::findSlot(T* element, std::pair<uint32_t, uint32_t>& pair) const
		{
			for (uint32_t i = 0; i < _chunks.size(); i++)
			{
				T* start = reinterpret_cast<T*>(_chunks[i]->data);
				T* end = start + CHUNK_SIZE;

				if (element >= start && element < end)
				{
					pair = { i, static_cast<uint32_t>(element - start) };
					return true;
				}
			}

			return false;
		}

	}
}