#include "Projectile.h"
#include "cyclone/core.h"

siegelablib::AimVec3 normalizeWithCore(const siegelablib::AimVec3& d)
{
    cyclone::Vector3 vec(d.x, d.y, d.z);
    vec.normalise();

    siegelablib::AimVec3 out;
    out.x = vec.x;
    out.y = vec.y;
    out.z = vec.z;
    return out;
}


namespace siegelablib
{

    Projectile::Projectile()
        : radius(0.28f)
    {
        sphere.body = &body;
        sphere.radius = radius;
        sphere.calculateInternals();
    }

    Projectile::~Projectile()
    {
    }

    void Projectile::setupBodyAndSphere(float mass, float radiusprojectile)
    {
        radius = radiusprojectile;
        body.setMass(mass);
        body.setDamping(0.99f, 0.8f);
        body.setAcceleration(cyclone::Vector3::GRAVITY);

        const float inertiaDiag = (2.0f / 5.0f) * mass * radius * radius;
        cyclone::Matrix3 inertia;
        inertia.setDiagonal(inertiaDiag, inertiaDiag, inertiaDiag);
        body.setInertiaTensor(inertia);
        body.setAwake(true);
        body.setCanSleep(true);
        body.calculateDerivedData();

        sphere.body = &body;
        sphere.radius = radius;
        sphere.calculateInternals();
    }

    void Projectile::fire(
        const AimVec3& startPos,
        const AimVec3& direction,
        float speed)
    {
        const AimVec3 dir = normalizeWithCore(direction);
        body.setPosition(startPos.x, startPos.y, startPos.z);
        body.setVelocity(dir.x * speed, dir.y * speed, dir.z * speed);
        body.setRotation(0.0f, 0.0f, 0.0f);
        body.setAcceleration(cyclone::Vector3::GRAVITY);
        body.clearAccumulators();
        body.setAwake(true);
        body.calculateDerivedData();

        sphere.body = &body;
        sphere.radius = radius;
        sphere.calculateInternals();
    }

    void Projectile::update(float dt)
    {
        body.integrate(dt);
        sphere.calculateInternals();
    }

    cyclone::CollisionSphere& Projectile::getSphere() { return sphere; }
    const cyclone::CollisionSphere& Projectile::getSphere() const { return sphere; }
    float Projectile::getRadius() const { return radius; }
}