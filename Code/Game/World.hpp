#pragma once

//-----------------------------------------------------------------------------------------------
#include <vector>

//-----------------------------------------------------------------------------------------------
class Chunk;
class PlayerController;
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

    PlayerController*     m_player = nullptr;
    std::vector< Chunk* > m_activeChunks;
};