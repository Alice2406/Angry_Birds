#ifndef SIEGELAB_LIBRARY_LEVEL_BUILDER_H_
#define SIEGELAB_LIBRARY_LEVEL_BUILDER_H_

#include <vector>

#include <cyclone/core.h>
#include <cyclone/joints.h>
#include <cyclone/fgen.h>

#include "DamageSystem.h"
#include "EntityId.h"
#include "PhysicsWorld.h"
#include "SceneObjects.h"

namespace siegelablib
{
    class LevelBuilder
    {
    public:
        LevelBuilder(SceneObjects& _scene, DamageSystem& _damage,
          PhysicsWorld& _world);
        ~LevelBuilder();
        LevelBuilder(const LevelBuilder&) = delete;
        LevelBuilder& operator=(const LevelBuilder&) = delete;
        int Build(int _level_index);
        bool IsTarget(EntityId _id) const;
        void RemoveTarget(EntityId _id);
        int GetTargetsLeft() const;

    private:
        EntityId AddBlock(const cyclone::Vector3& _position,
          const cyclone::Vector3& _half_size, float _mass, float _threshold,
          bool _target, EntityId _required_source = EntityId{},
          bool _destructible = true, bool _render_cage = false);
        void BuildLevelOne();
        void BuildLevelTwo();
        void BuildLevelThree();
        void BuildWreckingBall();
        void BuildLevelThreeStructure();
        void ReleaseConstraints();
        void ReleaseSprings();
        void ReleaseJoints();

        SceneObjects& m_scene;
        DamageSystem& m_damage;
        PhysicsWorld& m_world;
        cyclone::Joint* m_seesaw_joint = nullptr;
        cyclone::Joint* m_wrecking_ball_joint = nullptr;
        struct SpringRegistration
        {
            cyclone::RigidBody* body;
            cyclone::Spring* spring;
        };
        void RegisterSpring(GameEntity* _body, GameEntity* _anchor,
          float _spring_k, float _rest_length);
        std::vector<SpringRegistration> m_springs;
        std::vector<EntityId> m_targets;
    };
}

#endif
