#ifndef SIEGELAB_LIBRARY_CAMERA_MANAGER_H_
#define SIEGELAB_LIBRARY_CAMERA_MANAGER_H_

#include <raylib.h>

namespace siegelablib
{

    class ICameraController;
    struct InputSnapshot;

    class CameraManager
    {
    public:
        CameraManager() = default;
        ~CameraManager();

        CameraManager(const CameraManager&) = delete;
        CameraManager& operator=(const CameraManager&) = delete;
        CameraManager(CameraManager&&) noexcept;
        CameraManager& operator=(CameraManager&&) noexcept;

        void SetActive(ICameraController* _controller);
        void Update(const InputSnapshot& _input, float _dt);
        Camera3D GetCamera() const;
        void Reset();

    private:
        ICameraController* m_active_controller = nullptr;
    };

}

#endif
