#include "TrajectoryPredictor.h"
#include "Launcher.h"
#include "Projectile.h"

namespace siegelablib
{
    struct BoxObstacleSnapshot
    {
        cyclone::RigidBody body;
        cyclone::CollisionBox box;
    };

    struct ObstacleList
    {
        static const int MaxCount = 5 + SceneObjects::MaxEntities;
        BoxObstacleSnapshot boxes[MaxCount];
        int count = 0;
    };

    static BoxObstacleSnapshot makeBoxObstacle(
        float posX, float posY, float posZ,
        float halfX, float halfY, float halfZ)
    {
        BoxObstacleSnapshot obs;
        obs.body.setPosition(posX, posY, posZ);
        obs.body.setVelocity(0.0f, 0.0f, 0.0f);
        obs.body.setRotation(0.0f, 0.0f, 0.0f);
        obs.body.setInverseMass(0.0f);
        obs.body.setAwake(false);
        obs.body.calculateDerivedData();
        obs.box.body = &obs.body;
        obs.box.halfSize = cyclone::Vector3(halfX, halfY, halfZ);
        obs.box.offset = cyclone::Matrix4();
        obs.box.calculateInternals();
        return obs;
    }

    static void addDefaultObstacles(ObstacleList& list)
    {
        list.boxes[list.count++] = makeBoxObstacle(
            6.0f, 1.25f, 0.0f, 0.4f, 1.25f, 0.4f);
        list.boxes[list.count++] = makeBoxObstacle(
            10.0f, 0.5f, 0.0f, 0.5f, 0.5f, 0.5f);
        list.boxes[list.count++] = makeBoxObstacle(
            13.0f, 0.8f, -1.0f, 0.2f, 0.8f, 0.2f);
        list.boxes[list.count++] = makeBoxObstacle(
            13.0f, 0.8f, 1.0f, 0.2f, 0.8f, 0.2f);
        list.boxes[list.count++] = makeBoxObstacle(
            13.0f, 1.7f, 0.0f, 1.2f, 0.2f, 1.2f);
    }

    static ObstacleList buildObstacleList(const SceneObjects& scene)
    {
        ObstacleList list;
        addDefaultObstacles(list);
        for (int i = 0; i < SceneObjects::MaxEntities
            && list.count < ObstacleList::MaxCount; ++i)
        {
            const EntityId id{ i, scene.getGenerationAt(i) };
            const GameEntity* entity = scene.get(id);
            if (entity != nullptr)
            {
                const cyclone::Vector3 p = entity->getBody().getPosition();
                list.boxes[list.count++] = makeBoxObstacle(
                    static_cast<float>(p.x), static_cast<float>(p.y),
                    static_cast<float>(p.z), 0.4f, 0.4f, 0.4f);
            }
        }
        return list;
    }

    static cyclone::CollisionData makeContactData(
        cyclone::Contact* contacts,
        int capacity)
    {
        cyclone::CollisionData data;
        data.contactArray = contacts;
        data.contacts = contacts;
        data.contactsLeft = capacity;
        data.contactCount = 0;
        data.friction = 0.0f;
        data.restitution = 0.0f;
        data.tolerance = 0.005f;
        return data;
    }

    static bool checkFirstContact(
        GhostBody& ghost,
        const cyclone::CollisionPlane& ground,
        const ObstacleList& obstacles)
    {
        cyclone::Contact contacts[8];
        cyclone::CollisionData data = makeContactData(contacts, 8);
        cyclone::CollisionDetector::sphereAndTruePlane(
            ghost.getSphere(), ground, &data);
        if (data.contactCount > 0) { return true; }

        for (int i = 0; i < obstacles.count; ++i)
        {
            cyclone::CollisionDetector::boxAndSphere(
                obstacles.boxes[i].box, ghost.getSphere(), &data);
            if (data.contactCount > 0) { return true; }
        }
        return false;
    }

    static PredictionPath simulateGhostPath(
        GhostBody& ghost,
        const ObstacleList& obstacles,
        int maxSteps)
    {
        cyclone::CollisionPlane ground;
        ground.direction = cyclone::Vector3(0.0f, 1.0f, 0.0f);
        ground.offset = 0.0f;

        PredictionPath path;
        path.points[path.pointCount++] = ghost.getPosition();
        for (int step = 0; step < maxSteps; ++step)
        {
            ghost.stepFixed(1.0f / 60.0f);
            if (path.pointCount < PredictionPath::MaxPoints)
            {
                path.points[path.pointCount++] = ghost.getPosition();
            }
            if (checkFirstContact(ghost, ground, obstacles))
            {
                path.hitContact = true;
                return path;
            }
        }
        path.reachedStepLimit = true;
        return path;
    }

    PredictionPath TrajectoryPredictor::predictUntilFirstContact(
        const ShotSettings& settings,
        const AimVec3& startPos,
        const AimVec3& direction,
        const SceneObjects& scene,
        int maxSteps) const
    {
        if (maxSteps <= 0)
        {
            PredictionPath empty;
            empty.reachedStepLimit = true;
            return empty;
        }
        if (maxSteps > PredictionPath::MaxPoints)
        {
            maxSteps = PredictionPath::MaxPoints;
        }
        const ObstacleList obstacles = buildObstacleList(scene);
        GhostBody ghost;
        ghost.configureFromShot(settings, startPos, direction);
        return simulateGhostPath(ghost, obstacles, maxSteps);
    }

    PredictionPath TrajectoryPredictor::predictUntilFirstContact(
        const Launcher& launcher,
        const AimVec3& startPos,
        const SceneObjects& scene,
        int maxSteps) const
    {
        return predictUntilFirstContact(
            launcher.makeShotSettings(),
            startPos,
            launcher.getDirection(),
            scene,
            maxSteps);
    }
}