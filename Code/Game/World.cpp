#include "Game/World.hpp"
#include "Game/Player.hpp"
#include "Game/BlockDefinition.hpp"
#include "Game/Chunk.hpp"
#include "Game/StaticMeshDefinition.hpp"

//-----------------------------------------------------------------------------------------------
#include "Engine/Core/Core.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Renderer/DebugRenderSystem.hpp"

//-----------------------------------------------------------------------------------------------
World::World()
{
    StaticMeshDefinition::InitializeDefinitions();
    BlockDefinition::InitializeDefinitions();
    m_player                = new Player();
    m_player->m_position    = Vec3( -50.f, -50.f, 150.f );
    m_player->m_orientation = EulerAngles( 45.f, 45.f, 0.f );
    DebugAddWorldBasis( 5.f, 0.2f, DebugRenderMode::X_RAY );

    m_activeChunks.push_back( new Chunk( IntVec2( 0, 0 ) ) );
    m_activeChunks.push_back( new Chunk( IntVec2( 2, 0 ) ) );
    m_activeChunks.push_back( new Chunk( IntVec2( 2, 1 ) ) );
    m_activeChunks.push_back( new Chunk( IntVec2( 2, -1 ) ) );
}

World::~World()
{
    BlockDefinition::ClearDefinitions();
    DestroyAllChunks();
    SAFE_RELEASE( m_player );
}

//-----------------------------------------------------------------------------------------------
void World::Update()
{
    m_player->Update();
    UpdateCamera();
}

//-----------------------------------------------------------------------------------------------
void World::Render() const
{
    g_engine->m_render->BeginCamera( *m_player->m_worldCamera );

    for ( Chunk* chunk : m_activeChunks )
    {
        if ( chunk ) chunk->Render();
    }

    m_player->Render();

    g_engine->m_render->EndCamera( *m_player->m_worldCamera );
    DebugRenderWorld( *m_player->m_worldCamera );
}

//-----------------------------------------------------------------------------------------------
void World::UpdateCamera()
{
    IntVec2 dimensions = g_engine->m_window->GetClientDimensions();
    float   aspect     = static_cast< float >( dimensions.x ) / static_cast< float >( dimensions.y );
    m_player->m_worldCamera->SetPerspectiveView( aspect, 60.f, 0.1f, 1000.0f );
}

//-----------------------------------------------------------------------------------------------
void World::DestroyAllChunks()
{
    for ( Chunk*& chunk : m_activeChunks )
    {
        if ( chunk ) delete chunk;
    }
    m_activeChunks.clear();
}