#include "Terrain.h"
#include "Camera.h"
#include "ComputeShader.h"
#include "Input.h"
#include "Model.h"
#include "Player.h"
#include "Renderer.h"
#include "Resources.h"
#include "SDL3/SDL_keycode.h"
#include "Shader.h"
#include "Transform.h"
#include "Window.h"
#include "glm/common.hpp"
#include "glm/ext/matrix_transform.hpp"
#include "glm/geometric.hpp"
#include "glm/gtc/type_ptr.hpp"
#include "imgui.h"
#include <cstddef>
#include <string>
#include <utility>
#include <random>
#include <algorithm>
#include "glm/fwd.hpp"

//TODO():
//--Fix off by one error. Setting height on edges is wierd. Made it clamp to border because 
//previously it was affecting parallel edges.
//--Upscaling/Downscaling could maybe use some work, even if scaling to the same vertex count it 
//produces the same result, however maybe that should be expected. Read about it.

const char* heightOperations[] = 
{
    "Add/Subtract",
    "Smooth"
};

const i32 keycodes[9] = {
  SDLK_1,
  SDLK_2,
  SDLK_3,
  SDLK_4,
  SDLK_5,
  SDLK_6,
  SDLK_7,
  SDLK_8,
  SDLK_9
};

const char* numberTexts[9] = {
  "1",
  "2",
  "3",
  "4",
  "5",
  "6",
  "7",
  "8",
  "9"
};

i32 sliderIndex = 0;
i32 modeIndex = 0;

//Consider adding more to reduce the size
TextureInfo heightTexInfo = {
    1,
    GL_R32F,
    GL_RED,
    GL_FLOAT,
    GL_FLOAT,
    GL_CLAMP_TO_BORDER, 
    GL_CLAMP_TO_BORDER, 
    GL_NEAREST,
    GL_NEAREST,
    false
};

TextureInfo blendMapTextureInfo = {
    4,
    GL_RGBA32F,
    GL_RGBA,
    GL_FLOAT,
    GL_FLOAT,
    GL_REPEAT, 
    GL_REPEAT, 
    GL_LINEAR,
    GL_LINEAR,
    false
    //GL_LINEAR,
    //GL_LINEAR
};

TextureInfo albedoTexInfo2 = {
    3,
    GL_RGB32F,
    GL_RGB,
    GL_FLOAT,
    GL_FLOAT,
    GL_REPEAT, 
    GL_REPEAT, 
    GL_LINEAR_MIPMAP_LINEAR,
    GL_LINEAR,
    true
};

TextureInfo shadowMapTexInfo = {
    1,
    GL_DEPTH_COMPONENT,//GL_R32F,
    GL_DEPTH_COMPONENT,//GL_RED,
    GL_FLOAT,
    GL_FLOAT,
    GL_CLAMP_TO_BORDER, 
    GL_CLAMP_TO_BORDER, 
    GL_LINEAR,
    GL_LINEAR,
    false
};

u32 grassInstanceVBO;
std::vector<mat4> grassInstances;

ImGuiStyle style;

// Generates N points uniformly inside a circle centered in a rectangle
std::vector<glm::vec3> GenerateGrassPointsInCircle(
    int count,
    const glm::vec2& rectMin,
    const glm::vec2& rectMax,
    const glm::vec2& circleCenter,
    float radius)
{
    std::vector<glm::vec3> points;
    points.reserve(count);

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dist01(0.0f, 1.0f);
    std::uniform_real_distribution<float> distAngle(0.0f, 6.2831853f);

    for (int i = 0; i < count; i++)
    {
        float u = dist01(gen);
        float v = dist01(gen);

        // uniform disk sampling
        float r = radius * std::sqrt(u);
        float theta = 2.0f * 3.14159265f * v;

        float x = circleCenter.x + r * std::cos(theta);
        float z = circleCenter.y + r * std::sin(theta);

        // optional: clamp to rectangle bounds
        if (x < rectMin.x || x > rectMax.x ||
            z < rectMin.y || z > rectMax.y)
        {
            continue; // skip points outside rectangle
        }

        points.emplace_back(x, 0.0f, z);
    }

    return points;
}

Terrain::Terrain(Player* player)
{
    this->player = player;
    editMode = HEIGHT_MODE;

    heightModeBrushSize = 2;
    heightModeStrength = 0.5;
    heightOperation = HeightOperation::ADD;
    heightModeBrushSizeMax = 10;
    heightModeStrengthValueMax = 0.04;
    heightModeBrushSizeStep = 0.2;
    heightModeStrengthStep = 0.05;
    heightModeInverse = false;
    heightModeCooldownT = 0;
    heightModeCooldown = 100;

    FastEditVariable heightModeBrushSizeFEV = {&heightModeBrushSize, &heightModeBrushSizeMax, &heightModeBrushSizeStep};
    FastEditVariable heightModeStrengthFEV = {&heightModeStrength, nullptr, &heightModeStrengthStep};
   
    objectShader = resources.shaders["basic_tex"];
    tree.LoadModel("Models/grass.glb", treeDiffuseMaps);
    //std::cout<<"DIFFUSE MAP COUNT: "<<treeDiffuseMaps.size()<<std::endl;
    
    glBindVertexArray(tree.meshes[0].VAO);
    glGenBuffers(1, &grassInstanceVBO);
    glBindBuffer(GL_ARRAY_BUFFER, grassInstanceVBO);
    glBufferData(GL_ARRAY_BUFFER,
                 grassInstances.size() * sizeof(glm::mat4),
                 grassInstances.data(),
                 GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)0);
    glVertexAttribDivisor(3, 1);

    std::size_t vec4Size = sizeof(glm::vec4);

    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)(vec4Size));
    glVertexAttribDivisor(4, 1);

    glEnableVertexAttribArray(5);
    glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)(2 * vec4Size));
    glVertexAttribDivisor(5, 1);

    glEnableVertexAttribArray(6);
    glVertexAttribPointer(6, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4), (void*)(3 * vec4Size));
    glVertexAttribDivisor(6, 1);

    glBindVertexArray(0);

    objectPlacementModeBrushSize = 2;
    objectPlacementModeStrength = 0.5;
    objectPlacementModeBrushSizeMax = 20;
    objectPlacementModeStrengthValueMax = 25;
    objectPlacementModeBrushSizeStep = 0.2;
    objectPlacementModeStrengthStep = 0.05;
    objectPlacementObjectSize = 0.25;
    objectPlacementModeInverse = false;
    objectPlacementModeCooldownT = 0;
    objectPlacementModeCooldown = 100;

    FastEditVariable objectPlacementBrushSizeFEV = {&objectPlacementModeBrushSize, &objectPlacementModeBrushSizeMax, &objectPlacementModeBrushSizeStep};
    FastEditVariable objectPlacementStrengthFEV = {&objectPlacementModeStrength, nullptr, &objectPlacementModeStrengthStep};

    paintModeBrushSize = 2;
    paintModeStrength = 0.5;
    paintModeBrushSizeMax = 10;
    paintModeStrengthValueMax = 0.1;
    paintModeBrushSizeStep = 0.2;
    paintModeStrengthStep= 0.05;
    paintModeCooldownT = 0;
    paintModeCooldown = 100;

    FastEditVariable paintModeBrushSizeFEV = {&paintModeBrushSize, &paintModeBrushSizeMax, &paintModeBrushSizeStep};
    FastEditVariable paintModeStrengthFEV = {&paintModeStrength, nullptr, &paintModeStrengthStep};
 
    vertexCount = 100;
    planeSize = 10;
    maxHeight = 10;
    minHeight = 0;
    blendMapResolution = vertexCount;//1000; 
    tileSize = 1;
    tilingFrequency = 10;
    tilingVariation = 2;
    firstClick = true;
    firstMove = true;
    subMenuIndex = 0;
  
    FastEditPage heightModeFEP = {0, {heightModeBrushSizeFEV, heightModeStrengthFEV}};
    FastEditPage objectPlacementModeFEP = {0, {objectPlacementBrushSizeFEV, objectPlacementStrengthFEV}};
    FastEditPage paintModeFEP = {4, {paintModeBrushSizeFEV, paintModeStrengthFEV}};
    fastEditPages.push_back(heightModeFEP);
    fastEditPages.push_back(objectPlacementModeFEP);
    fastEditPages.push_back(paintModeFEP);

    std::vector<f32> vertexData;
    std::vector<u32> indices;
    vertexData.push_back(-1);
    vertexData.push_back(-1);
    vertexData.push_back(0);
    vertexData.push_back(0);
 
    vertexData.push_back(1);
    vertexData.push_back(-1);
    vertexData.push_back(1);
    vertexData.push_back(0);
 
    vertexData.push_back(1);
    vertexData.push_back(1);
    vertexData.push_back(1);
    vertexData.push_back(1);

    vertexData.push_back(-1);
    vertexData.push_back(1);
    vertexData.push_back(0);
    vertexData.push_back(1);

    indices.push_back(0);
    indices.push_back(1);
    indices.push_back(2);

    indices.push_back(2);
    indices.push_back(3);
    indices.push_back(0);
    
    shadowResolution = 2048;
    lightOrthoSize = 10.0;
    f32 near_plane = 1.0f, far_plane = 100.0f;
    lightProjection = glm::ortho(-lightOrthoSize, lightOrthoSize, -lightOrthoSize, lightOrthoSize, near_plane, far_plane);  
    blendLayer = vec4(1.0f, 0.0f, 0.0f, 0.0f);

    heightOpComputeShader.load("ComputeShaders/height_op_cs.glsl");
    blendOpComputeShader.load("ComputeShaders/blend_op_cs.glsl");

    ModelData modelData;
    std::vector<DataDescriptor> dataLayout {Vec2, Vec2};
    modelData.Create(vertexData, indices, dataLayout);
    resources.AddModelData(modelData, "Quad");
    quadDataHandle = resources.GetModelDataHandle("Quad");
    texFillSetShader = resources.shaders["tex_fill_set"];
    texCopyShader = resources.shaders["tex_copy"];
    positionPassShader = resources.shaders["terrain_position_pass"];
    shadowMapShader = resources.shaders["terrain_depth"];
    
	  //i32 width, height, nrChannels;
	  //stbi_set_flip_vertically_on_load(true);
	  //float* data = stbi_loadf("Textures/grass.png", &width, &height, &nrChannels, 0);
    //std::cout<<"nrChannels: "<<nrChannels<<std::endl;

    //incrementing nrChannels by 1, PARAMETRIZE THIS SHIT!
    //currentPaintTex = renderer.CreateCPUTexture(width, height, data, albedoTexInfo2);
    GenerateMesh(false); 
    terrainModelH = renderer.CreateModel("TerrainMesh", "terrain", Transform(vec3(0), vec3(0), vec3(1)), {false, false ,false});
    Model& terrainModel = renderer.GetModel(terrainModelH);
    terrainModel.SetMat4("model", terrainModel.GetTransform().GetModelMatrix());
    
    positionTexture = renderer.CreateTexture(window.SCR_WIDTH, window.SCR_HEIGHT, vec4(0.0f), blendMapTextureInfo, 0);
    heightMapTextureA = renderer.CreateTexture(vertexCount, vertexCount, vec4(0.0f), heightTexInfo, 0);
    heightMapTextureB = renderer.CreateTexture(vertexCount, vertexCount, vec4(0.0f), heightTexInfo, 0);
    heightMapTexture = heightMapTextureB;
    blendMapTextureA = renderer.CreateTexture(blendMapResolution, blendMapResolution, vec4(1.0f, 0.0f, 0.0f, 0.0f), blendMapTextureInfo, 2);
    blendMapTextureB = renderer.CreateTexture(blendMapResolution, blendMapResolution, vec4(1.0f, 0.0f, 0.0f, 0.0f), blendMapTextureInfo, 2);
    blendMapTexture = blendMapTextureB;
    //shadowMap = renderer.CreateTexture(window.SCR_WIDTH, window.SCR_HEIGHT, vec4(0.0f), shadowMapTexInfo, 1);
    shadowMap = renderer.CreateTexture(shadowResolution, shadowResolution, vec4(0.0f), shadowMapTexInfo, 1);
    layerTexture1 = resources.textures["Layer1"];
    layerTexture2 = resources.textures["Layer2"];
    layerTexture3 = resources.textures["Layer3"];
    layerTexture4 = resources.textures["Layer4"];
    layerTexture1.order = 4;
    layerTexture2.order = 5;
    layerTexture3.order = 6;
    layerTexture4.order = 7;

    //lightOffset = vec3(planeSize*2, maxHeight, -planeSize);
    //lightTarget = vec3(0.0f, 0.0f, planeSize);
    
    lightOffset = vec3(planeSize, planeSize, 0);
    lightTarget = vec3(0.0f, 0.0f, planeSize);
    bias = 0.005;

    //PARAMETRIZE THE RENDERER FUNCTION
    heightMap = renderer.CreateCPUTexture(vertexCount, vertexCount, vec4(0.0f),heightTexInfo, 0);
    albedo = renderer.CreateCPUTexture(blendMapResolution, blendMapResolution, 50, vec4(0.2f), vec4(0.5f), blendMapTextureInfo, 1);
    whiteNoise = resources.textures["WhiteNoise"];
    whiteNoise.order = 3;
    glGenRenderbuffers(1, &positionPassDepthRBO);
    glBindRenderbuffer(GL_RENDERBUFFER, positionPassDepthRBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, window.SCR_WIDTH, window.SCR_HEIGHT);

    glGenFramebuffers(1, &positionPassFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, positionPassFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, positionTexture.id, 0);  
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, positionPassDepthRBO);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) std::cout << "FBO not complete!" << std::endl;

    glGenFramebuffers(1, &shadowMapPassFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapPassFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowMap.id, 0);  
    //glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, shadowMap.id, 0);  
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) std::cout << "FBO not complete!" << std::endl;
    /*
    glGenFramebuffers(1, &texFillSetPassFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, texFillSetPassFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, heightMapTexture.id, 0);  
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) std::cout << "FBO not complete!" << std::endl;

    glGenFramebuffers(1, &intermediatePassFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, intermediatePassFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, intermediateTexture.id, 0);  
    glBindFramebuffer(GL_FRAMEBUFFER, 0);


    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) std::cout << "FBO not complete!" << std::endl;
    //glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, positionPassFBO);
    */ 

}

void Terrain::Update() 
{
    style = ImGui::GetStyle();
    sliderIndex = 0;
    modeIndex = 0;

    f32 near_plane = 1.0f, far_plane = 20.0f;
    lightProjection = glm::ortho(-lightOrthoSize, lightOrthoSize, -lightOrthoSize, lightOrthoSize, near_plane, far_plane);  

    Model& terrainModel = renderer.GetModel(terrainModelH);
    terrainModel.SetVec3("selectionColor", vec3(0.25, 0.25, 0.25));
    terrainModel.SetVec3("selectionCircleColor", vec3(0.85, 0.85, 0.85));
    terrainModel.SetMat4("model", terrainModel.GetTransform().GetModelMatrix());
    terrainModel.SetInt("heightPreview", 0);
    terrainModel.SetInt("colorPreview", 0);
    terrainModel.SetFloat("selectionCircleStrokeMin", 0.08);
    terrainModel.SetFloat("selectionCircleStrokeMax", 0.09);

    Texture heightMapCasted;
    heightMapCasted.id = heightMap.id;
    heightMapCasted.order = heightMap.order;
    heightMapCasted.width = heightMap.width;
    heightMapCasted.height = heightMap.height;

    Texture albedoCasted;
    albedoCasted.id = albedo.id;
    albedoCasted.order = albedo.order;
    albedoCasted.width = albedo.width;
    albedoCasted.height = albedo.height;

    glBindFramebuffer(GL_FRAMEBUFFER, positionPassFBO);
    glEnable(GL_DEPTH_TEST);
    //glReadBuffer(GL_COLOR_ATTACHMENT0);
    //glViewport(0, 0, window.SCR_WIDTH, window.SCR_HEIGHT); // don't forget to configure the viewport to the capture dimensions.
    glClearColor(0.0, 0.0, 0.0, 0.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    positionPassShader.use();
    positionPassShader.setMat4("model", terrainModel.GetTransform().GetModelMatrix());
    positionPassShader.setFloat("maxHeight", maxHeight);
    glActiveTexture(GL_TEXTURE0);
    //glBindTexture(GL_TEXTURE_2D, heightMapCasted.id);
    glBindTexture(GL_TEXTURE_2D, heightMapTexture.id); 

    terrainModel.Draw();
    float point[4];
    bool terrainHit = false;
    glReadPixels(input.mouseXPos, window.SCR_HEIGHT - input.mouseYPos, 1, 1, GL_RGBA, GL_FLOAT, &point);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    vec3 playerPos = transforms.Get(player->transformH).position;
    /*
    if(input.KeyPressed(SDLK_4))
    {
        lightOffset = playerPos;
        //lightTarget = playerPos + player->camera->Front;
    }
    */
    mat4 lightView = lookAt(lightOffset, lightTarget, vec3(0.0f, 1.0f, 0.0f));
    lightSpaceMatrix = lightProjection * lightView;
    //lightSpaceMatrix = lightProjection * player->camera->GetViewMatrix();

    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapPassFBO);
    glEnable(GL_DEPTH_TEST);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glViewport(0, 0, shadowResolution, shadowResolution); 
    //glCullFace(GL_FRONT);
    shadowMapShader.use();
    shadowMapShader.setMat4("model", terrainModel.GetTransform().GetModelMatrix());
    shadowMapShader.setVec3("lightPos", lightOffset);
    shadowMapShader.setMat4("lightSpaceMatrix", lightSpaceMatrix);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, heightMapTexture.id);
    terrainModel.Draw();
    //glCullFace(GL_BACK);
    glViewport(0, 0, window.SCR_WIDTH, window.SCR_HEIGHT); 
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    if(input.MousePressed(1))
    {
        if(firstMove) 
        {
            prevMousePos.x = input.mouseXPos;
            prevMousePos.y = input.mouseYPos;
            firstMove = false;
        }
        player->camera->ProcessMouseMovement((float)input.mouseX, (float)-input.mouseY);
        window.SetCursorVisible(false);
        window.SetCursorPosition(prevMousePos.x, prevMousePos.y);
    }
    else
    {
        firstMove = true;
        window.SetCursorVisible(true);
    }

    if(point[0] != 0 && point[2] != 0 && !input.MousePressed(1)) terrainHit = true;
    else
    {
        point[0]= 999999;
        point[1]= 999999;
        point[2]= 999999;
        point[3]= 999999;
    }
    //consider adding a uniform to differenatie chunks, the chunks id would get written into the framebuffer 
    //glReadPixels(input.mouseXPos, input.mouseYPos, 1, 1, GL_RGBA, GL_FLOAT, &pixel);
    //std::cout<< "R: "<< point[0] << " G: " << point[1] << " B: " << point[2] << std::endl;
    //std::cout<< "MX: "<< input.mouseXPos << " MY: " << input.mouseYPos << std::endl;

    if(input.KeyPressedOnce(SDLK_E) || input.KeyPressedOnce(SDLK_Q))
    {
        subMenuIndex++;

        if(subMenuIndex > 1) subMenuIndex = 0;
    }


    ImGui::Begin("Terrain Editor");
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4, 4));

    //ImGuiStyle& style = ImGui::GetStyle();
    //style.Colors[ImGuiCol_WindowBg] = ImVec4(0.1f, 0.05f, 0.0f, 0.8f);
    style.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.2f, 0.05f, 0.0f, 1.0f);

    //ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.7f, 0.4f, 0.1f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, style.Colors[ImGuiCol_ButtonHovered]);
    DrawModeButton("Height Mode", "HeightModeIcon", HEIGHT_MODE, "Height edit mode.");
    DrawModeButton("Object Placement Mode", "ObjectPlacementModeIcon", OBJECT_PLACEMENT_MODE, "Object placement mode.");
    DrawModeButton("Paint Mode", "PaintModeIcon", PAINT_MODE, "Paint mode.");
    DrawModeButton("Settings Mode", "SettingsModeIcon", SETTINGS_MODE, "Settings mode.", true);
    ImGui::PopStyleColor();
  
    /*
    ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.9f, 0.6f, 0.2f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(0.7f, 0.4f, 0.1f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0.35f, 0.15f, 0.05f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.35f, 0.15f, 0.05f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(0.2f, 0.1f, 0.0f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.35f, 0.15f, 0.05f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, ImVec4(0.7f, 0.4f, 0.1f, 1.0f));
    */

    if(input.KeyPressed(SDLK_LCTRL))
    {
        if(input.KeyPressed(SDLK_1)) editMode = HEIGHT_MODE;
        if(input.KeyPressed(SDLK_2)) editMode = OBJECT_PLACEMENT_MODE;
        if(input.KeyPressed(SDLK_3)) editMode = PAINT_MODE;
        if(input.KeyPressed(SDLK_4)) editMode = SETTINGS_MODE;
    }

    heightModeCooldownT += timer.deltaTime;
    objectPlacementModeCooldownT += timer.deltaTime;
    paintModeCooldownT += timer.deltaTime;

    terrainModel.SetVec3("point", vec3(point[0], point[1], point[2]));
    ImGui::Dummy(ImVec2(0, 10));
    
    if(editMode == HEIGHT_MODE) 
    {
        DrawHeightMode();
        f32 heightDir = heightModeInverse ? -1.0f : 1.0f;
        terrainModel.SetFloat("size", heightModeBrushSize);
        terrainModel.SetFloat("strength", heightModeStrength * heightModeStrengthValueMax * heightDir);
        terrainModel.SetInt("heightPreview", 1);

        //Techniclaly maybe we should like approve 0 but not anything < 0 you know
        //GPU side like this should work but I'm missing something
        if(input.MousePressed(0) 
            && ((input.mouseX != 0 && input.mouseY != 0) || firstClick) 
            && terrainHit 
            && heightModeCooldownT > heightModeCooldown)
        {
            heightModeCooldownT = 0;
            std::swap(heightMapTextureA, heightMapTextureB);
            firstClick = false;
            heightOpComputeShader.use();
            heightOpComputeShader.setVec2("point", vec2(point[0], point[2]));
            heightOpComputeShader.setVec2("maxHeight", vec2(minHeight, maxHeight));
            heightOpComputeShader.setFloat("worldSize", planeSize);
            heightOpComputeShader.setFloat("brushSize", heightModeBrushSize);
            heightOpComputeShader.setFloat("strength", heightModeStrength * heightModeStrengthValueMax * heightDir);
            heightOpComputeShader.setInt("heightOperation", heightOperation);
	          glBindImageTexture(0, heightMapTextureA.id, 0, GL_FALSE, 0, GL_READ_ONLY, heightTexInfo.internalFormat);
	          glBindImageTexture(1, heightMapTextureB.id, 0, GL_FALSE, 0, GL_WRITE_ONLY, heightTexInfo.internalFormat);
            GLuint groups = (vertexCount + 16 - 1) / 16;
		        glDispatchCompute(groups, groups, 1);
		        glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
            heightMapTexture = heightMapTextureB;

            std::vector<float> data(vertexCount * vertexCount);

            glBindTexture(GL_TEXTURE_2D, heightMapTexture.id);
            glGetTexImage(GL_TEXTURE_2D, 0, GL_RED, GL_FLOAT, data.data());

            for(i32 i = 0; i < grassInstances.size(); i++)
            {
                vec3 point = vec3(grassInstances[i][3]);

                float u = point.x / planeSize;
                float v = point.z / planeSize;

                u = glm::clamp(u, 0.0f, 1.0f);
                v = glm::clamp(v, 0.0f, 1.0f);

                int x = (int)(u * (vertexCount - 1));
                int y = (int)(v * (vertexCount - 1));

                int index = y * vertexCount + x;

                point.y = data[index];


                float hL = data[max(x - 1, 0) + y * vertexCount];
                float hR = data[std::min(x + 1, vertexCount - 1) + y * vertexCount];
                float hD = data[x + max(y - 1, 0) * vertexCount];
                float hU = data[x + std::min(y + 1, vertexCount - 1) * vertexCount];

                glm::vec3 normal(
                    hL - hR,
                    2.0f,        // exaggerates "up"
                    hD - hU
                    );

                normal = glm::normalize(normal);
                glm::vec3 up = glm::vec3(0, 1, 0);

                glm::quat q = glm::rotation(up, normal);
                glm::vec3 euler = glm::eulerAngles(q);
                Transform transform = Transform(point, euler, vec3(objectPlacementObjectSize));
                grassInstances[i] = transform.GetModelMatrix();
            }

            glBindBuffer(GL_ARRAY_BUFFER, grassInstanceVBO);

            glBufferData(GL_ARRAY_BUFFER,
                grassInstances.size() * sizeof(glm::mat4),
                grassInstances.data(),
                GL_DYNAMIC_DRAW);
        }
        else if(!input.MousePressed(0)) firstClick = true; 
        //could be maybe more readable if it was like MousePressedUp or smth like that  but its fine
    }
    if(editMode == OBJECT_PLACEMENT_MODE)
    {
        if(input.MousePressed(0)
            && ((input.mouseX != 0 && input.mouseY != 0) || firstClick) 
            && terrainHit
            && objectPlacementModeCooldownT > objectPlacementModeCooldown)
        {
            objectPlacementModeCooldownT = 0;
            firstClick = false;
            if(objectPlacementModeInverse)
            {
              float radius2 = objectPlacementModeBrushSize * objectPlacementModeBrushSize;

              // 1. remove from CPU vector (swap-back method)
              for (size_t i = 0; i < grassInstances.size(); )
              {
                glm::vec3 instancePos = glm::vec3(grassInstances[i][3]); // extract position

                float dx = instancePos.x - point[0];
                float dz = instancePos.z - point[2];

                float dist2 = dx*dx + dz*dz;

                if (dist2 <= radius2)
                {
                  // swap with last and remove
                  grassInstances[i] = grassInstances.back();
                  grassInstances.pop_back();
                }
                else
                {
                  i++;
                }
              }

              // 2. update GPU buffer
              glBindBuffer(GL_ARRAY_BUFFER, grassInstanceVBO);

              glBufferData(GL_ARRAY_BUFFER,
                  grassInstances.size() * sizeof(glm::mat4),
                  grassInstances.data(),
                  GL_DYNAMIC_DRAW);
            }
            else
            {
              std::vector<glm::vec3> points = 
                GenerateGrassPointsInCircle(
                    objectPlacementModeStrength * objectPlacementModeStrengthValueMax, 
                    vec2(0,0),
                    vec2(planeSize, planeSize), 
                    vec2(point[0], point[2]),
                    objectPlacementModeBrushSize);

              std::vector<float> data(vertexCount * vertexCount);

              glBindTexture(GL_TEXTURE_2D, heightMapTexture.id);
              glGetTexImage(GL_TEXTURE_2D, 0, GL_RED, GL_FLOAT, data.data());
              for(i32 i = 0; i < points.size(); i++)
              {
                vec3 point = points[i];

                float u = point.x / planeSize;
                float v = point.z / planeSize;

                u = glm::clamp(u, 0.0f, 1.0f);
                v = glm::clamp(v, 0.0f, 1.0f);

                int x = (int)(u * (vertexCount - 1));
                int y = (int)(v * (vertexCount - 1));

                int index = y * vertexCount + x;

                point.y = data[index];

                float hL = data[max(x - 1, 0) + y * vertexCount];
                float hR = data[std::min(x + 1, vertexCount - 1) + y * vertexCount];
                float hD = data[x + max(y - 1, 0) * vertexCount];
                float hU = data[x + std::min(y + 1, vertexCount - 1) * vertexCount];

                glm::vec3 normal(
                    hL - hR,
                    2.0f,        // exaggerates "up"
                    hD - hU
                    );

                normal = glm::normalize(normal);
                glm::vec3 up = glm::vec3(0, 1, 0);

                glm::quat q = glm::rotation(up, normal);
                glm::vec3 euler = glm::eulerAngles(q);

                Transform transform = Transform(point, euler, vec3(objectPlacementObjectSize));
                grassInstances.push_back(transform.GetModelMatrix());
              }
              glBindBuffer(GL_ARRAY_BUFFER, grassInstanceVBO);

              glBufferData(GL_ARRAY_BUFFER,
                  grassInstances.size() * sizeof(glm::mat4),
                  grassInstances.data(),
                  GL_DYNAMIC_DRAW);

            }
        } else if(!input.MousePressed(0)) firstClick = true; 
        DrawObjectPlacementMode();
        terrainModel.SetFloat("size", objectPlacementModeBrushSize);
        terrainModel.SetFloat("strength", objectPlacementModeStrength);
    }
    if(editMode == PAINT_MODE)
    {
        DrawPaintMode();
        terrainModel.SetFloat("size", paintModeBrushSize);
        terrainModel.SetFloat("paintStrength", paintModeStrength * paintModeStrengthValueMax);
        terrainModel.SetVec4("blendLayer", blendLayer);
        terrainModel.SetInt("colorPreview", 1);

        if(input.MousePressed(0) 
            && ((input.mouseX != 0 && input.mouseY != 0) || firstClick) 
            && terrainHit
            && paintModeCooldownT > paintModeCooldown)
        {
            paintModeCooldownT = 0;
            firstClick = false;

            std::swap(blendMapTextureA, blendMapTextureB);
            firstClick = false;
            blendOpComputeShader.use();
            blendOpComputeShader.setVec4("blendLayer", blendLayer);
            blendOpComputeShader.setVec2("point", vec2(point[0], point[2]));
            blendOpComputeShader.setFloat("worldSize", planeSize);
            blendOpComputeShader.setFloat("brushSize", paintModeBrushSize);
            blendOpComputeShader.setFloat("strength", paintModeStrength * paintModeStrengthValueMax);
	          glBindImageTexture(0, blendMapTextureA.id, 0, GL_FALSE, 0, GL_READ_ONLY, blendMapTextureInfo.internalFormat);
	          glBindImageTexture(1, blendMapTextureB.id, 0, GL_FALSE, 0, GL_WRITE_ONLY, blendMapTextureInfo.internalFormat);
            GLuint groups = (vertexCount + 16 - 1) / 16;
		        glDispatchCompute(groups, groups, 1);
		        glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);

            blendMapTexture = blendMapTextureB;
 
            //AdditiveFillColor(albedo.data, point[0], point[2]);
            //renderer.UpdateCPUTexture(albedo, GL_RGB, GL_FLOAT); //Save these in texture
        }
        else if(!input.MousePressed(0)) firstClick = true; 
    }
    if(editMode == SETTINGS_MODE)
    {
        point[0]= 999999;
        point[1]= 999999;
        point[2]= 999999;
        point[3]= 999999;

        DrawSettingsMode();
    }
    
    terrainModel.SetMat4("lightSpaceMatrix", lightSpaceMatrix);
    terrainModel.SetFloat("bias", bias);
    terrainModel.SetFloat("tilingFrequency", tilingFrequency);
    terrainModel.SetFloat("tilingVariation", tilingVariation);
    terrainModel.SetInt("heightOperation", heightOperation);
    terrainModel.SetVec3("lightPos", lightOffset);
    //terrainModel.SetTexture("heightMap", heightMapCasted);
    //terrainModel.SetTexture("albedo", albedoCasted);
    //terrainModel.SetTexture("albedo", albedoCasted);
    //Texture currentPaintTexCasted;
    //currentPaintTexCasted.id = currentPaintTex.id;
    //currentPaintTexCasted.order = 1;
    //terrainModel.SetTexture("albedo", albedoCasted);
    //terrainModel.SetTexture("blendMap", currentPaintTexCasted);
    terrainModel.SetTexture("heightMap", heightMapTexture);
    terrainModel.SetTexture("shadowMap", shadowMap);
    terrainModel.SetTexture("blendMap", blendMapTexture);
    terrainModel.SetTexture("whiteNoise", whiteNoise);
    terrainModel.SetTexture("layer1", layerTexture1);
    terrainModel.SetTexture("layer2", layerTexture2);
    terrainModel.SetTexture("layer3", layerTexture3);
    terrainModel.SetTexture("layer4", layerTexture4);

    /*
  if(ImGui::ImageButton("Height Mode", resources.textures["HeightModeIcon"].id, ImVec2(64, 64))) editMode = HEIGHT_MODE;
  ImGui::SameLine();
  if(ImGui::ImageButton("Object Placement Mode", resources.textures["ObjectPlacementModeIcon"].id,ImVec2(64, 64))) editMode = OBJECT_PLACEMENT_MODE;
  ImGui::SameLine();
  if(ImGui::ImageButton("Paint Mode", resources.textures["PaintModeIcon"].id, ImVec2(64, 64))) editMode = PAINT_MODE;
  ImGui::SameLine();
  if(ImGui::ImageButton("Settings Mode", resources.textures["SettingsModeIcon"].id, ImVec2(64, 64))) editMode = SETTINGS_MODE;
  */ 

    //ImGui::PopStyleColor(7);
    ImGui::PopStyleVar();
    ImGui::End();

}

void Terrain::PostRenderUpdate()
{   
    objectShader.use();
    objectShader.setMat4("model", Transform(vec3(0), vec3(0), vec3(1)).GetModelMatrix());
    glActiveTexture(GL_TEXTURE0);
    //glBindTexture(GL_TEXTURE_2D, treeDiffuseMaps[0].id);
    glBindTexture(GL_TEXTURE_2D, resources.textures["Grass"].id);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);  
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ZERO);
    tree.Bind();
    glDrawElementsInstanced(GL_TRIANGLES, tree.meshes[0].indices.size(), GL_UNSIGNED_INT, 0, grassInstances.size());
    glEnable(GL_BLEND);
    glEnable(GL_CULL_FACE);
    glBindVertexArray(0);
}

void Terrain::DrawModeButton(const char* buttonName, const char* textureName, EditMode mode, const char* tooltip, bool last)
{
    bool clicked = false;

    //if(editMode == mode) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.9f, 0.6f, 0.2f,1.0f));
    if(editMode == mode) ImGui::PushStyleColor(ImGuiCol_Button, style.Colors[ImGuiCol_ButtonHovered]);
    if(ImGui::ImageButton(buttonName, resources.textures[textureName].id, ImVec2(64, 64))) clicked = true; 

    if (ImGui::IsItemHovered())
    {
        ImGui::BeginTooltip();
        ImGui::Text(tooltip);
        //ImGui::Separator();
        //ImGui::Text("Extra details here");
        ImGui::EndTooltip();
    }


    ImVec2 min = ImGui::GetItemRectMin();
    ImVec2 max = ImGui::GetItemRectMax();

    const char* text = numberTexts[modeIndex];

    ImVec2 textSize = ImGui::CalcTextSize(text);

    ImVec2 textPos(
        min.x + (128 - textSize.x) * 0.5f,
        max.y - textSize.y - 4.0f
    );

    auto* dl = ImGui::GetWindowDrawList();

    dl->AddText(
        ImVec2(textPos.x + 1, textPos.y + 1),
        IM_COL32(0,0,0,255),
        text
    );

    dl->AddText(
        textPos,
        IM_COL32(255,255,255,255),
        text
    );
    if(editMode == mode) ImGui::PopStyleColor();
    if(clicked) editMode = mode;
       if(!last) 
    {
        ImGui::SameLine(0.0, -1.0);
        ImGui::Dummy(ImVec2(2, 0));
        ImGui::SameLine(0.0, -1.0);
    }



    modeIndex++;
}

void Terrain::DrawLayerButton(const char* buttonName, vec4 blendData, bool last)
{
    bool clicked = false;
    if(input.KeyPressedOnce(keycodes[sliderIndex]) && !input.KeyPressed(SDLK_LCTRL) && subMenuIndex != 0)
    {
        //fastEditPages[2].index = 0;
        clicked = true;
    }
    sliderIndex++; 
    //if(blendLayer == blendData) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.7f, 0.4f, 0.1f, 1.0f));
    if(blendLayer == blendData) ImGui::PushStyleColor(ImGuiCol_Button, style.Colors[ImGuiCol_ButtonHovered]);
    if(ImGui::Button(buttonName)) clicked = true; 
    if(blendLayer == blendData) ImGui::PopStyleColor();
    if(clicked) blendLayer = blendData;
    if(!last) 
    {
        ImGui::SameLine(0.0, -1.0);
        ImGui::Dummy(ImVec2(2, 0));
        ImGui::SameLine(0.0, -1.0);
    }
}

void Terrain::DrawSlider(const char* label, FastEditVariable& fev, FastEditPage& fep, const char* tooltip)
{
    bool lctrlOn = input.KeyPressed(SDLK_LCTRL);
    if(!lctrlOn && input.KeyPressed(keycodes[sliderIndex])) fep.index = sliderIndex;

    bool isCurrentIndex = fep.index == sliderIndex;

    if(isCurrentIndex) 
    {
        //if(lctrlOn) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.4f, 0.2f, 0.02f, 1.0f));
        //if(lctrlOn) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.4f, 0.2f, 0.02f, 1.0f));
        if(lctrlOn) ImGui::PushStyleColor(ImGuiCol_Text, style.Colors[ImGuiCol_TextDisabled]);
        else ImGui::PushStyleColor(ImGuiCol_Text, style.Colors[ImGuiCol_ButtonHovered]);
        //else ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.7f, 0.4f, 0.1f, 1.0f));
    }
    
    ImGui::Text(numberTexts[sliderIndex]);
    ImGui::SameLine(0.0, -1.0);
    
    if(isCurrentIndex) ImGui::PopStyleColor();
 
    if(isCurrentIndex)
    {
        if(lctrlOn)
        {
            ImGui::PushStyleColor(ImGuiCol_SliderGrab, style.Colors[ImGuiCol_Button]);
            ImGui::PushStyleColor(ImGuiCol_FrameBg, style.Colors[ImGuiCol_ScrollbarGrab]);
            ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, style.Colors[ImGuiCol_SliderGrab]);
            ImGui::PushStyleColor(ImGuiCol_FrameBgActive, style.Colors[ImGuiCol_ScrollbarGrab]);
            ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, style.Colors[ImGuiCol_ScrollbarGrab]);

            /*
            ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(0.4f, 0.2f, 0.02f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.5f, 0.25f, 0.05f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, ImVec4(0.4f, 0.2f, 0.02f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0.5f, 0.25f, 0.05f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.5f, 0.25f, 0.05f, 1.0f));
            */
        }
        else 
        {
            ImGui::PushStyleColor(ImGuiCol_SliderGrab, style.Colors[ImGuiCol_ButtonHovered]);
            ImGui::PushStyleColor(ImGuiCol_FrameBg, style.Colors[ImGuiCol_ScrollbarGrabActive]);
            ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, style.Colors[ImGuiCol_SliderGrabActive]);
            ImGui::PushStyleColor(ImGuiCol_FrameBgActive, style.Colors[ImGuiCol_ScrollbarGrabActive]);
            ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, style.Colors[ImGuiCol_ScrollbarGrabActive]);

            //ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(0.7f, 0.4f, 0.1f, 1.0f));
            //ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.9f, 0.6f, 0.2f, 1.0f));
            //ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, ImVec4(0.7f, 0.4f, 0.1f, 1.0f));
            //ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0.9f, 0.6f, 0.2f, 1.0f));
            //ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.9f, 0.6f, 0.2f, 1.0f));
        }
        if(abs(input.scrollY) > 0 && !lctrlOn) *fev.variable += input.scrollY * (*fev.variableStep);
    }
     
    f32 max = fev.variableMax == nullptr ? 1.0 : *fev.variableMax;
    ImGui::SliderFloat(label, fev.variable, 0.001, max);
    *fev.variable = glm::clamp(*fev.variable, 0.001f, max);

    if (ImGui::IsItemHovered())
    {
        ImGui::BeginTooltip();
        ImGui::Text(tooltip);
        //ImGui::Separator();
        //ImGui::Text("Extra details here");
        ImGui::EndTooltip();
    }


    if(isCurrentIndex) ImGui::PopStyleColor(5);

    sliderIndex++;
}

void Terrain::DrawHeightMode()
{
    bool lctrlOn = input.KeyPressed(SDLK_LCTRL);

    if(lctrlOn) ImGui::BeginDisabled(true);
  
    const char* arr[2] = {"Performs basic addition/subtraction on the terrain.", "Smooths terrain based on the vertice normal."};
    if(ImGui::BeginCombo("##select", heightOperations[heightOperation]))
    {
        for(i32 i = 0; i < IM_ARRAYSIZE(heightOperations); i++)
        {
            bool isSelected = (heightOperation == i);
            
            if(ImGui::Selectable(heightOperations[i], isSelected))
            {
                heightOperation = (HeightOperation)i;
                break;
            }

            if (ImGui::IsItemHovered())
            {
              ImGui::BeginTooltip();
              ImGui::Text(arr[i]);
              //ImGui::Separator();
              //ImGui::Text("Extra details here");
              ImGui::EndTooltip();
            }


            if(isSelected) ImGui::SetItemDefaultFocus();
        }

        ImGui::EndCombo();
    }
  
    DrawSlider("Brush Size", fastEditPages[0].fastEditVariables[0], fastEditPages[0], "Area size of the brush.");
    DrawSlider("Strength", fastEditPages[0].fastEditVariables[1], fastEditPages[0], "How big should terrain height change be.");
    if(input.KeyPressedOnce(SDLK_R) && !lctrlOn) heightModeInverse = !heightModeInverse;
    ImGui::Text(heightModeInverse ? "Direction: DOWN" : "Direction: UP");

    //ImGui::SliderFloat("Brush Size", &heightModeBrushSize, 0.001, heightModeBrushSizeMax, "%.3f");
    //ImGui::SliderFloat("Strength", &heightModeStrength, 0.001, 1.0, "%.3f");
    
    if(lctrlOn) ImGui::EndDisabled();
}

void Terrain::DrawObjectPlacementMode()
{
    //ImGui::SliderFloat("Brush Size", &objectPlacementModeBrushSize, 0.001, objectPlacementModeBrushSizeMax, "%.3f");
    //ImGui::SliderFloat("Strength", &objectPlacementModeStrength, 0.001, 1.0, "%.3f");
    //ImGui::SliderFloat("Density", &objectPlacementModeDensity, 0.001, 1.0, "%.3f");
    
    bool lctrlOn = input.KeyPressed(SDLK_LCTRL);

    if(lctrlOn) ImGui::BeginDisabled(true);
    DrawSlider("Brush Size", fastEditPages[1].fastEditVariables[0], fastEditPages[1], "Area size of the brush.");
    DrawSlider("Strength", fastEditPages[1].fastEditVariables[1], fastEditPages[1], "How many objects should be placed.");
    //DrawSlider("Density", fastEditPages[1].fastEditVariables[2], fastEditPages[1]);
    if(input.KeyPressedOnce(SDLK_R) && !lctrlOn) objectPlacementModeInverse = !objectPlacementModeInverse;
    ImGui::Text(objectPlacementModeInverse ? "Operation: REMOVE" : "Operation: ADD");
    if(lctrlOn) ImGui::EndDisabled();
}

void Terrain::DrawPaintMode()
{
    bool lctrlOn = input.KeyPressed(SDLK_LCTRL);

    if(lctrlOn) ImGui::BeginDisabled(true);
    //ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.7f, 0.4f, 0.1f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, style.Colors[ImGuiCol_ButtonHovered]);

    if(subMenuIndex == 0 && !lctrlOn) 
    {
        ImGui::BeginDisabled(true);
    }

    DrawLayerButton("Layer 1", vec4(1.0f, 0.0f, 0.0f, 0.0f));
    DrawLayerButton("Layer 2", vec4(0.0f, 1.0f, 0.0f, 0.0f));
    DrawLayerButton("Layer 3", vec4(0.0f, 0.0f, 1.0f, 0.0f));
    DrawLayerButton("Layer 4", vec4(0.0f, 0.0f, 0.0f, 1.0f), true);

    if(subMenuIndex == 0 && !lctrlOn) 
    {
        sliderIndex = 0;
        ImGui::EndDisabled();
    }

    //ImGui::SliderFloat("Brush Size", &paintModeBrushSize, 0.001, paintModeBrushSizeMax, "%.3f");
    //ImGui::SliderFloat("Strength", &paintModeStrength, 0.001, 1.0, "%.3f");
    
    if(subMenuIndex == 1 && !lctrlOn) 
    {
        ImGui::BeginDisabled(true);
    }
    DrawSlider("Brush Size", fastEditPages[2].fastEditVariables[0], fastEditPages[2], "Area size of the brush.");
    DrawSlider("Strength", fastEditPages[2].fastEditVariables[1], fastEditPages[2], "How much blending should be done.");

    if(subMenuIndex == 1 && !lctrlOn) 
    {
        ImGui::EndDisabled();
    }

    ImGui::PopStyleColor();
    if(lctrlOn) ImGui::EndDisabled();
}

void Terrain::DrawSettingsMode()
{
    ImGui::DragInt("Vertex Count", &vertexCount, 1);
    vertexCount = vertexCount < 2 ? 2 : vertexCount; 
    ImGui::SliderFloat("Tile Size", &tileSize, 1.0f, 1000.0f, "%.3f");
    if(ImGui::Button("Regenerate")) 
    {
        //renderer.ResizeTexture(heightMap, vertexCount, vertexCount, ONE_TO_ONE);
        heightMapTextureA = renderer.CreateTexture(vertexCount, vertexCount, vec4(0.0f), heightTexInfo, 0);
        heightMapTextureB = renderer.CreateTexture(vertexCount, vertexCount, vec4(0.0f), heightTexInfo, 0);

        //renderer.ResizeTexture(heightMap, vertexCount, vertexCount, AVERAGE_LINEAR);
        GenerateMesh(true);
    }
    ImGui::Dummy(ImVec2(0, 10));
    ImGui::Text("General");
    ImGui::DragInt("Blend Map Resolution", &blendMapResolution, 1); //check if there is something like on drag end
    if(ImGui::Button("Apply Blend Map Resolution")) renderer.ResizeTexture(albedo, blendMapResolution, blendMapResolution, AVERAGE_LINEAR);
    ImGui::Dummy(ImVec2(0, 10));
    if(vertexCount < 2) vertexCount = 2;
    ImGui::SliderFloat("Plane Size", &planeSize, 0.001, 1000.0, "%.3f");
    ImGui::SliderFloat("Max Height", &maxHeight, minHeight, 1000.0, "%.3f");
    ImGui::SliderFloat("Min Height", &minHeight, -1000.0, maxHeight - 0.001, "%.3f");
    ImGui::SliderFloat("Tiling Frequency", &tilingFrequency, 1.0f, 1000.0f, "%.3f");
    ImGui::SliderFloat("Tiling Variation", &tilingVariation, 1.0f, 1000.0f, "%.3f");
    ImGui::Dummy(ImVec2(0, 10));
/*
    ImGui::DragFloat("Bias", &bias, 0.0001, 0.0, 0.0, "%.3f");
    ImGui::DragFloat("Light Ortho Size", &lightOrthoSize, 0.1, 0.0, 0.0, "%.3f");
    ImGui::DragFloat3("Light Offset", value_ptr(lightOffset), 0.01, 0.0, 0.0, "%.3f");
    ImGui::DragFloat3("Light Target", value_ptr(lightTarget), 0.01, 0.0, 0.0, "%.3f");
    if(ImGui::ImageButton("Shadow Map Visualization", shadowMap.id, ImVec2(256, 256), ImVec2(0,1), ImVec2(1,0))); 
*/
    ImGui::Dummy(ImVec2(0, 10));
    ImGui::Text("Height Mode");
    ImGui::DragFloat("HM Brush Size Max", &heightModeBrushSizeMax, 0.001, 1000.0);
    ImGui::DragFloat("HM Strength Value Max", &heightModeStrengthValueMax, 0.001, 10.0);
    ImGui::DragFloat("HM Brush Size Step", &heightModeBrushSizeStep, 0.001, 10.0);
    ImGui::DragFloat("HM Strength Step", &heightModeStrengthStep, 0.001, 1.0);
    ImGui::DragInt("HM Apply Cooldown", &heightModeCooldown, 1, 1000);
 
    ImGui::Dummy(ImVec2(0, 10));

    ImGui::Dummy(ImVec2(0, 10));
    ImGui::Text("Object Placement Mode");
    ImGui::DragFloat("OPM  Brush Size Max", &objectPlacementModeBrushSizeMax, 0.001, 1000.0);
    ImGui::DragFloat("OPM Strength Value Max", &objectPlacementModeStrengthValueMax, 0.001, 10.0);
    ImGui::DragFloat("OPM Brush Size Step", &objectPlacementModeBrushSizeStep, 0.001, 10.0);
    ImGui::DragFloat("OPM Strength Step", &objectPlacementModeStrengthStep, 0.001, 1.0);
    ImGui::DragFloat("OPM Object Size", &objectPlacementObjectSize, 0.001, 1000.0);
    ImGui::DragInt("OPM Apply Cooldown", &objectPlacementModeCooldown, 1, 1000);
    ImGui::Dummy(ImVec2(0, 10));

    ImGui::Dummy(ImVec2(0, 10));
    ImGui::Text("Paint Mode");
    ImGui::DragFloat("PM Brush Size Max", &paintModeBrushSizeMax, 0.001, 1000.0);
    ImGui::DragFloat("PM Strength Value Max", &paintModeStrengthValueMax, 0.001, 10.0);
    ImGui::DragFloat("PM Brush Size Step", &paintModeBrushSizeStep, 0.001, 10.0);
    ImGui::DragFloat("PM Strength Step", &paintModeStrengthStep, 0.001, 1.0);
    ImGui::DragInt("PM Apply Cooldown", &paintModeCooldown, 1, 1000);
    ImGui::Dummy(ImVec2(0, 10));

    //TODO():
    if(ImGui::Button("Load Terrain"));
    if(ImGui::Button("Save Terrain"));
    if(ImGui::Button("Export Terrain"));
}

void Terrain::AdditiveFillHeightMap(std::vector<float>& data, float pX, float pY)
{
    //to pixels coordinate system
    int halfSize = (vertexCount * (heightModeBrushSize/this->planeSize)) / 2;
    //int halfSizeY = (vertexCount * (size/this->size)) / 2;
    //std::cout<<"BEFORE PX: " << pX << " PY: " << pY << std::endl;
    
    //to pixels coordinate system
    pX = vertexCount * (pX/this->planeSize); //this->size == world size 
    pY = vertexCount* (pY/this->planeSize);
    //std::cout<<"AFTER PX: " << pX << " PY: " << pY << std::endl << std::endl;
    //

    //to pxel coordinate system
    float pixelSize = (vertexCount * heightModeBrushSize/this->planeSize)/2;
    //float pixelSize = size/this->size;
    for(int x = pX - halfSize; x <= pX + halfSize; x++) 
    {
        for(int y = pY - halfSize; y <= pY + halfSize; y++) 
        {
            if(x < 0 || y < 0 || x >= vertexCount || y >= vertexCount) continue;

            float distance = glm::distance(vec2(x, y), vec2(pX, pY));
            //float distance = glm::distance(vec3(x, heightMap.data[x + y * heightMap.width], y), vec3(pX, heightMap.data[pX + pY * heightMap.width], pY));
            //std::cout << "DATA: " <<  distance << std::endl;
            //std::cout<<"DST"<<distance<<std::endl;
            if (distance > pixelSize) continue;
            //distance = glm::smoothstep(0.0f, 1.0f, (1.0f - distance/pixelSize));
            distance = glm::clamp(0.0f, 1.0f, 1.0f - distance/pixelSize);

            i32 index = (x + y * vertexCount) * 4;
            //should only store R FIX IT!!!!!
            for(int i = 0; i < 4; i++)
            {
                data[index + i] += distance * heightModeStrength;
                data[index + i] = glm::clamp(data[index + i], minHeight, maxHeight);
            }
        }
    }
}

//I'm pretty sure this is done differently.
//Make terrain uv's less uniform and repeat.
//Somethings bugged, when painting some color data gets corrupted!
///t
void Terrain::AdditiveFillColor(std::vector<float>& data, float pX, float pY)
{
   //to pixels coordinate system
    int halfSize = (blendMapResolution * (paintModeBrushSize/this->planeSize)) / 2;
    //int halfSizeY = (vertexCount * (size/this->size)) / 2;
    //std::cout<<"BEFORE PX: " << pX << " PY: " << pY << std::endl;
    //to pixels coordinate system
    pX = blendMapResolution * (pX/this->planeSize); //this->size == world size 
    pY = blendMapResolution * (pY/this->planeSize);
    //std::cout<<"AFTER PX: " << pX << " PY: " << pY << std::endl << std::endl;
    //

    //to pxel coordinate system
    float pixelSize = (blendMapResolution * (paintModeBrushSize/this->planeSize))/2;//blendMapResolution * (paintModeSize/this->planeSize);
    //float pixelSize = size/this->size;
    for(int y = pY - halfSize; y <= pY + halfSize; y++) 
    {
        for(int x = pX - halfSize; x <= pX + halfSize; x++) 
        {
            if(x < 0 || y < 0 || x >= blendMapResolution || y >= blendMapResolution) continue;

            float distance = glm::distance(vec2(x, y), vec2(pX, pY));
            //float distance = glm::distance(vec3(x, albedo.data[x + y * albedo.width], y), vec3(pX, albedo.data[pX + pY * albedo.width], pY));
            //std::cout << "DATA: " <<  distance << std::endl;
            //std::cout<<"DST"<<distance<<std::endl;
            //if(x % 25) std::cout<<distance<<std::endl;
            if (distance > pixelSize) continue;
            //distance = glm::smoothstep(0.0f, 1.0f, (1.0f - distance/pixelSize));
            distance = glm::clamp(0.0f, 1.0f, 1.0f - distance/pixelSize);
  
            i32 cX = ((x+halfSize)/(f32)(pX+halfSize*2.0f)) * currentPaintTex.width;
            i32 cY = ((y+halfSize)/(f32)(pY+halfSize*2.0f)) * currentPaintTex.height;
            i32 index = (x + y * blendMapResolution) * 3;
            i32 cIndex = (cX + cY * currentPaintTex.width) * 3;
            //should only store R FIX IT!!!!!
            for(int i = 0; i < 3; i++)
            {
                data[index + i] = currentPaintTex.data[cIndex + i];
                //data[index + i] = 1;//currentPaintTex.data[cX + cY * currentPaintTex.width + i];
                data[index + i] = glm::clamp(data[index + i], 0.0f, 1.0f);
            }
        }
    }
 
}

void Terrain::GenerateMesh(bool initialised)
{
    if(initialised)
    {
        ModelData& modelData = resources.GetModelData(terrainDataHandle);
        modelData.Free();
    }

    std::vector<f32> vertexData;
    std::vector<u32> indices;

    vertexData.reserve(5 * sizeof(f32) * vertexCount * vertexCount);
    indices.reserve((vertexCount - 1) * (vertexCount - 1) * 6 * sizeof(u32));
    
    i32 triIndex = 0;
    for(i32 x = 0; x < vertexCount; x++)
    {
        for(i32 y = 0; y < vertexCount; y++)
        {
            vertexData.push_back((f32)x/(vertexCount-1) * planeSize);
            vertexData.push_back(0);
            vertexData.push_back((f32)y/(vertexCount-1) * planeSize);
            //vertexData.push_back((f32)x/(tileSize - 1));
            //vertexData.push_back((f32)y/(tileSize - 1));
            vertexData.push_back((f32)x/(vertexCount - 1));
            vertexData.push_back((f32)y/(vertexCount - 1));
            //vertexData.push_back(x/((f32)tileSize-1.0f) - (x/tileSize));
            //vertexData.push_back(y/((f32)tileSize-1.0f) - (y/tileSize));

            if (x < vertexCount - 1 && y < vertexCount - 1)
            {
                indices.push_back(triIndex);
                indices.push_back(triIndex + vertexCount + 1);
                indices.push_back(triIndex + vertexCount);

                indices.push_back(triIndex + 1);
                indices.push_back(triIndex + vertexCount + 1);
                indices.push_back(triIndex);
            }

            triIndex++;
        }
    }

    std::vector<DataDescriptor> dataLayout = {Vec3, Vec2};
    if(!initialised)
    {
        ModelData modelData;
        modelData.Create(vertexData, indices, dataLayout);
        resources.AddModelData(modelData, "TerrainMesh");
        terrainDataHandle = resources.GetModelDataHandle("TerrainMesh");
    }
    else 
    {
        ModelData& modelData = resources.GetModelData(terrainDataHandle);
        modelData.Create(vertexData, indices, dataLayout);
    }
}
