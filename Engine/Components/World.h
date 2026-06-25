#pragma once
#include <Renderer.h>
#include <FastNoiseLite.h>

#define WORLD_SIZE 256

enum TileType
{
    WATER,
    GROUND,
    HIGHER_GROUND
};

class World
{
public:
    World()
    {
        octaves = 6;
        lacunarity = 2.0f;
        persistence = 1.0f;
        scale = 5.0;
        seed = 100000;

        waterThreshold = 0.5;
        groundThreshold = 1.7;

        a = 3.0;   
        b = 1.1;

        colorOctaves = 4;
        colorLacunarity = 1.0f;
        colorPersistence = 0.8f;
        colorScale = 0.15;
        colorThreshold = glm::vec2(0.35f, 0.7f);

        riverOctaves = 4;
        riverLacunarity = 2.0f;
        riverPersistence = 1.0;
        riverScale = 2.0;
        riverThreshold = glm::vec2(0.1f, 0.3f);

        worldMH = {0, 0};     
        treeMaterialHandle = {0, 0, 0};   
        treeThreshold = 0.85f;
    }
    
    void Generate();
    bool IsWalkable(i32 x, i32 y);
    void UpdateIMGUI();
private:
    ModelHandle worldMH;
    std::vector<ModelHandle> trees;
    f32 treeThreshold;
    MaterialHandle treeMaterialHandle;
    TileType tiles[WORLD_SIZE][WORLD_SIZE];

    i32 octaves;
    f32 lacunarity;
    f32 persistence;
    f32 scale;
    u32 seed;

    f32 a;
    f32 b;

    f32 waterThreshold;
    f32 groundThreshold;

    i32 colorOctaves;
    f32 colorLacunarity;
    f32 colorPersistence;
    f32 colorScale;
    glm::vec2 colorThreshold;

    i32 riverOctaves;
    f32 riverLacunarity;
    f32 riverPersistence;
    f32 riverScale;
    glm::vec2 riverThreshold;
};

extern World world;