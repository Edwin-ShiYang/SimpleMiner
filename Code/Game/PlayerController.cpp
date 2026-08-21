#include "Game/PlayerController.hpp"
#include "Game/Game.hpp"

#include "Engine/Renderer/Camera.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Clock.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/DebugRenderSystem.hpp"

//-----------------------------------------------------------------------------------------------
PlayerController::PlayerController()
{
    m_worldCamera = new Camera();
    m_worldCamera->SetCameraToRenderTransform( Mat44::MakeCameraToRenderTransform() );
}

PlayerController::~PlayerController()
{
    delete m_worldCamera;
    m_worldCamera = nullptr;
}

//-----------------------------------------------------------------------------------------------
void PlayerController::Update()
{
    float                 speed        = 2.0f;
    float                 rotateSpeed  = 90.f;
    Vec3                  direction    = Vec3::ZERO;
    float                 deltaSeconds = static_cast< float >( Clock::GetSystemClock().GetDeltaSeconds() );
    XboxController const& controller   = g_engine->m_input->GetController( 0 );

    if ( g_engine->m_input->IsKeyDown( KEYCODE_SHIFT ) || controller.IsButtonDown( XboxButtonID::A ) )
    {
        speed *= 10.f;
    }

    if ( g_engine->m_input->IsKeyDown( 'Z' ) || controller.IsButtonDown( XboxButtonID::LEFT_SHOULDER ) )
    {
        direction -= Vec3::WORLD_UP;
    }

    if ( g_engine->m_input->IsKeyDown( 'C' ) || controller.IsButtonDown( XboxButtonID::RIGHT_SHOULDER ) )
    {
        direction += Vec3::WORLD_UP;
    }

    if ( g_engine->m_input->IsKeyDown( 'H' ) || controller.WasButtonJustPressed( XboxButtonID::START ) )
    {
        m_position    = Vec3::ZERO;
        m_orientation = EulerAngles();
    }

    UpdateFromKeyboard( direction, rotateSpeed, deltaSeconds );
    UpdateFromController( direction, rotateSpeed, deltaSeconds );

    if ( direction.GetLengthSquared() > 1.0f )
    {
        direction = direction.GetNormalized();
    }

    m_velocity = direction * speed;
    m_position += m_velocity * deltaSeconds;

    UpdatePlayerCamera();
}

//-----------------------------------------------------------------------------------------------
void PlayerController::UpdateFromKeyboard( Vec3& direction, float rotateSpeed, float deltaSeconds )
{
    Vec2  cursorDelta      = g_engine->m_input->GetCursorClientDelta();
    float mouseSensitivity = 0.125f;

    Mat44 orientationMatrix = m_orientation.GetAsMatrix_IFwd_JLeft_KUp();

    Vec3  forwardVector = orientationMatrix.GetIBasis3D();
    Vec3  leftVector    = orientationMatrix.GetJBasis3D();

    if ( g_engine->m_input->IsKeyDown( 'S' ) )
    {
        direction -= forwardVector;
    }

    if ( g_engine->m_input->IsKeyDown( 'W' ) )
    {
        direction += forwardVector;
    }

    if ( g_engine->m_input->IsKeyDown( 'A' ) )
    {
        direction += leftVector;
    }

    if ( g_engine->m_input->IsKeyDown( 'D' ) )
    {
        direction -= leftVector;
    }

    if ( g_engine->m_input->IsKeyDown( 'Q' ) )
    {
        m_orientation.m_rollDegrees -= deltaSeconds * rotateSpeed;
    }

    if ( g_engine->m_input->IsKeyDown( 'E' ) )
    {
        m_orientation.m_rollDegrees += deltaSeconds * rotateSpeed;
    }

    if ( g_engine->m_input->WasKeyJustPressed( '1' ) )
    {
        DebugAddWorldCylinder( m_position, m_position + forwardVector * 20.f, 0.0625f, 10.f, Rgba8::YELLOW, Rgba8::YELLOW, DebugRenderMode::X_RAY );
    }

    if ( g_engine->m_input->IsKeyDown( '2' ) )
    {
        DebugAddWorldSphere( Vec3( m_position.x, m_position.y, 0.f ), 1.f, 60.f, Rgba8( 150, 75, 0 ), Rgba8( 150, 75, 0 ), DebugRenderMode::USE_DEPTH );
    }

    if ( g_engine->m_input->WasKeyJustPressed( '3' ) )
    {
        DebugAddWorldWireSphere( m_position + forwardVector * 2.f, 1.f, 5.f, Rgba8::GREEN, Rgba8::RED, DebugRenderMode::USE_DEPTH );
    }

    if ( g_engine->m_input->WasKeyJustPressed( '4' ) )
    {
        DebugAddBasis( GetModelToWorldTransform(), 20.f, 2.f, 0.2f, 1.0f, 1.f, DebugRenderMode::USE_DEPTH );
    }

    if ( g_engine->m_input->WasKeyJustPressed( '5' ) )
    {
        std::string playerPosition    = Stringf( "Position: %0.2f, %0.2f, %0.2f ", m_position.x, m_position.y, m_position.z );
        std::string playerOrientation = Stringf( "Orientation: %0.2f, %0.2f, %0.2f", m_orientation.m_yawDegrees, m_orientation.m_pitchDegrees, m_orientation.m_rollDegrees );

        DebugAddWorldBillboardText( playerPosition + playerOrientation, m_position, 0.125, Vec2( 0.5f, 0.5f ), 10.f, Rgba8::WHITE, Rgba8::RED, DebugRenderMode::USE_DEPTH );
    }

    if ( g_engine->m_input->WasKeyJustPressed( '6' ) )
    {
        DebugAddWorldWireCylinder( m_position, m_position + Vec3::WORLD_UP, 0.5f, 10.f, Rgba8::WHITE, Rgba8::RED, DebugRenderMode::USE_DEPTH );
    }

    if ( g_engine->m_input->WasKeyJustPressed( '7' ) )
    {
        std::string cameraOrientation = Stringf( "Camera Orientation: %0.2f, %0.2f, %0.2f", m_orientation.m_yawDegrees, m_orientation.m_pitchDegrees, m_orientation.m_rollDegrees );
        DebugAddMessage( cameraOrientation, 5.0f, Rgba8::CATPPUCCIN_SKY );
    }

    float newYaw   = m_orientation.m_yawDegrees - cursorDelta.x * mouseSensitivity;
    float newPitch = GetClamped( m_orientation.m_pitchDegrees + cursorDelta.y * mouseSensitivity, -85.f, 85.f );
    float newRoll  = GetClamped( m_orientation.m_rollDegrees, -45.f, 45.f );

    m_orientation = EulerAngles( newYaw, newPitch, newRoll );
}

//-----------------------------------------------------------------------------------------------
void PlayerController::UpdateFromController( Vec3& direction, float rotateSpeed, float deltaSeconds )
{
    XboxController const& controller = g_engine->m_input->GetController( 0 );

    Mat44                 orientationMatrix = m_orientation.GetAsMatrix_IFwd_JLeft_KUp();
    Vec3                  forwardVector     = orientationMatrix.GetIBasis3D();
    Vec3                  leftVector        = orientationMatrix.GetJBasis3D();

    Vec2                  leftStickPos  = controller.GetLeftStick().GetPosition();
    Vec2                  rightStickPos = controller.GetRightStick().GetPosition();
    float                 leftTrigger   = controller.GetLeftTrigger();
    float                 rightTrigger  = controller.GetRightTrigger();

    direction += forwardVector * leftStickPos.y;
    direction -= leftVector * leftStickPos.x;

    m_orientation.m_rollDegrees += deltaSeconds * rotateSpeed * rightTrigger;
    m_orientation.m_rollDegrees -= deltaSeconds * rotateSpeed * leftTrigger;

    float newYaw   = m_orientation.m_yawDegrees - rightStickPos.x * rotateSpeed * deltaSeconds;
    float newPitch = GetClamped( m_orientation.m_pitchDegrees - rightStickPos.y * rotateSpeed * deltaSeconds, -85.f, 85.f );
    float newRoll  = GetClamped( m_orientation.m_rollDegrees, -45.f, 45.f );

    m_orientation = EulerAngles( newYaw, newPitch, newRoll );
}

//-----------------------------------------------------------------------------------------------
void PlayerController::UpdatePlayerCamera()
{
    m_worldCamera->SetPosition( m_position );
    m_worldCamera->SetOrientation( m_orientation );
}

//-----------------------------------------------------------------------------------------------
Mat44 PlayerController::GetModelToWorldTransform() const
{
    Mat44 modelToWorldTransform;

    Mat44 rotation = m_orientation.GetAsMatrix_IFwd_JLeft_KUp();
    rotation.Orthonormalize_XFwd_YLeft_ZUp();

    Mat44 scaleMatrix = Mat44::MakeNonUniformScale3D( m_scale );

    modelToWorldTransform.AppendTranslation3D( m_position );
    modelToWorldTransform.Append( rotation );
    modelToWorldTransform.Append( scaleMatrix );
    return modelToWorldTransform;
}