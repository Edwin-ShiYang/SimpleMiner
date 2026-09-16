#pragma once

//-----------------------------------------------------------------------------------------------
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Math/Vec2.hpp"

//-----------------------------------------------------------------------------------------------
#include <unordered_map>
#include <functional>

//-----------------------------------------------------------------------------------------------
class Chunk;
class Player;
class SpriteSheet;
class Game;

//-----------------------------------------------------------------------------------------------
struct IntVec2Hash
{
    size_t operator()( IntVec2 const& coords ) const noexcept
    {
        size_t hashX = std::hash< int >{}( coords.x );
        size_t hashY = std::hash< int >{}( coords.y );

        return hashX ^ ( hashY << 1 );
    }
};

//-----------------------------------------------------------------------------------------------
class World
{
public:
    World( Game* game );
    ~World();

    void                                               Update();
    void                                               Render() const;
    void                                               GenerateBlocksForChunk( Chunk* chunk );

    Chunk*                                             CreateNearestChunk( Vec2 const& cameraPosition );
    Chunk*                                             FindFarthestChunk( Vec2 const& cameraPosition );

    Chunk*                                             FindNearestDirtyChunk();
    bool                                               IsChunkActive( IntVec2 const& coords );
    Chunk*                                             GetChunkAtCoords( IntVec2 const& coords ) const;

    void                                               SaveToChunkFile( Chunk const* chunk ) const;
    bool                                               LoadFromChunkFile( Chunk* chunk );
    bool                                               IsChunkQueued( IntVec2 const& coords );
    bool                                               RemoveChunkFromQueued( Chunk* chunk );
    void                                               ActivateChunk( Chunk* chunk );

    std::unordered_map< IntVec2, Chunk*, IntVec2Hash > m_activeChunks;
    std::unordered_map< IntVec2, Chunk*, IntVec2Hash > m_queuedChunks;

    bool                                               m_showDebugDraw = false;
    Player*                                            m_player        = nullptr;
    Game*                                              m_game          = nullptr;

private:
    void UpdateCamera();
    void DeactivateAllChunks();
};