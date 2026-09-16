#include "Game/App.hpp"
#include "Game/GameCommon.hpp"
#include "Game/Game.hpp"

#include "Engine/Core/Clock.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Engine/Renderer/DebugRenderSystem.hpp"

#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Math/AABB2.hpp"
#include "Engine/Renderer/Texture.hpp"
#include "Engine/Core/Core.hpp"

//-----------------------------------------------------------------------------------------------
#include <thread>

//-----------------------------------------------------------------------------------------------
App*                  g_app = nullptr;
RandomNumberGenerator g_rng;
SpriteSheet*          g_spriteSheet = nullptr;

//-----------------------------------------------------------------------------------------------
App::App()
{
    Clock::CreateSystemClock();

    EngineConfig config = CreateEngineConfig();
    g_engine            = new Engine( config );
    g_engine->Startup();

    DebugRenderConfig debugRenderConfig;
    DebugRenderSystemStartup( debugRenderConfig );

    Texture* spriteSheetTexture = g_engine->m_render->CreateOrGetTextureFromFile( "Data/Images/SpriteSheet_Classic_Faithful_32x.png", true, false );
    g_spriteSheet               = new SpriteSheet( *spriteSheetTexture, IntVec2( 8, 8 ) );

    m_game = new Game();

    SubscribeEventCallbackFunction( "Quit", App::Event_Quit );
    SubscribeEventCallbackFunction( "TimeScale", App::Event_SetTimeScale );

    LogKeyBindings();
    g_engine->m_devConsole->PrintRegisteredCommands();
}

//-----------------------------------------------------------------------------------------------
App::~App()
{
    SAFE_RELEASE( m_game );

    DebugRenderSystemShutdown();
    Clock::DestroySystemClock();

    g_engine->Shutdown();

    SAFE_RELEASE( g_engine );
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
    XboxController const& controller = g_engine->m_input->GetController( 0 );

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

    if ( g_engine->m_input->WasKeyJustPressed( KEYCODE_F8 ) || controller.WasButtonJustPressed( XboxButtonID::B ) )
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
    if ( !g_engine->m_devConsole || !g_engine->m_devConsole->IsOpen() ) return false;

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
EngineConfig App::CreateEngineConfig()
{
    LoadGameConfig( "Data/GameConfig.xml" );
    EngineConfig engineConfig;

    // job system
    unsigned int numOfThreads                         = std::thread::hardware_concurrency();
    engineConfig.m_jobSystemConfig.m_numWorkerThreads = numOfThreads > 1 ? numOfThreads - 1 : 1;

    //window
    engineConfig.m_windowConfig.m_windowTitle  = g_gameConfigBlackboard.GetValue( "windowTitle", "Unknow Title" );
    engineConfig.m_windowConfig.m_isFullScreen = g_gameConfigBlackboard.GetValue( "windowFullscreen", true );

    //imgui
    engineConfig.m_dearImGUISystemConfig.m_fontPath = g_gameConfigBlackboard.GetValue( "imguiFontPath", "Data/Fonts/Consolas-Regular.ttf" );
    engineConfig.m_dearImGUISystemConfig.m_fontSize = g_gameConfigBlackboard.GetValue( "imguiFontSize", 18.0f );

    engineConfig.m_renderConfig.m_enablePBR                = true;
    engineConfig.m_renderConfig.m_hdrTexture               = g_gameConfigBlackboard.GetValue( "hdrTexture", "" );
    engineConfig.m_renderConfig.m_pbrLitStatic             = g_gameConfigBlackboard.GetValue( "pbrLitStatic", "Data/Shaders/pbrLitStatic" );
    engineConfig.m_renderConfig.m_pbrLitSkinned            = g_gameConfigBlackboard.GetValue( "pbrLitSkinned", "Data/Shaders/pbrLitSkinned" );
    engineConfig.m_renderConfig.m_brightPass               = g_gameConfigBlackboard.GetValue( "brightPass", "Data/Shaders/BrightPass" );
    engineConfig.m_renderConfig.m_horizontalBlurPass       = g_gameConfigBlackboard.GetValue( "horizontalBlurPass", "Data/Shaders/HorizontalBlurPass" );
    engineConfig.m_renderConfig.m_verticalBlurPass         = g_gameConfigBlackboard.GetValue( "verticalBlurPass", "Data/Shaders/VerticalBlur" );
    engineConfig.m_renderConfig.m_toneMappingPass          = g_gameConfigBlackboard.GetValue( "toneMappingPass", "Data/Shaders/ToneMapping" );
    engineConfig.m_renderConfig.m_shadowMap                = g_gameConfigBlackboard.GetValue( "shadowMap", "Data/Shaders/ShadowMap" );
    engineConfig.m_renderConfig.m_skybox                   = g_gameConfigBlackboard.GetValue( "skybox", "Data/Shaders/Skybox" );
    engineConfig.m_renderConfig.m_equirectangularToCubemap = g_gameConfigBlackboard.GetValue( "equirectangularToCubemap", "Data/Shaders/EquirectangularToCubemap" );
    engineConfig.m_renderConfig.m_irradianceConvolution    = g_gameConfigBlackboard.GetValue( "irradianceConvolution", "Data/Shaders/IrradianceConvolution" );
    engineConfig.m_renderConfig.m_prefilterEnvironment     = g_gameConfigBlackboard.GetValue( "prefilterEnvironment", "Data/Shaders/PrefilterEnvironment" );
    engineConfig.m_renderConfig.m_brdfIntegration          = g_gameConfigBlackboard.GetValue( "brdfIntegration", "Data/Shaders/BRDFIntegration" );
    engineConfig.m_renderConfig.m_shadowMapSkinned         = g_gameConfigBlackboard.GetValue( "shadowMapSkinned", "Data/Shaders/shadowMapSkinned" );

    return engineConfig;
}

//-----------------------------------------------------------------------------------------------
void App::LogKeyBindings() const
{
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_GREEN, "Key Bindings" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|Mouse x-axis |Right stick x-axis            - Yaw" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|Mouse y-axis |Right stick y-axis            - Pitch" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|A/D          |Left stick x-axis             - Move left or right, relative to the camera" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|W/S          |Left stick y-axis             - Move forward or back, relative to the camera" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|Q/E          |Left shoulder/ right shoulder - Move up or down, relative to the world" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|Shift        |Left trigger/ right trigger   - Increase speed while held" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|C            |Dpad Up                       - Toggle camera mode" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|LMB          |X button                      - Digs a block" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|RMB          |Y button                      - Places a block" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|1            |Dpad left                     - Select glowstone" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|2            |Dpad down                     - Select cobblestone" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|3            |Dpad right                    - Select chiseled brick" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|F2           |A button                      - Toggle debug draw" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|F8           |B button                      - Reload" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|ESC                                         - Quit Game / Attract Mode" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|P                                           - Toggle Pause" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|O                                           - Step Single Frame" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|Hold T                                      - Slow Motion" );
    g_engine->m_devConsole->AddLine( Rgba8::CATPPUCCIN_SKY, "|~                                           - Toggle DevConsole" );
}