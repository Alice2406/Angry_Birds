#include "CameraManager.h"

#include <utility>

#include "ICameraController.h"
#include "InputController.h"

namespace siegelablib
{

    CameraManager::~CameraManager() = default;
    CameraManager::CameraManager(CameraManager&&) noexcept = default;
    CameraManager& CameraManager::operator=(CameraManager&&) noexcept = default;

    void CameraManager::SetActive(
      std::unique_ptr<ICameraController> _controller)
    {
        m_active_controller = std::move(_controller);
    }

    void CameraManager::Update(const InputSnapshot& _input, float _dt)
    {
        if (m_active_controller)
        {
            m_active_controller->Update(_input, _dt);
        }
    }

    Camera3D CameraManager::GetCamera() const
    {
        if (m_active_controller)
        {
            return m_active_controller->GetCamera();
        }

        Camera3D camera{ 0 };
        camera.position = { 0.0f, 1.0f, 12.0f };
        camera.target = { 0.0f, 1.0f, 0.0f };
        camera.up = { 0.0f, 1.0f, 0.0f };
        camera.fovy = 45.0f;
        camera.projection = CAMERA_PERSPECTIVE;
        return camera;
    }

    void CameraManager::Reset()
    {
        if (m_active_controller)
        {
            m_active_controller->Reset();
        }
    }

}
