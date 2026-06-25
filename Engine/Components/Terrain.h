#pragma once
#include "ComputeShader.h"
#include "Entity.h"
#include "Model.h"
#include <FastNoiseLite.h>
#include <Renderer.h>
#include "Renderer.h"
#include "Resources.h"
#include "Player.h"
#include "glm/fwd.hpp"

enum HeightOperation
{
    ADD = 0,
    SMOOTH = 1
};

enum EditMode 
{
    HEIGHT_MODE,
    OBJECT_PLACEMENT_MODE,
    PAINT_MODE,
    SETTINGS_MODE
};

struct FastEditVariable
{
    f32* variable;
    f32* variableMax;
    f32* variableStep;
};

struct FastEditPage
{
    i32 index;
    std::vector<FastEditVariable> fastEditVariables;
};

class Terrain : public Component 
{
public:
  Terrain(Player* player);
  void Update() override;
  void PostRenderUpdate() override;
private:
  void DrawModeButton(const char* buttonName, const char* textureName, EditMode mode, const char* tooltip, bool last = false);
  void DrawLayerButton(const char* buttonName, vec4 blendData, bool last = false);
  void DrawHeightMode();
  void DrawObjectPlacementMode();
  void DrawPaintMode();
  void DrawSettingsMode();
  void GenerateMesh(bool initialised = false);
  void AdditiveFillHeightMap(std::vector<float>& data, float x, float y);
  void AdditiveFillColor(std::vector<float>& data, float x, float y);
  void FreeMesh();
  void DrawSlider(const char* label, FastEditVariable& fev, FastEditPage& fep, const char *tooltip);
 
  Player* player; //should be user really

  EditMode editMode;
  Shader positionPassShader;
  Shader texFillSetShader;
  Shader texCopyShader;
  Shader shadowMapShader;
  ComputeShader heightOpComputeShader;
  ComputeShader blendOpComputeShader;
  u32 positionPassFBO;
  u32 texFillSetPassFBO;
  u32 positionPassDepthRBO;
  u32 shadowMapPassFBO;

  ModelDataHandle terrainDataHandle;
  ModelDataHandle quadDataHandle;
  ModelHandle terrainModelH;
  Texture positionTexture;
  Texture heightMapTextureA;
  Texture heightMapTextureB;
  Texture heightMapTexture;
  Texture blendMapTextureA;
  Texture blendMapTextureB;
  Texture blendMapTexture;
  Texture layerTexture1;
  Texture layerTexture2;
  Texture layerTexture3;
  Texture layerTexture4;
  Texture whiteNoise;
  Texture shadowMap;
  CPUTexture albedo;
  CPUTexture heightMap;

  //Small explanation is needed here. 
  //While strength and density is a percentage. Brush size is not.
  f32 heightModeBrushSize;
  f32 heightModeStrength;
  HeightOperation heightOperation;
  f32 heightModeBrushSizeMax;
  f32 heightModeStrengthValueMax; 
  f32 heightModeBrushSizeStep;
  f32 heightModeStrengthStep; 
  bool heightModeInverse;
  i32 heightModeCooldownT;
  i32 heightModeCooldown;

  ModelHandle treeHandle;
  std::vector<Texture> treeDiffuseMaps;
  Shader objectShader;
  AModel tree;
  f32 objectPlacementModeBrushSize;
  f32 objectPlacementModeStrength;
  f32 objectPlacementModeBrushSizeMax; 
  f32 objectPlacementModeStrengthValueMax; 
  f32 objectPlacementModeBrushSizeStep; 
  f32 objectPlacementModeStrengthStep; 
  f32 objectPlacementObjectSize; 
  bool objectPlacementModeInverse;
  i32 objectPlacementModeCooldownT;
  i32 objectPlacementModeCooldown;

  vec4 blendLayer;
  f32 paintModeBrushSize;
  f32 paintModeStrength;
  CPUTexture currentPaintTex;
  f32 paintModeBrushSizeMax;
  f32 paintModeStrengthValueMax;
  f32 paintModeBrushSizeStep;
  f32 paintModeStrengthStep;
  i32 paintModeCooldownT;
  i32 paintModeCooldown;

  i32 vertexCount;
  i32 blendMapResolution;
  f32 planeSize;
  f32 maxHeight;
  f32 minHeight;
  f32 tileSize;
  f32 tilingFrequency;
  f32 tilingVariation;
  f32 flyingSpeed;
  f32 fastFlyingSpeed;
  f32 cameraSpeed;

  bool firstClick;
  f32 lightOrthoSize;
  mat4 lightProjection;
  mat4 lightSpaceMatrix;
  vec3 lightOffset;
  vec3 lightTarget;

  i32 shadowResolution;
  f32 bias;
  bool firstMove;
  ivec2 prevMousePos;
  std::vector<FastEditPage> fastEditPages;
  i32 subMenuIndex;
};
