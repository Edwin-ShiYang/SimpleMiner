#include "GenerateChunkJob.hpp"
#include "Chunk.hpp"
#include "World.hpp"

//-----------------------------------------------------------------------------------------------
#include <Noise/SmoothNoise.hpp>
#include <Noise/RawNoise.hpp>
#include <Engine/Math/MathUtils.hpp>

//-----------------------------------------------------------------------------------------------
GenerateChunkJob ::GenerateChunkJob( Chunk* chunk, World* world )
    : m_chunk( chunk )
    , m_world( world )
{
}

//-----------------------------------------------------------------------------------------------
GenerateChunkJob ::~GenerateChunkJob()
{
}

//-----------------------------------------------------------------------------------------------
void GenerateChunkJob ::Execute()
{
    if ( m_chunk )
    {
        m_chunk->m_position    = Vec3( static_cast< float >( m_chunk->m_chunkCoords.x * CHUNK_SIZE_X ), static_cast< float >( m_chunk->m_chunkCoords.y * CHUNK_SIZE_Y ), 0.f );
        m_chunk->m_worldBounds = AABB3( m_chunk->m_position, m_chunk->m_position + Vec3( static_cast< float >( CHUNK_SIZE_X ), static_cast< float >( CHUNK_SIZE_Y ), static_cast< float >( CHUNK_SIZE_Z ) ) );

        unsigned int terrainSeed     = GAME_SEED;             // unsigned int 0
        unsigned int humiditySeed    = GAME_SEED + 1u;        // unsigned int 1
        unsigned int temperatureSeed = humiditySeed + 1u;     // unsigned int 2
        unsigned int hillSeed        = temperatureSeed + 1u;  // unsigned int 3
        unsigned int oceanSeed       = hillSeed + 1u;         // unsigned int 4
        unsigned int dirtSeed        = oceanSeed + 1u;        // unsigned int 5

        //pass1
        for ( int y = 0; y < CHUNK_SIZE_Y; y++ )
        {
            for ( int x = 0; x < CHUNK_SIZE_X; x++ )
            {
                int   globalX = m_chunk->m_chunkCoords.x * CHUNK_SIZE_X + x;
                int   globalY = m_chunk->m_chunkCoords.y * CHUNK_SIZE_Y + y;

                // humidity
                float humidity = 0.5f + 0.5f * Compute2dPerlinNoise( static_cast< float >( globalX ), static_cast< float >( globalY ), HUMIDITY_NOISE_SCALE, HUMIDITY_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, humiditySeed );

                // temperature
                float temperature = Get2dNoiseNegOneToOne( globalX, globalY, temperatureSeed ) * TEMPERATURE_RAW_NOISE_SCALE;
                temperature       = temperature + 0.5f + 0.5f * Compute2dPerlinNoise( static_cast< float >( globalX ), static_cast< float >( globalY ), TEMPERATURE_NOISE_SCALE, TEMPERATURE_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, temperatureSeed );

                // hill
                float rawHill = Compute2dPerlinNoise( static_cast< float >( globalX ), static_cast< float >( globalY ), HILLINESS_NOISE_SCALE, HILLINESS_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, hillSeed );
                float hill    = SmoothStep3( RangeMap( rawHill, -1, 1, 0, 1 ) );

                // ocean
                float ocean = Compute2dPerlinNoise( static_cast< float >( globalX ), static_cast< float >( globalY ), OCEANESS_NOISE_SCALE, OCEANESS_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, oceanSeed );

                // rawTerrain
                float rawTerrain = Compute2dPerlinNoise( static_cast< float >( globalX ), static_cast< float >( globalY ), TERRAIN_NOISE_SCALE, TERRAIN_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, terrainSeed );

                // terrainHeightF
                float terrainHeightF = DEFAULT_TERRAIN_HEIGHT + hill * RangeMap( abs( rawTerrain ), 0, 1, -RIVER_DEPTH, DEFAULT_TERRAIN_HEIGHT );

                // Ocean depressions
                if ( ocean > OCEAN_START_THRESHOLD )
                {
                    float oceanBlend = RangeMapClamped( ocean, OCEAN_START_THRESHOLD, OCEAN_END_THRESHOLD, 0, 1 );
                    terrainHeightF   = terrainHeightF - Interpolate( 0, OCEAN_DEPTH, oceanBlend );
                }

                // Dirt layer thickness driven by noise
                float dirtDepthPct = Get2dNoiseZeroToOne( globalX, globalY, dirtSeed );
                int   dirtDepth    = MIN_DIRT_OFFSET_Z + static_cast< int >( roundf( dirtDepthPct * ( MAX_DIRT_OFFSET_Z - MIN_DIRT_OFFSET_Z ) ) );

                int   indexXY                          = y * CHUNK_SIZE_X + x;
                m_chunk->m_humidityMapXY[ indexXY ]    = humidity;
                m_chunk->m_temperatureMapXY[ indexXY ] = temperature;
                m_chunk->m_heightMapXY[ indexXY ]      = RoundDownToInt( terrainHeightF );
                m_chunk->m_dirtDepthMapXY[ indexXY ]   = dirtDepth;
            }
        }

        //pass2
        for ( int z = 0; z < CHUNK_SIZE_Z; z++ )
        {
            for ( int y = 0; y < CHUNK_SIZE_Y; y++ )
            {
                for ( int x = 0; x < CHUNK_SIZE_X; x++ )
                {
                    IntVec3 globalCoords = m_chunk->GetGlobalCoords( m_chunk->m_chunkCoords, IntVec3( x, y, z ) );
                    int     index        = m_chunk->LocalCoordsToIndex( x, y, z );
                    int     indexXY      = y * CHUNK_SIZE_X + x;

                    int     terrainHeight = m_chunk->m_heightMapXY[ indexXY ];
                    int     dirtDepth     = m_chunk->m_dirtDepthMapXY[ indexXY ];
                    float   humidity      = m_chunk->m_humidityMapXY[ indexXY ];
                    float   temperature   = m_chunk->m_temperatureMapXY[ indexXY ];
                    int     iceDepth      = static_cast< int >( DEFAULT_TERRAIN_HEIGHT - RoundDownToInt( RangeMapClamped( temperature, ICE_TEMPERATURE_MAX, ICE_TEMPERATURE_MIN, ICE_DEPTH_MIN, ICE_DEPTH_MAX ) ) );
                    Block&  block         = m_chunk->m_blocks[ index ];

                    uint8_t type = 0;
                    if ( globalCoords.z > terrainHeight && globalCoords.z < SEA_LEVEL_Z )
                    {
                        type = 1;  // water
                        if ( temperature < 0.38f && globalCoords.z > iceDepth )
                        {
                            type = 4;  // ice
                        }
                        block.m_typeIndex = type;
                    }

                    if ( globalCoords.z == terrainHeight )
                    {
                        type = 16;  // grass
                        if ( humidity < MIN_SAND_HUMIDITY )
                        {
                            type = 2;  // sand
                        }

                        if ( humidity < MAX_SAND_HUMIDITY && terrainHeight <= DEFAULT_TERRAIN_HEIGHT )
                        {
                            type = 2;  // sand
                        }
                        block.m_typeIndex = type;
                    }

                    int dirtTopZ = terrainHeight - dirtDepth;
                    int sandTopZ = terrainHeight - RoundDownToInt( RangeMapClamped( humidity, MIN_SAND_DEPTH_HUMIDITY, MAX_SAND_DEPTH_HUMIDITY, SAND_DEPTH_MIN, SAND_DEPTH_MAX ) );
                    if ( globalCoords.z < terrainHeight && globalCoords.z >= dirtTopZ )
                    {
                        type = 5;  // dirt
                        if ( globalCoords.z >= sandTopZ )
                        {
                            type = 2;  // sand
                        }
                        block.m_typeIndex = type;
                    }

                    if ( globalCoords.z < dirtTopZ )
                    {
                        if ( globalCoords.z == OBSIDIAN_Z )
                        {
                            block.m_typeIndex = 11;  // Obsidian
                        }
                        else if ( globalCoords.z == LAVA_Z )
                        {
                            block.m_typeIndex = 12;  // Lava
                        }
                        else
                        {
                            float oreNoise = Get3dNoiseZeroToOne( globalCoords.x, globalCoords.y, globalCoords.z );
                            if ( oreNoise < DIAMOND_CHANCE )
                            {
                                type = 10;  // Diamond
                            }
                            else if ( oreNoise < GOLD_CHANCE )
                            {
                                type = 9;  // gold
                            }
                            else if ( oreNoise < IRON_CHANCE )
                            {
                                type = 8;  // iron
                            }
                            else if ( oreNoise < COAL_CHANCE )
                            {
                                type = 7;  // Coal
                            }
                            else
                            {
                                type = 6;  // stone
                            }
                            block.m_typeIndex = type;
                        }
                    }
                }
            }
        }
    }
}

//-----------------------------------------------------------------------------------------------
void GenerateChunkJob ::OnFinish()
{
    if ( m_world->RemoveChunkFromQueued( m_chunk ) )
    {
        m_world->ActivateChunk( m_chunk );
    }
}