#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/norm.hpp>
#include <unordered_map>
#include <string>
#include <Transform.h>
#include <Shader.h>
#include <Renderer.h>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

using namespace glm;

struct Texture;
struct CubeMap;
struct UniformInfo;
enum UniformType;

enum Primitive
{
    CUBE,
    PLANE,
    ICOSPHERE,
    ICOSPHERE_SUB
};

enum Face
{
    TOP_FACE = 0,
    BOTTOM_FACE = 1,
    LEFT_FACE = 2,
    RIGHT_FACE = 3,
    FORWARD_FACE = 4,
    BACK_FACE = 5
};

enum DataDescriptor
{
    Vec3,
    Vec2
};

struct LightingSettings
{
    bool useLight;
    bool useShadows;
    bool pbr;
};

struct MaterialHandle
{
	u32 index;
	u32 gen;

    u32 renderListIndex;
};

struct ModelDataHandle
{
    i32 index;
};

extern LightingSettings useLight;
extern LightingSettings useLightWithShadow;
extern LightingSettings noLight;
extern LightingSettings useLightPBR;

struct Vertex {
    glm::vec3 Position;
    glm::vec3 Normal;
    glm::vec2 TexCoords;
};

class AMesh
{
  public:
    // mesh data
    std::vector<Vertex>       vertices;
    std::vector<unsigned int> indices;
    std::vector<Texture>      textures;

    AMesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices, std::vector<Texture> textures);
    void Draw();
    unsigned int VAO, VBO, EBO;
  private:
    //  render data

    void SetupMesh();
};

class AModel 
{
  public:
    AModel(){};
    AModel(char *path, std::vector<Texture>& diffuse)
    {
      LoadModel(path, diffuse);
    }
    void LoadModel(std::string path, std::vector<Texture>& diffuse);
    void Draw();	
    void Bind();	
    std::vector<AMesh> meshes;
  private:
    std::vector<std::pair<std::string, Texture>> textures_loaded;	// stores all the textures loaded so far, optimization to make sure textures aren't loaded more than once.
    std::string directory;

    void ProcessNode(aiNode *node, const aiScene *scene, std::vector<Texture>& diffuse);
    AMesh ProcessMesh(aiMesh *mesh, const aiScene *scene, std::vector<Texture>& diffuse);
    std::vector<Texture> LoadMaterialTextures(aiMaterial *mat, aiTextureType type, std::string typeName);
};

class ModelData
{
public:
    ModelData() {}
    ModelData(Primitive primitive);
    ModelData(const char* path, unsigned char** textureData, size_t* textureSize);
    ModelData(std::vector<f32>& vertexData, std::vector<u32>& indices);
    void Create(std::vector<f32>& vertexData, std::vector<u32>& indices);
    void Create(std::vector<f32>& vertexData, std::vector<u32>& indices, std::vector<DataDescriptor>& dataLayout);
    void Free();

    std::vector<u32> VAO;
    std::vector<u32> VBO;
    std::vector<u32> EBO;

    std::vector<u32> indiceCounts;
private:
    void SetupBuffers(std::vector<f32>& vertexData, std::vector<u32>& indices, std::vector<DataDescriptor>& dataLayout);
};

class Model
{
public:
    Model() { lightingSettings = {false, false}; }
    Model(ModelDataHandle modelDataHandle, MaterialHandle materialHandle, Transform transform, LightingSettings lightingSettings);
    Model(ModelDataHandle modelDataHandle, MaterialHandle materialHandle, TransformHandle transformHandle, LightingSettings lightingSettings);
    void Draw();
    void Draw(Shader customShader);
    void SetMat4(std::string name, mat4 mat);
    void SetMat3(std::string name, mat3 mat);
    void SetMat2(std::string name, mat2 mat);
    void SetVec4(std::string name, vec4 vec);
    void SetVec3(std::string name, vec3 vec);
    void SetVec2(std::string name, vec2 vec);
    void SetFloat(std::string name, f32 floatVal);
    void SetInt(std::string name, i32 intVal);
    void SetTexture(std::string name, Texture texture);
    void SetCubeMap(std::string name, CubeMap cubeMap);

    inline Transform& GetTransform()
    {
        return transforms.Get(transformHandle);
    }

    //std::unordered_map<std::string, glm::vec3> uniformVec3; 
    //std::unordered_map<std::string, glm::f32> uniformF32; 
    //std::unordered_map<std::string, glm::i32> uniformInt; 
    //std::unordered_map<std::string, glm::i32> uniformTex;
    //Assumes that model renders has specified material properties
    LightingSettings lightingSettings;
    
private:
    friend class Renderer;
    friend class MeshRenderer;

    void CheckUniform(std::string& name, UniformType givenType, bool& hasUniform, bool& hasStaticUniform);
    bool CheckStaticUniform(std::string& name, UniformType expectedType);

    TransformHandle transformHandle;
    ModelDataHandle modelDataHandle;
    MaterialHandle materialHandle;
    //Shader shader;
};


extern glm::vec3 faceVerticePos[6][4]; 
extern glm::vec3 faceNormal[6];
extern glm::vec2 faceUV[4];

void AddFace(std::vector<glm::f32>& vertexData, u32 face, glm::vec3 color);
void AddFace(std::vector<glm::f32>& vertexData, u32 face, glm::vec3 color, glm::vec3 offset);
