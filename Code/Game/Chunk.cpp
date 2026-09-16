#include "Game/Chunk.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "App.hpp"
#include "BlockDefinition.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "BlockIterator.hpp"

//-----------------------------------------------------------------------------------------------
Chunk::Chunk( IntVec2 const& chunkCoords )
    : m_chunkCoords( chunkCoords )
{
}

//-----------------------------------------------------------------------------------------------
Chunk::~Chunk()
{
}

//-----------------------------------------------------------------------------------------------
void Chunk::Update()
{
}

//-----------------------------------------------------------------------------------------------
void Chunk::Render() const
{
    if ( !m_vertexBuffer || !m_indexBuffer )
    {
        return;
    }

    g_engine->m_render->BindShader( ShaderType::Default );
    g_engine->m_render->BindTextureWithSampler( { &g_spriteSheet->GetTexture(), SamplerMode::POINT_CLAMP, ShaderResourceSlot::DIFFUSE } );

    g_engine->m_render->DrawIndexedVertexBuffer( m_vertexBuffer.get(), m_indexBuffer.get(), static_cast< unsigned int >( m_indices.size() ) );

    g_engine->m_render->ResetSamplerModes();
    g_engine->m_render->BindShader( nullptr );
    g_engine->m_render->BindTexture( nullptr );
}

//-----------------------------------------------------------------------------------------------
void Chunk::DebugRender() const
{
    if ( !m_debugVertexBuffer || !m_debugIndexBuffer )
    {
        return;
    }

    g_engine->m_render->DrawIndexedVertexBuffer( m_debugVertexBuffer.get(), m_debugIndexBuffer.get(), static_cast< unsigned int >( m_debugIndices.size() ) );
}

//-----------------------------------------------------------------------------------------------
void Chunk::AddVertsForChunk()
{
    m_vertices.clear();
    m_indices.clear();
    for ( int blockIndex = 0; blockIndex < BLOCKS_PER_CHUNK; ++blockIndex )
    {
        Block&                 block    = m_blocks[ blockIndex ];
        BlockDefinition const& blockDef = *BlockDefinition::s_definitions.at( block.m_typeIndex );

        if ( !blockDef.m_isVisible )
        {
            continue;
        }

        AABB3 bounds;
        bounds.m_mins.x = static_cast< float >( blockIndex & CHUNK_MASK_X ) + m_worldBounds.m_mins.x;
        bounds.m_mins.y = static_cast< float >( ( blockIndex & CHUNK_MASK_Y ) >> CHUNK_BITS_X ) + m_worldBounds.m_mins.y;
        bounds.m_mins.z = static_cast< float >( ( blockIndex & CHUNK_MASK_Z ) >> ( CHUNK_BITS_X + CHUNK_BITS_Y ) );
        bounds.m_maxs   = bounds.m_mins + Vec3( 1.f, 1.f, 1.f );

        BlockIterator it( this, blockIndex );
        Block const*  northBlock = it.GetNorthBlock();
        Block const*  southBlock = it.GetSouthBlock();
        Block const*  westBlock  = it.GetWestBlock();
        Block const*  eastBlock  = it.GetEastBlock();
        Block const*  upBlock    = it.GetUpBlock();
        Block const*  downBlock  = it.GetDownBlock();

        Vec3          posA = Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_mins.z );
        Vec3          posB = Vec3( bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_mins.z );
        Vec3          posC = Vec3( bounds.m_maxs.x, bounds.m_maxs.y, bounds.m_maxs.z );
        Vec3          posD = Vec3( bounds.m_maxs.x, bounds.m_mins.y, bounds.m_maxs.z );
        Vec3          posE = Vec3( bounds.m_mins.x, bounds.m_mins.y, bounds.m_mins.z );
        Vec3          posF = Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_mins.z );
        Vec3          posG = Vec3( bounds.m_mins.x, bounds.m_maxs.y, bounds.m_maxs.z );
        Vec3          posH = Vec3( bounds.m_mins.x, bounds.m_mins.y, bounds.m_maxs.z );

        IntVec2       sideUVCoords   = blockDef.m_sideSpriteCoords;
        IntVec2       topUVCoords    = blockDef.m_topSpriteCoords;
        IntVec2       bottomUVCoords = blockDef.m_bottomSpriteCoords;

        if ( eastBlock == nullptr || !BlockDefinition::s_definitions.at( eastBlock->m_typeIndex )->m_isOpaque )
        {
            AddVertsForQuad3D( m_vertices, m_indices, posA, posB, posC, posD, Rgba8( 230, 230, 230 ), g_spriteSheet->GetSpriteUVs( sideUVCoords ) );  // +X
        }

        if ( westBlock == nullptr || !BlockDefinition::s_definitions.at( westBlock->m_typeIndex )->m_isOpaque )
        {
            AddVertsForQuad3D( m_vertices, m_indices, posF, posE, posH, posG, Rgba8( 230, 230, 230 ), g_spriteSheet->GetSpriteUVs( sideUVCoords ) );  // -X
        }

        if ( southBlock == nullptr || !BlockDefinition::s_definitions.at( southBlock->m_typeIndex )->m_isOpaque )
        {
            AddVertsForQuad3D( m_vertices, m_indices, posE, posA, posD, posH, Rgba8( 200, 200, 200 ), g_spriteSheet->GetSpriteUVs( sideUVCoords ) );  // -Y
        }

        if ( northBlock == nullptr || !BlockDefinition::s_definitions.at( northBlock->m_typeIndex )->m_isOpaque )
        {
            AddVertsForQuad3D( m_vertices, m_indices, posB, posF, posG, posC, Rgba8( 200, 200, 200 ), g_spriteSheet->GetSpriteUVs( sideUVCoords ) );  // +Y
        }

        if ( upBlock == nullptr || !BlockDefinition::s_definitions.at( upBlock->m_typeIndex )->m_isOpaque )
        {
            AddVertsForQuad3D( m_vertices, m_indices, posH, posD, posC, posG, Rgba8::WHITE, g_spriteSheet->GetSpriteUVs( topUVCoords ) );  // +Z
        }

        if ( downBlock == nullptr || !BlockDefinition::s_definitions.at( downBlock->m_typeIndex )->m_isOpaque )
        {
            AddVertsForQuad3D( m_vertices, m_indices, posF, posB, posA, posE, Rgba8::WHITE, g_spriteSheet->GetSpriteUVs( bottomUVCoords ) );  // -Z
        }
    }
}

//-----------------------------------------------------------------------------------------------
void Chunk::CreateBuffers()
{
    unsigned int vertexBufferStride = sizeof( Vertex );
    unsigned int vertexBufferSize   = static_cast< unsigned int >( m_vertices.size() ) * vertexBufferStride;
    m_vertexBuffer                  = g_engine->m_render->CreateVertexBuffer( vertexBufferSize, vertexBufferStride );
    g_engine->m_render->CopyCPUToGPU( m_vertices.data(), static_cast< unsigned int >( m_vertices.size() ) * sizeof( Vertex ), m_vertexBuffer.get() );

    unsigned int indexBufferStride = sizeof( unsigned int );
    unsigned int indexBufferSize   = static_cast< unsigned int >( m_indices.size() ) * indexBufferStride;
    m_indexBuffer                  = g_engine->m_render->CreateIndexBuffer( indexBufferSize, indexBufferStride );
    g_engine->m_render->CopyCPUToGPU( m_indices.data(), static_cast< unsigned int >( m_indices.size() ) * sizeof( unsigned int ), m_indexBuffer.get() );

    m_debugVertices.clear();
    m_debugIndices.clear();
    AddVertsForChunkBounds();

    unsigned int debugVertexBufferStride = sizeof( Vertex );
    unsigned int debugVertexBufferSize   = static_cast< unsigned int >( m_debugVertices.size() ) * debugVertexBufferStride;
    m_debugVertexBuffer                  = g_engine->m_render->CreateVertexBuffer( debugVertexBufferSize, debugVertexBufferStride );
    g_engine->m_render->CopyCPUToGPU( m_debugVertices.data(), static_cast< unsigned int >( m_debugVertices.size() ) * sizeof( Vertex ), m_debugVertexBuffer.get() );

    unsigned int debugIndexBufferStride = sizeof( unsigned int );
    unsigned int debugIndexBufferSize   = static_cast< unsigned int >( m_debugIndices.size() ) * debugIndexBufferStride;
    m_debugIndexBuffer                  = g_engine->m_render->CreateIndexBuffer( debugIndexBufferSize, debugIndexBufferStride );
    g_engine->m_render->CopyCPUToGPU( m_debugIndices.data(), static_cast< unsigned int >( m_debugIndices.size() ) * sizeof( unsigned int ), m_debugIndexBuffer.get() );
}

//-----------------------------------------------------------------------------------------------
void Chunk::AddVertsForChunkBounds()
{
    AddVertsForAABBWireFrame3D( m_debugVertices, m_debugIndices, m_worldBounds, 0.15f );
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
int Chunk::LocalCoordsToIndex( IntVec3 const& localCoords )
{
    return ( localCoords.x & CHUNK_MAX_X ) + ( ( localCoords.y & CHUNK_MAX_Y ) << CHUNK_BITS_X ) + ( ( localCoords.z & CHUNK_MAX_Z ) << ( CHUNK_BITS_X + CHUNK_BITS_Y ) );
}

//-----------------------------------------------------------------------------------------------
IntVec3 Chunk::IndexToLocalCoords( int index )
{
    return IntVec3( IndexToLocalX( index ), IndexToLocalY( index ), IndexToLocalZ( index ) );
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
int Chunk::LocalCoordsToIndex( int x, int y, int z )
{
    return ( x & CHUNK_MAX_X ) | ( ( y & CHUNK_MAX_Y ) << CHUNK_BITS_X ) | ( ( z & CHUNK_MAX_Z ) << ( CHUNK_BITS_X + CHUNK_BITS_Y ) );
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