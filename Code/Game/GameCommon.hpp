#pragma once

//-----------------------------------------------------------------------------------------------
#include "Engine/Core/NamedStrings.hpp"
#include "Engine/Math/Mat44.hpp"

//-----------------------------------------------------------------------------------------------
extern NamedStrings g_gameConfigBlackboard;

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