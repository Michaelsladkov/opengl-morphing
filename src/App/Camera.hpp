#pragma once

#include <QMatrix4x4>

class Camera {
  private:
    QVector3D pos{0.0, 0.0, 0.0};
    float yaw;
    float pitch;
    float mouse_sensitivity = 0.5;
    float move_speed = 10;
    QVector3D front{0.0f, 0.0f, -1.0f};
    QVector3D up{0.0f, 1.0f, 0.0f};
    QVector3D right{1.0f, 0.0f, 0.0f};
    QVector3D world_up{0.0f, 1.0f, 0.0f};
    bool view_dirty = true;
    QMatrix4x4 view;

    static constexpr float max_pitch = 89.0f;
    static constexpr float min_pitch = -89.0f;

    void updateCameraVectors();
    void updateViewMatrix();

  public:
    Camera();
    ~Camera() = default;
    const QMatrix4x4 &getViewMatrix();
    void moveForward(float distance);
    void moveBackward(float distance);
    void moveLeft(float distance);
    void moveRight(float distance);
    void moveUp(float distance);
    void moveDown(float distance);
    void setYaw(float yaw);
    void setPitch(float pitch);
    float getYaw() const { return yaw; }
    float getPitch() const { return pitch; }
    const QVector3D& getFront() const { return front; }

    void setMouseSensitivity(float sensitivity) {
        mouse_sensitivity = sensitivity;
    }
    void setMoveSpeed(float speed) { move_speed = speed; }
    const QVector3D & getPosition() const { return pos; }

    void processMouseMovement(float xOffset, float yOffset);
    void processKeyboardInput(const QSet<int> &pressedKeys, float deltaTime);
};