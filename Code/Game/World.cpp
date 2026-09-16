#include "Game/World.hpp"
#include "Game/Player.hpp"
#include "Game/BlockDefinition.hpp"
#include "Game/Chunk.hpp"

//-----------------------------------------------------------------------------------------------
#include "Engine/Core/Core.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Renderer/DebugRenderSystem.hpp"
#include <Noise/SmoothNoise.hpp>
#include <Noise/RawNoise.hpp>
#include <Engine/Math/MathUtils.hpp>
#include <Engine/Core/ErrorWarningAssert.hpp>

#include <filesystem>
#include "GenerateChunkJob.hpp"
#include "LoadChunkJob.hpp"
#include "SaveChunkJob.hpp"

#include <thread>

//-----------------------------------------------------------------------------------------------
World::World( Game* game )
    : m_game( game )
{
    BlockDefinition::InitializeDefinitions();
    m_player                = new Player( this );
    m_player->m_position    = Vec3( 0.f, 0.f, 128.f );
    m_player->m_orientation = EulerAngles( -45.f, 30.f, 0.f );

    DebugAddWorldBasis( 1.f, 0.05f, DebugRenderMode::ALWAYS );

    Mat44 transform;
    transform.AppendTranslation3D( Vec3( -0.01f, 1.2f, 0.3f ) );
    transform.AppendScaleUniform3D( 0.5f );
    transform.AppendZRotation( 180.f );
    DebugAddWorldText( "y - left", transform, 0.5f, Vec2( 0.5f, 0.5f ), -1.f, Rgba8::GREEN );

    transform = Mat44();
    transform.AppendTranslation3D( Vec3( 1.6f, -0.01f, 0.3f ) );
    transform.AppendScaleUniform3D( 0.5f );
    transform.AppendZRotation( -90.f );
    DebugAddWorldText( "x - forward", transform, 0.5f, Vec2( 0.5f, 0.5f ), -1.f, Rgba8::RED );

    transform = Mat44();
    transform.AppendTranslation3D( Vec3( 0.f, -0.3f, 1.f ) );
    transform.AppendZRotation( 180.f );
    transform.AppendScaleUniform3D( 0.5f );
    transform.AppendXRotation( 90.f );
    DebugAddWorldText( "z - up", transform, 0.5f, Vec2( 0.5f, 0.5f ), -1.f, Rgba8::BLUE );
}

World::~World()
{
    DeactivateAllChunks();
    BlockDefinition::ClearDefinitions();
    SAFE_RELEASE( m_player );
}

//-----------------------------------------------------------------------------------------------
void World::Update()
{
    Chunk* dirtyChunk = FindNearestDirtyChunk();
    if ( dirtyChunk )
    {
        dirtyChunk->m_indices.clear();
        dirtyChunk->m_vertices.clear();
        dirtyChunk->m_vertexBuffer.reset();
        dirtyChunk->m_indexBuffer.reset();

        dirtyChunk->AddVertsForChunk();
        dirtyChunk->CreateBuffers();
        dirtyChunk->m_isMeshDirty = false;
    }
    else if ( m_activeChunks.size() < MAX_ACTIVE_CHUNKS )
    {
        Chunk* chunk = CreateNearestChunk( Vec2( m_player->m_position.x, m_player->m_position.y ) );
        if ( chunk )
        {
            m_queuedChunks.emplace( chunk->m_chunkCoords, chunk );
            LoadChunkJob* loadChunkJob = new LoadChunkJob( chunk, this );
            g_engine->m_jobSystem->AddToPendingList( loadChunkJob );
        }
    }
    else
    {
        if ( Chunk* farthestChunk = FindFarthestChunk( Vec2( m_player->m_position.x, m_player->m_position.y ) ) )
        {
            if ( farthestChunk->m_north )
            {
                farthestChunk->m_north->m_south = nullptr;
                farthestChunk->m_north          = nullptr;
            }

            if ( farthestChunk->m_south )
            {
                farthestChunk->m_south->m_north = nullptr;
                farthestChunk->m_south          = nullptr;
            }

            if ( farthestChunk->m_east )
            {
                farthestChunk->m_east->m_west = nullptr;
                farthestChunk->m_east         = nullptr;
            }

            if ( farthestChunk->m_west )
            {
                farthestChunk->m_west->m_east = nullptr;
                farthestChunk->m_west         = nullptr;
            }

            m_activeChunks.erase( farthestChunk->m_chunkCoords );
            if ( farthestChunk->m_needsSaving )
            {
                m_queuedChunks.emplace( farthestChunk->m_chunkCoords, farthestChunk );
                SaveChunkJob* saveChunkJob = new SaveChunkJob( farthestChunk, this );
                g_engine->m_jobSystem->AddToPendingList( saveChunkJob );
            }
            else
            {
                delete farthestChunk;
            }
        }
    }

    for ( auto const& pair : m_activeChunks )
    {
        Chunk* chunk = pair.second;
        if ( !chunk ) continue;
        chunk->Update();
    }

    m_player->Update();
    UpdateCamera();

    while ( true )
    {
        Job* completedJob = g_engine->m_jobSystem->RetrieveCompletedJob();
        if ( !completedJob )
        {
            break;
        }
        completedJob->OnFinish();
        delete completedJob;
    }
}

//-----------------------------------------------------------------------------------------------
void World::ActivateChunk( Chunk* chunk )
{
    m_activeChunks[ chunk->m_chunkCoords ] = chunk;

    Chunk* northChunk = GetChunkAtCoords( IntVec2( chunk->m_chunkCoords + IntVec2( 0, 1 ) ) );
    if ( northChunk )
    {
        chunk->m_north      = northChunk;
        northChunk->m_south = chunk;
    }

    Chunk* southChunk = GetChunkAtCoords( IntVec2( chunk->m_chunkCoords + IntVec2( 0, -1 ) ) );
    if ( southChunk )
    {
        chunk->m_south      = southChunk;
        southChunk->m_north = chunk;
    }

    Chunk* westChunk = GetChunkAtCoords( IntVec2( chunk->m_chunkCoords + IntVec2( -1, 0 ) ) );
    if ( westChunk )
    {
        chunk->m_west     = westChunk;
        westChunk->m_east = chunk;
    }

    Chunk* eastChunk = GetChunkAtCoords( IntVec2( chunk->m_chunkCoords + IntVec2( 1, 0 ) ) );
    if ( eastChunk )
    {
        chunk->m_east     = eastChunk;
        eastChunk->m_west = chunk;
    }
    chunk->m_isMeshDirty = true;
}

//-----------------------------------------------------------------------------------------------
void World::Render() const
{
    g_engine->m_render->BeginCamera( *m_player->m_worldCamera );
    for ( auto const& pair : m_activeChunks )
    {
        Chunk* chunk = pair.second;
        if ( !chunk ) continue;

        chunk->Render();
        if ( m_showDebugDraw ) chunk->DebugRender();
    }

    m_player->Render();

    g_engine->m_render->BindShader( ShaderType::PBRLitStatic );
    g_engine->m_render->DrawSkyCube( m_player->m_worldCamera, 500.f );
    g_engine->m_render->BindShader( ShaderType::Default );

    g_engine->m_render->EndCamera( *m_player->m_worldCamera );
    DebugRenderWorld( *m_player->m_worldCamera );
}

//-----------------------------------------------------------------------------------------------
void World::GenerateBlocksForChunk( Chunk* chunk )
{
    chunk->m_position    = Vec3( static_cast< float >( chunk->m_chunkCoords.x * CHUNK_SIZE_X ), static_cast< float >( chunk->m_chunkCoords.y * CHUNK_SIZE_Y ), 0.f );
    chunk->m_worldBounds = AABB3( chunk->m_position, chunk->m_position + Vec3( static_cast< float >( CHUNK_SIZE_X ), static_cast< float >( CHUNK_SIZE_Y ), static_cast< float >( CHUNK_SIZE_Z ) ) );

    unsigned int terrainSeed     = GAME_SEED;             // unsigned int 0
    unsigned int humiditySeed    = GAME_SEED + 1u;        // unsigned int 1
    unsigned int temperatureSeed = humiditySeed + 1u;     // unsigned int 2
    unsigned int hillSeed        = temperatureSeed + 1u;  // unsigned int 3
    unsigned int oceanSeed       = hillSeed + 1u;         // unsigned int 4
    unsigned int dirtSeed        = oceanSeed + 1u;        // unsigned int 5

    //pass1
    for ( int y = 0; y < CHUNK_SIZE_Y; y++ )
    {
        for ( int x = 0; x < CHUNK_SIZE_X; x++ )
        {
            int   globalX = chunk->m_chunkCoords.x * CHUNK_SIZE_X + x;
            int   globalY = chunk->m_chunkCoords.y * CHUNK_SIZE_Y + y;

            // humidity
            float humidity = 0.5f + 0.5f * Compute2dPerlinNoise( static_cast< float >( globalX ), static_cast< float >( globalY ), HUMIDITY_NOISE_SCALE, HUMIDITY_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, humiditySeed );

            // temperature
            float temperature = Get2dNoiseNegOneToOne( globalX, globalY, temperatureSeed ) * TEMPERATURE_RAW_NOISE_SCALE;
            temperature       = temperature + 0.5f + 0.5f * Compute2dPerlinNoise( static_cast< float >( globalX ), static_cast< float >( globalY ), TEMPERATURE_NOISE_SCALE, TEMPERATURE_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, temperatureSeed );

            // hill
            float rawHill = Compute2dPerlinNoise( static_cast< float >( globalX ), static_cast< float >( globalY ), HILLINESS_NOISE_SCALE, HILLINESS_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, hillSeed );
            float hill    = SmoothStep3( RangeMap( rawHill, -1, 1, 0, 1 ) );

            // ocean
            float ocean = Compute2dPerlinNoise( static_cast< float >( globalX ), static_cast< float >( globalY ), OCEANESS_NOISE_SCALE, OCEANESS_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, oceanSeed );

            // rawTerrain
            float rawTerrain = Compute2dPerlinNoise( static_cast< float >( globalX ), static_cast< float >( globalY ), TERRAIN_NOISE_SCALE, TERRAIN_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, terrainSeed );

            // terrainHeightF
            float terrainHeightF = DEFAULT_TERRAIN_HEIGHT + hill * RangeMap( abs( rawTerrain ), 0, 1, -RIVER_DEPTH, DEFAULT_TERRAIN_HEIGHT );

            // Ocean depressions
            if ( ocean > OCEAN_START_THRESHOLD )
            {
                float oceanBlend = RangeMapClamped( ocean, OCEAN_START_THRESHOLD, OCEAN_END_THRESHOLD, 0, 1 );
                terrainHeightF   = terrainHeightF - Interpolate( 0, OCEAN_DEPTH, oceanBlend );
            }

            // Dirt layer thickness driven by noise
            float dirtDepthPct = Get2dNoiseZeroToOne( globalX, globalY, dirtSeed );
            int   dirtDepth    = MIN_DIRT_OFFSET_Z + static_cast< int >( roundf( dirtDepthPct * ( MAX_DIRT_OFFSET_Z - MIN_DIRT_OFFSET_Z ) ) );

            int   indexXY                        = y * CHUNK_SIZE_X + x;
            chunk->m_humidityMapXY[ indexXY ]    = humidity;
            chunk->m_temperatureMapXY[ indexXY ] = temperature;
            chunk->m_heightMapXY[ indexXY ]      = RoundDownToInt( terrainHeightF );
            chunk->m_dirtDepthMapXY[ indexXY ]   = dirtDepth;
        }
    }

    //pass2
    for ( int z = 0; z < CHUNK_SIZE_Z; z++ )
    {
        for ( int y = 0; y < CHUNK_SIZE_Y; y++ )
        {
            for ( int x = 0; x < CHUNK_SIZE_X; x++ )
            {
                IntVec3 globalCoords = chunk->GetGlobalCoords( chunk->m_chunkCoords, IntVec3( x, y, z ) );
                int     index        = chunk->LocalCoordsToIndex( x, y, z );
                int     indexXY      = y * CHUNK_SIZE_X + x;

                int     terrainHeight = chunk->m_heightMapXY[ indexXY ];
                int     dirtDepth     = chunk->m_dirtDepthMapXY[ indexXY ];
                float   humidity      = chunk->m_humidityMapXY[ indexXY ];
                float   temperature   = chunk->m_temperatureMapXY[ indexXY ];
                int     iceDepth      = static_cast< int >( DEFAULT_TERRAIN_HEIGHT - RoundDownToInt( RangeMapClamped( temperature, ICE_TEMPERATURE_MAX, ICE_TEMPERATURE_MIN, ICE_DEPTH_MIN, ICE_DEPTH_MAX ) ) );
                Block&  block         = chunk->m_blocks[ index ];

                uint8_t type = 0;
                if ( globalCoords.z > terrainHeight && globalCoords.z < SEA_LEVEL_Z )
                {
                    type = 1;  // water
                    if ( temperature < 0.38f && globalCoords.z > iceDepth )
                    {
                        type = 4;  // ice
                    }
                    block.m_typeIndex = type;
                }

                if ( globalCoords.z == terrainHeight )
                {
                    type = 16;  // grass
                    if ( humidity < MIN_SAND_HUMIDITY )
                    {
                        type = 2;  // sand
                    }

                    if ( humidity < MAX_SAND_HUMIDITY && terrainHeight <= DEFAULT_TERRAIN_HEIGHT )
                    {
                        type = 2;  // sand
                    }
                    block.m_typeIndex = type;
                }

                int dirtTopZ = terrainHeight - dirtDepth;
                int sandTopZ = terrainHeight - RoundDownToInt( RangeMapClamped( humidity, MIN_SAND_DEPTH_HUMIDITY, MAX_SAND_DEPTH_HUMIDITY, SAND_DEPTH_MIN, SAND_DEPTH_MAX ) );
                if ( globalCoords.z < terrainHeight && globalCoords.z >= dirtTopZ )
                {
                    type = 5;  // dirt
                    if ( globalCoords.z >= sandTopZ )
                    {
                        type = 2;  // sand
                    }
                    block.m_typeIndex = type;
                }

                if ( globalCoords.z < dirtTopZ )
                {
                    if ( globalCoords.z == OBSIDIAN_Z )
                    {
                        block.m_typeIndex = 11;  // Obsidian
                    }
                    else if ( globalCoords.z == LAVA_Z )
                    {
                        block.m_typeIndex = 12;  // Lava
                    }
                    else
                    {
                        float oreNoise = Get3dNoiseZeroToOne( globalCoords.x, globalCoords.y, globalCoords.z );
                        if ( oreNoise < DIAMOND_CHANCE )
                        {
                            type = 10;  // Diamond
                        }
                        else if ( oreNoise < GOLD_CHANCE )
                        {
                            type = 9;  // gold
                        }
                        else if ( oreNoise < IRON_CHANCE )
                        {
                            type = 8;  // iron
                        }
                        else if ( oreNoise < COAL_CHANCE )
                        {
                            type = 7;  // Coal
                        }
                        else
                        {
                            type = 6;  // stone
                        }
                        block.m_typeIndex = type;
                    }
                }
            }
        }
    }
}

//-----------------------------------------------------------------------------------------------
void World::DeactivateAllChunks()
{
    while ( !m_queuedChunks.empty() )
    {
        Job* completedJob = g_engine->m_jobSystem->RetrieveCompletedJob();
        if ( completedJob == nullptr )
        {
            std::this_thread::yield();
            continue;
        }

        completedJob->OnFinish();
        delete completedJob;
    }

    while ( !m_activeChunks.empty() )
    {
        auto   iterator = m_activeChunks.begin();
        Chunk* chunk    = iterator->second;

        m_activeChunks.erase( iterator );

        if ( chunk == nullptr )
        {
            continue;
        }

        if ( chunk->m_needsSaving )
        {
            m_queuedChunks.emplace( chunk->m_chunkCoords, chunk );
            SaveChunkJob* saveChunkJob = new SaveChunkJob( chunk, this );
            g_engine->m_jobSystem->AddToPendingList( saveChunkJob );
        }
        else
        {
            delete chunk;
        }
    }

    while ( !m_queuedChunks.empty() )
    {
        Job* completedJob = g_engine->m_jobSystem->RetrieveCompletedJob();
        if ( completedJob == nullptr )
        {
            std::this_thread::yield();
            continue;
        }

        completedJob->OnFinish();
        delete completedJob;
    }
}

//-----------------------------------------------------------------------------------------------
Chunk* World::CreateNearestChunk( Vec2 const& cameraPosition )
{
    IntVec2 cameraChunkCoords( RoundDownToInt( cameraPosition.x / CHUNK_SIZE_X ), RoundDownToInt( cameraPosition.y / CHUNK_SIZE_Y ) );
    IntVec2 startCoords( cameraChunkCoords.x - CHUNK_ACTIVATION_RADIUS_X, cameraChunkCoords.y - CHUNK_ACTIVATION_RADIUS_Y );

    IntVec2 nearestCoords;
    float   minDistSquared = FLT_MAX;

    for ( int y = 0; y < 2 * CHUNK_ACTIVATION_RADIUS_Y; ++y )
    {
        for ( int x = 0; x < 2 * CHUNK_ACTIVATION_RADIUS_X; ++x )
        {
            IntVec2 candidateCoords( startCoords.x + x, startCoords.y + y );
            if ( IsChunkActive( candidateCoords ) || IsChunkQueued( candidateCoords ) )
            {
                continue;
            }

            Vec2  candidateCenter( candidateCoords.x * CHUNK_SIZE_X + CHUNK_SIZE_X * 0.5f, candidateCoords.y * CHUNK_SIZE_Y + CHUNK_SIZE_Y * 0.5f );
            float distanceSquared = GetDistanceSquared2D( cameraPosition, candidateCenter );

            if ( distanceSquared > CHUNK_ACTIVATION_RANGE * CHUNK_ACTIVATION_RANGE )
            {
                continue;
            }

            if ( distanceSquared < minDistSquared )
            {
                minDistSquared = distanceSquared;
                nearestCoords  = candidateCoords;
            }
        }
    }

    if ( minDistSquared == FLT_MAX )
    {
        return nullptr;
    }

    return new Chunk( nearestCoords );
}

//-----------------------------------------------------------------------------------------------
Chunk* World::FindFarthestChunk( Vec2 const& cameraPosition )
{
    Chunk* farthestChunk  = nullptr;
    float  maxDistSquared = 0.f;

    for ( auto const& pair : m_activeChunks )
    {
        Chunk* chunk = pair.second;
        if ( !chunk )
        {
            continue;
        }

        Vec3  center          = chunk->m_worldBounds.GetCenter();
        float distanceSquared = GetDistanceSquared2D( cameraPosition, Vec2( center.x, center.y ) );
        if ( distanceSquared > maxDistSquared )
        {
            maxDistSquared = distanceSquared;
            farthestChunk  = chunk;
        }
    }

    if ( maxDistSquared > CHUNK_DEACTIVATION_RANGE * CHUNK_DEACTIVATION_RANGE )
    {
        return farthestChunk;
    }

    return nullptr;
}

//-----------------------------------------------------------------------------------------------
Chunk* World::FindNearestDirtyChunk()
{
    Chunk* nearestDirtyChunk = nullptr;
    float  minDistSquared    = FLT_MAX;
    Vec2   cameraPosition( m_player->m_position.x, m_player->m_position.y );

    for ( auto const& pair : m_activeChunks )
    {
        Chunk* chunk = pair.second;
        if ( !chunk || !chunk->m_isMeshDirty ) continue;

        Vec3  center          = chunk->m_worldBounds.GetCenter();
        float distanceSquared = GetDistanceSquared2D( cameraPosition, Vec2( center.x, center.y ) );

        if ( distanceSquared < minDistSquared )
        {
            minDistSquared    = distanceSquared;
            nearestDirtyChunk = chunk;
        }
    }

    return nearestDirtyChunk;
}

//-----------------------------------------------------------------------------------------------
bool World::IsChunkActive( IntVec2 const& coords )
{
    return m_activeChunks.find( coords ) != m_activeChunks.end();
}

//-----------------------------------------------------------------------------------------------
void World::SaveToChunkFile( Chunk const* chunk ) const
{
    if ( !chunk )
    {
        return;
    }

    std::vector< uint8_t > buffer;

    buffer.push_back( 'G' );
    buffer.push_back( 'C' );
    buffer.push_back( 'H' );
    buffer.push_back( 'K' );
    buffer.push_back( 1 );
    buffer.push_back( CHUNK_BITS_X );
    buffer.push_back( CHUNK_BITS_Y );
    buffer.push_back( CHUNK_BITS_Z );

    uint8_t type   = chunk->m_blocks[ 0 ].m_typeIndex;
    uint8_t length = 0;
    for ( Block const& block : chunk->m_blocks )
    {
        if ( block.m_typeIndex == type && length < 255 )
        {
            length++;
        }
        else
        {
            buffer.push_back( type );
            buffer.push_back( length );
            type   = block.m_typeIndex;
            length = 1;
        }
    }
    buffer.push_back( type );
    buffer.push_back( length );

    std::filesystem::create_directories( "Saves" );
    std::string chunkFilePath = Stringf( "Saves/Chunk(%i,%i)", chunk->m_chunkCoords.x, chunk->m_chunkCoords.y ) + ".chunk";
    FILE*       file          = nullptr;
    errno_t     error         = fopen_s( &file, chunkFilePath.c_str(), "wb" );
    GUARANTEE_OR_DIE( error == 0 && file != nullptr, "Failed to open chunk file" );

    unsigned int bufferCount = static_cast< unsigned int >( buffer.size() );
    if ( bufferCount > 0 )
    {
        GUARANTEE_OR_DIE( fwrite( buffer.data(), sizeof( uint8_t ), bufferCount, file ) == bufferCount, "Failed to write buffer" );
    }

    GUARANTEE_OR_DIE( fclose( file ) == 0, "Failed to close chunk file" );
}

//-----------------------------------------------------------------------------------------------
bool World::LoadFromChunkFile( Chunk* chunk )
{
    std::string chunkFilePath = Stringf( "Saves/Chunk(%i,%i).chunk", chunk->m_chunkCoords.x, chunk->m_chunkCoords.y );

    FILE*       file  = nullptr;
    errno_t     error = fopen_s( &file, chunkFilePath.c_str(), "rb" );
    if ( error != 0 || file == nullptr )
    {
        return false;
    }

    GUARANTEE_OR_DIE( fseek( file, 0, SEEK_END ) == 0, "Failed to seek chunk file" );
    long fileSize = ftell( file );
    GUARANTEE_OR_DIE( fileSize >= 8, "Invalid chunk file size" );
    GUARANTEE_OR_DIE( fseek( file, 0, SEEK_SET ) == 0, "Failed to seek chunk file" );

    std::vector< uint8_t > buffer( static_cast< size_t >( fileSize ) );
    size_t                 bytesRead = fread( buffer.data(), sizeof( uint8_t ), buffer.size(), file );
    GUARANTEE_OR_DIE( bytesRead == buffer.size(), "Failed to read complete chunk file" );
    GUARANTEE_OR_DIE( fclose( file ) == 0, "Failed to close chunk file" );

    GUARANTEE_OR_DIE( buffer[ 0 ] == 'G' && buffer[ 1 ] == 'C' && buffer[ 2 ] == 'H' && buffer[ 3 ] == 'K', "Invalid chunk file identifier" );
    GUARANTEE_OR_DIE( buffer[ 4 ] == 1, "Invalid chunk file version" );
    GUARANTEE_OR_DIE( buffer[ 5 ] == CHUNK_BITS_X && buffer[ 6 ] == CHUNK_BITS_Y && buffer[ 7 ] == CHUNK_BITS_Z, "Invalid chunk dimensions" );

    size_t bufferReadIndex = 8;
    int    blockIndex      = 0;

    while ( blockIndex < BLOCKS_PER_CHUNK )
    {
        GUARANTEE_OR_DIE( bufferReadIndex + 1 < buffer.size(), "Chunk RLE data ended early" );

        uint8_t blockType = buffer[ bufferReadIndex ];
        uint8_t runLength = buffer[ bufferReadIndex + 1 ];
        bufferReadIndex += 2;

        GUARANTEE_OR_DIE( runLength > 0, "Invalid zero-length RLE run" );
        GUARANTEE_OR_DIE( blockIndex + runLength <= BLOCKS_PER_CHUNK, "Chunk RLE contains too many blocks" );

        for ( int runIndex = 0; runIndex < runLength; ++runIndex )
        {
            chunk->m_blocks[ blockIndex ].m_typeIndex = blockType;
            ++blockIndex;
        }
    }

    GUARANTEE_OR_DIE( bufferReadIndex == buffer.size(), "Chunk file contains extra data" );

    chunk->m_position    = Vec3( static_cast< float >( chunk->m_chunkCoords.x * CHUNK_SIZE_X ), static_cast< float >( chunk->m_chunkCoords.y * CHUNK_SIZE_Y ), 0.f );
    chunk->m_worldBounds = AABB3( chunk->m_position, chunk->m_position + Vec3( static_cast< float >( CHUNK_SIZE_X ), static_cast< float >( CHUNK_SIZE_Y ), static_cast< float >( CHUNK_SIZE_Z ) ) );

    return true;
}

//-----------------------------------------------------------------------------------------------
bool World::IsChunkQueued( IntVec2 const& coords )
{
    return m_queuedChunks.find( coords ) != m_queuedChunks.end();
}

//-----------------------------------------------------------------------------------------------
bool World::RemoveChunkFromQueued( Chunk* chunk )
{
    if ( chunk == nullptr )
    {
        return false;
    }

    auto found = m_queuedChunks.find( chunk->m_chunkCoords );
    if ( found == m_queuedChunks.end() )
    {
        return false;
    }

    if ( found->second != chunk )
    {
        return false;
    }

    m_queuedChunks.erase( found );

    return true;
}

//-----------------------------------------------------------------------------------------------
Chunk* World::GetChunkAtCoords( IntVec2 const& coords ) const
{
    auto found = m_activeChunks.find( coords );
    if ( found == m_activeChunks.end() ) return nullptr;
    return found->second;
}

//-----------------------------------------------------------------------------------------------
void World::UpdateCamera()
{
    IntVec2 dimensions = g_engine->m_window->GetClientDimensions();
    float   aspect     = static_cast< float >( dimensions.x ) / static_cast< float >( dimensions.y );
    m_player->m_worldCamera->SetPerspectiveView( aspect, 60.f, 0.1f, 512.f );
}