#pragma once

#include <QMatrix4x4>
#include <QVector3D>
#include <QtMath>

class Camera
{
public:
    void rotate(float deltaX, float deltaY);
    void zoom(float delta);
    void pan(float deltaX, float deltaY);

    QMatrix4x4 viewMatrix() const;
    QVector3D position() const;

    void reset();

private:
    float m_yaw = 0.0f;
    float m_pitch = qDegreesToRadians(15.0f);  // Look slightly from above
    float m_radius = 2.0f;  // Camera distance from origin
    float m_panX = 0.0f;
    float m_panY = 0.0f;
    float m_panZ = 0.0f;
};
