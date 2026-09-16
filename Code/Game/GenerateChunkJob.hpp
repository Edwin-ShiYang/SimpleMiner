#pragma once

//-----------------------------------------------------------------------------------------------
#include "Engine/JobSystem/Job.hpp"

//-----------------------------------------------------------------------------------------------
class Chunk;
class World;

//-----------------------------------------------------------------------------------------------
class GenerateChunkJob : public Job
{
public:
    GenerateChunkJob( Chunk* chunk, World* world );
    ~GenerateChunkJob();

    virtual void OnFinish() override;
    virtual void Execute() override;

public:
    Chunk* m_chunk = nullptr;
    World* m_world = nullptr;
};