#pragma once
#include <Camera.h>
#include <DataStructures.h>
#include <Model.h>
#include <ComputeShader.h>
#include <Resources.h>
#include <Timer.h>
#include <Window.h>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <imgui_impl_sdl3.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>


#include <string>
#include <unordered_map>
#include <vector>
#define MAX_POINT_LIGHTS 128

using namespace glm;

class Model;
class ModelData;
struct LightingSettings;
struct MaterialHandle;
struct ModelDataHandle;

struct DirectionalLight {
  glm::vec3 ambient;
  glm::vec3 diffuse;
  glm::vec3 specular;
  glm::vec3 dir;
};

struct PointLight {
  glm::vec3 position;
  glm::vec3 color;
  f32 intensity;
};

struct PointLightHandle {
  u32 index;
};

struct ModelHandle {
  u32 index;
  u32 gen;

  u32 renderListIndex;
};

struct Material {
  vec3 ambient;
  vec3 diffuse;
  vec3 specular;
  vec3 emmision;
  float shininess;
};

struct MaterialPBR {
  glm::vec3 albedo;
  f32 metallic;
  f32 roughness;
  f32 ao;
};

struct TextureInfo {
  u32 channelCount;
  GLenum internalFormat; // number of color components in texture
  GLenum format;
  GLenum colorInputDataType;
  GLenum colorDataType;
  GLenum wrapS;
  GLenum wrapT;
  GLenum minFilter;
  GLenum magFiler;
  bool generateMipMaps;
};

struct Texture {
  u32 id;
  u32 order;
  i32 width;
  i32 height;

  TextureInfo info;
};

struct CPUTexture {
  u32 id;
  u32 order;
  i32 width;
  i32 height;
  TextureInfo info;
  std::vector<float> data;

  void SetPixel(i32 x, i32 y, ivec4 color);
};

struct CubeMap {
  u32 id;
  u32 order;
};

extern std::string uniformTypeString[11];

enum UniformType {
  V_MAT4 = 0,
  V_MAT3 = 1,
  V_MAT2 = 2,
  V_VEC4 = 3,
  V_VEC3 = 4,
  V_VEC2 = 5,
  V_FLOAT = 6,
  V_INT = 7,
  V_TEXTURE = 8,
  V_CUBEMAP = 9,
  V_STRUCT = 10
};

struct UniformHandle {
  u32 index;
  u32 gen;
};

struct UniformInfo {
  std::string name;
  UniformType type;
  i32 id;
};

struct RenderList {
  Shader shader;
  std::unordered_map<std::string, i32> uniformsOffsets;
  // Info about each uniform
  std::vector<UniformInfo> uniforms;
  // User defined uniform globals | Globals for each object of this shader
  // program
  std::unordered_map<std::string, UniformInfo> uniformsStaticInfo;
  std::unordered_map<std::string, UniformHandle> uniformsStatic;
  // Material (set of uniforms for a given shader)
  // MH:0                           MH:1                            MH:2
  // |vec3 - vec3 - int - float| -> |vec3 - vec3 - int - float | -> |vec3 - vec3
  // - int - float | Actual layout |vec3 - vec3 - int - float - vec3 - vec3 -
  // int - float - vec3 - vec3 - int - float|
  ArrayPool<UniformHandle, MaterialHandle> materials;
  Pool<Model, ModelHandle> models;

  friend class Pool<Model, ModelHandle>;
};

enum ResizeMode 
{
    ONE_TO_ONE,
    AVERAGE_LINEAR
};

class Renderer {
public:
  void Init(Camera *camera);
  void SetupImguiFrame();
  void EndImguiFrame();

  ModelHandle CreateModel(ModelDataHandle model, std::string shaderName,
                          Transform transform,
                          LightingSettings lightingSettings);
  ModelHandle CreateModel(std::string modelName, std::string shaderName,
                          Transform transform,
                          LightingSettings lightingSettings);
  ModelHandle CreateModel(std::string modelName, std::string shaderName,
                          LightingSettings lightingSettings);
  ModelHandle CreateModel(std::string modelName, std::string shaderName,
                          Transform transform, MaterialHandle materialHandle,
                          LightingSettings lightingSettings);
  ModelHandle CreateModel(std::string modelName, std::string shaderName,
                          MaterialHandle materialHandle,
                          LightingSettings lightingSettings);
  MaterialHandle CreateMaterial(std::string shaderName);
  void RemoveModel(ModelHandle modelHandle);
  Model &GetModel(ModelHandle modelHandle);
  bool HasModel(ModelHandle modelHandle);
  void Draw();
  
  u32 CreateFBO();

  UniformHandle AddMat4(mat4 mat) { return mat4Uniforms.Append(mat); }
  UniformHandle AddMat3(mat3 mat) { return mat3Uniforms.Append(mat); }
  UniformHandle AddMat2(mat2 mat) { return mat2Uniforms.Append(mat); }
  UniformHandle AddVec4(vec4 v) { return vec4Uniforms.Append(v); }
  UniformHandle AddVec3(vec3 v) { return vec3Uniforms.Append(v); }
  UniformHandle AddVec2(vec2 v) { return vec2Uniforms.Append(v); }
  UniformHandle AddFloat(f32 floatVal) {
    return floatUniforms.Append(floatVal);
  }
  UniformHandle AddInt(i32 intVal) { return intUniforms.Append(intVal); }
  UniformHandle AddTexture(Texture texture) {
    return textureUniforms.Append(texture);
  }
  UniformHandle AddCubeMap(CubeMap cubeMap) {
    return cubeMapUniforms.Append(cubeMap);
  }
  Texture CreateTexture(i32 width, i32 height, vec4 color, TextureInfo info, u32 order = 0);
  CPUTexture CreateCPUTexture(i32 width, i32 height, i32 patternSize, vec4 color1, vec4 color2, TextureInfo info, u32 order = 0);
  CPUTexture CreateCPUTexture(i32 width, i32 height, vec4 color, TextureInfo info, u32 order = 0);
  CPUTexture CreateCPUTexture(i32 width, i32 height, const float* data, TextureInfo info, i32 order = 0);
  void UpdateCPUTexture(const CPUTexture& cpuTexture, GLenum texType = GL_RGBA, GLenum dataType = GL_FLOAT);
  void ResizeTexture(CPUTexture& cpuTexture, i32 width, i32 height, ResizeMode resizeMode);
  void SetMat4(ModelHandle modelHandle, mat4 mat);
  void SetMat3(ModelHandle modelHandle, mat3 mat);
  void SetMat2(ModelHandle modelHandle, mat2 mat);
  void SetVec4(ModelHandle modelHandle, vec4 mat);
  void SetVec3(ModelHandle modelHandle, vec3 mat);
  void SetVec2(ModelHandle modelHandle, vec2 mat);
  void SetFloat(ModelHandle modelHandle, f32 floatVal);
  void SetInt(ModelHandle modelHandle, i32 intVal);
  void SetTexture(ModelHandle modelHandle, Texture texture);
  void SetCubeMap(ModelHandle modelHandle, CubeMap cubeMap);

  void SetMaterial(std::string materialName, ModelHandle modelHandle);
  void SetMaterial(std::string materialName, Model &modelRender);
  void SetMaterial(Material material, ModelHandle modelHandle);
  void SetMaterial(Material material, Model &modelRender);

  void SetMaterialPBR(std::string materialName, ModelHandle modelHandle);
  void SetMaterialPBR(std::string materialName, Model &modelRender);

  void AddPointLight(PointLight pointLight, PointLightHandle *pointLightHandle);
  void UpdatePointLight(PointLight pointLight,
                        PointLightHandle pointLightHandle);

  u32 HDRToCubeMap(u32 hdrTexture, i32 width, i32 height);
  u32 HDRToCubeMapIrradiance(u32 cubeMapID, i32 width, i32 height);

  // std::unordered_map<std::string, Model> models;

private:
  friend class Model;
  friend class Resources;
  void InitUBOs();
  void InitShadow();
  void InitImgui();
  void SetShadow(Shader shader);
  void SetUBOs();

  u32 captureFBO, captureRBO;
  Shader equirectToCubeMapShader;
  Shader equirectToIrradianceShader;

  Shader shadowDepthShader;
  Shader skyboxShader;

  glm::vec3 lightPos;

  float constant;
  float linear;
  float quadratic;

  CubeMap skyboxCubeMap;
  CubeMap irradianceCubeMap;
  // This causesLinkerErrors
  // Model skyboxModel;
  ModelHandle skyboxModelHandle;
  Pool<Model, ModelHandle> models;

  // string being the shaders name
  // std::unordered_map<std::string, RenderList> renderLists;
  std::vector<RenderList> renderLists;
  std::unordered_map<std::string, i32> renderListOrder;

  PointLight pointLights[MAX_POINT_LIGHTS];
  u32 lightCount;
  // Needed for when we are removing lights so that we can update the handles
  // accordingly. Can't use a pool cause we would have more loop iterations in
  // shaders
  std::vector<PointLightHandle *> pointLightHandles;

  Pool<glm::mat4, UniformHandle> mat4Uniforms;
  Pool<glm::mat3, UniformHandle> mat3Uniforms;
  Pool<glm::mat2, UniformHandle> mat2Uniforms;
  Pool<glm::vec4, UniformHandle> vec4Uniforms;
  Pool<glm::vec3, UniformHandle> vec3Uniforms;
  Pool<glm::vec2, UniformHandle> vec2Uniforms;
  Pool<f32, UniformHandle> floatUniforms;
  Pool<i32, UniformHandle> intUniforms;
  Pool<Texture, UniformHandle> textureUniforms;
  Pool<CubeMap, UniformHandle> cubeMapUniforms;

  glm::mat4 perspectiveProjection;
  glm::mat4 lightSpaceMatrix;

  const u32 SHADOW_WIDTH = 1024;
  const u32 SHADOW_HEIGHT = 1024;

  u32 depthMapFBO;
  u32 depthMap;
  Camera *camera;

  u32 uboProjectionView;
  u32 uboPointLights;
};

extern Renderer renderer;
