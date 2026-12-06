#ifndef SIEGELAB_PHYSICS_REGISTRATION_H_
#define SIEGELAB_PHYSICS_REGISTRATION_H_

#include "EntityId.h"
#include "pch.h"
#include "cyclone/body.h"
#include "cyclone/collide_fine.h"

namespace siegelablib
{

    enum class ShapeKind
    {
        kSphere,
        kBox,
      };

    struct PhysicsRegistration
    {
        EntityId id;
        cyclone::RigidBody* body = nullptr;
        cyclone::CollisionSphere* sphere = nullptr;
        cyclone::CollisionBox* box = nullptr;
        ShapeKind kind = ShapeKind::kSphere;
    };

}  // namespace siegelablib

#endif  // SIEGELAB_PHYSICS_REGISTRATION_H_