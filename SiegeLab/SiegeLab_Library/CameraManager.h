#ifndef SIEGELAB_LIBRARY_CAMERA_MANAGER_H_
#define SIEGELAB_LIBRARY_CAMERA_MANAGER_H_

#include <memory>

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

        void SetActive(std::unique_ptr<ICameraController> _controller);
        void Update(const InputSnapshot& _input, float _dt);
        Camera3D GetCamera() const;
        void Reset();

    private:
        std::unique_ptr<ICameraController> m_active_controller;
    };

}

#endif
