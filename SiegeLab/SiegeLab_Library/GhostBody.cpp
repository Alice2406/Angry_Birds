#include "GhostBody.h"
#include "cyclone/core.h"

namespace siegelablib
{
    GhostBody::GhostBody()
        : radius_(0.28f)
    {
        sphere_.body = &body_;
        sphere_.radius = radius_;
        sphere_.calculateInternals();
    }

    void GhostBody::configureFromShot(
        const ShotSettings& settings,
        const AimVec3& startPos,
        const AimVec3& direction)
    {
        float mass = 1.0f;
        float radius = 0.28f;

        if (settings.kind == ShotKind::Heavy)
        {
            mass = 2.0f;
            radius = 0.36f;
        }

        radius_ = radius;
        body_.setMass(mass);
        body_.setDamping(0.99f, 0.8f);
        body_.setAcceleration(cyclone::Vector3::GRAVITY);

        const float inertiaDiag = (2.0f / 5.0f) * mass * radius * radius;
        cyclone::Matrix3 inertia;
        inertia.setDiagonal(inertiaDiag, inertiaDiag, inertiaDiag);
        body_.setInertiaTensor(inertia);

        cyclone::Vector3 dir(direction.x, direction.y, direction.z);
        dir.normalise();

        body_.setPosition(startPos.x, startPos.y, startPos.z);
        body_.setVelocity(
            dir.x * settings.speed,
            dir.y * settings.speed,
            dir.z * settings.speed);
        body_.setRotation(0.0f, 0.0f, 0.0f);
        body_.clearAccumulators();
        body_.setAwake(true);
        body_.setCanSleep(false);
        body_.calculateDerivedData();

        sphere_.body = &body_;
        sphere_.radius = radius_;
        sphere_.offset = cyclone::Matrix4();
        sphere_.calculateInternals();
    }

    void GhostBody::stepFixed(float dt)
    {
        body_.integrate(dt);
        sphere_.calculateInternals();
    }

    AimVec3 GhostBody::getPosition() const
    {
        const cyclone::Vector3 pos = body_.getPosition();
        AimVec3 out;
        out.x = static_cast<float>(pos.x);
        out.y = static_cast<float>(pos.y);
        out.z = static_cast<float>(pos.z);
        return out;
    }

    const cyclone::CollisionSphere& GhostBody::getSphere() const
    {
        return sphere_;
    }

    cyclone::CollisionSphere& GhostBody::getSphere()
    {
        return sphere_;
    }
}