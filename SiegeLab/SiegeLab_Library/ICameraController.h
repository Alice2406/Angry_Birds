#ifndef SIEGELAB_LIBRARY_I_CAMERA_CONTROLLER_H_
#define SIEGELAB_LIBRARY_I_CAMERA_CONTROLLER_H_

#include <raylib.h>

namespace siegelablib
{

    struct InputSnapshot;

    class ICameraController
    {
    public:
        virtual ~ICameraController() = default;

        virtual void Update(const InputSnapshot& _input, float _dt) = 0;
        virtual Camera3D GetCamera() const = 0;
        virtual void Reset() = 0;
    };

}

#endif
