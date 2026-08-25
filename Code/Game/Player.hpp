#pragma once

//-----------------------------------------------------------------------------------------------
#include "Engine/Math/Vec3.hpp"
#include "Engine/Math/Mat44.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/GameFramework/Actor.hpp"

//-----------------------------------------------------------------------------------------------
class Camera;

//-----------------------------------------------------------------------------------------------
class Player : public Actor
{
public:
    Player();
    ~Player();

    void        Update() override;
    void        Render() const override;
    void        UpdateFromKeyboard( Vec3& direction, float rotateSpeed, float deltaSeconds );
    void        UpdateFromController( Vec3& direction, float rotateSpeed, float deltaSeconds );
    void        UpdatePlayerCamera();
    Mat44       GetModelToWorldTransform() const override;

    Camera*     m_worldCamera;
    Vec3        m_velocity;
    EulerAngles m_angularVelocity;
};