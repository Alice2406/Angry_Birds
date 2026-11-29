#include "Launcher.h"
#include "cyclone/core.h"
#include <cmath>

float clampFloat(float value, float minVal, float maxVal)
{
    if (value < minVal) { return minVal; }
    if (value > maxVal) { return maxVal; }
    return value;
}

float toRadians(float degrees)
{
    const float pi = 3.14159265358979323846f;
    return degrees * (pi / 180.0f);
}

siegelablib::ShotSettings makeShotSettingsHelper(
    float angleXDeg,
    float angleYDeg,
    float speed,
    siegelablib::ShotKind kind)
{
    siegelablib::ShotSettings settings;
    settings.angleXDeg = angleXDeg;
    settings.angleYDeg = angleYDeg;
    settings.speed = speed;
    settings.kind = kind;
    return settings;
}

namespace siegelablib
{

    const float Launcher::MinAngleXDeg = -30.0f;
    const float Launcher::MaxAngleXDeg = 30.0f;
    const float Launcher::MinAngleYDeg = 5.0f;
    const float Launcher::MaxAngleYDeg = 55.0f;
    const float Launcher::MinSpeed = 8.0f;
    const float Launcher::MaxSpeed = 22.0f;

    Launcher::Launcher()
        : angleXDeg_(0.0f)
        , angleYDeg_(30.0f)
        , speed_(16.0f)
        , kind_(ShotKind::Standard)
    {
    }

    void Launcher::setAim(float angleXDeg, float angleYDeg, float speed)
    {
        angleXDeg_ = clampFloat(angleXDeg, MinAngleXDeg, MaxAngleXDeg);
        angleYDeg_ = clampFloat(angleYDeg, MinAngleYDeg, MaxAngleYDeg);
        speed_ = clampFloat(speed, MinSpeed, MaxSpeed);
    }

    void Launcher::chooseKindFromKey(int key)
    {
        if (key == 2) { kind_ = ShotKind::Heavy; }
        else if (key == 1) { kind_ = ShotKind::Standard; }
    }

    float Launcher::getAngleXDeg() const { return angleXDeg_; }
    float Launcher::getAngleYDeg() const { return angleYDeg_; }
    float Launcher::getSpeed() const { return speed_; }
    ShotKind Launcher::getKind() const { return kind_; }

    AimVec3 Launcher::getDirection() const
    {
        const float radX = toRadians(angleXDeg_);
        const float radY = toRadians(angleYDeg_);
        const float cosY = std::cos(radY);

        cyclone::Vector3 vec(
            cosY * std::cos(radX),
            std::sin(radY),
            cosY * std::sin(radX));
        vec.normalise();

        AimVec3 dir;
        dir.x = vec.x;
        dir.y = vec.y;
        dir.z = vec.z;
        return dir;
    }

    ShotSettings Launcher::makeShotSettings() const
    {
        return makeShotSettingsHelper(angleXDeg_, angleYDeg_, speed_, kind_);
    }
}