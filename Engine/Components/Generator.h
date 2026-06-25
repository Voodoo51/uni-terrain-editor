#pragma once
#include <Entity.h>
#include <Renderer.h>
#include <FastNoiseLite.h>
#include <fstream>
#include <filesystem>

struct SubdivisionData
{
    glm::vec3 facePoint;
    u32 indice1;
    u32 indice2;
};

struct NoiseSettings
{
    f32 lacunarity;
    f32 persistence;
    f32 scale;
    i32 octaves;
    i32 seed;
    f32 heightScale;
};

struct WaterSettings
{
    f32 lacunarity;
    f32 persistence;
    f32 scale;
    i32 octaves;
    f32 heightScale;
    f32 yOffset;
    f32 timeScale;
    f32 foamMin;
    f32 foamMax;
    bool generate;

    MaterialPBR materialPBR;
};

struct GeneratorSettings
{
    f32 width;
    i32 size;
    i32 ySize;
    f32 grassColor[3];
    f32 rockColor[3];
    f32 a;
    f32 b;
    MaterialPBR materialPBR;
};

enum ErosionWaterMode
{
    Everywhere,
    HeightAndNormal
};

struct ErosionSettings
{
    i32 erosionIterationCount = 5 * 60;
    f32 waterIncrementAmount = 1.0f;
    f32 cellDistance = 0.001f;
    f32 crossAreaSize = 0.00001f;
    f32 pipeLength = 0.00005f;
    f32 g = 9.8f/8;
    f32 distanceBetween = 0.005f;
    f32 sedimentCapacity = 0.05f;
    f32 dissolving = 0.005f;
    f32 evaporation = 0.5f;
    ErosionWaterMode erosionWaterMode;
};

enum GenerationType
{
    SIMPLE_2D,
    SUB_CUBE_3D
};

struct SettingsFile
{
    std::string filename;
    NoiseSettings noiseSettings;
    GeneratorSettings generatorSettings;
    ErosionSettings erosionSettings;
};

class Generator : public Component
{
public:
    Generator(NoiseSettings noiseSettings, GeneratorSettings generatorSettings, ErosionSettings erosionSettings, WaterSettings waterSettings, GenerationType generationType);
    void Update() override;
private:
    void GenerateSimple2D();
    void GenerateSimple2D2();
    void GenerateSubCube3D();
    void GenerateWater();

    void Subdivide(std::vector<glm::vec3>& positions, std::vector<u32>& indices);
    void LoadSettings();
    void SaveSettings();
    void DrawSettings();
    void DrawSettingsFiles();

    Texture fileIcon;
    
    ModelData modelData;
    ModelHandle modelH;
    bool generated;
    
    ModelData waterModelData;
    ModelHandle waterModelH;
    bool waterGenerated;

    char filename[50];
    std::vector<SettingsFile> settingsFiles;

    NoiseSettings noiseSettings;
    GeneratorSettings generatorSettings;
    ErosionSettings erosionSettings;
    WaterSettings waterSettings;
};
