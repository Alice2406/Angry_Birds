#include "pch.h"

#include <cmath>
#include <memory>

#include "CameraManager.h"
#include "ICameraController.h"
#include "InputController.h"
#include "Launcher.h"
#include "OrbitCamera.h"

namespace tests
{
  namespace
  {
    class FixedCameraController : public siegelablib::ICameraController
    {
    public:
      explicit FixedCameraController(const ::Vector3& _position)
        : position(_position), update_count(0), reset_count(0) {}

      void Update(const siegelablib::InputSnapshot&, float) override
      {
        ++update_count;
      }

      Camera3D GetCamera() const override
      {
        Camera3D camera{};
        camera.position = position;
        camera.target = { 0.0f, 1.0f, 0.0f };
        camera.up = { 0.0f, 1.0f, 0.0f };
        camera.fovy = 45.0f;
        camera.projection = CAMERA_PERSPECTIVE;
        return camera;
      }

      void Reset() override { ++reset_count; }

      ::Vector3 position;
      int update_count;
      int reset_count;
    };
  }

  TEST(OrbitCameraTests, CAM01_DefaultTargetAndRadiusAreStable)
  {
    siegelablib::OrbitCamera camera;
    EXPECT_FLOAT_EQ(camera.GetTarget().x, 0.0f);
    EXPECT_FLOAT_EQ(camera.GetTarget().y, 1.0f);
    EXPECT_FLOAT_EQ(camera.GetTarget().z, 0.0f);
    EXPECT_FLOAT_EQ(camera.GetRadius(), 12.0f);
    const Camera3D pose = camera.GetCamera();
    EXPECT_NEAR(pose.position.x, 0.0f, 1e-5f);
    EXPECT_NEAR(pose.position.y, 1.0f, 1e-5f);
    EXPECT_NEAR(pose.position.z, 12.0f, 1e-5f);
    EXPECT_FLOAT_EQ(pose.target.y, 1.0f);
  }

  TEST(OrbitCameraTests, CAM02_MouseDegreesPerPixelDoesNotUseDeltaTime)
  {
    siegelablib::OrbitCamera camera({ 0.0f, 0.0f, 0.0f }, 10.0f, 90.0f, 0.25f);
    siegelablib::InputSnapshot input;
    input.right_mouse_down = true;
    input.mouse_delta = { 40.0f, -20.0f };
    camera.Update(input, 0.001f);
    EXPECT_NEAR(camera.GetYaw(), 10.0f, 1e-5f);
    EXPECT_NEAR(camera.GetPitch(), 5.0f, 1e-5f);
  }

  TEST(OrbitCameraTests, CAM03_KeyboardRotationScalesWithDeltaTime)
  {
    siegelablib::OrbitCamera one_step({ 0.0f, 0.0f, 0.0f }, 10.0f, 90.0f);
    siegelablib::OrbitCamera two_steps({ 0.0f, 0.0f, 0.0f }, 10.0f, 90.0f);
    siegelablib::InputSnapshot input;
    input.camera_yaw_axis = 1.0f;
    input.camera_pitch_axis = 1.0f;
    one_step.Update(input, 0.5f);
    two_steps.Update(input, 0.25f);
    two_steps.Update(input, 0.25f);
    EXPECT_NEAR(one_step.GetYaw(), 45.0f, 1e-5f);
    EXPECT_NEAR(two_steps.GetYaw(), 45.0f, 1e-5f);
    EXPECT_NEAR(one_step.GetPitch(), two_steps.GetPitch(), 1e-5f);
  }

  TEST(OrbitCameraTests, CAM04_PitchAndZoomAreClamped)
  {
    siegelablib::OrbitCamera camera({ 0.0f, 0.0f, 0.0f }, 12.0f, 1000.0f);
    siegelablib::InputSnapshot input;
    input.camera_pitch_axis = 1.0f;
    input.mouse_wheel = 100.0f;
    camera.Update(input, 1.0f);
    EXPECT_NEAR(camera.GetPitch(), 85.0f, 1e-5f);
    EXPECT_NEAR(camera.GetRadius(), 3.0f, 1e-5f);
    input.camera_pitch_axis = -1.0f;
    input.mouse_wheel = -100.0f;
    camera.Update(input, 1.0f);
    EXPECT_NEAR(camera.GetPitch(), -85.0f, 1e-5f);
    EXPECT_NEAR(camera.GetRadius(), 40.0f, 1e-5f);
  }

  TEST(OrbitCameraTests, CAM05_OrbitDoesNotMutateLauncherAim)
  {
    siegelablib::Launcher launcher;
    launcher.SetAim(20.0f, 30.0f, 16.0f);
    const siegelablib::AimVec3 before = launcher.GetDirection();
    siegelablib::OrbitCamera camera;
    siegelablib::InputSnapshot input;
    input.right_mouse_down = true;
    input.mouse_delta = { 240.0f, -80.0f };
    input.camera_yaw_axis = 1.0f;
    camera.Update(input, 1.0f);
    const siegelablib::AimVec3 after = launcher.GetDirection();
    EXPECT_NEAR(after.x, before.x, 1e-6f);
    EXPECT_NEAR(after.y, before.y, 1e-6f);
    EXPECT_NEAR(after.z, before.z, 1e-6f);
  }

  TEST(OrbitCameraTests, CAM06_CameraManagerCanSubstituteController)
  {
    siegelablib::CameraManager manager;
    manager.SetActive(std::unique_ptr<siegelablib::ICameraController>(
      new FixedCameraController({ 5.0f, 2.0f, 5.0f })));
    siegelablib::InputSnapshot input;
    manager.Update(input, 0.25f);
    const Camera3D pose = manager.GetCamera();
    EXPECT_FLOAT_EQ(pose.position.x, 5.0f);
    EXPECT_FLOAT_EQ(pose.position.y, 2.0f);
    EXPECT_FLOAT_EQ(pose.position.z, 5.0f);
    manager.Reset();
  }
}
