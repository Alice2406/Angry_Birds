#include "TrajectoryPredictor.h"

#include <memory>

#include "Launcher.h"
#include "Projectile.h"

namespace siegelablib
{

  namespace
  {

    const float kFixedStepDt = 1.0f / 60.0f;
    const int kMaxContactChecks = 8;
    const float kContactTolerance = 0.005f;
    const float kDefaultObstacleHalfExtent = 0.4f;
    const int kDefaultObstacleCount = 5;

    struct BoxObstacleSnapshot
    {
      cyclone::RigidBody body;
      cyclone::CollisionBox box;
    };

    struct ObstacleList
    {
      static const int kMaxCount = kDefaultObstacleCount + SceneObjects::kMaxEntities;
      BoxObstacleSnapshot boxes[kMaxCount];
      int count = 0;
    };

    BoxObstacleSnapshot MakeBoxObstacle(float _pos_x, float _pos_y, float _pos_z,
      float _half_x, float _half_y,
      float _half_z)
    {
      BoxObstacleSnapshot obs;
      obs.body.setPosition(_pos_x, _pos_y, _pos_z);
      obs.body.setVelocity(0.0f, 0.0f, 0.0f);
      obs.body.setRotation(0.0f, 0.0f, 0.0f);
      obs.body.setInverseMass(0.0f);
      obs.body.setAwake(false);
      obs.body.calculateDerivedData();
      obs.box.body = &obs.body;
      obs.box.halfSize = cyclone::Vector3(_half_x, _half_y, _half_z);
      obs.box.offset = cyclone::Matrix4();
      obs.box.calculateInternals();
      return obs;
    }

    void AddDefaultObstacles(ObstacleList& _list)
    {
      _list.boxes[_list.count++] =
        MakeBoxObstacle(6.0f, 1.25f, 0.0f, 0.4f, 1.25f, 0.4f);
      _list.boxes[_list.count++] =
        MakeBoxObstacle(10.0f, 0.5f, 0.0f, 0.5f, 0.5f, 0.5f);
      _list.boxes[_list.count++] =
        MakeBoxObstacle(13.0f, 0.8f, -1.0f, 0.2f, 0.8f, 0.2f);
      _list.boxes[_list.count++] =
        MakeBoxObstacle(13.0f, 0.8f, 1.0f, 0.2f, 0.8f, 0.2f);
      _list.boxes[_list.count++] =
        MakeBoxObstacle(13.0f, 1.7f, 0.0f, 1.2f, 0.2f, 1.2f);
    }

    std::unique_ptr<ObstacleList> BuildObstacleList(const SceneObjects& _scene)
    {
      auto list = std::make_unique<ObstacleList>();
      AddDefaultObstacles(*list);
      for (int i = 0;
        i < SceneObjects::kMaxEntities && list->count < ObstacleList::kMaxCount;
        ++i)
      {
        const EntityId id{ i, _scene.GetGenerationAt(i) };
        const GameEntity* entity = _scene.Get(id);
        if (entity != nullptr)
        {
          const cyclone::Vector3 p = entity->GetBody().getPosition();
          list->boxes[list->count++] = MakeBoxObstacle(
            static_cast<float>(p.x), static_cast<float>(p.y),
            static_cast<float>(p.z), kDefaultObstacleHalfExtent,
            kDefaultObstacleHalfExtent, kDefaultObstacleHalfExtent);
        }
      }
      return list;
    }

    cyclone::CollisionData MakeContactData(cyclone::Contact* _contacts,
      int _capacity)
    {
      cyclone::CollisionData data;
      data.contactArray = _contacts;
      data.contacts = _contacts;
      data.contactsLeft = _capacity;
      data.contactCount = 0;
      data.friction = 0.0f;
      data.restitution = 0.0f;
      data.tolerance = kContactTolerance;
      return data;
    }

    bool CheckFirstContact(GhostBody& _ghost,
      const cyclone::CollisionPlane& _ground,
      const ObstacleList& _obstacles)
    {
      cyclone::Contact contacts[kMaxContactChecks];
      cyclone::CollisionData data = MakeContactData(contacts, kMaxContactChecks);
      cyclone::CollisionDetector::sphereAndTruePlane(_ghost.GetSphere(), _ground,
        &data);
      if (data.contactCount > 0)
      {
        return true;
      }
      for (int i = 0; i < _obstacles.count; ++i)
      {
        cyclone::CollisionDetector::boxAndSphere(_obstacles.boxes[i].box,
          _ghost.GetSphere(), &data);
        if (data.contactCount > 0)
        {
          return true;
        }
      }
      return false;
    }

    PredictionPath SimulateGhostPath(GhostBody& _ghost,
      const ObstacleList& _obstacles,
      int _max_steps)
    {
      cyclone::CollisionPlane ground;
      ground.direction = cyclone::Vector3(0.0f, 1.0f, 0.0f);
      ground.offset = 0.0f;

      PredictionPath path;
      path.points[path.point_count++] = _ghost.GetPosition();
      for (int step = 0; step < _max_steps; ++step)
      {
        _ghost.StepFixed(kFixedStepDt);
        if (path.point_count < PredictionPath::kMaxPoints)
        {
          path.points[path.point_count++] = _ghost.GetPosition();
        }
        if (CheckFirstContact(_ghost, ground, _obstacles))
        {
          path.hit_contact = true;
          return path;
        }
      }
      path.reached_step_limit = true;
      return path;
    }

  }

  PredictionPath TrajectoryPredictor::PredictUntilFirstContact(
    const ShotSettings& _settings,
    const AimVec3& _start_pos,
    const AimVec3& _direction,
    const SceneObjects& _scene,
    int _max_steps) const
  {
    if (_max_steps <= 0)
    {
      PredictionPath empty;
      empty.reached_step_limit = true;
      return empty;
    }
    if (_max_steps > PredictionPath::kMaxPoints)
    {
      _max_steps = PredictionPath::kMaxPoints;
    }
    const std::unique_ptr<ObstacleList> obstacles = BuildObstacleList(_scene);
    GhostBody ghost;
    ghost.ConfigureFromShot(_settings, _start_pos, _direction);
    return SimulateGhostPath(ghost, *obstacles, _max_steps);
  }

  PredictionPath TrajectoryPredictor::PredictUntilFirstContact(
    const Launcher& _launcher,
    const AimVec3& _start_pos,
    const SceneObjects& _scene,
    int _max_steps) const
  {
    return PredictUntilFirstContact(_launcher.MakeShotSettings(), _start_pos,
      _launcher.GetDirection(), _scene, _max_steps);
  }

}