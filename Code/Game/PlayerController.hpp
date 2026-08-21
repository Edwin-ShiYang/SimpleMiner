#pragma once

//-----------------------------------------------------------------------------------------------
#include "Engine/Math/Vec3.hpp"
#include "Engine/Math/Mat44.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/Core/Rgba8.hpp"

//-----------------------------------------------------------------------------------------------
class Camera;

//-----------------------------------------------------------------------------------------------
class PlayerController
{
public:
    PlayerController();
    ~PlayerController();

    void        Update();
    void        UpdateFromKeyboard( Vec3& direction, float rotateSpeed, float deltaSeconds );
    void        UpdateFromController( Vec3& direction, float rotateSpeed, float deltaSeconds );
    void        UpdatePlayerCamera();
    Mat44       GetModelToWorldTransform() const;

    Camera*     m_worldCamera;
    Vec3        m_position;
    Vec3        m_velocity;
    Vec3        m_scale = Vec3( 1.0f, 1.0f, 1.0f );
    EulerAngles m_orientation;
    EulerAngles m_angularVelocity;
    Rgba8       m_color = Rgba8::WHITE;
};