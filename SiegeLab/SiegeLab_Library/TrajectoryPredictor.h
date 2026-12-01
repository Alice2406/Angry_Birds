#ifndef SIEGELAB_LIBRARY_TRAJECTORYPREDICTOR_H_
#define SIEGELAB_LIBRARY_TRAJECTORYPREDICTOR_H_
#include "GhostBody.h"
#include "SceneObjects.h"
#include "ShotSettings.h"

namespace siegelablib 
{
    class Launcher;

    struct PredictionPath 
    {
        static const int MaxPoints = 240;

        AimVec3 points[MaxPoints];
        int pointCount = 0;
        bool hitContact = false;
        bool reachedStepLimit = false;
    };

    class TrajectoryPredictor 
    {
    public:
        static const int DefaultMaxSteps = 180;

        PredictionPath predictUntilFirstContact(
            const ShotSettings& settings,
            const AimVec3& startPos,
            const AimVec3& direction,
            const SceneObjects& scene,
            int maxSteps = DefaultMaxSteps) const;

        PredictionPath predictUntilFirstContact(
            const Launcher& launcher,
            const AimVec3& startPos,
            const SceneObjects& scene,
            int maxSteps = DefaultMaxSteps) const;
    };

}
#endif