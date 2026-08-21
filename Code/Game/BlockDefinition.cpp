#include "Game/BlockDefinition.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"

//-----------------------------------------------------------------------------------------------
void BlockDefinition::LoadFromXmlElement( XmlElement const& element )
{
    m_name = ParseXmlAttribute( element, "name", m_name );
    GUARANTEE_OR_DIE( !m_name.empty(), "BlockDefinition is missing name" );

    m_isOpaque           = ParseXmlAttribute( element, "isOpaque", m_isOpaque );
    m_isSolid            = ParseXmlAttribute( element, "isSolid", m_isSolid );
    m_isVisible          = ParseXmlAttribute( element, "isVisible", m_isVisible );
    m_sideSpriteCoords   = ParseXmlAttribute( element, "sideSpriteCoords", m_sideSpriteCoords );
    m_topSpriteCoords    = ParseXmlAttribute( element, "topSpriteCoords", m_topSpriteCoords );
    m_bottomSpriteCoords = ParseXmlAttribute( element, "bottomSpriteCoords", m_bottomSpriteCoords );
    m_indoorLighting     = ParseXmlAttribute( element, "indoorLighting", m_indoorLighting );
}

//-----------------------------------------------------------------------------------------------
void BlockDefinition::InitializeDefinitions()
{
    std::string filePath = "Data/Definitions/BlockSpriteSheet_BlockDefinitions.xml";

    XmlDocument blockDefsXml;
    XmlResult   result = blockDefsXml.LoadFile( filePath.c_str() );
    GUARANTEE_OR_DIE( result == XML_SUCCESS, Stringf( "Failed to load block defs file: %s", filePath.c_str() ) )

    XmlElement* rootElement = blockDefsXml.RootElement();
    GUARANTEE_OR_DIE( rootElement, Stringf( "Root Element is not found!" ) )

    XmlElement* blockDefElement = rootElement->FirstChildElement();
    while ( blockDefElement )
    {
        std::string blockDefElementName = blockDefElement->Name();
        GUARANTEE_OR_DIE( blockDefElementName == "BlockDefinition", Stringf( "BlockDefinition is not found" ) )

        BlockDefinition* blockDef = new BlockDefinition();
        blockDef->LoadFromXmlElement( *blockDefElement );

        s_definitions.push_back( blockDef );
        blockDefElement = blockDefElement->NextSiblingElement();
    }
}

//-----------------------------------------------------------------------------------------------
void BlockDefinition::ClearDefinitions()
{
    for ( BlockDefinition*& blockDef : s_definitions )
    {
        if ( blockDef ) delete blockDef;
    }
    s_definitions.clear();
}

//-----------------------------------------------------------------------------------------------
BlockDefinition const& BlockDefinition::GetDefinitionByName( std::string const& name )
{
    for ( BlockDefinition*& blockDef : s_definitions )
    {
        if ( blockDef && blockDef->m_name == name ) return *blockDef;
    }

    ERROR_AND_DIE( "BlockDefinition is not found" )
}

//-----------------------------------------------------------------------------------------------
std::vector< BlockDefinition* > BlockDefinition::s_definitions;