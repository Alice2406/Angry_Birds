#ifndef SIEGELAB_LIBRARY_OBJECT_POOL_H_
#define SIEGELAB_LIBRARY_OBJECT_POOL_H_

#include <array>
#include <optional>
#include <vector>

#include "EntityId.h"

namespace siegelablib
{

  template <typename ElementType, int Capacity>
  class ObjectPool
  {
  public:
    ObjectPool() : m_active_count(0)
    {
      m_free_slots.reserve(Capacity);
      for (int i = Capacity - 1; i >= 0; --i)
      {
        m_free_slots.push_back(i);
      }
    }

    EntityId Create(const ElementType& _item)
    {
      if (m_free_slots.empty())
      {
        return EntityId{ -1, 0 };
      }
      const int slot_index = m_free_slots.back();
      m_free_slots.pop_back();
      m_slots[slot_index].value = _item;
      ++m_active_count;
      return EntityId{ slot_index, m_slots[slot_index].generation };
    }

    ElementType* Get(EntityId _id)
    {
      if (!IsValid(_id))
      {
        return nullptr;
      }
      return &m_slots[_id.slot].value.value();
    }

    bool Destroy(EntityId _id)
    {
      if (!IsValid(_id))
      {
        return false;
      }
      m_slots[_id.slot].value.reset();
      ++m_slots[_id.slot].generation;
      m_free_slots.push_back(_id.slot);
      --m_active_count;
      return true;
    }

    void Clear()
    {
      m_free_slots.clear();
      for (int i = Capacity - 1; i >= 0; --i)
      {
        if (m_slots[i].value.has_value())
        {
          m_slots[i].value.reset();
          ++m_slots[i].generation;
        }
        m_free_slots.push_back(i);
      }
      m_active_count = 0;
    }

    int GetActiveCount() const
    {
      return m_active_count;
    }

    template <typename FuncType>
    void ForEach(FuncType _func)
    {
      for (int i = 0; i < Capacity; ++i)
      {
        if (m_slots[i].value.has_value())
        {
          _func(m_slots[i].value.value());
        }
      }
    }

  private:
    struct Slot
    {
      std::optional<ElementType> value;
      int generation = 1;
    };

    bool IsValid(EntityId _id) const
    {
      return _id.slot >= 0 && _id.slot < Capacity &&
        m_slots[_id.slot].generation == _id.generation &&
        m_slots[_id.slot].value.has_value();
    }

    std::array<Slot, Capacity> m_slots;
    std::vector<int> m_free_slots;
    int m_active_count = 0;
  };

}

#endif