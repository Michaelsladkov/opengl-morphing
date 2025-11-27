#include "Camera.hpp"

#include <cmath>

namespace {
constexpr float degreesToRadians(float degrees) {
    constexpr float pi = 3.14159265358979323846;
    return degrees * static_cast<float>(pi) / 180.0f;
}
} // namespace

void Camera::updateCameraVectors() {
    QVector3D new_front;
    new_front.setX(cos(degreesToRadians(yaw)) * cos(degreesToRadians(pitch)));
    new_front.setY(sin(degreesToRadians(pitch)));
    new_front.setZ(sin(degreesToRadians(yaw)) * cos(degreesToRadians(pitch)));
    front = new_front.normalized();

    right = QVector3D::crossProduct(front, world_up).normalized();
    up = QVector3D::crossProduct(right, front).normalized();
    view_dirty = true;
}

Camera::Camera() {
    yaw = -90.0f;
    pitch = 0.0f;

    updateCameraVectors();
}

void Camera::updateViewMatrix() {
    view.setToIdentity();
    view.lookAt(pos, pos + front, up);
}

const QMatrix4x4 &Camera::getViewMatrix() {
    if (view_dirty) {
        updateViewMatrix();
        view_dirty = false;
    }
    return view;
}

void Camera::setYaw(float yaw) {
    this->yaw = yaw;
    updateCameraVectors();
}

void Camera::setPitch(float pitch) {
    this->pitch = qBound(min_pitch, pitch, max_pitch);
    updateCameraVectors();
}

void Camera::processMouseMovement(float xOffset, float yOffset) {
    xOffset *= mouse_sensitivity;
    yOffset *= mouse_sensitivity;

    yaw += xOffset;
    pitch += yOffset;

    pitch = qBound(min_pitch, pitch, max_pitch);

    updateCameraVectors();
}

void Camera::processKeyboardInput(const QSet<int> &pressedKeys,
                                  float deltaTime) {
    float velocity = move_speed * deltaTime;

    if (pressedKeys.contains(Qt::Key_W)) {
        moveForward(velocity);
    }
    if (pressedKeys.contains(Qt::Key_S)) {
        moveBackward(velocity);
    }
    if (pressedKeys.contains(Qt::Key_A)) {
        moveLeft(velocity);
    }
    if (pressedKeys.contains(Qt::Key_D)) {
        moveRight(velocity);
    }
    if (pressedKeys.contains(Qt::Key_Space)) {
        moveUp(velocity);
    }
    if (pressedKeys.contains(Qt::Key_Shift)) {
        moveDown(velocity);
    }
}

void Camera::moveForward(float distance) {
    pos += front * distance;
    view_dirty = true;
}

void Camera::moveBackward(float distance) {
    pos -= front * distance;
    view_dirty = true;
}

void Camera::moveLeft(float distance) {
    pos -= right * distance;
    view_dirty = true;
}

void Camera::moveRight(float distance) {
    pos += right * distance;
    view_dirty = true;
}

void Camera::moveUp(float distance) {
    pos += up * distance;
    view_dirty = true;
}

void Camera::moveDown(float distance) {
    pos -= up * distance;
    view_dirty = true;
}
