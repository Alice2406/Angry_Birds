#ifndef SIEGELAB_LIBRARY_CONTACT_SNAPSHOT_H_
#define SIEGELAB_LIBRARY_CONTACT_SNAPSHOT_H_
#include <cyclone/core.h>
#include "EntityId.h"
namespace siegelablib
{
struct ContactSnapshot
{
  EntityId entity_a;
  EntityId entity_b;
  cyclone::Vector3 point;
  cyclone::Vector3 normal;
  float closing_speed = 0.0f;
};
}
#endif
