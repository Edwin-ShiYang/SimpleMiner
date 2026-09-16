#include "Game/Game.hpp"
#include "Game/World.hpp"

#include "Engine/Core/Clock.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/DebugRenderSystem.hpp"
#include "Engine/Core/Core.hpp"
#include "Engine/Core/Engine.hpp"
#include "Chunk.hpp"
#include "Player.hpp"
#include "App.hpp"
#include <Engine/Math/MathUtils.hpp>

//-----------------------------------------------------------------------------------------------
Game::Game()
    : m_world( new World( this ) )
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
    if ( m_currentGameMode == GAME_MODE_ATTRACT )
    {
        g_engine->m_input->SetCursorMode( CursorMode::POINTER );
        UpdateAttractMode();
    }

    if ( m_currentGameMode == GAME_MODE_PLAYING )
    {
        if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_ESC ) )
        {
            m_nextGameMode = GAME_MODE_ATTRACT;
        }

        if ( m_world ) m_world->Update();

        AABB2       dimensions = g_engine->m_window->GetClientBounds();
        float       padding    = 5.f;
        AABB2       bounds     = AABB2( Vec2( padding, padding ), Vec2( dimensions.m_maxs.x - padding, dimensions.m_maxs.y - padding ) );

        std::string blockType = "Glowstone";
        switch ( m_world->m_player->m_currentTypeIndex )
        {
            case 13: blockType = "Glowstone"; break;
            case 14: blockType = "Cobblestone"; break;
            case 15: blockType = "Chiseledstone"; break;
        }

        DebugAddScreenText( Stringf( "[LMB] Dig" ), bounds, 15.f, Vec2( 0.0f, 1.f ), 0.f, Rgba8::CATPPUCCIN_SKY );
        DebugAddScreenText( Stringf( "[RMB] Add %s", blockType.c_str() ), bounds, 15.f, Vec2( 0.07f, 1.f ), 0.f, Rgba8::CATPPUCCIN_SKY );
        DebugAddScreenText( Stringf( "[1] Glowstone" ), bounds, 15.f, Vec2( 0.3f, 1.f ), 0.f, Rgba8::CATPPUCCIN_SKY );
        DebugAddScreenText( Stringf( "[2] Cobblestone" ), bounds, 15.f, Vec2( 0.4f, 1.f ), 0.f, Rgba8::CATPPUCCIN_SKY );
        DebugAddScreenText( Stringf( "[3] Chiseledstone" ), bounds, 15.f, Vec2( 0.51f, 1.f ), 0.f, Rgba8::CATPPUCCIN_SKY );

        std::string cameraMode = "Spectator";
        switch ( m_world->m_player->m_cameraMode )
        {
            case CameraMode::Spectator: cameraMode = "Spectator"; break;
            case CameraMode::SpectatorXY: cameraMode = "SpectatorXY"; break;
        }

        DebugAddScreenText( Stringf( "[C] Camera: %s", cameraMode.c_str() ), bounds, 15.f, Vec2( 0.75f, 1.f ), 0.f, Rgba8::CATPPUCCIN_SKY );
        DebugAddScreenText( Stringf( "Time: %.2f", m_clock->GetTotalSeconds() ), bounds, 15.f, Vec2( 0.92f, 1.f ), 0.f, Rgba8::CATPPUCCIN_SKY );
        DebugAddScreenText( Stringf( "FPS: %3.0f", m_clock->GetFrameRate() ), bounds, 15.f, Vec2( 1.f, 1.f ), 0.f, Rgba8::CATPPUCCIN_SKY );

        if ( m_world && m_world->m_showDebugDraw )
        {
            IntVec3 globalCoords( RoundDownToInt( m_world->m_player->m_position.x ), RoundDownToInt( m_world->m_player->m_position.y ), RoundDownToInt( m_world->m_player->m_position.z ) );
            IntVec2 chunkCoords( globalCoords.x >> CHUNK_BITS_X, globalCoords.y >> CHUNK_BITS_Y );
            Chunk*  chunk = m_world->GetChunkAtCoords( chunkCoords );

            DebugAddScreenText( Stringf( "Position: %.2f,%.2f,%.2f", m_world->m_player->m_position.x, m_world->m_player->m_position.y, m_world->m_player->m_position.z ), bounds, 15.f, Vec2( 0.f, 0.98f ), 0.f, Rgba8::CATPPUCCIN_YELLOW );
            DebugAddScreenText( Stringf( "ChunkCoords: %d,%d", chunkCoords.x, chunkCoords.y ), bounds, 15.f, Vec2( 0.22f, 0.98f ), 0.f, Rgba8::CATPPUCCIN_YELLOW );

            if ( chunk )
            {
                IntVec3 localCoords = chunk->GlobalCoordsToLocalCoords( globalCoords );
                DebugAddScreenText( Stringf( "LocalCoords: %d,%d,%d", localCoords.x, localCoords.y, localCoords.z ), bounds, 15.f, Vec2( 0.36f, 0.98f ), 0.f, Rgba8::CATPPUCCIN_YELLOW );
            }

            DebugAddScreenText( Stringf( "GlobalCoords: %d,%d,%d", RoundDownToInt( m_world->m_player->m_position.x ), RoundDownToInt( m_world->m_player->m_position.y ), RoundDownToInt( m_world->m_player->m_position.z ) ), bounds, 15.f, Vec2( 0.53f, 0.98f ), 0.f, Rgba8::CATPPUCCIN_YELLOW );

            DebugAddScreenText( Stringf( "Chunks: %zu", m_world->m_activeChunks.size() ), bounds, 15.f, Vec2( 0.66f, 0.98f ), 0.f, Rgba8::CATPPUCCIN_YELLOW );
            int totalVertex = 0;
            int totalIndex  = 0;
            for ( auto const& pair : m_world->m_activeChunks )
            {
                totalVertex += static_cast< int >( pair.second->m_vertices.size() );
                totalIndex += static_cast< int >( pair.second->m_indices.size() );
            }

            DebugAddScreenText( Stringf( "Vertices: %d", totalVertex ), bounds, 15.f, Vec2( 0.79f, 0.98f ), 0.f, Rgba8::CATPPUCCIN_YELLOW );
            DebugAddScreenText( Stringf( "Indices: %d", totalIndex ), bounds, 15.f, Vec2( 0.92f, 0.98f ), 0.f, Rgba8::CATPPUCCIN_YELLOW );
        }
    }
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
    if ( m_currentGameMode == GAME_MODE_ATTRACT )
    {
        g_engine->m_render->ClearScreen( Rgba8::BLACK );
        RenderAttractMode();
        return;
    }

    g_engine->m_render->BeginHDRPass();
    g_engine->m_render->SetDepthMode( DepthMode::READ_WRITE_LESS_EQUAL );
    if ( m_world ) m_world->Render();
    g_engine->m_render->EndHDRPass();

    g_engine->m_render->BeginBrightPass();
    g_engine->m_render->SetBloomConstants( 1.f );
    g_engine->m_render->DrawFullQuad();
    g_engine->m_render->EndBrightPass();

    g_engine->m_render->BeginHorizontalBlurPass();
    g_engine->m_render->DrawFullQuad();
    g_engine->m_render->EndHorizontalBlurPass();

    g_engine->m_render->BeginVerticalBlurPass();
    g_engine->m_render->DrawFullQuad();
    g_engine->m_render->EndVerticalBlurPass();

    g_engine->m_render->BeginToneMappingPass();
    g_engine->m_render->SetToneMappingConstants( 0.3f, 0.f );
    g_engine->m_render->DrawFullQuad();
    g_engine->m_render->EndToneMappingPass();

    g_engine->m_render->BindShader( ShaderType::Default );
    g_engine->m_render->ResetSamplerModes();

    DebugRenderScreen( *m_screenCamera );
}

//-----------------------------------------------------------------------------------------------
void Game::UpdateAttractMode()
{
    if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_SPACE ) )
    {
        m_nextGameMode = GAME_MODE_PLAYING;
    }

    if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_ESC ) )
    {
        g_app->SetIsQuitting();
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

    font->AddVertsForTextInBox2D( textVerts, "Press Space to start", bounds, 50.f, Rgba8::CATPPUCCIN_SKY, 1.f, Vec2( 0.5f, 0.5f ), TextDrawMode::SHRINK_TO_FIT );
    g_engine->m_render->DrawVertexArray( textVerts );
    g_engine->m_render->BindTexture( nullptr );

    g_engine->m_render->EndCamera( *m_screenCamera );
}