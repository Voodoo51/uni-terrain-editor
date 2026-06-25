#include "Renderer.h"
#include "Camera.h"
#include "glm/fwd.hpp"
#include "imgui.h"
#include "imgui_impl_win32.h"
#define MAX_ERROR_MESSAGES 10
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

i32 messageCount = 0;

glm::mat4 captureProjection = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, 10.0f);
glm::mat4 captureViews[] = 
{
   glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3( 1.0f,  0.0f,  0.0f), glm::vec3(0.0f, -1.0f,  0.0f)),
   glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(-1.0f,  0.0f,  0.0f), glm::vec3(0.0f, -1.0f,  0.0f)),
   glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3( 0.0f,  1.0f,  0.0f), glm::vec3(0.0f,  0.0f,  1.0f)),
   glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3( 0.0f, -1.0f,  0.0f), glm::vec3(0.0f,  0.0f, -1.0f)),
   glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3( 0.0f,  0.0f,  1.0f), glm::vec3(0.0f, -1.0f,  0.0f)),
   glm::lookAt(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3( 0.0f,  0.0f, -1.0f), glm::vec3(0.0f, -1.0f,  0.0f))
};

std::string uniformTypeString[11] = {"MAT4", "MAT3", "MAT2", "VEC4", "VEC3", "VEC2", "FLOAT", "INT", "TEXTURE", "CUBEMAP", "STRUCT"};
Renderer renderer;

void CPUTexture::SetPixel(i32 x, i32 y, ivec4 color)
{
    i32 index = (y * width + x) * 4;
    data[index + 0] = color.r;
    data[index + 1] = color.g;
    data[index + 2] = color.b;
    data[index + 3] = color.a;
}

void APIENTRY glDebugOutput(GLenum source, 
                            GLenum type, 
                            unsigned int id, 
                            GLenum severity, 
                            GLsizei length, 
                            const char *message, 
                            const void *userParam)
{
    if(messageCount >= MAX_ERROR_MESSAGES) return;
    // ignore non-significant error/warning codes
    if(id == 131169 || id == 131185 || id == 131218 || id == 131204) return; 

    std::cout << "---------------" << std::endl;
    std::cout << "Debug message (" << id << "): " <<  message << std::endl;

    switch (source)
    {
        case GL_DEBUG_SOURCE_API:             std::cout << "Source: API"; break;
        case GL_DEBUG_SOURCE_WINDOW_SYSTEM:   std::cout << "Source: Window System"; break;
        case GL_DEBUG_SOURCE_SHADER_COMPILER: std::cout << "Source: Shader Compiler"; break;
        case GL_DEBUG_SOURCE_THIRD_PARTY:     std::cout << "Source: Third Party"; break;
        case GL_DEBUG_SOURCE_APPLICATION:     std::cout << "Source: Application"; break;
        case GL_DEBUG_SOURCE_OTHER:           std::cout << "Source: Other"; break;
    } std::cout << std::endl;

    switch (type)
    {
        case GL_DEBUG_TYPE_ERROR:               std::cout << "Type: Error"; break;
        case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR: std::cout << "Type: Deprecated Behaviour"; break;
        case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR:  std::cout << "Type: Undefined Behaviour"; break; 
        case GL_DEBUG_TYPE_PORTABILITY:         std::cout << "Type: Portability"; break;
        case GL_DEBUG_TYPE_PERFORMANCE:         std::cout << "Type: Performance"; break;
        case GL_DEBUG_TYPE_MARKER:              std::cout << "Type: Marker"; break;
        case GL_DEBUG_TYPE_PUSH_GROUP:          std::cout << "Type: Push Group"; break;
        case GL_DEBUG_TYPE_POP_GROUP:           std::cout << "Type: Pop Group"; break;
        case GL_DEBUG_TYPE_OTHER:               std::cout << "Type: Other"; break;
    } std::cout << std::endl;
    
    switch (severity)
    {
        case GL_DEBUG_SEVERITY_HIGH:         std::cout << "Severity: high"; break;
        case GL_DEBUG_SEVERITY_MEDIUM:       std::cout << "Severity: medium"; break;
        case GL_DEBUG_SEVERITY_LOW:          std::cout << "Severity: low"; break;
        case GL_DEBUG_SEVERITY_NOTIFICATION: std::cout << "Severity: notification"; break;
    } std::cout << std::endl;
    std::cout << std::endl;

    messageCount++;
}

void Renderer::Init(Camera* camera)
{

    //if (flags & GL_CONTEXT_FLAG_DEBUG_BIT)
    //{
        glEnable(GL_DEBUG_OUTPUT);
        glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS); 
        glDebugMessageCallback(glDebugOutput, nullptr);
        glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, nullptr, GL_TRUE);
    //} 
    this->camera = camera;

	  float aspectRatio = (float)window.SCR_WIDTH / (float)window.SCR_HEIGHT;
	  perspectiveProjection = glm::perspective(glm::radians(camera->Zoom), aspectRatio, 0.01f, 1000.0f);

    //directionalLight = {glm::vec3(0.2), glm::vec3(0.6), glm::vec3(0.9), glm::normalize(glm::vec3(1,-1,1))};

    //change this later
    //pointLights.push_back({glm::vec3(0.2), glm::vec3(0.6), glm::vec3(0.9), glm::vec3(0)});
    //pointLights.push_back({glm::vec3(0.2), glm::vec3(0.65), 0.8});
    lightCount = 0;
    //change this later
    
    constant = 1.0f;
    linear = 0.09f;
    quadratic = 0.032f;


    shadowDepthShader = resources.shaders["shadow_depth"];

    skyboxCubeMap = resources.cubeMaps["Skybox4"];
    irradianceCubeMap = resources.cubeMaps["Skybox4Irradiance"];

    InitShadow();
    InitImgui();
    InitUBOs();
}

//IMPORTANT NOTE, YOU NEED TO SET ALL THE UNIFORMS YOURSELF
ModelHandle Renderer::CreateModel(ModelDataHandle modelDataHandle, std::string shaderName, Transform transform, LightingSettings lightingSettings)
{ 
    if(renderListOrder.find(shaderName) == renderListOrder.end())
    {
        std::cout<<"Shader: "<<shaderName<<" not found while creating Model. "<<std::endl;
        return {0,0};
    }

    //ModelHandle handle = modelRenders.Append(Model(resources.GetModelDataHandleByRef(modelName), resources.shaders[shaderName], transform, lightingSettings));
    //ModelHandle handle = renderLists[renderListOrder[shaderName]].models.Append(Model(resources.GetModelDataHandleByRef(modelName), resources.shaders[shaderName], transform, lightingSettings));
    RenderList& renderList = renderLists[renderListOrder[shaderName]];
    ModelHandle handle = renderList.models.Append(Model(modelDataHandle, renderList.materials.Append({0, 0}), transform, lightingSettings)); 

    renderList.models.Get(handle).materialHandle.renderListIndex = renderListOrder[shaderName];
    handle.renderListIndex = renderListOrder[shaderName];
    return handle;
}

ModelHandle Renderer::CreateModel(std::string modelName, std::string shaderName, Transform transform, LightingSettings lightingSettings)
{ 
    if(renderListOrder.find(shaderName) == renderListOrder.end())
    {
        std::cout<<"Shader: "<<shaderName<<" not found while creating Model: " << modelName <<std::endl;
        return {0,0};
    }

    if(resources.models.find(modelName) == resources.models.end())
    {
        std::cout<<"Model: " <<modelName<<" not found."<<std::endl;
        return {0,0};
    }
    //ModelHandle handle = modelRenders.Append(Model(resources.GetModelDataHandleByRef(modelName), resources.shaders[shaderName], transform, lightingSettings));
    //ModelHandle handle = renderLists[renderListOrder[shaderName]].models.Append(Model(resources.GetModelDataHandleByRef(modelName), resources.shaders[shaderName], transform, lightingSettings));

    RenderList& renderList = renderLists[renderListOrder[shaderName]];
    ModelHandle handle = renderList.models.Append(Model(resources.GetModelDataHandleByRef(modelName), renderList.materials.Append({0, 0}), transform, lightingSettings));
    renderList.models.Get(handle).materialHandle.renderListIndex = renderListOrder[shaderName];
    handle.renderListIndex = renderListOrder[shaderName];
    return handle;
}

ModelHandle Renderer::CreateModel(std::string modelName, std::string shaderName, LightingSettings lightingSettings)
{ 
    if(renderListOrder.find(shaderName) == renderListOrder.end())
    {
        std::cout<<"Shader: "<<shaderName<<" not found while creating Model: " << modelName <<std::endl;
        return {0,0};
    }
    if(resources.models.find(modelName) == resources.models.end())
    {
        std::cout<<"Model: " <<modelName<<" not found."<<std::endl;
        return {0,0};
    }
    //ModelHandle handle = modelRenders.Append(Model(resources.GetModelDataHandleByRef(modelName), resources.shaders[shaderName], transform, lightingSettings));
    //ModelHandle handle = renderLists[renderListOrder[shaderName]].models.Append(Model(resources.GetModelDataHandleByRef(modelName), resources.shaders[shaderName], transform, lightingSettings));
    RenderList& renderList = renderLists[renderListOrder[shaderName]];
    ModelHandle handle = renderList.models.Append(Model(resources.GetModelDataHandleByRef(modelName), renderList.materials.Append({0, 0}), Transform(), lightingSettings));    
    renderList.models.Get(handle).materialHandle.renderListIndex = renderListOrder[shaderName];
    handle.renderListIndex = renderListOrder[shaderName];
    return handle;
}

ModelHandle Renderer::CreateModel(std::string modelName, std::string shaderName, Transform transform, MaterialHandle materialHandle, LightingSettings lightingSettings)
{ 
    if(renderListOrder.find(shaderName) == renderListOrder.end())
    {
        std::cout<<"Shader: "<<shaderName<<" not found while creating Model: " << modelName <<std::endl;
        return {0,0};
    }

    if(resources.models.find(modelName) == resources.models.end())
    {
        std::cout<<"Model: " <<modelName<<" not found."<<std::endl;
        return {0,0};
    }
    //ModelHandle handle = modelRenders.Append(Model(resources.GetModelDataHandleByRef(modelName), resources.shaders[shaderName], transform, lightingSettings));
    //ModelHandle handle = renderLists[renderListOrder[shaderName]].models.Append(Model(resources.GetModelDataHandleByRef(modelName), resources.shaders[shaderName], transform, lightingSettings));

    RenderList& renderList = renderLists[renderListOrder[shaderName]];
    ModelHandle handle = renderList.models.Append(Model(resources.GetModelDataHandleByRef(modelName), materialHandle, transform, lightingSettings));
    renderList.models.Get(handle).materialHandle.renderListIndex = renderListOrder[shaderName];
    handle.renderListIndex = renderListOrder[shaderName];
    return handle;
}

ModelHandle Renderer::CreateModel(std::string modelName, std::string shaderName, MaterialHandle materialHandle, LightingSettings lightingSettings)
{ 
    if(renderListOrder.find(shaderName) == renderListOrder.end())
    {
        std::cout<<"Shader: "<<shaderName<<" not found while creating Model: " << modelName <<std::endl;
        return {0,0};
    }
    if(resources.models.find(modelName) == resources.models.end())
    {
        std::cout<<"Model: " <<modelName<<" not found."<<std::endl;
        return {0,0};
    }
    //ModelHandle handle = modelRenders.Append(Model(resources.GetModelDataHandleByRef(modelName), resources.shaders[shaderName], transform, lightingSettings));
    //ModelHandle handle = renderLists[renderListOrder[shaderName]].models.Append(Model(resources.GetModelDataHandleByRef(modelName), resources.shaders[shaderName], transform, lightingSettings));
    RenderList& renderList = renderLists[renderListOrder[shaderName]];
    ModelHandle handle = renderList.models.Append(Model(resources.GetModelDataHandleByRef(modelName), materialHandle, Transform(), lightingSettings));    
    renderList.models.Get(handle).materialHandle.renderListIndex = renderListOrder[shaderName];
    handle.renderListIndex = renderListOrder[shaderName];
    return handle;
}

MaterialHandle Renderer::CreateMaterial(std::string shaderName)
{
    if(renderListOrder.find(shaderName) == renderListOrder.end())
    {
        std::cout<<"Shader: "<<shaderName<<" not found while creating material. " <<std::endl;
        return {0,0,0};
    }

    RenderList& renderList = renderLists[renderListOrder[shaderName]];
    MaterialHandle materialHandle = renderList.materials.Append({0, 0});
    materialHandle.renderListIndex = renderListOrder[shaderName];
    return materialHandle;
}

void Renderer::RemoveModel(ModelHandle modelHandle)
{
    renderLists[modelHandle.renderListIndex].models.Remove(modelHandle);
    //models.Remove(modelHandle);
}

Model& Renderer::GetModel(ModelHandle modelHandle)
{
    return renderLists[modelHandle.renderListIndex].models.Get(modelHandle);
}

bool Renderer::HasModel(ModelHandle modelHandle)
{
    return renderLists[modelHandle.renderListIndex].models.HasIndex(modelHandle.index);
}

void Renderer::Draw()
{
    SetUBOs();
    /*
    glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
    glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, depthMap);
    //glCullFace(GL_BACK);
    glClear(GL_DEPTH_BUFFER_BIT);

    shadowDepthShader.use();
    shadowDepthShader.setMat4("lightSpaceMatrix", lightSpaceMatrix);
    for(int i = 0; i < models.data.size(); i++)
    {
        if(!models.HasIndex(i)) continue;
        
        models.data[i].Draw(shadowDepthShader);
        /*
        modelRenders.data[i].shader.use();
        modelRenders.data[i].shader.setMat4("projection", perspectiveProjection);
        modelRenders.data[i].shader.setMat4("view", camera->GetViewMatrix());
        modelRenders.data[i].shader.setVec3("cameraPosition", camera->Position);

        //if(modelRenders.data[i].lightingSettings.useLight) SetLight(modelRenders.data[i].shader);

        modelRenders.data[i].Draw();
        */
//    }
    
    /*
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    //glCullFace(GL_BACK);
    glViewport(0, 0, window.SCR_WIDTH, window.SCR_HEIGHT);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    //glClearColor(0.1f, 0.1f, 0.7f, 1.0f);
    glDepthMask(GL_FALSE);

    
	glCullFace(GL_FRONT);
    glDepthFunc(GL_LEQUAL);  // change depth function so depth test passes when values are equal to depth buffer's content
    */

    /*
    skyboxModel.shader.use();
    skyboxModel.shader.setMat4("projection", perspectiveProjection);
    skyboxModel.shader.setMat4("view", glm::mat4(glm::mat3(camera->GetViewMatrix())));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, skyboxCubeMap.id);
    skyboxModel.Draw();
    glDepthFunc(GL_LESS); // set depth function back to default
    glCullFace(GL_BACK);
    glDepthMask(GL_TRUE);


    for(int i = 0; i < modelRenders.data.size(); i++)
    {
        if(!modelRenders.HasIndex(i)) continue;

        modelRenders.data[i].shader.use();
        modelRenders.data[i].shader.setMat4("projection", perspectiveProjection);
        modelRenders.data[i].shader.setMat4("view", camera->GetViewMatrix());
        modelRenders.data[i].shader.setVec3("cameraPosition", camera->Position);

        if(modelRenders.data[i].lightingSettings.useLight)
        {
            if(modelRenders.data[i].lightingSettings.pbr)
            {
                SetLightPBR(modelRenders.data[i].shader);
            }
            else
            {
                SetLight(modelRenders.data[i].shader);
            }
        } 

        if(modelRenders.data[i].lightingSettings.useShadows) SetShadow(modelRenders.data[i].shader);

        modelRenders.data[i].Draw();
    }
    */
    //glCullFace(GL_BACK);
    glViewport(0, 0, window.SCR_WIDTH, window.SCR_HEIGHT);
    glClearColor(0.1f, 0.1f, 0.7f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    for(i32 i = 0; i < renderLists.size(); i++)
    {
        RenderList& renderList = renderLists[i];
        renderList.shader.use();
        //set globals
        for(auto& staticUniform : renderList.uniformsStatic)
        {
            UniformInfo& uniformInfo = renderList.uniformsStaticInfo[staticUniform.first];
            UniformHandle& uniformHandle = staticUniform.second;

            switch (uniformInfo.type)
            {
            case V_MAT4: renderList.shader.setMat4(mat4Uniforms.Get(uniformHandle), uniformInfo.id); break;
            case V_MAT3: renderList.shader.setMat3(mat3Uniforms.Get(uniformHandle), uniformInfo.id); break;
            case V_MAT2: renderList.shader.setMat2(mat2Uniforms.Get(uniformHandle), uniformInfo.id); break;

            case V_VEC4: renderList.shader.setVec4(vec4Uniforms.Get(uniformHandle), uniformInfo.id); break;
            case V_VEC3: renderList.shader.setVec3(vec3Uniforms.Get(uniformHandle), uniformInfo.id); break;
            case V_VEC2: renderList.shader.setVec2(vec2Uniforms.Get(uniformHandle), uniformInfo.id); break;

            case V_FLOAT: renderList.shader.setFloat(floatUniforms.Get(uniformHandle), uniformInfo.id); break;
            case V_INT: renderList.shader.setInt(intUniforms.Get(uniformHandle), uniformInfo.id); break;

            case V_TEXTURE: 
                renderList.shader.setInt(textureUniforms.Get(uniformHandle).order, uniformInfo.id); 
                glActiveTexture(GL_TEXTURE0 + textureUniforms.Get(uniformHandle).order);
                glBindTexture(GL_TEXTURE_2D, textureUniforms.Get(uniformHandle).id);
            break;
            case V_CUBEMAP: renderList.shader.setInt(cubeMapUniforms.Get(uniformHandle).order, uniformInfo.id); 
                glActiveTexture(GL_TEXTURE0 + cubeMapUniforms.Get(uniformHandle).order);
                glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMapUniforms.Get(uniformHandle).id);
            break;
            }
        }

        //for(i32 j = 1; j < renderList.materials.genIndexes.size(); j++)
        for(i32 j = 1; j < renderList.models.data.size(); j++)
        {
            //if(!renderList.materials.HasIndex(j)) continue;
            if(!renderList.models.HasIndex(j)) continue;
            for(i32 k = 0; k < renderList.materials.arraySize; k++)
            {
                //renderList.shader.();
                //UniformHandle uniformHandle = renderList.materials.Get(renderList.materials.genIndexes[j], k);
                //UniformHandle uniformHandle = renderList.materials.data[j * renderList.materials.arraySize + k];//renderList.materials.Get(renderList.models., k);
                UniformHandle uniformHandle = renderList.materials.data[renderList.models.data[j].materialHandle.index * renderList.materials.arraySize + k];//renderList.materials.Get(renderList.models., k);
                UniformInfo uniformInfo = renderList.uniforms[k];
                
                switch (uniformInfo.type)
                {
                case V_MAT4: renderList.shader.setMat4(mat4Uniforms.Get(uniformHandle), uniformInfo.id); break;
                case V_MAT3: renderList.shader.setMat3(mat3Uniforms.Get(uniformHandle), uniformInfo.id); break;
                case V_MAT2: renderList.shader.setMat2(mat2Uniforms.Get(uniformHandle), uniformInfo.id); break;

                case V_VEC4: renderList.shader.setVec4(vec4Uniforms.Get(uniformHandle), uniformInfo.id); break;
                case V_VEC3: renderList.shader.setVec3(vec3Uniforms.Get(uniformHandle), uniformInfo.id); break;
                case V_VEC2: renderList.shader.setVec2(vec2Uniforms.Get(uniformHandle), uniformInfo.id); break;

                case V_FLOAT: renderList.shader.setFloat(floatUniforms.Get(uniformHandle), uniformInfo.id); break;
                case V_INT: renderList.shader.setInt(intUniforms.Get(uniformHandle), uniformInfo.id); break;

                case V_TEXTURE: 
                    renderList.shader.setInt(textureUniforms.Get(uniformHandle).order, uniformInfo.id); 
                    glActiveTexture(GL_TEXTURE0 + textureUniforms.Get(uniformHandle).order);
                    glBindTexture(GL_TEXTURE_2D, textureUniforms.Get(uniformHandle).id);
                break;
                case V_CUBEMAP: renderList.shader.setInt(cubeMapUniforms.Get(uniformHandle).order, uniformInfo.id); 
                    glActiveTexture(GL_TEXTURE0 + cubeMapUniforms.Get(uniformHandle).order);
                    glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMapUniforms.Get(uniformHandle).id);
                break;
                }
            }
            
            renderList.models.data[j].Draw();
        }
    }
}

void Renderer::SetupImguiFrame()
{
  ImGuiIO& io = ImGui::GetIO(); (void)io;
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
	io.MousePos = ImVec2(input.mouseXPos, input.mouseYPos);

  ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplSDL3_NewFrame();
	ImGui::NewFrame();
}

void Renderer::EndImguiFrame()
{
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    ImGui::Render();
	  glViewport(0, 0, (int)io.DisplaySize.x, (int)io.DisplaySize.y);
	  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    ImGui::UpdatePlatformWindows();
    ImGui::RenderPlatformWindowsDefault();
}

Texture Renderer::CreateTexture(i32 width, i32 height, vec4 color, TextureInfo info, u32 order)
{
    Texture texture;
    texture.width = width;
    texture.height = height;
    texture.order = order;
    texture.info = info;

    std::vector<float> data;
    i32 channelCount = info.channelCount;
    data.resize(width * height * channelCount);

    for (int i = 0; i < width * height; ++i) {
        for(int c = 0; c < channelCount; c++)
        {
            data[i * channelCount + c] = color[c]; 
        }
    }

    glGenTextures(1, &texture.id);
    glBindTexture(GL_TEXTURE_2D, texture.id);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, info.wrapS);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, info.wrapT);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, info.minFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, info.magFiler);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        info.internalFormat,//GL_RGB32F,//GL_RGBA32F, 
        width,
        height,
        0,
        info.format,//GL_RGB,
        info.colorDataType,//GL_FLOAT,
        data.data()
    );        
    if(info.generateMipMaps) glGenerateMipmap(GL_TEXTURE_2D);

    glBindTexture(GL_TEXTURE_2D, 0);

    return texture;
}

CPUTexture Renderer::CreateCPUTexture(i32 width, i32 height, i32 patternSize, vec4 color1, vec4 color2, TextureInfo info, u32 order)
{
    CPUTexture cpuTexture = {};
    cpuTexture.width = width;
    cpuTexture.height = height;
    cpuTexture.order = order;
    cpuTexture.info = info;
    i32 channelCount = info.channelCount;
    cpuTexture.data.resize(width * height * channelCount);

    for (int y = 0; y < height; y++) 
    {
        for (int x = 0; x < width; x++) 
        {
            int index = (x + y * width) * channelCount;
            if(((x / patternSize) + (y / patternSize)) % 2 == 0)
            {
                for(int c = 0; c < channelCount; c++)
                {
                    cpuTexture.data[index + c] = color1[c];
                }

                //cpuTexture.data[index + 0] = color1.r; 
                //cpuTexture.data[index + 1] = color1.g; 
                //cpuTexture.data[index + 2] = color1.b; 
                //cpuTexture.data[index + 3] = color1.a; 
            }
            else
            {
                for(int c = 0; c < channelCount; c++)
                {
                    cpuTexture.data[index + c] = color2[c];
                }
 
                //cpuTexture.data[index + 0] = color2.r; 
                //cpuTexture.data[index + 1] = color2.g; 
                //cpuTexture.data[index + 2] = color2.b; 
                //cpuTexture.data[index + 3] = color2.a; 
            }
        }
    }

   

    /*
    for (int i = 0; i < width * height; ++i) {
        
        cpuTexture.data[i * 4 + 0] = color.r; 
        cpuTexture.data[i * 4 + 1] = color.g;
        cpuTexture.data[i * 4 + 2] = color.b;
        cpuTexture.data[i * 4 + 3] = color.a;
    }
    */

    glGenTextures(1, &cpuTexture.id);
    glBindTexture(GL_TEXTURE_2D, cpuTexture.id);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, info.wrapS);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, info.wrapT);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, info.minFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, info.magFiler);
    
    //PARAMETRIZE
    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        info.internalFormat,//GL_RGB32F,//GL_RGBA32F, GL_RGBA
        width,
        height,
        0,
        info.format,//GL_RGBA32F,
        info.colorDataType,//GL_FLOAT,
        cpuTexture.data.data()
    );    
    if(info.generateMipMaps) glGenerateMipmap(GL_TEXTURE_2D);

    glBindTexture(GL_TEXTURE_2D, 0);

    return cpuTexture; 
   
}

CPUTexture Renderer::CreateCPUTexture(i32 width, i32 height, vec4 color, TextureInfo info, u32 order)
{
    CPUTexture cpuTexture = {};
    cpuTexture.width = width;
    cpuTexture.height = height;
    cpuTexture.order = order;
    i32 channelCount = info.channelCount;
    cpuTexture.data.resize(width * height * channelCount);
    cpuTexture.info = info;
    
    for (int i = 0; i < width * height; ++i) {
        for(int c = 0; c < channelCount; c++)
        {
            cpuTexture.data[i * channelCount + c] = color[c]; 
        }
    }


    glGenTextures(1, &cpuTexture.id);
    glBindTexture(GL_TEXTURE_2D, cpuTexture.id);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, info.wrapS);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, info.wrapT);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, info.minFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, info.magFiler);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        info.internalFormat,//GL_RGB32F,//GL_RGBA32F, 
        width,
        height,
        0,
        info.format,//GL_RGB,
        info.colorDataType,//GL_FLOAT,
        cpuTexture.data.data()
    );    
    if(info.generateMipMaps) glGenerateMipmap(GL_TEXTURE_2D);

    glBindTexture(GL_TEXTURE_2D, 0);

    return cpuTexture; 
}

CPUTexture Renderer::CreateCPUTexture(i32 width, i32 height, const float* data, TextureInfo info, i32 order)
{
    std::vector<float> convertedData {data, data + width * height * info.channelCount};

    CPUTexture cpuTexture = {};
    cpuTexture.width = width;
    cpuTexture.height = height;
    cpuTexture.order = order;
    cpuTexture.data = convertedData;
    cpuTexture.info = info;
    glGenTextures(1, &cpuTexture.id);
    glBindTexture(GL_TEXTURE_2D, cpuTexture.id);

    /*
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    */ 

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, info.wrapS);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, info.wrapT);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, info.minFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, info.magFiler);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        info.internalFormat,//GL_RGB32F,//GL_RGBA32F, 
        width,
        height,
        0,
        info.format,//GL_RGB,
        info.colorDataType,//GL_FLOAT,
        cpuTexture.data.data()
    );
    if(info.generateMipMaps) glGenerateMipmap(GL_TEXTURE_2D);

    glBindTexture(GL_TEXTURE_2D, 0);

    return cpuTexture; 
}

void Renderer::UpdateCPUTexture(const CPUTexture& cpuTexture, GLenum texType, GLenum dataType)
{
    glBindTexture(GL_TEXTURE_2D, cpuTexture.id);

    glTexSubImage2D(
        GL_TEXTURE_2D,
        0,
        0,
        0,
        cpuTexture.width,
        cpuTexture.height,
        texType,
        dataType,
        cpuTexture.data.data()
    );

    glBindTexture(GL_TEXTURE_2D, 0);
}

void Renderer::ResizeTexture(CPUTexture& cpuTexture, i32 width, i32 height, ResizeMode resizeMode)
{
    std::vector<float> data;
    data.resize(width * height * 4);

    for(i32 y = 0; y < height; y++)
    {
        for(i32 x = 0; x < width; x++)
        {
            i32 tX = (x / (f32)width) * cpuTexture.width; 
            i32 tY = (y / (f32)height) * cpuTexture.height;
          
            i32 dstIndex = (x + y * width) * 4;
            vec4 col = vec4(0);

            if(resizeMode == ONE_TO_ONE)
            {
                i32 srcIndex = (tX + tY * cpuTexture.width) * 4;
                //if(tX >= cpuTexture.width || tY > cpuTexture.height) std::cout<<"TX: "<<tX<< " TY: "<<tY<<std::endl;
                //if(srcIndex >= cpuTexture.data.size()) 
                //{
                    //std::cout<<"calctX: "<< (x / (f32)width) << "   calctY: " << (y / (f32)height) << std::endl;
                    //std::cout<<"tX: "<<tX<<" tY: "<<tY<<std::endl;
                    //std::cout<<"srcIndex: " << srcIndex << std::endl;
                //}
                //if(dstIndex >= data.size()) std::cout<<"dstIndex: " << dstIndex << std::endl;
                col.r = cpuTexture.data[srcIndex + 0];
                col.g = cpuTexture.data[srcIndex + 1];
                col.b = cpuTexture.data[srcIndex + 2];
                col.a = cpuTexture.data[srcIndex + 3];
            }
            else if (resizeMode == AVERAGE_LINEAR)
            {
                //std::cout<<"YE"<<std::endl;

                for(i32 aTY = tY - 1; aTY <= tY + 1; aTY++)
                {
                    for(i32 aTX = tX - 1; aTX <= tX + 1; aTX++)
                    {
                        if(aTX < 0 || aTY < 0 || aTX >= cpuTexture.width || aTY >= cpuTexture.height) continue;

                        i32 srcIndex = (aTX + aTY * cpuTexture.width) * 4;
                        col.r += cpuTexture.data[srcIndex + 0];
                        col.g += cpuTexture.data[srcIndex + 1];
                        col.b += cpuTexture.data[srcIndex + 2];
                        col.a += cpuTexture.data[srcIndex + 3];
                    }
                }

                col /= 9.0f;
                
                //if(tX >= cpuTexture.width || tY > cpuTexture.height) std::cout<<"TX: "<<tX<< " TY: "<<tY<<std::endl;
                //if(srcIndex >= cpuTexture.data.size()) 
                //{
                    //std::cout<<"calctX: "<< (x / (f32)width) << "   calctY: " << (y / (f32)height) << std::endl;
                    //std::cout<<"tX: "<<tX<<" tY: "<<tY<<std::endl;
                    //std::cout<<"srcIndex: " << srcIndex << std::endl;
                //}
                //if(dstIndex >= data.size()) std::cout<<"dstIndex: " << dstIndex << std::endl;

              }
            data[dstIndex + 0] = col.r;
            data[dstIndex + 1] = col.g;
            data[dstIndex + 2] = col.b;
            data[dstIndex + 3] = col.a;
        }
    }
    
    cpuTexture.width = width;
    cpuTexture.height = height;
    cpuTexture.data = data;
    glBindTexture(GL_TEXTURE_2D, cpuTexture.id);
    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA32F,
        width,
        height,
        0,
        GL_RGBA,
        GL_FLOAT,
        cpuTexture.data.data()
    );
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Renderer::AddPointLight(PointLight pointLight, PointLightHandle* pointLightHandle)
{
    if(lightCount >= MAX_POINT_LIGHTS)
    {
        std::cout<<"Attempting to add a Point Light unsuccessful. Point Light count is at max."<<std::endl;
        return;
    }

    *pointLightHandle = {lightCount};
    pointLightHandles.push_back(pointLightHandle);
    pointLights[lightCount] = pointLight;
    lightCount++;
    size_t firstElementAt = (lightCount - 1) * sizeof(glm::vec4) * 3;
    size_t secondElementAt = firstElementAt + sizeof(glm::vec4);
    size_t thirdElementAt = secondElementAt + sizeof(glm::vec4);
    glBufferSubData(GL_UNIFORM_BUFFER, firstElementAt, sizeof(glm::vec4), glm::value_ptr(pointLights[lightCount - 1].position));
    glBufferSubData(GL_UNIFORM_BUFFER, secondElementAt, sizeof(glm::vec4), glm::value_ptr(pointLights[lightCount - 1].color));
    glBufferSubData(GL_UNIFORM_BUFFER, thirdElementAt, sizeof(glm::vec4), (void *)(&pointLights[lightCount - 1].intensity));
    glBufferSubData(GL_UNIFORM_BUFFER, 3 * 128 * sizeof(glm::vec4), sizeof(int), (void *)&lightCount);
}

void Renderer::UpdatePointLight(PointLight pointLight, PointLightHandle pointLightHandle)
{
    i32 index = pointLightHandle.index;
    pointLights[index] = pointLight;

    size_t firstElementAt = index * sizeof(glm::vec4) * 3;
    size_t secondElementAt = firstElementAt + sizeof(glm::vec4);
    size_t thirdElementAt = secondElementAt + sizeof(glm::vec4);
    glBufferSubData(GL_UNIFORM_BUFFER, firstElementAt, sizeof(glm::vec4), glm::value_ptr(pointLights[index].position));
    glBufferSubData(GL_UNIFORM_BUFFER, secondElementAt, sizeof(glm::vec4), glm::value_ptr(pointLights[index].color));
    glBufferSubData(GL_UNIFORM_BUFFER, thirdElementAt, sizeof(glm::vec4), (void *)(&pointLights[index].intensity));
}

void Renderer::SetShadow(Shader shader)
{
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, depthMap);

    shader.setMat4("lightSpaceMatrix", lightSpaceMatrix);
    shader.setVec3("lightPos", lightPos);
}

void Renderer::SetMaterial(std::string name, ModelHandle modelHandle)
{
    Model& modelRender = models.Get(modelHandle);
    if(resources.materials.find(name) == resources.materials.end())
    {
        std::cout<<"Material couldn't be set, Material: "<< name <<" not found."<<std::endl;
        return;
    }

    Material material = resources.materials[name];
    SetMaterial(material, modelRender);
    /*
    modelRender.uniformVec3["material.ambient"] = material.ambient;
    modelRender.uniformVec3["material.diffuse"] = material.diffuse;
    modelRender.uniformVec3["material.specular"] = material.specular;
    modelRender.uniformVec3["material.emmision"] = material.emmision;
    modelRender.uniformF32["material.shininess"] = material.shininess;
    */
}

void Renderer::SetMaterial(std::string name, Model& modelRender)
{
    if(resources.materials.find(name) == resources.materials.end())
    {
        std::cout<<"Material couldn't be set, Material: "<< name <<" not found."<<std::endl;
        return;
    }

    Material material = resources.materials[name];
    SetMaterial(material, modelRender);
    /*
    modelRender.uniformVec3["material.ambient"] = material.ambient;
    modelRender.uniformVec3["material.diffuse"] = material.diffuse;
    modelRender.uniformVec3["material.specular"] = material.specular;
    modelRender.uniformVec3["material.emmision"] = material.emmision;
    modelRender.uniformF32["material.shininess"] = material.shininess;
    */
}

void Renderer::SetMaterial(Material material, ModelHandle modelHandle)
{
    Model& modelRender = models.Get(modelHandle);

    SetMaterial(material, modelRender);
    /*
    modelRender.uniformVec3["material.ambient"] = material.ambient;
    modelRender.uniformVec3["material.diffuse"] = material.diffuse;
    modelRender.uniformVec3["material.specular"] = material.specular;
    modelRender.uniformVec3["material.emmision"] = material.emmision;
    modelRender.uniformF32["material.shininess"] = material.shininess;
    */
}

void Renderer::SetMaterial(Material material, Model& modelRender)
{
    //modelRender.uniformVec3["material.ambient"] = material.ambient;
    //modelRender.uniformVec3["material.diffuse"] = material.diffuse;
    //modelRender.uniformVec3["material.specular"] = material.specular;
    //modelRender.uniformVec3["material.emmision"] = material.emmision;
    //modelRender.uniformF32["material.shininess"] = material.shininess;
}

void Renderer::SetMaterialPBR(std::string name, ModelHandle modelH)
{
    Model& model = renderer.GetModel(modelH);
    SetMaterialPBR(name, model);
}

void Renderer::SetMaterialPBR(std::string name, Model& model)
{
    if(resources.materialsPBR.find(name) == resources.materialsPBR.end())
    {
        std::cout<<"Material couldn't be set, Material: "<< name <<" not found."<<std::endl;
        return;
    }

    MaterialPBR material = resources.materialsPBR[name];
    //model.uniformVec3["albedo"] = material.albedo;
    //model.uniformF32["ao"] = material.ao;
    //model.uniformF32["metallic"] = material.metallic;
    //model.uniformF32["roughness"] = material.roughness;
}

void Renderer::InitShadow()
{
    glGenFramebuffers(1, &depthMapFBO);
    // create depth texture
    glGenTextures(1, &depthMap);
    glBindTexture(GL_TEXTURE_2D, depthMap);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    //glTexImage2D(GL_TEXTURE_2D, 0, GL_RG32F, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    //glTexImage2D(GL_TEXTURE_2D, 0, GL_RG32F, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_RG, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
    // attach depth texture as FBO's depth buffer
    glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMap, 0);
    //glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, depthMap, 0);
    glDrawBuffer(GL_NONE);
    //glDrawBuffer(GL_COLOR_ATTACHMENT0);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    f32 nearPlane = 0.1f, farPlane = 1000.0f;
    f32 size = 1000.0f;
    glm::mat4 lightProjection = glm::ortho(-size, size, -size, size, nearPlane, farPlane); ;

    lightPos = glm::vec3(20, 10, 20);
    glm::mat4 lightView = glm::lookAt(lightPos, glm::vec3(10, 0, 10), glm::vec3(0.0, 1.0, 0.0));
    lightSpaceMatrix = lightProjection * lightView;
}

void Renderer::InitImgui()
{
    // Setup Dear ImGui context
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	// Setup Dear ImGui style
	ImGui::StyleColorsDark();
	//ImGui::StyleColorsLight();

	const char* glslVersion = "#version 410";
	// Setup Platform/Renderer backends
	ImGui_ImplSDL3_InitForOpenGL(window.window, window.context);
	ImGui_ImplOpenGL3_Init(glslVersion);

  ImGuiStyle& style = ImGui::GetStyle();
}

u32 Renderer::HDRToCubeMap(u32 hdrTexture, i32 width, i32 height)
{
    unsigned int envCubemap;
    glGenTextures(1, &envCubemap);
    glBindTexture(GL_TEXTURE_CUBE_MAP, envCubemap);
    for (unsigned int i = 0; i < 6; ++i)
    {
        // note that we store each face with 16 bit floating point values
        //glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB16F, 
        //            width, height, 0, GL_RGB, GL_FLOAT, nullptr);

        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB16F, 
                    1024, 1024, 0, GL_RGB, GL_FLOAT, nullptr);
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    equirectToCubeMapShader.use();
    equirectToCubeMapShader.setInt("equirectangularMap", 0);
    equirectToCubeMapShader.setMat4("projection", captureProjection);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, hdrTexture);

    glViewport(0, 0, 1024, 1024); // don't forget to configure the viewport to the capture dimensions.
    glBindFramebuffer(GL_FRAMEBUFFER, captureFBO);
    glCullFace(GL_FRONT);
    for (unsigned int i = 0; i < 6; ++i)
    {
        equirectToCubeMapShader.setMat4("view", captureViews[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                            GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, envCubemap, 0);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        //skyboxModel.Draw();
        models.Get(skyboxModelHandle).Draw();
    }
    glCullFace(GL_BACK);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);  

    return envCubemap;
}

u32 Renderer::HDRToCubeMapIrradiance(u32 cubeMapID, i32 width, i32 height)
{
    unsigned int envCubemap;
    glGenTextures(1, &envCubemap);
    glBindTexture(GL_TEXTURE_CUBE_MAP, envCubemap);
    for (unsigned int i = 0; i < 6; ++i)
    {
        // note that we store each face with 16 bit floating point values
        //glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB16F, 
        //            width, height, 0, GL_RGB, GL_FLOAT, nullptr);

        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB16F, 
                    64, 64, 0, GL_RGB, GL_FLOAT, nullptr);
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    equirectToIrradianceShader.use();
    equirectToIrradianceShader.setInt("equirectangularMap", 0);
    equirectToIrradianceShader.setMat4("projection", captureProjection);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMapID);

    glViewport(0, 0, 64, 64); // don't forget to configure the viewport to the capture dimensions.
    glBindFramebuffer(GL_FRAMEBUFFER, captureFBO);
    glCullFace(GL_FRONT);
    for (unsigned int i = 0; i < 6; ++i)
    {
        equirectToIrradianceShader.setMat4("view", captureViews[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, 
                            GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, envCubemap, 0);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        //skyboxModel.Draw();
        models.Get(skyboxModelHandle).Draw();
    }
    glCullFace(GL_BACK);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);  

    return envCubemap;
}

void Renderer::InitUBOs()
{
    for(auto& shader : resources.shaders)
    {
        u32 uniformBlockIndex = glGetUniformBlockIndex(shader.second.ID, "ProjectionView");
        if (uniformBlockIndex == GL_INVALID_INDEX) continue;
        glUniformBlockBinding(shader.second.ID, uniformBlockIndex, 0);
        uniformBlockIndex = glGetUniformBlockIndex(shader.second.ID, "PointLights");
        if (uniformBlockIndex == GL_INVALID_INDEX) continue;
        glUniformBlockBinding(shader.second.ID, uniformBlockIndex, 1);
        //PointLightsPBR
    }
    
    glGenBuffers(1, &uboProjectionView);

    glBindBuffer(GL_UNIFORM_BUFFER, uboProjectionView);
    glBufferData(GL_UNIFORM_BUFFER, 2 * sizeof(glm::mat4), NULL, GL_STATIC_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);

    glBindBufferRange(GL_UNIFORM_BUFFER, 0, uboProjectionView, 0, 2 * sizeof(glm::mat4));
    glBindBuffer(GL_UNIFORM_BUFFER, uboProjectionView);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(glm::mat4), glm::value_ptr(perspectiveProjection));    
    glBufferSubData(GL_UNIFORM_BUFFER, sizeof(glm::mat4), sizeof(glm::mat4), glm::value_ptr(camera->GetViewMatrix()));

    glGenBuffers(1, &uboPointLights);

    //128 Is max light count
    size_t size = 3 * MAX_POINT_LIGHTS * sizeof(glm::vec4) + sizeof(int);
    glBindBuffer(GL_UNIFORM_BUFFER, uboPointLights);
    glBufferData(GL_UNIFORM_BUFFER, size, NULL, GL_STATIC_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);

    glBindBufferRange(GL_UNIFORM_BUFFER, 1, uboPointLights, 0, size);
    glBindBuffer(GL_UNIFORM_BUFFER, uboPointLights);
    glBufferSubData(GL_UNIFORM_BUFFER, 3 * MAX_POINT_LIGHTS * sizeof(glm::vec4) , sizeof(int), &lightCount);    
}

void Renderer::SetUBOs()
{
    glBindBuffer(GL_UNIFORM_BUFFER, uboProjectionView);
    glBufferSubData(GL_UNIFORM_BUFFER, sizeof(glm::mat4), sizeof(glm::mat4), glm::value_ptr(camera->GetViewMatrix()));
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
}
