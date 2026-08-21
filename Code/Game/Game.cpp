#include "Game/Game.hpp"
#include "Game/App.hpp"
#include "Game/GameCommon.hpp"
#include "Game/PlayerController.hpp"
#include "Game/BlockDefinition.hpp"

#include "Engine/Core/Clock.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Vertex.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Math/Vec3.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Renderer/DebugRenderSystem.hpp"
#include "Engine/Renderer/RenderConstants.hpp"
#include "Engine/Core/Core.hpp"

//-----------------------------------------------------------------------------------------------
Game::Game()
{
    BlockDefinition::InitializeDefinitions();
    m_lightCBO = g_engine->m_render->CreateConstantBuffer( sizeof( LightConstants ) );

    m_screenCamera = new Camera();
    m_clock        = new Clock( Clock::GetSystemClock() );

    m_player             = new PlayerController();
    m_player->m_position = Vec3( -2.f, 0.f, 1.0f );

    DebugAddWorldBasis( Mat44(), -1.0f );
}

//-----------------------------------------------------------------------------------------------
Game::~Game()
{
    BlockDefinition::ClearDefinitions();
    SAFE_RELEASE( m_screenCamera );
    SAFE_RELEASE( m_vertexBuffer );
    SAFE_RELEASE( m_indexBuffer );
    SAFE_RELEASE( m_clock );
}

//-----------------------------------------------------------------------------------------------
void Game::BeginFrame()
{
}

//-----------------------------------------------------------------------------------------------
void Game::EndFrame()
{
}

//-----------------------------------------------------------------------------------------------
void Game::Update()
{
    if ( m_currentGameMode == GAME_MODE_ATTRACT )
    {
        g_engine->m_input->SetCursorMode( CursorMode::POINTER );
        UpdateAttractMode();
    }

    if ( m_currentGameMode == GAME_MODE_PLAYING )
    {
        UpdateFromKeyboard();
        UpdateFromController();
        m_player->Update();

        // Screen Text
        std::string position = Stringf( "Player Position: %0.2f, %0.2f, %0.2f", m_player->m_position.x, m_player->m_position.y, m_player->m_position.z );
        DebugAddMessage( position, 0.0f, Rgba8::CATPPUCCIN_SKY );

        AABB2       dimensions = g_engine->m_window->GetClientBounds();
        float       padding    = 5.f;
        AABB2       bounds     = AABB2( Vec2( padding, padding ), Vec2( dimensions.m_maxs.x - padding, dimensions.m_maxs.y - padding ) );

        std::string totalSeconds = Stringf( "Time: %.2f", m_clock->GetTotalSeconds() );
        DebugAddScreenText( totalSeconds, bounds, 15.f, Vec2( 1.f, 1.f ), 0.f, Rgba8::CATPPUCCIN_SKY );
    }

    UpdateCameras();
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateFromKeyboard()
{
    if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_ESC ) )
    {
        m_nextGameMode = GAME_MODE_ATTRACT;
    }
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateFromController()
{
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateCameras()
{
    IntVec2 dimensions = g_engine->m_window->GetClientDimensions();
    float   aspect     = static_cast< float >( dimensions.x ) / static_cast< float >( dimensions.y );

    m_player->m_worldCamera->SetPerspectiveView( aspect, 60.f, 0.1f, 100.0f );
    m_screenCamera->SetOrthographicView( Vec2( 0.f, 0.f ), Vec2( static_cast< float >( dimensions.x ), static_cast< float >( dimensions.y ) ) );
}

//-----------------------------------------------------------------------------------------------
void Game::Render() const
{
    g_engine->m_render->ClearScreen( Rgba8( 0, 0, 0 ) );
    if ( m_currentGameMode == GAME_MODE_ATTRACT )
    {
        RenderAttractMode();
        return;
    }

    g_engine->m_render->BeginCamera( *m_player->m_worldCamera );

    g_engine->m_render->EndCamera( *m_player->m_worldCamera );

    DebugRenderScreen( *m_screenCamera );
    DebugRenderWorld( *m_player->m_worldCamera );
}

//-----------------------------------------------------------------------------------------------
void Game::SetLightConstants() const
{
    LightConstants lightingConstants = {};

    lightingConstants.c_sunColor[ 0 ] = NormalizeByte( static_cast< unsigned char >( m_sunColor.x ) );
    lightingConstants.c_sunColor[ 1 ] = NormalizeByte( static_cast< unsigned char >( m_sunColor.y ) );
    lightingConstants.c_sunColor[ 2 ] = NormalizeByte( static_cast< unsigned char >( m_sunColor.z ) );
    lightingConstants.c_sunColor[ 3 ] = NormalizeByte( static_cast< unsigned char >( m_sunColor.w ) );
    lightingConstants.c_sunNormal     = m_sunDirection.GetNormalized();

    Mat44 lightCameraMatrix;
    Vec3  iBasis = m_sunDirection.GetNormalized();
    Vec3  jBasis;
    Vec3  kBasis;
    Vec3  lightPosition = Vec3::ZERO + ( -iBasis * 10.f );

    if ( abs( DotProduct3D( iBasis, Vec3::WORLD_UP ) ) < 0.99999f )
    {
        jBasis = CrossProduct3D( Vec3::WORLD_UP, iBasis ).GetNormalized();
        kBasis = CrossProduct3D( iBasis, jBasis ).GetNormalized();
    }
    else
    {
        kBasis = CrossProduct3D( iBasis, Vec3::WORLD_LEFT ).GetNormalized();
        jBasis = CrossProduct3D( kBasis, iBasis ).GetNormalized();
    }

    lightCameraMatrix.SetIJKT3D( iBasis, jBasis, kBasis, lightPosition );
    Mat44 lightViewMatrix = lightCameraMatrix.GetOrthonormalInverse();

    float shadowHalfSize                          = 3.f;
    float shadowNear                              = 0.1f;
    float shadowFar                               = 50.f;
    Mat44 lightProjectionMatrix                   = Mat44::MakeOrthoProjection( -shadowHalfSize, shadowHalfSize, -shadowHalfSize, shadowHalfSize, shadowNear, shadowFar );
    lightingConstants.c_lightViewMatrix           = lightViewMatrix;
    lightingConstants.c_lightCameraToRenderMatrix = Mat44::MakeCameraToRenderTransform();
    lightingConstants.c_lightProjectionMatrix     = lightProjectionMatrix;

    g_engine->m_render->CopyCPUToGPU( &lightingConstants, sizeof( LightConstants ), m_lightCBO.get() );
    g_engine->m_render->BindConstantBuffer( static_cast< int >( ConstantBufferSlot::Light ), m_lightCBO.get() );
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateAttractMode()
{
    if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_SPACE ) )
    {
        m_nextGameMode = GAME_MODE_PLAYING;
    }
}

//-----------------------------------------------------------------------------------------------
void Game::RenderAttractMode() const
{
    g_engine->m_render->BeginCamera( *m_screenCamera );

    IntVec2               dimensions = g_engine->m_window->GetClientDimensions();

    std::vector< Vertex > textVerts;
    AABB2                 bounds = AABB2( Vec2( 0.f, 0.f ), Vec2( static_cast< float >( dimensions.x ), static_cast< float >( dimensions.y ) ) );

    BitmapFont*           font = g_engine->m_render->m_loadedFontsByName[ "SquirrelFixedFont" ];
    g_engine->m_render->BindTexture( &font->GetTexture() );

    font->AddVertsForTextInBox2D( textVerts, "Attract Mode", bounds, 100.f, Rgba8::CATPPUCCIN_SKY, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );
    g_engine->m_render->DrawVertexArray( textVerts );
    g_engine->m_render->BindTexture( nullptr );

    g_engine->m_render->EndCamera( *m_screenCamera );
}

//-----------------------------------------------------------------------------------------------
void Game::LoadAndRegisterTexture( char const* imageFilePath, std::string const& textureName )
{
    Texture* texture = g_engine->m_render->CreateOrGetTextureFromFile( imageFilePath );
    GUARANTEE_OR_DIE( texture, Stringf( "LoadAndRegisterTexture - Couldn't load texture with path: %s", imageFilePath ) );
    g_engine->m_render->m_loadedTexturesByName[ textureName ] = texture;
}