#include "camera.h"

#include <QtMath>

void Camera::rotate(float deltaX, float deltaY)
{
    m_yaw += deltaX;
    m_pitch += deltaY;

    const float pitchLimit = qDegreesToRadians(85.0f);
    if (m_pitch > pitchLimit)
        m_pitch = pitchLimit;
    if (m_pitch < -pitchLimit)
        m_pitch = -pitchLimit;
}

void Camera::zoom(float delta)
{
    m_radius *= (1.0f - delta * 0.1f);

    if (m_radius < 0.05f)
        m_radius = 0.05f;
    if (m_radius > 50.0f)
        m_radius = 50.0f;
}

void Camera::pan(float deltaX, float deltaY)
{
    const float sensitivity = 0.002f;
    m_panX += deltaX * sensitivity;
    m_panY += deltaY * sensitivity;
}

QVector3D Camera::position() const
{
    const float x = m_radius * qCos(m_pitch) * qSin(m_yaw);
    const float y = m_radius * qSin(m_pitch);
    const float z = m_radius * qCos(m_pitch) * qCos(m_yaw);
    return QVector3D(x, y, z);
}

QMatrix4x4 Camera::viewMatrix() const
{
    QMatrix4x4 view;
    QVector3D target = QVector3D(m_panX, m_panY, m_panZ);
    view.lookAt(position() + target, target, QVector3D(0.0f, 1.0f, 0.0f));
    return view;
}

void Camera::reset()
{
    m_yaw = 0.0f;
    m_pitch = 0.0f;
    m_radius = 1.5f;
    m_panX = 0.0f;
    m_panY = 0.0f;
    m_panZ = 0.0f;
}
