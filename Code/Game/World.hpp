#pragma once

//-----------------------------------------------------------------------------------------------
class World
{
public:
    World()  = default;
    ~World() = default;

    void Update();
    void Render() const;
};