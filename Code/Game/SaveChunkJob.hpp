#pragma once

//-----------------------------------------------------------------------------------------------
#include "Engine/JobSystem/Job.hpp"

//-----------------------------------------------------------------------------------------------
class Chunk;
class World;

//-----------------------------------------------------------------------------------------------
class SaveChunkJob : public Job
{
public:
    SaveChunkJob( Chunk* chunk, World* world );
    ~SaveChunkJob();

    virtual void OnFinish() override;
    virtual void Execute() override;

public:
    Chunk* m_chunk = nullptr;
    World* m_world = nullptr;
};