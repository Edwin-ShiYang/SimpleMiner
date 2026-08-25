#pragma once

//-----------------------------------------------------------------------------------------------
#include <vector>

//-----------------------------------------------------------------------------------------------
class Chunk;
class Player;
class SpriteSheet;

//-----------------------------------------------------------------------------------------------
class World
{
public:
    World();
    ~World();

    void Update();
    void Render() const;

private:
    void                  UpdateCamera();
    void                  DestroyAllChunks();

    Player*               m_player = nullptr;
    std::vector< Chunk* > m_activeChunks;
};