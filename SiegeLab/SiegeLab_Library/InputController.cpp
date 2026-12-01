#include "InputController.h"
#include "Launcher.h"
#include "raylib.h"

namespace
{
    const int kRaylibKeys[static_cast<int>(siegelablib::E_Keys::Count)] = {
        KEY_ONE,
        KEY_TWO,
        KEY_LEFT,
        KEY_RIGHT,
        KEY_UP,
        KEY_DOWN,
        KEY_W,
        KEY_S,
        KEY_SPACE
    };

    int axisSign(bool negativeDown, bool positiveDown)
    {
        int sign = 0;
        if (negativeDown) { --sign; }
        if (positiveDown) { ++sign; }
        return sign;
    }
}

namespace siegelablib
{
    InputController::InputController()
        : snapshot_()
    {
    }

    void InputController::capture()
    {
        const int count = static_cast<int>(E_Keys::Count);
        for (int i = 0; i < count; ++i)
        {
            snapshot_.key[i] = IsKeyDown(kRaylibKeys[i]);
        }
    }

    const InputSnapshot& InputController::getSnapshot() const
    {
        return snapshot_;
    }

    AimInputDelta InputController::computeAimDelta(float dt) const
    {
        const int xSign = axisSign(
            snapshot_.key[static_cast<int>(E_Keys::Left)],
            snapshot_.key[static_cast<int>(E_Keys::Right)]);
        const int ySign = axisSign(
            snapshot_.key[static_cast<int>(E_Keys::Down)],
            snapshot_.key[static_cast<int>(E_Keys::Up)]);
        const int sSign = axisSign(
            snapshot_.key[static_cast<int>(E_Keys::S)],
            snapshot_.key[static_cast<int>(E_Keys::W)]);

        AimInputDelta out;
        out.deltaAngleX = static_cast<float>(xSign) * 30.0f * dt;
        out.deltaAngleY = static_cast<float>(ySign) * 30.0f * dt;
        out.deltaSpeed = static_cast<float>(sSign) * 10.0f * dt;
        return out;
    }

    void InputController::applyAimStep(
        float dt,
        float& angleX,
        float& angleY,
        float& speed,
        Launcher& launcher) const
    {
        const AimInputDelta d = computeAimDelta(dt);
        angleX += d.deltaAngleX;
        angleY += d.deltaAngleY;
        speed += d.deltaSpeed;
        launcher.setAim(angleX, angleY, speed);
        angleX = launcher.getAngleXDeg();
        angleY = launcher.getAngleYDeg();
        speed = launcher.getSpeed();
    }

    void InputController::onKeyPressed(int key, Launcher& launcher)
    {
        launcher.chooseKindFromKey(key);
    }

    void InputController::onAimInput(
        float angleXDeg, float angleYDeg, float speed, Launcher& launcher)
    {
        launcher.setAim(angleXDeg, angleYDeg, speed);
    }
}