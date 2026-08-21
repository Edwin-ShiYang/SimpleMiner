#pragma once

//-----------------------------------------------------------------------------------------------
#include "Engine/Math/IntVec4.hpp"
#include "Engine/Math/Vec3.hpp"
#include "Engine/Renderer/ConstantBuffer.hpp"
#include "Engine/Renderer/IndexBuffer.hpp"
#include "Engine/Renderer/VertexBuffer.hpp"

//-----------------------------------------------------------------------------------------------
#include <string>
#include <vector>

//-----------------------------------------------------------------------------------------------
class Camera;
class Clock;
class Chunk;
class PlayerController;
struct Vertex;

//-----------------------------------------------------------------------------------------------
enum GameMode
{
    GAME_MODE_ATTRACT,
    GAME_MODE_PLAYING,
};

//-----------------------------------------------------------------------------------------------
class Game
{
public:
    Game();
    ~Game();

    void BeginFrame();
    void EndFrame();

    void Update();
    void UpdateFromKeyboard();
    void UpdateFromController();
    void UpdateCameras();

    void Render() const;
    void SetLightConstants() const;

private:
    void RenderAttractMode() const;
    void UpdateAttractMode();
    void LoadAndRegisterTexture( char const* imageFilePath, std::string const& textureName );

public:
    PlayerController*     m_player          = nullptr;
    Clock*                m_clock           = nullptr;
    GameMode              m_nextGameMode    = GAME_MODE_ATTRACT;
    GameMode              m_currentGameMode = GAME_MODE_ATTRACT;

    VertexBuffer*         m_vertexBuffer = nullptr;
    IndexBuffer*          m_indexBuffer  = nullptr;
    std::vector< Vertex > m_verts;

    std::vector< Chunk* > m_activeChunks;

private:
    // light
    std::unique_ptr< ConstantBuffer > m_lightCBO;
    Vec3                              m_sunDirection = Vec3( 3.f, 1.0f, -2.0f );
    IntVec4                           m_sunColor     = IntVec4( 255, 255, 255, 255 );
    Camera*                           m_screenCamera;
};