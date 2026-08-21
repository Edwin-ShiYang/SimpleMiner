#include "Game/App.hpp"
#include "Engine/Core/Clock.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Time.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/DebugRenderSystem.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Game/Game.hpp"

#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Math/AABB2.hpp"
#include "GameCommon.hpp"

//-----------------------------------------------------------------------------------------------
App* g_app = nullptr;

//-----------------------------------------------------------------------------------------------
App::App()
{
    EngineConfig config;
    BuildEngineConfig( config );

    Clock::CreateSystemClock();

    g_engine = new Engine( config );
    g_engine->Startup();

    DebugRenderConfig debugRenderConfig;
    DebugRenderSystemStartup( debugRenderConfig );

    m_game = new Game();

    SubscribeEventCallbackFunction( "Quit", App::Event_Quit );
    SubscribeEventCallbackFunction( "TimeScale", App::Event_SetTimeScale );

    PrintKeyBindings();
    g_engine->m_devConsole->PrintRegisteredCommands();
}

//-----------------------------------------------------------------------------------------------
App::~App()
{
    delete m_game;
    m_game = nullptr;

    DebugRenderSystemShutdown();
    Clock::DestroySystemClock();

    g_engine->Shutdown();
    delete g_engine;
    g_engine = nullptr;
}

//-----------------------------------------------------------------------------------------------
void App::RunMainLoop()
{
    while ( !IsQuitting() )
    {
        RunFrame();
    }
}

//-----------------------------------------------------------------------------------------------
void App::RunFrame()
{
    Clock::GetSystemClock().TickSystemClock();

    g_engine->BeginFrame();
    DebugRenderBeginFrame();
    m_game->BeginFrame();

    Update();
    Render();

    m_game->EndFrame();
    DebugRenderEndFrame();
    g_engine->EndFrame();
}

//-----------------------------------------------------------------------------------------------
void App::Update()
{
    if ( m_game->m_currentGameMode != m_game->m_nextGameMode )
    {
        m_game->m_currentGameMode = m_game->m_nextGameMode;

        if ( m_game->m_currentGameMode == GAME_MODE_ATTRACT )
        {
            ResetGame();
        }
    }

    UpdateFromKeyboard();

    bool lostFocus = !g_engine->m_window->HasFocus();
    if ( lostFocus || g_engine->m_devConsole->IsOpen() )
    {
        g_engine->m_input->SetCursorMode( CursorMode::POINTER );
    }
    else
    {
        g_engine->m_input->SetCursorMode( CursorMode::FPS );
    }

    if ( m_game )
    {
        m_game->Update();
    }

    UpdateImGUI();
}

//-----------------------------------------------------------------------------------------------
void App::Render() const
{
    if ( m_game )
    {
        m_game->Render();
    }

    if ( g_engine->m_devConsole->GetMode() == DevConsoleMode::OPEN_FULL )
    {
        IntVec2 dimensions      = g_engine->m_window->GetClientDimensions();
        AABB2   devConsoleBound = AABB2( Vec2( 0.f, 0.f ), Vec2( static_cast< float >( dimensions.x ), static_cast< float >( dimensions.y ) ) );
        g_engine->m_devConsole->Render( devConsoleBound );
    }
}

//-----------------------------------------------------------------------------------------------
void App::UpdateFromKeyboard()
{
    if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_TILDE ) )
    {
        g_engine->m_devConsole->ToggleOpen( DevConsoleMode::OPEN_FULL );
        g_engine->m_input->SetCursorMode( CursorMode::POINTER );
    }

    if ( g_engine->m_input->WasKeyJustPressed( 'O' ) )
    {
        m_game->m_clock->StepSingleFrame();
    }

    if ( g_engine->m_input->WasKeyJustPressed( 'P' ) )
    {
        m_game->m_clock->TogglePause();
    }

    if ( g_engine->m_input->IsKeyDown( 'T' ) )
    {
        m_game->m_clock->SetTimeScale( 0.1 );
    }

    if ( g_engine->m_input->WasKeyJustReleased( 'T' ) )
    {
        m_game->m_clock->SetTimeScale( 1 );
    }

    if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_F8 ) )
    {
        ResetGame();
    }
}

//-----------------------------------------------------------------------------------------------
void App::UpdateImGUI()
{
    ImGui::Begin( "Performance" );
    ImGui::Text( "FPS      : %3.0f", Clock::GetSystemClock().GetFrameRate() );
    ImGui::Text( "FPS   avg: %3.0f", ImGui::GetIO().Framerate );
    ImGui::Text( "Frame avg: %5.2f ms", 1000.0f / ImGui::GetIO().Framerate );
    ImGui::End();
}

//-----------------------------------------------------------------------------------------------
void App::SetIsQuitting()
{
    m_isQuitting = true;
}

//-----------------------------------------------------------------------------------------------
bool App::IsQuitting() const
{
    return m_isQuitting;
}

//-----------------------------------------------------------------------------------------------
void App::LoadGameConfig( char const* path )
{
    XmlResult result = m_gameConfigDoc.LoadFile( path );
    GUARANTEE_OR_DIE( result == XML_SUCCESS, "Failed to load XML file!" );

    XmlElement* root = m_gameConfigDoc.RootElement();
    GUARANTEE_OR_DIE( root != nullptr, "No root element!" );

    g_gameConfigBlackboard.PopulateFromXmlElementAttributes( *root );
}

//-----------------------------------------------------------------------------------------------
void App::PrintKeyBindings() const
{
    g_engine->m_devConsole->AddLine( Rgba8( 166, 227, 161 ), "Key Bindings" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|Mouse x-axis       |Right stick x-axis               - Yaw" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|Mouse y-axis       |Right stick y-axis               - Pitch" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|Q/E                                                  - Left trigger / right trigger - Roll" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|A/D                |Left stick x-axis                - Move left or right, relative to player orientation" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|W/S                |Left stick y-axis                - Move forward or back, relative to player orientation" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|Z/C                |Left shoulder/right shoulder     - Move down or up, relative to the world" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|H/Start button                                       - Reset position and orientation to zero" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|Shift/A button                                       - Increase speed by a factor of 10 while held" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|P                                                    - Toggle Pause" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|O                                                    - Step Single Frame" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|Hold T                                               - Slow Motion" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|F8                                                   - Reset Game" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|1                                                    - Spawn Line" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|2(Held)                                              - Spawn Point" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|3                                                    - Spawn Wireframe Sphere" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|4                                                    - Spawn Basis" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|5                                                    - Spawn Billboard Text" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|6                                                    - Spawn Wireframe Cylinder" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|7                                                    - Add   Message" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|~                                                    - Toggle DevConsole" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|ESC                                                  - Quit Game / Attract Mode" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|Space                                                - Start Game" );
}

//-----------------------------------------------------------------------------------------------
void App::ResetGame()
{
    delete m_game;
    m_game = nullptr;
    m_game = new Game();
}

//-----------------------------------------------------------------------------------------------
bool App::Event_Quit( [[maybe_unused]] EventArgs& args )
{
    g_app->SetIsQuitting();
    return true;
}

//-----------------------------------------------------------------------------------------------
bool App::Event_SetTimeScale( EventArgs& args )
{
    if ( !g_engine->m_devConsole || !g_engine->m_devConsole->IsOpen() )
    {
        return false;
    }

    float scale = static_cast< float >( args.GetValue( "Scale", -1.f ) );

    if ( scale < 0.f )
    {
        g_engine->m_devConsole->AddLine( DevConsole::ERROR_COLOR, "[Error] Set the time scale by typing: TimeScale Scale=0.1" );

        return false;
    }

    g_app->m_game->m_clock->SetTimeScale( scale );
    return true;
}

//-----------------------------------------------------------------------------------------------
void App::BuildEngineConfig( EngineConfig& config )
{
    LoadGameConfig( "Data/GameConfig.xml" );
    bool        isFullScreen = g_gameConfigBlackboard.GetValue( "isFullScreen", false );
    std::string windowTitle  = g_gameConfigBlackboard.GetValue( "windowTitle", "Unknow Title" );

    std::string imguiFontPath = g_gameConfigBlackboard.GetValue( "imguiFontPath", "Data/Fonts/Consolas-Regular.ttf" );
    float       imguiFontSize = g_gameConfigBlackboard.GetValue( "imguiFontSize", 18.0f );

    config.m_windowConfig.m_windowTitle  = windowTitle;
    config.m_windowConfig.m_isFullScreen = isFullScreen;

    config.m_dearImGUISystemConfig.m_fontPath = imguiFontPath;
    config.m_dearImGUISystemConfig.m_fontSize = imguiFontSize;
}