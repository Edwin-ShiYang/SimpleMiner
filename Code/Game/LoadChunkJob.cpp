#include "LoadChunkJob.hpp"
#include "Chunk.hpp"
#include "World.hpp"
#include <Engine/Core/ErrorWarningAssert.hpp>
#include "GenerateChunkJob.hpp"
#include "Engine/Core/Engine.hpp"

//-----------------------------------------------------------------------------------------------
LoadChunkJob::LoadChunkJob( Chunk* chunk, World* world )
    : m_chunk( chunk )
    , m_world( world )
{
}

//-----------------------------------------------------------------------------------------------
LoadChunkJob::~LoadChunkJob()
{
}

//-----------------------------------------------------------------------------------------------
void LoadChunkJob::Execute()
{
    std::string chunkFilePath = Stringf( "Saves/Chunk(%i,%i).chunk", m_chunk->m_chunkCoords.x, m_chunk->m_chunkCoords.y );
    FILE*       file          = nullptr;
    errno_t     error         = fopen_s( &file, chunkFilePath.c_str(), "rb" );
    if ( error != 0 || file == nullptr )
    {
        m_loadedFromFile = false;
        return;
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
            m_chunk->m_blocks[ blockIndex ].m_typeIndex = blockType;
            ++blockIndex;
        }
    }

    GUARANTEE_OR_DIE( bufferReadIndex == buffer.size(), "Chunk file contains extra data" );
    m_chunk->m_position    = Vec3( static_cast< float >( m_chunk->m_chunkCoords.x * CHUNK_SIZE_X ), static_cast< float >( m_chunk->m_chunkCoords.y * CHUNK_SIZE_Y ), 0.f );
    m_chunk->m_worldBounds = AABB3( m_chunk->m_position, m_chunk->m_position + Vec3( static_cast< float >( CHUNK_SIZE_X ), static_cast< float >( CHUNK_SIZE_Y ), static_cast< float >( CHUNK_SIZE_Z ) ) );
    m_loadedFromFile       = true;
}

//-----------------------------------------------------------------------------------------------
void LoadChunkJob::OnFinish()
{
    if ( !m_loadedFromFile )
    {
        GenerateChunkJob* job = new GenerateChunkJob( m_chunk, m_world );
        g_engine->m_jobSystem->AddToPendingList( job );
        return;
    }

    if ( m_world->RemoveChunkFromQueued( m_chunk ) )
    {
        m_world->ActivateChunk( m_chunk );
    }
}