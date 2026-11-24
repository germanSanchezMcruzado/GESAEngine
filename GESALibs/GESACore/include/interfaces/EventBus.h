#pragma once
#include <functional>
#include <typeindex>

namespace GESA
{
	namespace Event
	{
		/// <summary>
		/// Class that  manages events and subscribers.
		/// When someone publishs an event, every subscriber subscribes to it via callback
        /// Note that subscribers only subscribe to events of T type which means they only hear what they want
        /// IMPORTANT::whenever a suscriber is destroyed (and their called function with them) they MUST
        /// call unsuscribe, as there is no safety checking to see whether the obj is still alive.
        /// 
        /// To call the functions there is a map from type index to Listener (a SID and a callback)
        /// this map does not check for duplicates, do not suscribe twice.
        /// 
        /// IMPORTANT : ACTUALLY THERE IS NO RECURSION CHECKING, DO NOT ADD OR REMOVE INSIDE CALLBACKS FOR SAFETY
		/// </summary>
        class EventBus
        {
            public:

                using SubscriptionID = uint64_t;

                template<typename T>
                static SubscriptionID subscribe(std::function<void(const T&)> callback);

                template<typename T>
                static void unsubscribe(SubscriptionID id);

                template<typename T>
                static void publish(const T& event);

            private:

                struct Listener
                {
                    SubscriptionID id;
                    std::function<void(const void*)> callback;
                    bool valid = true;
                };

                static SubscriptionID& getNextId()
                {
                    static SubscriptionID nextId = 0;
                    return nextId;
                }

                static std::unordered_map<std::type_index, std::vector<Listener>>& getListeners()
                {
                    static std::unordered_map<std::type_index, std::vector<Listener>> listeners;
                    return listeners;
                }
        };

        template<typename T>
        EventBus::SubscriptionID EventBus::subscribe(std::function<void(const T&)> callback)
        {
            SubscriptionID id = ++getNextId();

            Listener listener;
            listener.id = id;
            listener.callback = [callback](const void* event) {
                callback(*static_cast<const T*>(event));
            };

            getListeners()[typeid(T)].push_back(listener);
            return id;
        }

        template<typename T>
        void EventBus::unsubscribe(SubscriptionID id)
        {
            std::vector<Listener>& listeners = getListeners()[typeid(T)];

            for (std::vector<Listener>::iterator it = listeners.begin(); it != listeners.end(); ++it)
            {
                if (it->id == id)
                {
                    listeners.erase(it);
                    return;
                }
            }
        }

        template<typename T>
        void EventBus::publish(const T& event)
        {
            std::unordered_map<std::type_index, std::vector<Listener>>::iterator it = getListeners().find(typeid(T));
            if (it == getListeners().end()) return;

            for (std::vector<Listener>::iterator func = it->second.begin(); func != it->second.end(); ++func)
            {
                func->callback(&event);
            }
        }

	}
}