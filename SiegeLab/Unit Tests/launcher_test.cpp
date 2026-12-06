#include "pch.h"

#include <cmath>

#include <cyclone/core.h>

#include "InputController.h"
#include "Launcher.h"
#include "ShotSettings.h"

namespace tests
{

  namespace
  {

    float ToCycloneLength(const siegelablib::AimVec3& _vec)
    {
      const cyclone::Vector3 vec(_vec.x, _vec.y, _vec.z);
      return static_cast<float>(vec.magnitude());
    }

    float FakeCameraYaw(float _yaw_deg)
    {
      return _yaw_deg;
    }

  }

  TEST(LauncherTests, L01_ZeroAzimuthHasNoZComponent)
  {
    siegelablib::Launcher launcher;
    launcher.SetAim(0.0f, 30.0f, 16.0f);
    const siegelablib::AimVec3 dir = launcher.GetDirection();

    EXPECT_NEAR(dir.x, 0.8660f, 1e-4f);
    EXPECT_NEAR(dir.y, 0.5000f, 1e-4f);
    EXPECT_NEAR(dir.z, 0.0000f, 1e-4f);
  }

  TEST(LauncherTests, L02_DirectionIsNormalized)
  {
    siegelablib::Launcher launcher;
    launcher.SetAim(30.0f, 30.0f, 16.0f);
    const siegelablib::AimVec3 dir_1 = launcher.GetDirection();
    EXPECT_NEAR(dir_1.x, 0.7500f, 1e-4f);
    EXPECT_NEAR(dir_1.y, 0.5000f, 1e-4f);
    EXPECT_NEAR(dir_1.z, 0.4330f, 1e-4f);
    EXPECT_NEAR(ToCycloneLength(dir_1), 1.0f, 1e-4f);

    launcher.SetAim(-30.0f, 45.0f, 16.0f);
    const siegelablib::AimVec3 dir_2 = launcher.GetDirection();
    EXPECT_NEAR(dir_2.x, 0.6124f, 1e-4f);
    EXPECT_NEAR(dir_2.y, 0.7071f, 1e-4f);
    EXPECT_NEAR(dir_2.z, -0.3536f, 1e-4f);
    EXPECT_NEAR(ToCycloneLength(dir_2), 1.0f, 1e-4f);
  }

  TEST(LauncherTests, L03_ParametersAreClamped)
  {
    siegelablib::Launcher launcher;
    launcher.SetAim(45.0f, -10.0f, 30.0f);

    EXPECT_NEAR(launcher.GetAngleXDeg(), 30.0f, 1e-4f);
    EXPECT_NEAR(launcher.GetAngleYDeg(), 5.0f, 1e-4f);
    EXPECT_NEAR(launcher.GetSpeed(), 22.0f, 1e-4f);
  }

  TEST(LauncherTests, L04_AimIsIndependentFromCamera)
  {
    siegelablib::Launcher launcher;
    launcher.SetAim(20.0f, 30.0f, 16.0f);
    const float yaw_0 = FakeCameraYaw(0.0f);
    const siegelablib::AimVec3 dir_before = launcher.GetDirection();
    const float yaw_1 = FakeCameraYaw(120.0f);
    const siegelablib::AimVec3 dir_after = launcher.GetDirection();

    EXPECT_NEAR(yaw_1 - yaw_0, 120.0f, 1e-4f);
    EXPECT_NEAR(dir_before.x, 0.8138f, 1e-4f);
    EXPECT_NEAR(dir_before.y, 0.5000f, 1e-4f);
    EXPECT_NEAR(dir_before.z, 0.2962f, 1e-4f);
    EXPECT_NEAR(std::abs(dir_after.x - dir_before.x), 0.0f, 1e-4f);
    EXPECT_NEAR(std::abs(dir_after.y - dir_before.y), 0.0f, 1e-4f);
    EXPECT_NEAR(std::abs(dir_after.z - dir_before.z), 0.0f, 1e-4f);
  }

  TEST(LauncherTests, L05_SelectsConcreteProjectileKind)
  {
    siegelablib::Launcher launcher;
    siegelablib::InputController input;
    input.OnAimInput(0.0f, 30.0f, 16.0f, launcher);

    input.OnKeyPressed(2, launcher);
    const siegelablib::ShotSettings shot_2 = launcher.MakeShotSettings();
    EXPECT_EQ(shot_2.kind, siegelablib::ShotKind::kHeavy);
    EXPECT_NEAR(shot_2.speed, 16.0f, 1e-4f);

    input.OnKeyPressed(1, launcher);
    const siegelablib::ShotSettings shot_1 = launcher.MakeShotSettings();
    EXPECT_EQ(shot_1.kind, siegelablib::ShotKind::kStandard);
    EXPECT_NEAR(shot_1.speed, 16.0f, 1e-4f);
  }

}