#include "Game/Player.hpp"
#include "Game/World.hpp"

#include "Engine/Renderer/Camera.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Clock.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/GameFramework/Actor.hpp"
#include "Engine/Renderer/DebugRenderSystem.hpp"
#include "StaticMeshDefinition.hpp"
#include "Engine/GameFramework/StaticMeshComponent.hpp"

//-----------------------------------------------------------------------------------------------
Player::Player( World* world )
    : m_world( world )
{
    m_worldCamera = new Camera();
    m_worldCamera->SetCameraToRenderTransform( Mat44::MakeCameraToRenderTransform() );

    // StaticMeshDefinition const& staticMeshDef = StaticMeshDefinition::GetDefinitionById( "SM_Weapon_DiamondSword" );
    // StaticModel const&          staticModel   = g_engine->m_modelAssets->CreateOrGetStaticModel( staticMeshDef.m_filePath );
    // AddComponent( new StaticMeshComponent( this, staticModel ) );
}

Player::~Player()
{
    delete m_worldCamera;
    m_worldCamera = nullptr;
}

//-----------------------------------------------------------------------------------------------
void Player::Update()
{
    float                 speed        = 4.0f;
    float                 rotateSpeed  = 180.f;
    Vec3                  direction    = Vec3::ZERO;
    float                 deltaSeconds = static_cast< float >( Clock::GetSystemClock().GetDeltaSeconds() );
    XboxController const& controller   = g_engine->m_input->GetController( 0 );

    if ( g_engine->m_input->IsKeyDown( KEYCODE_SHIFT ) || controller.IsButtonDown( XboxButtonID::LEFT_TRIGGER ) || controller.IsButtonDown( XboxButtonID::RIGHT_TRIGGER ) )
    {
        speed *= 20.f;
    }

    if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_F2 ) || controller.WasButtonJustPressed( XboxButtonID::A ) )
    {
        m_world->m_showDebugDraw = !m_world->m_showDebugDraw;
    }

    UpdateFromKeyboard( direction );
    UpdateFromController( direction, rotateSpeed, deltaSeconds );

    if ( direction.GetLengthSquared() > 1.0f )
    {
        direction = direction.GetNormalized();
    }

    m_velocity = direction * speed;
    m_position += m_velocity * deltaSeconds;

    UpdatePlayerCamera();

    Vec3  forward       = m_orientation.GetForwardDir_IFwd_JLeft_KUp();
    Vec3  basisPosition = m_position + forward * 50.f;

    Mat44 transform;
    transform.SetTranslation3D( basisPosition );

    DebugAddWorldBasis( 1.f, 0.05f, DebugRenderMode::ALWAYS, 0.f, transform );

    Actor::Update();
}

//-----------------------------------------------------------------------------------------------
void Player::Render() const
{
    Actor::Render();
}

//-----------------------------------------------------------------------------------------------
void Player::UpdateFromKeyboard( Vec3& direction )
{
    XboxController const& controller       = g_engine->m_input->GetController( 0 );
    Vec2                  cursorDelta      = g_engine->m_input->GetCursorClientDelta();
    float                 mouseSensitivity = 0.075f;

    Mat44                 orientationMatrix = m_orientation.GetAsMatrix_IFwd_JLeft_KUp();

    Vec3                  forwardVector = orientationMatrix.GetIBasis3D();
    Vec3                  leftVector    = orientationMatrix.GetJBasis3D();

    if ( g_engine->m_input->IsKeyDown( 'W' ) )
    {
        direction += forwardVector;
    }

    if ( g_engine->m_input->IsKeyDown( 'A' ) )
    {
        direction += leftVector;
    }

    if ( g_engine->m_input->IsKeyDown( 'S' ) )
    {
        direction -= forwardVector;
    }

    if ( g_engine->m_input->IsKeyDown( 'D' ) )
    {
        direction -= leftVector;
    }

    if ( g_engine->m_input->IsKeyDown( 'Q' ) || controller.IsButtonDown( XboxButtonID::LEFT_SHOULDER ) )
    {
        direction += Vec3::WORLD_UP;
    }

    if ( g_engine->m_input->IsKeyDown( 'E' ) || controller.IsButtonDown( XboxButtonID::RIGHT_SHOULDER ) )
    {
        direction += Vec3::WORLD_DOWN;
    }

    if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_LEFT_MOUSE ) )
    {
    }

    float newYaw   = m_orientation.m_yawDegrees - cursorDelta.x * mouseSensitivity;
    float newPitch = GetClamped( m_orientation.m_pitchDegrees + cursorDelta.y * mouseSensitivity, -85.f, 85.f );
    m_orientation  = EulerAngles( newYaw, newPitch, m_orientation.m_rollDegrees );
}

//-----------------------------------------------------------------------------------------------
void Player::UpdateFromController( Vec3& direction, float rotateSpeed, float deltaSeconds )
{
    XboxController const& controller = g_engine->m_input->GetController( 0 );

    Mat44                 orientationMatrix = m_orientation.GetAsMatrix_IFwd_JLeft_KUp();
    Vec3                  forwardVector     = orientationMatrix.GetIBasis3D();
    Vec3                  leftVector        = orientationMatrix.GetJBasis3D();

    Vec2                  leftStickPos  = controller.GetLeftStick().GetPosition();
    Vec2                  rightStickPos = controller.GetRightStick().GetPosition();

    direction += forwardVector * leftStickPos.y;
    direction -= leftVector * leftStickPos.x;

    float newYaw   = m_orientation.m_yawDegrees - rightStickPos.x * rotateSpeed * deltaSeconds;
    float newPitch = GetClamped( m_orientation.m_pitchDegrees - rightStickPos.y * rotateSpeed * deltaSeconds, -85.f, 85.f );
    m_orientation  = EulerAngles( newYaw, newPitch, m_orientation.m_rollDegrees );
}

//-----------------------------------------------------------------------------------------------
void Player::UpdatePlayerCamera()
{
    m_worldCamera->SetPosition( m_position );
    m_worldCamera->SetOrientation( m_orientation );
}

//-----------------------------------------------------------------------------------------------
Mat44 Player::GetModelToWorldTransform() const
{
    Mat44 rotation = m_orientation.GetAsMatrix_IFwd_JLeft_KUp();
    rotation.Orthonormalize_XFwd_YLeft_ZUp();

    Mat44 modelToWorldTransform;
    modelToWorldTransform.AppendTranslation3D( m_position );
    modelToWorldTransform.Append( rotation );
    modelToWorldTransform.AppendScaleNonUniform3D( m_scale );

    Mat44 localOffsetTransform;
    localOffsetTransform.AppendTranslation3D( Vec3( 0.5f, -0.18f, -0.15f ) );
    localOffsetTransform.Append( EulerAngles( 0.f, 10.f, 90.f ).GetAsMatrix_IFwd_JLeft_KUp() );
    localOffsetTransform.AppendScaleNonUniform3D( Vec3( 0.006f, 0.006f, 0.006f ) );

    //  modelToWorldTransform.Append( localOffsetTransform );

    return modelToWorldTransform;
}