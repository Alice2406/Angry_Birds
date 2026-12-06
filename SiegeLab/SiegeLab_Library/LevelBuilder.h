#ifndef SIEGELAB_LIBRARY_LEVEL_BUILDER_H_
#define SIEGELAB_LIBRARY_LEVEL_BUILDER_H_

#include <vector>

#include <cyclone/core.h>

#include "DamageSystem.h"
#include "EntityId.h"
#include "SceneObjects.h"

namespace siegelablib
{

    class LevelBuilder
    {
    public:
        LevelBuilder(SceneObjects& _scene, DamageSystem& _damage);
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

        SceneObjects& m_scene;
        DamageSystem& m_damage;
        std::vector<EntityId> m_targets;
    };

}

#endif
