#ifndef SIEGELAB_LIBRARY_GHOSTBODY_H_
#define SIEGELAB_LIBRARY_GHOSTBODY_H_

#include "ShotSettings.h"
#include "cyclone/body.h"
#include "cyclone/collide_fine.h"

namespace siegelablib 
{

    class GhostBody 
    {
    public:
        GhostBody();

        void configureFromShot(
            const ShotSettings& settings,
            const AimVec3& startPos,
            const AimVec3& direction);

        void stepFixed(float dt);
        AimVec3 getPosition() const;
        const cyclone::CollisionSphere& getSphere() const;
        cyclone::CollisionSphere& getSphere();

    private:
        cyclone::RigidBody body_;
        cyclone::CollisionSphere sphere_;
        float radius_;
    };

}

#endif