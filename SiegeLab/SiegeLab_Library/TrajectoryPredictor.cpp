#include "TrajectoryPredictor.h"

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


    struct BoxObstacleSnapshot
    {
      cyclone::RigidBody body;
      cyclone::CollisionBox box;
    };

    struct ObstacleList
    {
      static const int kMaxCount = SceneObjects::kMaxEntities;
      BoxObstacleSnapshot boxes[kMaxCount];
      int count = 0;
    };

    void ConfigureBoxObstacle(BoxObstacleSnapshot& _obstacle,
        cyclone::RigidBody& _body, float _pos_x, float _pos_y,
        float _pos_z)
    {
      _body.setPosition(_pos_x, _pos_y, _pos_z);
      _body.setVelocity(0.0f, 0.0f, 0.0f);
      _body.setRotation(0.0f, 0.0f, 0.0f);
      _body.setInverseMass(0.0f);
      _body.setAwake(false);
      _body.calculateDerivedData();
      _obstacle.box.body = &_body;
      _obstacle.box.halfSize = cyclone::Vector3(
          kDefaultObstacleHalfExtent, kDefaultObstacleHalfExtent,
          kDefaultObstacleHalfExtent);
      _obstacle.box.offset = cyclone::Matrix4();
      _obstacle.box.calculateInternals();
    }


    void BuildObstacleList(const SceneObjects& _scene,
        ObstacleList& _list)
    {
      for (int i = 0;
        i < SceneObjects::kMaxEntities && _list.count < ObstacleList::kMaxCount;
        ++i)
      {
        const EntityId id{ i, _scene.GetGenerationAt(i) };
        const GameEntity* entity = _scene.Get(id);
        if (entity != nullptr)
        {
          const cyclone::Vector3 p = entity->GetBody().getPosition();
          BoxObstacleSnapshot& obstacle = _list.boxes[_list.count++];
          ConfigureBoxObstacle(obstacle, obstacle.body,
              static_cast<float>(p.x), static_cast<float>(p.y),
              static_cast<float>(p.z));
        }
      }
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
      cyclone::CollisionData data =
          MakeContactData(contacts, kMaxContactChecks);
      cyclone::CollisionDetector::sphereAndTruePlane(
          _ghost.GetSphere(), _ground,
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

    void AppendPosition(PredictionPath& _path, const GhostBody& _ghost)
    {
      if (_path.point_count < PredictionPath::kMaxPoints)
      {
        _path.points[_path.point_count++] = _ghost.GetPosition();
      }
    }

    void SimulateSteps(GhostBody& _ghost, const ObstacleList& _obstacles,
        int _max_steps, PredictionPath& _path)
    {
      cyclone::CollisionPlane ground;
      ground.direction = cyclone::Vector3(0.0f, 1.0f, 0.0f);
      ground.offset = 0.0f;
      for (int step = 0; step < _max_steps; ++step)
      {
        _ghost.StepFixed(kFixedStepDt);
        AppendPosition(_path, _ghost);
        if (CheckFirstContact(_ghost, ground, _obstacles))
        {
          _path.hit_contact = true;
          return;
        }
      }
      _path.reached_step_limit = true;
    }

    PredictionPath SimulateGhostPath(GhostBody& _ghost,
        const ObstacleList& _obstacles, int _max_steps)
    {
      PredictionPath path;
      AppendPosition(path, _ghost);
      SimulateSteps(_ghost, _obstacles, _max_steps, path);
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
    ObstacleList obstacles;
    BuildObstacleList(_scene, obstacles);
    GhostBody ghost;
    ghost.ConfigureFromShot(_settings, _start_pos, _direction);
    return SimulateGhostPath(ghost, obstacles, _max_steps);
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