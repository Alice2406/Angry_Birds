#ifndef SIEGELAB_LIBRARY_SCENE_OBJECTS_H_
#define SIEGELAB_LIBRARY_SCENE_OBJECTS_H_

#include <type_traits>

#include "EntityId.h"
#include "GameEntity.h"

namespace siegelablib
{

  class SceneObjects
  {
  public:
    static const int kMaxEntities = 64;

    SceneObjects();
    ~SceneObjects();

    EntityId CreateEntity(GameEntity* _entity);

    template <typename EntityType>
    EntityId CreateEntity()
    {
      static_assert(std::is_base_of<GameEntity, EntityType>::value,
        "EntityType doit heriter de GameEntity");
      return CreateEntity(new EntityType());
    }

    GameEntity* Get(EntityId _id);
    const GameEntity* Get(EntityId _id) const;
    int GetGenerationAt(int _slot) const;
    void MarkForRemoval(EntityId _id);
    void FlushRemovals();
    void Clear();

    void UpdateAll(float _dt);
    void DrawAll();

  private:
    GameEntity* m_entities[kMaxEntities] = { nullptr };
    int m_generations[kMaxEntities] = { 0 };
    bool m_to_remove[kMaxEntities] = { false };
  };

}

#endif