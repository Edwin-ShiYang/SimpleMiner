#pragma once

//-----------------------------------------------------------------------------------------------
#include "Engine/Core/EventSystem.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Engine/Renderer/SpriteSheet.hpp"

//-----------------------------------------------------------------------------------------------
class Game;
class Camera;
class App;
class NamedStrings;
extern RandomNumberGenerator g_rng;
extern App*                  g_app;
extern SpriteSheet*          g_spriteSheet;

//-----------------------------------------------------------------------------------------------
class App
{
public:
    App();
    ~App();

    void        RunMainLoop();
    void        Update();
    void        Render() const;

    static bool Event_Quit( EventArgs& args );
    static bool Event_SetTimeScale( EventArgs& args );

private:
    void         UpdateFromKeyboard();
    void         UpdateImGUI();

    void         RunFrame();
    void         ResetGame();

    void         SetIsQuitting();
    bool         IsQuitting() const;

    void         LogKeyBindings() const;
    void         LoadGameConfig( char const* path );

    EngineConfig CreateEngineConfig();

public:
    bool        m_isQuitting = false;
    Game*       m_game;
    XmlDocument m_gameConfigDoc;
};