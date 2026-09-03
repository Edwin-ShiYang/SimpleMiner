#pragma once

//-----------------------------------------------------------------------------------------------
#include "Engine/Math/Vec3.hpp"
#include "Engine/Math/Mat44.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/GameFramework/Actor.hpp"

//-----------------------------------------------------------------------------------------------
class Camera;
class World;

//-----------------------------------------------------------------------------------------------
class Player : public Actor
{
public:
    Player( World* world );
    ~Player();

    void        Update() override;
    void        Render() const override;
    void        UpdateFromKeyboard( Vec3& direction );
    void        UpdateFromController( Vec3& direction, float rotateSpeed, float deltaSeconds );
    void        UpdatePlayerCamera();
    Mat44       GetModelToWorldTransform() const override;

    Vec3        m_velocity;
    Camera*     m_worldCamera;
    EulerAngles m_angularVelocity;
    World*      m_world = nullptr;
};