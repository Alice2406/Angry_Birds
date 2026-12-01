#ifndef SIEGELAB_LIBRARY_INPUTCONTROLLER_H_
#define SIEGELAB_LIBRARY_INPUTCONTROLLER_H_

namespace siegelablib
{
    class Launcher;

    enum class E_Keys
    {
        Key1 = 0,
        Key2,
        Left,
        Right,
        Up,
        Down,
        W,
        S,
        Space,
        Count
    };

    struct InputSnapshot
    {
        bool key[static_cast<int>(E_Keys::Count)] = { false };
    };

    struct AimInputDelta
    {
        float deltaAngleX = 0.0f;
        float deltaAngleY = 0.0f;
        float deltaSpeed = 0.0f;
    };

    class InputController
    {
    public:
        InputController();

        void capture();
        const InputSnapshot& getSnapshot() const;

        AimInputDelta computeAimDelta(float dt) const;
        void applyAimStep(
            float dt,
            float& angleX,
            float& angleY,
            float& speed,
            Launcher& launcher) const;

        void onKeyPressed(int key, Launcher& launcher);
        void onAimInput(
            float angleXDeg, float angleYDeg, float speed, Launcher& launcher);

    private:
        InputSnapshot snapshot_;
    };
}

#endif