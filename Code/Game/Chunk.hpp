#pragma once

//-----------------------------------------------------------------------------------------------
#include "Engine/Core/Vertex.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Math/AABB3.hpp"

//-----------------------------------------------------------------------------------------------
#include "Game/GameCommon.hpp"
#include "Game/Block.hpp"

//-----------------------------------------------------------------------------------------------
#include <vector>
#include <array>
#include <memory>
#include "Engine/Math/IntVec3.hpp"

//-----------------------------------------------------------------------------------------------
class VertexBuffer;
class IndexBuffer;

//-----------------------------------------------------------------------------------------------
class Chunk
{
public:
    Chunk( IntVec2 const& chunkCoords );
    ~Chunk() = default;

    void    Update();
    void    Render() const;
    void    DebugRender() const;

    IntVec3 IndexToLocalCoords( int index );
    int     LocalCoordsToIndex( IntVec3 const& localCoords );
    IntVec2 GetChunkCoords( IntVec3 const& globalCoords );
    IntVec3 GlobalCoordsToLocalCoords( IntVec3 const& globalCoords );
    int     GlobalCoordsToIndex( int x, int y, int z );
    IntVec3 GetGlobalCoords( Vec3 const& position );
    IntVec2 GetChunkCenter( IntVec2 const& chunkCoords );
    int     LocalCoordsToIndex( int x, int y, int z );
    IntVec3 GetGlobalCoords( IntVec2 const& chunkCoords, int blockIndex );
    IntVec3 GetGlobalCoords( IntVec2 const& chunkCoords, IntVec3 const& localCoords );

    void    AddVertsForChunk();
    void    CreateBuffers();
    int     IndexToLocalX( int index );
    int     IndexToLocalY( int index );
    int     IndexToLocalZ( int index );

private:
    void AddVertsForChunkBounds();

public:
    IntVec2                                          m_chunkCoords;
    AABB3                                            m_worldBounds;
    Vec3                                             m_position;
    bool                                             m_isMeshDirty = true;
    bool                                             m_needsSaving = false;

    std::vector< unsigned int >                      m_indices;
    std::vector< Vertex >                            m_vertices;

    std::vector< unsigned int >                      m_debugIndices;
    std::vector< Vertex >                            m_debugVertices;

    std::array< float, CHUNK_SIZE_X * CHUNK_SIZE_Y > m_humidityMapXY;
    std::array< float, CHUNK_SIZE_X * CHUNK_SIZE_Y > m_temperatureMapXY;

    std::array< int, CHUNK_SIZE_X * CHUNK_SIZE_Y >   m_heightMapXY;
    std::array< int, CHUNK_SIZE_X * CHUNK_SIZE_Y >   m_dirtDepthMapXY;
    std::array< Block, BLOCKS_PER_CHUNK >            m_blocks;

private:
    std::unique_ptr< VertexBuffer > m_vertexBuffer = nullptr;
    std::unique_ptr< IndexBuffer >  m_indexBuffer  = nullptr;

    std::unique_ptr< VertexBuffer > m_debugVertexBuffer = nullptr;
    std::unique_ptr< IndexBuffer >  m_debugIndexBuffer  = nullptr;
};