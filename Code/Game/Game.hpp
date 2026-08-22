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

public:
    Clock* m_clock = nullptr;

private:
    Camera* m_screenCamera = nullptr;
    World*  m_world        = nullptr;
};