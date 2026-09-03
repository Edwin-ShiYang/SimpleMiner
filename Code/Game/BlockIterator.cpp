#include "Game/BlockIterator.hpp"
#include "Game/Chunk.hpp"

BlockIterator::BlockIterator( Chunk* chunk, int blockIndex )
    : m_chunk( chunk )
    , m_blockIndex( blockIndex )
{
}

Block const* BlockIterator::GetNorthBlock() const
{
    if ( ( m_blockIndex & CHUNK_MASK_Y ) == CHUNK_MASK_Y ) return nullptr;
    return &m_chunk->m_blocks[ m_blockIndex + CHUNK_SIZE_X ];
}

Block const* BlockIterator::GetSouthBlock() const
{
    if ( ( m_blockIndex & CHUNK_MASK_Y ) == 0 ) return nullptr;
    return &m_chunk->m_blocks[ m_blockIndex - CHUNK_SIZE_X ];
}

Block const* BlockIterator::GetEastBlock() const
{
    if ( ( m_blockIndex & CHUNK_MASK_X ) == CHUNK_MASK_X ) return nullptr;
    return &m_chunk->m_blocks[ m_blockIndex + 1 ];
}

Block const* BlockIterator::GetWestBlock() const
{
    if ( ( m_blockIndex & CHUNK_MASK_X ) == 0 ) return nullptr;
    return &m_chunk->m_blocks[ m_blockIndex - 1 ];
}

Block const* BlockIterator::GetUpBlock() const
{
    if ( ( m_blockIndex & CHUNK_MASK_Z ) == CHUNK_MASK_Z ) return nullptr;
    return &m_chunk->m_blocks[ m_blockIndex + CHUNK_SIZE_X * CHUNK_SIZE_Y ];
}

Block const* BlockIterator::GetDownBlock() const
{
    if ( ( m_blockIndex & CHUNK_MASK_Z ) == 0 ) return nullptr;
    return &m_chunk->m_blocks[ m_blockIndex - CHUNK_SIZE_X * CHUNK_SIZE_Y ];
}