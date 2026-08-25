#include "Game/Chunk.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "App.hpp"
#include "BlockDefinition.hpp"
#include "Engine/Math/MathUtils.hpp"

//-----------------------------------------------------------------------------------------------
Chunk::Chunk( IntVec2 const& chunkCoords )
    : m_chunkCoords( chunkCoords )
{
    m_position    = Vec3( static_cast< float >( chunkCoords.x * CHUNK_SIZE_X ), static_cast< float >( chunkCoords.y * CHUNK_SIZE_Y ), 0.f );
    m_worldBounds = AABB3( m_position, m_position + Vec3( static_cast< float >( CHUNK_SIZE_X ), static_cast< float >( CHUNK_SIZE_Y ), static_cast< float >( CHUNK_SIZE_Z ) ) );

    Generateblocks();
    AddVertsForChunk();
    CreateBuffers();
}

//-----------------------------------------------------------------------------------------------
void Chunk::Update()
{
}

//-----------------------------------------------------------------------------------------------
void Chunk::Render() const
{
    g_engine->m_render->BindShader( ShaderType::Default );
    g_engine->m_render->BindTextureWithSampler( { &g_spriteSheet->GetTexture(), SamplerMode::POINT_CLAMP, ShaderResourceSlot::DIFFUSE } );

    g_engine->m_render->DrawIndexedVertexBuffer( m_vertexBuffer.get(), m_indexBuffer.get(), static_cast< unsigned int >( m_indices.size() ) );

    g_engine->m_render->ResetSamplerModes();
    g_engine->m_render->BindShader( nullptr );
    g_engine->m_render->BindTexture( nullptr );
}

//-----------------------------------------------------------------------------------------------
int Chunk::LocalCoordsToIndex( IntVec3 const& localCoords )
{
    return ( localCoords.x & CHUNK_MAX_X ) + ( ( localCoords.y & CHUNK_MAX_Y ) << CHUNK_BITS_X ) + ( ( localCoords.z & CHUNK_MAX_Z ) << ( CHUNK_BITS_X + CHUNK_BITS_Y ) );
}

//-----------------------------------------------------------------------------------------------
int Chunk::LocalCoordsToIndex( int x, int y, int z )
{
    return ( x & CHUNK_MAX_X ) + ( ( y & CHUNK_MAX_Y ) << CHUNK_BITS_X ) + ( ( z & CHUNK_MAX_Z ) << ( CHUNK_BITS_X + CHUNK_BITS_Y ) );
}

//-----------------------------------------------------------------------------------------------
int Chunk::IndexToLocalX( int index )
{
    return index & CHUNK_MASK_X;
}

//-----------------------------------------------------------------------------------------------
int Chunk::IndexToLocalY( int index )
{
    return ( index & CHUNK_MASK_Y ) >> CHUNK_BITS_X;
}

//-----------------------------------------------------------------------------------------------
int Chunk::IndexToLocalZ( int index )
{
    return ( index & CHUNK_MASK_Z ) >> ( CHUNK_BITS_X + CHUNK_BITS_Y );
}

//-----------------------------------------------------------------------------------------------
IntVec3 Chunk::IndexToLocalCoords( int index )
{
    return IntVec3( IndexToLocalX( index ), IndexToLocalY( index ), IndexToLocalZ( index ) );
}

//-----------------------------------------------------------------------------------------------
int Chunk::GlobalCoordsToIndex( IntVec3 const& globalCoords )
{
    IntVec3 localCoords;
    localCoords.x = globalCoords.x - m_chunkCoords.x * CHUNK_SIZE_X;
    localCoords.y = globalCoords.y - m_chunkCoords.y * CHUNK_SIZE_Y;
    localCoords.z = globalCoords.z;

    return LocalCoordsToIndex( localCoords );
}

//-----------------------------------------------------------------------------------------------
int Chunk::GlobalCoordsToIndex( int x, int y, int z )
{
    IntVec3 localCoords;
    localCoords.x = x - m_chunkCoords.x * CHUNK_SIZE_X;
    localCoords.y = y - m_chunkCoords.y * CHUNK_SIZE_Y;
    localCoords.z = z;

    return LocalCoordsToIndex( localCoords );
}

//-----------------------------------------------------------------------------------------------
IntVec2 Chunk::GetChunkCoords( IntVec3 const& globalCoords )
{
    int chunkX = globalCoords.x >> CHUNK_BITS_X;
    int chunkY = globalCoords.y >> CHUNK_BITS_Y;

    return IntVec2( chunkX, chunkY );
}

//-----------------------------------------------------------------------------------------------
IntVec3 Chunk::GlobalCoordsToLocalCoords( IntVec3 const& globalCoords )
{
    IntVec3 localCoords;
    localCoords.x = globalCoords.x - m_chunkCoords.x * CHUNK_SIZE_X;
    localCoords.y = globalCoords.y - m_chunkCoords.y * CHUNK_SIZE_Y;
    localCoords.z = globalCoords.z;

    return localCoords;
}

//-----------------------------------------------------------------------------------------------
IntVec3 Chunk::GetGlobalCoords( IntVec2 const& chunkCoords, int blockIndex )
{
    IntVec3 localCoords = IndexToLocalCoords( blockIndex );
    IntVec3 globalCoords;
    globalCoords.x = localCoords.x + chunkCoords.x * CHUNK_SIZE_X;
    globalCoords.y = localCoords.y + chunkCoords.y * CHUNK_SIZE_Y;
    globalCoords.z = localCoords.z;

    return globalCoords;
}

//-----------------------------------------------------------------------------------------------
IntVec3 Chunk::GetGlobalCoords( IntVec2 const& chunkCoords, IntVec3 const& localCoords )
{
    IntVec3 globalCoords;
    globalCoords.x = localCoords.x + chunkCoords.x * CHUNK_SIZE_X;
    globalCoords.y = localCoords.y + chunkCoords.y * CHUNK_SIZE_Y;
    globalCoords.z = localCoords.z;

    return globalCoords;
}

//-----------------------------------------------------------------------------------------------
IntVec3 Chunk::GetGlobalCoords( Vec3 const& position )
{
    return IntVec3( RoundDownToInt( position.x ), RoundDownToInt( position.y ), RoundDownToInt( position.z ) );
}

//-----------------------------------------------------------------------------------------------
IntVec2 Chunk::GetChunkCenter( IntVec2 const& chunkCoords )
{
    return IntVec2( chunkCoords.x * CHUNK_SIZE_X + CHUNK_SIZE_X / 2, chunkCoords.y * CHUNK_SIZE_Y + CHUNK_SIZE_Y / 2 );
}

//-----------------------------------------------------------------------------------------------
void Chunk::Generateblocks()
{
    // heightMapXY
    for ( int y = 0; y < CHUNK_SIZE_Y; ++y )
    {
        for ( int x = 0; x < CHUNK_SIZE_X; ++x )
        {
            int indexXY = y * CHUNK_SIZE_X + x;

            int globalX = m_chunkCoords.x * CHUNK_SIZE_X + x;
            int globalY = m_chunkCoords.y * CHUNK_SIZE_Y + y;

            int terrainHeightZ       = 50 + ( globalX / 3 ) + ( globalY / 5 ) + g_rng.RollRandomIntInRange( 0, 1 );
            m_heightMapXY[ indexXY ] = RoundDownToInt( terrainHeightZ );
        }
    }

    for ( int z = 0; z < CHUNK_SIZE_Z; ++z )
    {
        for ( int y = 0; y < CHUNK_SIZE_Y; ++y )
        {
            int dirtDepth = g_rng.RollRandomIntInRange( 3, 4 );
            for ( int x = 0; x < CHUNK_SIZE_X; ++x )
            {
                int    indexXY        = y * CHUNK_SIZE_X + x;
                int    terrainHeightZ = m_heightMapXY[ indexXY ];

                int    index = LocalCoordsToIndex( x, y, z );
                Block& block = m_blocks[ index ];

                if ( z == terrainHeightZ )
                {
                    block.m_typeIndex = 16;
                }
                else if ( z > terrainHeightZ )
                {
                    if ( z <= CHUNK_SIZE_Z / 2 )
                    {
                        // block.m_typeIndex = 1; water
                    }
                    else
                    {
                        block.m_typeIndex = 0;
                    }
                }
                else if ( z >= terrainHeightZ - dirtDepth )
                {
                    block.m_typeIndex = 5;
                }
                else
                {
                    if ( g_rng.RollRandomFloatZeroToOne() < 0.05f )
                    {
                        block.m_typeIndex = 7;
                    }
                    else if ( g_rng.RollRandomFloatZeroToOne() < 0.02f )
                    {
                        block.m_typeIndex = 8;
                    }
                    else if ( g_rng.RollRandomFloatZeroToOne() < 0.005f )
                    {
                        block.m_typeIndex = 9;
                    }
                    else if ( g_rng.RollRandomFloatZeroToOne() < 0.001f )
                    {
                        block.m_typeIndex = 10;
                    }
                    else
                    {
                        block.m_typeIndex = 6;
                    }
                }
            }
        }
    }
}

//-----------------------------------------------------------------------------------------------
void Chunk::AddVertsForChunk()
{
    for ( int blockIndex = 0; blockIndex < BLOCKS_PER_CHUNK; ++blockIndex )
    {
        AABB3 bounds;
        bounds.m_mins.x = static_cast< float >( blockIndex & CHUNK_MASK_X ) + m_worldBounds.m_mins.x;
        bounds.m_mins.y = static_cast< float >( ( blockIndex & CHUNK_MASK_Y ) >> CHUNK_BITS_X ) + m_worldBounds.m_mins.y;
        bounds.m_mins.z = static_cast< float >( ( blockIndex & CHUNK_MASK_Z ) >> ( CHUNK_BITS_X + CHUNK_BITS_Y ) );

        bounds.m_maxs = bounds.m_mins + Vec3( 1.f, 1.f, 1.f );

        Block&                 block    = m_blocks[ blockIndex ];
        BlockDefinition const& blockDef = *BlockDefinition::s_definitions.at( block.m_typeIndex );

        if ( !blockDef.m_isVisible )
        {
            continue;
        }

        Vec3    posA = Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z );
        Vec3    posB = Vec3( bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z );
        Vec3    posC = Vec3( bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_maxs.z );
        Vec3    posD = Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z );
        Vec3    posE = Vec3( bounds.m_mins.x, bounds.m_mins.y, bounds.m_mins.z );
        Vec3    posF = Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z );
        Vec3    posG = Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z );
        Vec3    posH = Vec3( bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z );

        IntVec2 sideUVCoords   = blockDef.m_sideSpriteCoords;
        IntVec2 topUVCoords    = blockDef.m_topSpriteCoords;
        IntVec2 bottomUVCoords = blockDef.m_bottomSpriteCoords;

        AddVertsForQuad3D( m_vertices, m_indices, posA, posB, posC, posD, Rgba8( 230, 230, 230 ), g_spriteSheet->GetSpriteUVs( sideUVCoords ) );  // +X
        AddVertsForQuad3D( m_vertices, m_indices, posF, posE, posH, posG, Rgba8( 230, 230, 230 ), g_spriteSheet->GetSpriteUVs( sideUVCoords ) );  // -X

        AddVertsForQuad3D( m_vertices, m_indices, posB, posF, posG, posC, Rgba8( 200, 200, 200 ), g_spriteSheet->GetSpriteUVs( sideUVCoords ) );  // +Y
        AddVertsForQuad3D( m_vertices, m_indices, posE, posA, posD, posH, Rgba8( 200, 200, 200 ), g_spriteSheet->GetSpriteUVs( sideUVCoords ) );  // -Y

        AddVertsForQuad3D( m_vertices, m_indices, posH, posD, posC, posG, Rgba8::WHITE, g_spriteSheet->GetSpriteUVs( topUVCoords ) );     // +Z
        AddVertsForQuad3D( m_vertices, m_indices, posF, posB, posA, posE, Rgba8::WHITE, g_spriteSheet->GetSpriteUVs( bottomUVCoords ) );  // -Z
    }
}

//-----------------------------------------------------------------------------------------------
void Chunk::CreateBuffers()
{
    unsigned int vertexBufferStride = sizeof( Vertex );
    unsigned int vertexBufferSize   = static_cast< unsigned int >( m_vertices.size() ) * vertexBufferStride;

    m_vertexBuffer = g_engine->m_render->CreateVertexBuffer( vertexBufferSize, vertexBufferStride );
    g_engine->m_render->CopyCPUToGPU( m_vertices.data(), static_cast< unsigned int >( m_vertices.size() ) * sizeof( Vertex ), m_vertexBuffer.get() );

    unsigned int indexBufferStride = sizeof( unsigned int );
    unsigned int indexBufferSize   = static_cast< unsigned int >( m_indices.size() ) * indexBufferStride;

    m_indexBuffer = g_engine->m_render->CreateIndexBuffer( indexBufferSize, indexBufferStride );
    g_engine->m_render->CopyCPUToGPU( m_indices.data(), static_cast< unsigned int >( m_indices.size() ) * sizeof( unsigned int ), m_indexBuffer.get() );
}