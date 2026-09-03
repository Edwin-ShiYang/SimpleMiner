#pragma once

//-----------------------------------------------------------------------------------------------
class Camera;
class Clock;
class World;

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
    void UpdateScreenCamera();
    void Render() const;

    void UpdateAttractMode();
    void RenderAttractMode() const;

public:
    Clock*   m_clock           = nullptr;
    GameMode m_nextGameMode    = GAME_MODE_ATTRACT;
    GameMode m_currentGameMode = GAME_MODE_ATTRACT;

private:
    Camera* m_screenCamera = nullptr;
    World*  m_world        = nullptr;
};