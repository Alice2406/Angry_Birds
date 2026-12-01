#ifndef SIEGELAB_LIBRARY_OBJECTPOOL_H_
#define SIEGELAB_LIBRARY_OBJECTPOOL_H_

#include "EntityId.h"
#include <array>
#include <optional>
#include <vector>

namespace siegelablib
{
    template <typename T, int Capacity>
    class ObjectPool
    {
    public:
        ObjectPool()
            : activeCount_(0)
        {
            freeSlots_.reserve(Capacity);
            for (int i = Capacity - 1; i >= 0; --i)
            {
                freeSlots_.push_back(i);
            }
        }

        EntityId create(const T& item)
        {
            if (freeSlots_.empty())
            {
                return EntityId{ -1, 0 };
            }
            const int slotIndex = freeSlots_.back();
            freeSlots_.pop_back();
            slots_[slotIndex].value = item;
            ++activeCount_;
            return EntityId{ slotIndex, slots_[slotIndex].generation };
        }

        T* get(EntityId id)
        {
            if (!isValid(id)) { return nullptr; }
            return &slots_[id.slot].value.value();
        }

        bool destroy(EntityId id)
        {
            if (!isValid(id)) { return false; }
            slots_[id.slot].value.reset();
            ++slots_[id.slot].generation;
            freeSlots_.push_back(id.slot);
            --activeCount_;
            return true;
        }

        void clear()
        {
            freeSlots_.clear();
            for (int i = Capacity - 1; i >= 0; --i)
            {
                if (slots_[i].value.has_value())
                {
                    slots_[i].value.reset();
                    ++slots_[i].generation;
                }
                freeSlots_.push_back(i);
            }
            activeCount_ = 0;
        }

        int getActiveCount() const { return activeCount_; }

        template <typename Func>
        void forEach(Func func)
        {
            for (int i = 0; i < Capacity; ++i)
            {
                if (slots_[i].value.has_value())
                {
                    func(slots_[i].value.value());
                }
            }
        }

    private:
        struct Slot
        {
            std::optional<T> value;
            int generation = 1;
        };

        bool isValid(EntityId id) const
        {
            return id.slot >= 0
                && id.slot < Capacity
                && slots_[id.slot].generation == id.generation
                && slots_[id.slot].value.has_value();
        }

        std::array<Slot, Capacity> slots_;
        std::vector<int> freeSlots_;
        int activeCount_;
    };
}

#endif