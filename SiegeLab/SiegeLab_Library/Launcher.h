#ifndef SIEGELAB_LIBRARY_LAUNCHER_H_
#define SIEGELAB_LIBRARY_LAUNCHER_H_

#include "ShotSettings.h"

namespace siegelablib
{
    struct LauncherLimits
    {
        float minAngleXDeg = -30.0f;
        float maxAngleXDeg = 30.0f;
        float minAngleYDeg = 5.0f;
        float maxAngleYDeg = 55.0f;
        float minSpeed = 8.0f;
        float maxSpeed = 22.0f;
    };

    class Launcher
    {
    public:
        Launcher();

        void setAim(float angleXDeg, float angleYDeg, float speed);
        void chooseKindFromKey(int key);

        float getAngleXDeg() const;
        float getAngleYDeg() const;
        float getSpeed() const;
        ShotKind getKind() const;
        const LauncherLimits& getLimits() const;

        AimVec3 getDirection() const;
        ShotSettings makeShotSettings() const;

    private:
        LauncherLimits limits_;
        float angleXDeg_;
        float angleYDeg_;
        float speed_;
        ShotKind kind_;
    };
}

#endif