#pragma once

//-----------------------------------------------------------------------------------------------
#include "Engine/Math/Vec2.hpp"
#include "Engine/Core/XmlUtils.hpp"

//-----------------------------------------------------------------------------------------------
#include <string>
#include <vector>

//-----------------------------------------------------------------------------------------------
class BlockDefinition
{
public:
    BlockDefinition()  = default;
    ~BlockDefinition() = default;
    void                          LoadFromXmlElement( XmlElement const& element );
    static void                   InitializeDefinitions();
    static void                   ClearDefinitions();
    static BlockDefinition const& GetDefinitionByName( std::string const& name );

public:
    std::string                            m_name;
    bool                                   m_isOpaque  = false;
    bool                                   m_isSolid   = false;
    bool                                   m_isVisible = false;
    Vec2                                   m_sideSpriteCoords;
    Vec2                                   m_topSpriteCoords;
    Vec2                                   m_bottomSpriteCoords;
    int                                    m_indoorLighting = 0;
    static std::vector< BlockDefinition* > s_definitions;
};