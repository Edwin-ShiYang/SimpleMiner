#pragma once

//-----------------------------------------------------------------------------------------------
#include "Engine/Core/NamedStrings.hpp"
#include "Engine/Math/Mat44.hpp"

//-----------------------------------------------------------------------------------------------
extern NamedStrings    g_gameConfigBlackboard;

//-----------------------------------------------------------------------------------------------
constexpr int          CHUNK_BITS_X = 4;
constexpr int          CHUNK_BITS_Y = 4;
constexpr int          CHUNK_BITS_Z = 7;

constexpr int          CHUNK_SIZE_X = 1 << CHUNK_BITS_X;
constexpr int          CHUNK_SIZE_Y = 1 << CHUNK_BITS_Y;
constexpr int          CHUNK_SIZE_Z = 1 << CHUNK_BITS_Z;

constexpr int          CHUNK_MAX_X = CHUNK_SIZE_X - 1;
constexpr int          CHUNK_MAX_Y = CHUNK_SIZE_Y - 1;
constexpr int          CHUNK_MAX_Z = CHUNK_SIZE_Z - 1;

constexpr int          CHUNK_MASK_X = CHUNK_MAX_X;
constexpr int          CHUNK_MASK_Y = CHUNK_MAX_Y << CHUNK_BITS_X;
constexpr int          CHUNK_MASK_Z = CHUNK_MAX_Z << ( CHUNK_BITS_X + CHUNK_BITS_Y );

constexpr int          BLOCKS_PER_CHUNK = CHUNK_SIZE_X * CHUNK_SIZE_Y * CHUNK_SIZE_Z;

constexpr int          CHUNK_ACTIVATION_RANGE   = 320;
constexpr int          CHUNK_DEACTIVATION_RANGE = CHUNK_ACTIVATION_RANGE + CHUNK_SIZE_X + CHUNK_SIZE_Y;

constexpr int          CHUNK_ACTIVATION_RADIUS_X = 1 + ( CHUNK_ACTIVATION_RANGE / CHUNK_SIZE_X );
constexpr int          CHUNK_ACTIVATION_RADIUS_Y = 1 + ( CHUNK_ACTIVATION_RANGE / CHUNK_SIZE_Y );

constexpr int          MAX_ACTIVE_CHUNKS = ( 2 * CHUNK_ACTIVATION_RADIUS_X ) * ( 2 * CHUNK_ACTIVATION_RADIUS_Y );

// unsigned int 0
constexpr unsigned int GAME_SEED = 0u;

constexpr float        DEFAULT_OCTAVE_PERSISTANCE = 0.5f;
constexpr float        DEFAULT_NOISE_OCTAVE_SCALE = 2.0f;

constexpr float        DEFAULT_TERRAIN_HEIGHT = 64.0f;
constexpr float        RIVER_DEPTH            = 8.0f;
constexpr float        TERRAIN_NOISE_SCALE    = 200.0f;
constexpr unsigned int TERRAIN_NOISE_OCTAVES  = 5u;

constexpr float        HUMIDITY_NOISE_SCALE   = 800.0f;
constexpr unsigned int HUMIDITY_NOISE_OCTAVES = 4u;

constexpr float        TEMPERATURE_RAW_NOISE_SCALE = 0.0075f;
constexpr float        TEMPERATURE_NOISE_SCALE     = 400.0f;
constexpr unsigned int TEMPERATURE_NOISE_OCTAVES   = 4u;

constexpr float        HILLINESS_NOISE_SCALE   = 250.0f;
constexpr unsigned int HILLINESS_NOISE_OCTAVES = 4u;

constexpr float        OCEAN_START_THRESHOLD = 0.0f;
constexpr float        OCEAN_END_THRESHOLD   = 0.5f;
constexpr float        OCEAN_DEPTH           = 30.0f;

constexpr float        OCEANESS_NOISE_SCALE   = 600.0f;
constexpr unsigned int OCEANESS_NOISE_OCTAVES = 3u;

constexpr int          MIN_DIRT_OFFSET_Z = 3;
constexpr int          MAX_DIRT_OFFSET_Z = 4;
constexpr float        MIN_SAND_HUMIDITY = 0.4f;
constexpr float        MAX_SAND_HUMIDITY = 0.7f;
constexpr int          SEA_LEVEL_Z       = CHUNK_SIZE_Z / 2;

constexpr float        ICE_TEMPERATURE_MAX = 0.37f;
constexpr float        ICE_TEMPERATURE_MIN = 0.0f;
constexpr float        ICE_DEPTH_MIN       = 0.0f;
constexpr float        ICE_DEPTH_MAX       = 8.0f;

constexpr float        MIN_SAND_DEPTH_HUMIDITY = 0.4f;
constexpr float        MAX_SAND_DEPTH_HUMIDITY = 0.0f;
constexpr float        SAND_DEPTH_MIN          = 0.0f;
constexpr float        SAND_DEPTH_MAX          = 6.0f;

constexpr float        COAL_CHANCE    = 0.05f;
constexpr float        IRON_CHANCE    = 0.02f;
constexpr float        GOLD_CHANCE    = 0.005f;
constexpr float        DIAMOND_CHANCE = 0.0001f;
constexpr int          OBSIDIAN_Z     = 1;
constexpr int          LAVA_Z         = 0;

//-----------------------------------------------------------------------------------------------
struct Light
{
    float c_color[ 4 ];
    Vec3  c_worldPosition;
    float pad0;
    Vec3  c_spotForward;
    float c_ambience;
    float c_innerRadius;
    float c_outerRadius;
    float c_innerDotThreshold;
    float c_outerDotThreshold;
};

//-----------------------------------------------------------------------------------------------
struct LightConstants
{
    float c_sunColor[ 4 ];
    Vec3  c_sunNormal;
    int   c_numLights;
    Light c_lightsArray[ 8 ];
    Mat44 c_lightViewMatrix;
    Mat44 c_lightCameraToRenderMatrix;
    Mat44 c_lightProjectionMatrix;
};