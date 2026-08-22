#include "Game/Game.hpp"
#include "Game/World.hpp"

#include "Engine/Core/Clock.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/DebugRenderSystem.hpp"
#include "Engine/Core/Core.hpp"
#include "Engine/Core/Engine.hpp"

//-----------------------------------------------------------------------------------------------
Game::Game()
    : m_world( new World() )
    , m_screenCamera( new Camera() )
    , m_clock( new Clock( Clock::GetSystemClock() ) )
{
}

//-----------------------------------------------------------------------------------------------
Game::~Game()
{
    SAFE_RELEASE( m_screenCamera );
    SAFE_RELEASE( m_clock );
    SAFE_RELEASE( m_world );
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
    if ( m_world ) m_world->Update();

    AABB2 dimensions = g_engine->m_window->GetClientBounds();
    float padding    = 5.f;
    AABB2 bounds     = AABB2( Vec2( padding, padding ), Vec2( dimensions.m_maxs.x - padding, dimensions.m_maxs.y - padding ) );
    DebugAddScreenText( Stringf( "FPS: %.2f", m_clock->GetFrameRate() ), bounds, 15.f, Vec2( 1.f, 1.f ), 0.f, Rgba8::CATPPUCCIN_SKY );

    UpdateScreenCamera();
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateScreenCamera()
{
    IntVec2 dimensions = g_engine->m_window->GetClientDimensions();
    m_screenCamera->SetOrthographicView( Vec2( 0.f, 0.f ), Vec2( static_cast< float >( dimensions.x ), static_cast< float >( dimensions.y ) ) );
}

//-----------------------------------------------------------------------------------------------
void Game::Render() const
{
    g_engine->m_render->ClearScreen( Rgba8::BLACK );

    if ( m_world ) m_world->Render();
    DebugRenderScreen( *m_screenCamera );
}