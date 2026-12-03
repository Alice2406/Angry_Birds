#ifndef SIEGELAB_LIBRARY_ENTITY_ID_H_
#define SIEGELAB_LIBRARY_ENTITY_ID_H_

namespace siegelablib
{

  struct EntityId
  {
    int slot = -1;
    int generation = 0;

    bool IsValid() const
    {
      return slot >= 0 && generation > 0;
    }
  };

}

#endif