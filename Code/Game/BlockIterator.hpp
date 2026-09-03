#pragma once

//-----------------------------------------------------------------------------------------------
#include "Game/Block.hpp"

//-----------------------------------------------------------------------------------------------
class Chunk;

//-----------------------------------------------------------------------------------------------
class BlockIterator
{
public:
    BlockIterator( Chunk* chunk, int blockIndex );
    ~BlockIterator() = default;

    Chunk*       m_chunk      = nullptr;
    int          m_blockIndex = -1;

    Block const* GetNorthBlock() const;
    Block const* GetSouthBlock() const;
    Block const* GetWestBlock() const;
    Block const* GetEastBlock() const;
    Block const* GetUpBlock() const;
    Block const* GetDownBlock() const;
};