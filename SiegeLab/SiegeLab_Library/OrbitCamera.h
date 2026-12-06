#ifndef SIEGELAB_LIBRARY_ORBIT_CAMERA_H_
#define SIEGELAB_LIBRARY_ORBIT_CAMERA_H_

#include <raylib.h>

#include "ICameraController.h"

namespace siegelablib
{

    struct InputSnapshot;

    class OrbitCamera : public ICameraController
    {
    public:
        explicit OrbitCamera(const ::Vector3& _target = { 0.0f, 1.0f, 0.0f },
          float _radius = 12.0f, float _rotation_speed_deg_per_second = 90.0f,
          float _degrees_per_pixel = 0.25f);

        void Update(const InputSnapshot& _input, float _dt) override;
        Camera3D GetCamera() const override;
        void Reset() override;

        float GetYaw() const;
        float GetPitch() const;
        float GetRadius() const;
        const ::Vector3& GetTarget() const;

    private:
        static constexpr float kMinPitchDeg = -85.0f;
        static constexpr float kMaxPitchDeg = 85.0f;
        static constexpr float kMinRadius = 3.0f;
        static constexpr float kMaxRadius = 40.0f;
        static constexpr float kWheelZoomStep = 1.0f;

        ::Vector3 m_target;
        ::Vector3 m_initial_target;
        float m_radius;
        float m_initial_radius;
        float m_rotation_speed_deg_per_second;
        float m_degrees_per_pixel;
        float m_yaw_deg;
        float m_pitch_deg;
    };

}

#endif