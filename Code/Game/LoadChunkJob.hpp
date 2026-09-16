#pragma once

//-----------------------------------------------------------------------------------------------
class Chunk;
class World;

//-----------------------------------------------------------------------------------------------
#include "Engine/JobSystem/Job.hpp"

//-----------------------------------------------------------------------------------------------
class LoadChunkJob : public Job
{
public:
    LoadChunkJob( Chunk* chunk, World* world );
    ~LoadChunkJob();

    virtual void OnFinish() override;

private:
    virtual void Execute() override;

public:
    Chunk* m_chunk          = nullptr;
    World* m_world          = nullptr;
    bool   m_loadedFromFile = false;
};