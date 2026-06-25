#pragma once
#include <unordered_map>
#include <Renderer.h>
#include <Model.h>
#include <Shader.h>
#include <stb_image.h>
#include <fstream>
#include <filesystem>

class Model;
class ModelData;
struct LightingSettings;
struct MaterialHandle;
struct ModelDataHandle;
struct UniformInfo;
enum UniformType;

struct Material;
struct MaterialPBR;
struct Texture;
struct CubeMap;


//ADD SOME CHECKING WHEN GETTING RESOURCES
class Resources
{
public:
    void Init();
    Texture LoadTexture(std::string path, bool mipmap = false);
    void AddMaterial(std::string& name, Material material);
    void AddModelData(ModelData modelData, std::string name);
    void ChangeModelData(ModelData modelData, std::string name);
    bool HasModel(std::string name);
    ModelData& GetModelData(ModelDataHandle modelDataHandle);
    //inline ModelDataHandle GetModelDataHandle(std::string name);
    ModelDataHandle GetModelDataHandle(std::string name);
    ModelDataHandle GetModelDataHandleByRef(std::string& name);
    std::unordered_map<std::string, i32> models;
    std::unordered_map<std::string, Shader> shaders;
    std::unordered_map<std::string, Material> materials;
    std::unordered_map<std::string, MaterialPBR> materialsPBR;
    std::unordered_map<std::string, Texture> textures;
    std::unordered_map<std::string, CubeMap> cubeMaps;
private:
    void InitModels();
    void InitShaders();
    void InitMaterials();
    void InitMaterialsPBR();
    void InitTextures();
    void InitCubeMaps();
    
    std::vector<ModelData> modelsData;
    std::string gfxPath;
};

extern Resources resources;

