#include "SaveChunkJob.hpp"
#include "World.hpp"
#include "Chunk.hpp"

//-----------------------------------------------------------------------------------------------
SaveChunkJob::SaveChunkJob( Chunk* chunk, World* world )
    : m_chunk( chunk )
    , m_world( world )
{
}

//-----------------------------------------------------------------------------------------------
SaveChunkJob::~SaveChunkJob()
{
}

//-----------------------------------------------------------------------------------------------
void SaveChunkJob::Execute()
{
    m_world->SaveToChunkFile( m_chunk );
}

//-----------------------------------------------------------------------------------------------
void SaveChunkJob::OnFinish()
{
    m_world->RemoveChunkFromQueued( m_chunk );
    delete m_chunk;
    m_chunk = nullptr;
}