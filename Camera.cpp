#include "camera.h"
#include <cmath>

void Camera::rotate(float deltaX, float deltaY) {
    m_yaw += deltaX * 0.005f;
    m_pitch += deltaY * 0.005f;

    
    if (m_pitch > qDegreesToRadians(89.0f))
        m_pitch = qDegreesToRadians(89.0f);
    if (m_pitch < qDegreesToRadians(-89.0f))
        m_pitch = qDegreesToRadians(-89.0f);
}

void Camera::zoom(float delta) {
    m_radius += delta;
    if (m_radius < 0.1f) m_radius = 0.1f;
    if (m_radius > 50.0f) m_radius = 50.0f;
}

void Camera::pan(float deltaX, float deltaY) {
    m_panX += deltaX * 0.01f;
    m_panY -= deltaY * 0.01f;
}

QMatrix4x4 Camera::viewMatrix() const {
    QMatrix4x4 view;
    
    float x = m_radius * std::cos(m_pitch) * std::sin(m_yaw);
    float y = m_radius * std::sin(m_pitch);
    float z = m_radius * std::cos(m_pitch) * std::cos(m_yaw);
    
    QVector3D eye(x + m_panX, y + m_panY, z);
    QVector3D center(m_panX, m_panY, 0.0f);
    QVector3D up(0.0f, 1.0f, 0.0f);
    
    view.lookAt(eye, center, up);
    return view;
}

QVector3D Camera::position() const {
    float x = m_radius * std::cos(m_pitch) * std::sin(m_yaw);
    float y = m_radius * std::sin(m_pitch);
    float z = m_radius * std::cos(m_pitch) * std::cos(m_yaw);
    return QVector3D(x + m_panX, y + m_panY, z);
}

void Camera::reset() {
    m_yaw = 0.0f;
    m_pitch = qDegreesToRadians(15.0f);
    m_radius = 2.0f;
    m_panX = 0.0f;
    m_panY = 0.0f;
    m_panZ = 0.0f;
}
