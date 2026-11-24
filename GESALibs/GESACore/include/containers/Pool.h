#pragma once
#include <vector>
#include <utility>
#include <functional>
#include <optional>

namespace GESA
{
	namespace Containers
	{
		/// <summary>
		/// Interface class to use generic pools. When allocating object you must mark wether that slot is active or not
		/// to kepp track of allocated blocks and initialized ones. When a reserved block is no longer used call free,
		/// which will mark unactive and call destructor if active and free the slot.
		/// The class handles independent contiguous blocks of memory, if any block contains at least one used element
		/// it keeps the whole block, whenever a block is destroyed this triggers the "empty check" action
		/// </summary>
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

				// Iterating (SAFE for reentrant iteration)
				virtual void forEach(std::function<void(void*)> callback) = 0;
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

			public:

				/// <summary>
				/// External iterator - each for loop gets its own state, safe for reentrant iteration.
				/// Usage: for (T& element : pool) { ... }
				/// </summary>
				class Iterator
				{
					public:

						Iterator(Pool& pool, uint32_t chunkIdx, uint32_t slotIdx, bool isEnd) : _pool(pool), _chunkIdx(chunkIdx), _slotIdx(slotIdx), _isEnd(isEnd)
						{
							if (!_isEnd)
							{
								advanceToActive();
							}
						}

						T& operator*()
						{
							return *reinterpret_cast<T*>(_pool._chunks[_chunkIdx]->data + _slotIdx * sizeof(T));
						}

						T* operator->()
						{
							return reinterpret_cast<T*>(_pool._chunks[_chunkIdx]->data + _slotIdx * sizeof(T));
						}

						Iterator& operator++()
						{
							// Move to next slot
							_slotIdx++;
							advanceToActive();
							return *this;
						}

						bool operator!=(const Iterator& other) const
						{
							if (_isEnd && other._isEnd) return false;
							if (_isEnd != other._isEnd) return true;
							return _chunkIdx != other._chunkIdx || _slotIdx != other._slotIdx;
						}

					private:
						void advanceToActive()
						{
							while (_chunkIdx < _pool._chunks.size())
							{
								while (_slotIdx < CHUNK_SIZE)
								{
									if (_pool._chunks[_chunkIdx]->active[_slotIdx])
									{
										return; // Found active element
									}
									_slotIdx++;
								}
								_chunkIdx++;
								_slotIdx = 0;
							}
							// No more active elements
							_isEnd = true;
						}

						Pool& _pool;
						uint32_t _chunkIdx;
						uint32_t _slotIdx;
						bool _isEnd;
				};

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

				// External iterators - SAFE for reentrant iteration
				Iterator begin();
				Iterator end();

				void forEach(std::function<void(void*)> callback) override;

				size_t chunkCount() const override;
				size_t activeCount() const override;

			private:

				void emptyChunk(Chunk* c);

				std::optional<std::pair<uint32_t,uint32_t>> findSlot(T* element) const;

				std::vector<Chunk*> _chunks;
				std::vector<std::pair<uint32_t,uint32_t>> _freeIndices;

		};

		template <typename T, size_t CHUNK_SIZE>
		Pool<T, CHUNK_SIZE>::Pool()
		{
			_chunks.clear();
			_freeIndices.clear();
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
			std::optional<std::pair<uint32_t, uint32_t>> slot = findSlot(element);
			if (!slot) return;
			_chunks[slot->first]->active[slot->second] = true;
		}

		template <typename T, size_t CHUNK_SIZE>
		void Pool<T, CHUNK_SIZE>::free(void* obj)
		{
			freeClass(static_cast<T*>(obj));
		}

		template <typename T, size_t CHUNK_SIZE>
		void Pool<T, CHUNK_SIZE>::freeClass(T* element)
		{
			std::optional<std::pair<uint32_t, uint32_t>> slot = findSlot(element);
			if (!slot) return;
			_chunks[slot->first]->active[slot->second] = false;
			_freeIndices.push_back(*slot);
		}

		template <typename T, size_t CHUNK_SIZE>
		void Pool<T, CHUNK_SIZE>::remove(void* obj)
		{
			removeClass(static_cast<T*>(obj));
		}

		template <typename T, size_t CHUNK_SIZE>
		void Pool<T, CHUNK_SIZE>::removeClass(T* element)
		{
			std::optional<std::pair<uint32_t, uint32_t>> slot = findSlot(element);
			if (!slot) return;

			element->~T();
			_chunks[slot->first]->active[slot->second] = false;
			_freeIndices.push_back(*slot);

			// if the chunk is empty delete it
			for (int j = 0; j < CHUNK_SIZE; j++)
			{
				if (_chunks[slot->first]->active[j]) return;
			}

			for (std::vector<std::pair<uint32_t,uint32_t>>::iterator it = _freeIndices.begin(); it != _freeIndices.end(); )
			{
				if (it->first == slot->first)
				{
					it = _freeIndices.erase(it);
				}
				else
				{
					if (it->first > slot->first)
					{
						it->first -= 1;
					}
					++it;
				}
			}

			delete _chunks[slot->first];
			_chunks.erase(_chunks.begin() + slot->first);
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
		void Pool<T, CHUNK_SIZE>::forEach(std::function<void(void*)> callback)
		{
			for (T& element : *this)
			{
				callback(static_cast<void*>(&element));
			}
		}

		template <typename T, size_t CHUNK_SIZE>
		std::optional<std::pair<uint32_t,uint32_t>> Pool<T, CHUNK_SIZE>::findSlot(T* element) const
		{
			for (uint32_t i = 0; i < _chunks.size(); i++)
			{
				T* start = reinterpret_cast<T*>(_chunks[i]->data);
				T* end = start + CHUNK_SIZE;

				if (element >= start && element < end)
				{
					return std::pair<uint32_t, uint32_t>{ i, static_cast<uint32_t>(element - start) };
				}
			}

			return std::nullopt;
		}

		// External iterators - SAFE for reentrant iteration
		template <typename T, size_t CHUNK_SIZE>
		typename Pool<T,CHUNK_SIZE>::Iterator Pool<T, CHUNK_SIZE>::begin()
		{
			return Iterator(*this, 0, 0, _chunks.size() == 0);
		}

		template <typename T, size_t CHUNK_SIZE>
		typename Pool<T,CHUNK_SIZE>::Iterator Pool<T, CHUNK_SIZE>::end()
		{
			return Iterator(*this, 0, 0, true);
		}

	}
}
