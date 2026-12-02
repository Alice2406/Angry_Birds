#include "Block.h"
#include "raylib.h"
#include "rlgl.h"

namespace siegelablib
{
    Block::Block(const cyclone::Vector3& halfSize, cyclone::real mass, const cyclone::Vector3& position)
    {
        const cyclone::real w = halfSize.x * 2;
        const cyclone::real h = halfSize.y * 2;
        const cyclone::real d = halfSize.z * 2;

        rigid_body.setPosition(position);
        rigid_body.setOrientation(1.0f, 0.0f, 0.0f, 0.0f);
        rigid_body.setVelocity(0.0f, 0.0f, 0.0f);
        rigid_body.setRotation(0.0f, 0.0f, 0.0f);
        rigid_body.setMass(mass);

        cyclone::Matrix3 inertia;
        inertia.setBlockInertiaTensor(halfSize, mass);
        rigid_body.setInertiaTensor(inertia);

        rigid_body.setDamping(0.98f, 0.85f);
        rigid_body.setAcceleration(cyclone::Vector3::GRAVITY);
        rigid_body.setCanSleep(true);
        rigid_body.setAwake(true);
        rigid_body.clearAccumulators();
        rigid_body.calculateDerivedData();

        collision_box.body = &rigid_body;
        collision_box.halfSize = halfSize;
        collision_box.calculateInternals();
    }

    void Block::update(cyclone::real duration)
    {
        rigid_body.integrate(duration);
        collision_box.calculateInternals();
    }

    void Block::prepareForStep()
    {
        
        rigid_body.calculateDerivedData();
        collision_box.calculateInternals();
    }

    void Block::draw()
    {
    
        float m[16];
        rigid_body.getGLTransform(m);
        rlPushMatrix();
        rlMultMatrixf(m);
        const Vector3 size = {
            collision_box.halfSize.x * 2,
            collision_box.halfSize.y * 2,
            collision_box.halfSize.z * 2
          };
        DrawCubeV({ 0, 0, 0 }, size, BROWN);
        DrawCubeWiresV({ 0, 0, 0 }, size, DARKBROWN);
        rlPopMatrix();

    }
}