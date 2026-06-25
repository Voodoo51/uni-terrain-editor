#include "ComputeShader.h"
#include <Resources.h>

Resources resources;

//Texture LoadTexture(std::string path, bool mipMap = false);
Texture LoadTexture(unsigned char* textureData, size_t textureSize, bool mipMap = false);

void Resources::Init()
{
    InitModels();
    InitShaders();
    //This needs to be done this way because Resources are initialized before renderer and resources need some of the renderer functionality (specifially in cubemaps)
    renderer.skyboxShader = Resources::shaders["skybox"];
    //renderer.skyboxModel = Model(Primitive::CUBE, renderer.skyboxShader, Transform(), noLight);
    //renderer.skyboxModel = renderer.GetModel(renderer.CreateModel("Cube", "skybox", Transform(), noLight));//Model(GetModelDataHandle("Cube"), std::string("skybox"), Transform(), noLight);
    renderer.equirectToCubeMapShader = Resources::shaders["equirectangular_to_cubemap"];
    renderer.equirectToIrradianceShader = Resources::shaders["equirectangular_to_cubemap_irradiance"];

    glGenFramebuffers(1, &renderer.captureFBO);
    glGenRenderbuffers(1, &renderer.captureRBO);

    glBindFramebuffer(GL_FRAMEBUFFER, renderer.captureFBO);
    glBindRenderbuffer(GL_RENDERBUFFER, renderer.captureRBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, 1024, 1024);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, renderer.captureRBO);
    InitMaterials();
    InitMaterialsPBR();
    InitTextures();
    //InitCubeMaps(); TODO():
}

void Resources::AddMaterial(std::string& name, Material material)
{
    materials[name] = material;
}

void Resources::AddModelData(ModelData modelData, std::string name)
{
    if(HasModel(name))
    {
        std::cout<<"ModelData with name: "<<name <<"already exists. Not creating new one!"<<std::endl;
        return;
    }

    models[name] = modelsData.size();
    modelsData.push_back(modelData);
}

void Resources::ChangeModelData(ModelData modelData, std::string name)
{
    if(!HasModel(name))
    {
        std::cout<<"Can't change name ModelData with name: "<< name <<" doesn't exists. "<<std::endl;
        return;
    }

    modelsData[models[name]] = modelData;
}

bool Resources::HasModel(std::string name)
{
    if(models.find(name) != models.end())
    {
        return true;
    }

    return false;
}

void Resources::InitModels()
{
    modelsData.push_back(ModelData(Primitive::CUBE));
    modelsData.push_back(ModelData(Primitive::PLANE));
    modelsData.push_back(ModelData(Primitive::ICOSPHERE));
    modelsData.push_back(ModelData(Primitive::ICOSPHERE_SUB));
    //modelsData.push_back(ModelData("C:/VSC Projects/cpp/VDENG/Models/Tree.glb"));
    unsigned char* treeTextureData;
    size_t treeTextureSize;
    //modelsData.push_back(ModelData("Models/Tree.glb", &treeTextureData, &treeTextureSize));
    //textures["Tree"] = LoadTexture(treeTextureData, treeTextureSize);
    //textures["TreeCutoff"] = LoadTexture("Textures/TreeCutoff.png");
    models["Cube"] = 0;
    models["Plane"] = 1;
    models["Icosphere"] = 2;
    models["Icosphere_Sub"] = 3;
    //models["SnowTree"] = ModelData("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Models/Snow_Tree_01.glb");
    models["Tree"] = 4;
}

ModelData& Resources::GetModelData(ModelDataHandle modelDataHandle)
{
    return modelsData[modelDataHandle.index];
}

ModelDataHandle Resources::GetModelDataHandle(std::string name)
{
    if(models.find(name) == models.end())
    {
        std::cout<<"Model: "<<name<<" doesn't exist."<<std::endl;
    }

    return { models[name] };
}

ModelDataHandle Resources::GetModelDataHandleByRef(std::string& name)
{
    if(models.find(name) == models.end())
    {
        std::cout<<"Model: "<<name<<" doesn't exist."<<std::endl;
    }

    return { models[name] };
}

//Things may broke if uniforms are not declared in one line (you're a retard if you declare it in 2 lines tho)
//So, you need to define every variable in one line. The same goes for struct variables.
//OK!
//uniform DirectionaLight dirLight
//{
// vec3 ambient;
//};
//NOT OK!
//uniform DirectionalLight dirLight { vec3 ambient; };
void Resources::InitShaders()
{
    std::string path = "Shaders/";

    //There is an assumption that only a framgent shader can lack a vertex shader but not vice versa
    std::unordered_map<std::string, std::string> vertexShaders;
    std::unordered_map<std::string, std::string> fragmentShaders;
    std::unordered_map<std::string, std::unordered_map<std::string, UniformType>> uniforms;


    auto GetUniformType = [](std::string& word)
    {
        if(word.compare("mat4") == 0) return V_MAT4;
        if(word.compare("mat3") == 0) return V_MAT3;
        if(word.compare("mat2") == 0) return V_MAT2;
        if(word.compare("vec4") == 0) return V_VEC4;
        if(word.compare("vec3") == 0) return V_VEC3;
        if(word.compare("vec2") == 0) return V_VEC2;
        if(word.compare("float") == 0) return V_FLOAT;
        if(word.compare("int") == 0) return V_INT;
        if(word.compare("sampler2D") == 0) return V_TEXTURE;
        if(word.compare("samplerCube") == 0) return V_CUBEMAP;

        //std::cout<<"NOT A TYPE: "<<word<<std::endl;
        return V_STRUCT;
        //assert(0);
    };

    //Make a general use split later on please.
    auto Split = [](std::string& line, i32& index)
    {
        std::string word = "";
        
        char c = ' ';
        while((c != ' ' || word.size() == 0) && index < line.size())
        {
            c = line[index];

            if(c == ' ')
            {
                index++;
                continue;
            }
            //https://encrypted-tbn0.gstatic.com/images?q=tbn:ANd9GcREQJ6cuANbiGst7AZE6eofC0GoGWW1UkswLQ&s
            if(c == '[')
            {
                index++;
                return word;
            }
            //This might not be needed actually.
            if(c == ';'|| c == ']')
            {
                return word;
            }

            word += c;
            index++;
        }

        return word;
    };    
    
    for (const auto & entry : std::filesystem::directory_iterator(path))
    {
        //std::ifstream settingsFile(entry.path(), std::ios::binary);
        //std::cout<<entry.path().filename()<<std::endl;
        std::string s = entry.path().filename().string();
        i32 i = s.size() - 1;
        //Shaders must have a name convention, _vs indicates vertex shader, _fs indicates fragment shader
        std::string key = s.substr(0, i - 7);
        std::string suffix = s.substr(i - 7, 3);
        std::cout<<"key:"<<key<<std::endl;
        if(suffix.compare("_vs") == 0)
        {
            vertexShaders[key] = entry.path().string();
        }
        else if(suffix.compare("_fs") == 0)
        {
            fragmentShaders[key] = entry.path().string();
        }
        //std::cout<<key<<std::endl;
        //std::cout<<s[i - 6]<< s[i - 5]<< s[i - 4]<< s[i - 3]<< s[i - 2]<< s[i - 1]<< s[i - 0]<<std::endl;
    }
    
    for(auto fragmentShader : fragmentShaders)
    {
        Shader shader;
        const char* vertexPath;
        const char* fragmentPath = fragmentShader.second.c_str();
        if(vertexShaders.find(fragmentShader.first) == vertexShaders.end())
        {
            std::cout<<"Vertex Shader not found for Fragment Shader: "<<fragmentShader.first<<". Setting Vertex Shader to basic."<<std::endl;
            std::cout<<"VS: "<< "basic_vs.glsl" << " FS: " << fragmentShader.second<< std::endl;
            vertexPath = vertexShaders["basic"].c_str();
        }
        else
        {
            std::cout<<"VS: "<< vertexShaders[fragmentShader.first]<< " FS: " << fragmentShader.second<< std::endl;
            vertexPath = vertexShaders[fragmentShader.first].c_str();
        }

        shaders[fragmentShader.first] = Shader(vertexPath, fragmentPath);
        shaders[fragmentShader.first].name = fragmentShader.first; 
        std::ifstream vertexShaderCode(vertexPath);
        std::ifstream fragmentShaderCode(fragmentPath);

        RenderList renderList;
        std::unordered_map<std::string, std::vector<UniformInfo>> structs;
        std::unordered_map<std::string, int> preprocessorInts;

        auto GetUniform = [&](std::string& line, std::string& name, UniformType& type)
        {
            //Skipping "uniform"
            i32 index = line.find('m') + 1;
            if(index > line.size())
            {
                std::cout<<"GETTING SHADER UNIFORM ERROR."<<std::endl;
                assert(0);
            }

            std::string typeString = Split(line, index);
            type = GetUniformType(typeString);
            name = Split(line, index);

            //std::cout<<typeString<<std::endl;
            //std::cout<<name<<std::endl;
        };
        auto GetUniformArray = [&](std::string& line, std::string& name, UniformType& type, i32& arraySize)
        {
            //Skipping "uniform"
            i32 index = line.find('m') + 1;
            if(index > line.size())
            {
                std::cout<<"GETTING SHADER UNIFORM ERROR."<<std::endl;
                assert(0);
            }

            std::string typeString = Split(line, index);
            type = GetUniformType(typeString);
            name = Split(line, index);
            std::string sizeString = Split(line, index);

            std::string::const_iterator it = sizeString.begin();

            while (it != sizeString.end() && std::isdigit(*it)) ++it;

            if(it == sizeString.end())
            {
                arraySize = atoi(sizeString.c_str());
            }
            else
            {
                arraySize = preprocessorInts[sizeString];
            }

            //std::cout<<typeString<<std::endl;
            //std::cout<<name<<std::endl;
            //std::cout<<arraySize<<std::endl;
        };

        auto AddStructName = [&](std::string& line)
        {
            i32 index = line.find('c') + 2;
            std::string structName = Split(line, index);
            return structName;
        };

        std::string types[5] = {"vec", "mat", "float", "int", "sampler"};
        auto AddStructVariable = [&](std::string& line, std::string& structName)
        {
            for(i32 i = 0; i < 5; i++)
            {
                if(line.find(types[i]) != std::string::npos)
                {
                    i32 index = 0;
                    std::string typeString = Split(line, index);
                    std::string name = Split(line, index);
                    UniformType type = GetUniformType(typeString);
                    structs[structName].push_back({name, type});
                    break;                    
                }
            }
        };

        auto AddUniformToRenderList = [&](std::string& line)
        {
            UniformType type;
            std::string uniformName;
            GetUniform(line, uniformName, type);
            bool isStatic = (line.find("//!static") != std::string::npos);
            if(type == UniformType::V_STRUCT)
            {
                i32 index = line.find("m") + 1;
                std::string structName = Split(line, index);
                if(structs.find(structName) == structs.end())
                {
                    std::cout<<"Struct: "<<structName<<" not found."<< " Check "<<fragmentShader.first<<" shader."<<std::endl;
                    return;
                } 
                uniformName += ".";
                for(i32 i = 0; i < structs[structName].size(); i++)
                {
                    std::string uniform = uniformName + structs[structName][i].name;

                    if(!isStatic)
                    {
                        if(renderList.uniformsOffsets.find(uniform) != renderList.uniformsOffsets.end()) return;

                        renderList.uniformsOffsets[uniform] = renderList.uniformsOffsets.size();
                        renderList.uniforms.push_back({uniform, structs[structName][i].type});
                    }
                    else
                    {
                        if(renderList.uniformsStatic.find(uniform) != renderList.uniformsStatic.end()) return;

                        renderList.uniformsStatic[uniform] = {0,0};
                        renderList.uniformsStaticInfo[uniformName] = {uniformName, structs[structName][i].type};
                    }
                }
            }
            else
            {
                if(!isStatic)
                {
                    if(renderList.uniformsOffsets.find(uniformName) != renderList.uniformsOffsets.end()) return;
                    renderList.uniformsOffsets[uniformName] = renderList.uniformsOffsets.size();
                    renderList.uniforms.push_back({uniformName, type});
                }
                else
                {
                    if(renderList.uniformsStatic.find(uniformName) != renderList.uniformsStatic.end()) return;

                    renderList.uniformsStatic[uniformName] = {0,0};
                    renderList.uniformsStaticInfo[uniformName] = {uniformName, type};
                }
            }
        };

        auto AddPreprocessorInt = [&](std::string& line)
        {
            i32 index = line.find("n")+2;
            std::string intName = Split(line, index);
            i32 intValue = std::stoi(Split(line, index));
            preprocessorInts[intName] = intValue;
        };

        //While maybe it won't be needed but consider optimising this shit.
        auto AddUniformArrayToRenderList = [&](std::string& line)
        {
            UniformType type;
            std::string uniformName;
            i32 arraySize;
            GetUniformArray(line, uniformName, type, arraySize);
            bool isStatic = (line.find("//!static") != std::string::npos);
            if(type == UniformType::V_STRUCT)
            {
                i32 index = line.find("m") + 1;
                std::string structName = Split(line, index);
                if(structs.find(structName) == structs.end())
                {
                    std::cout<<"Struct: "<<structName<<" not found."<< " Check "<<fragmentShader.first<<" shader."<<std::endl;
                    return;
                }
                for(i32 i = 0; i < arraySize; i++)
                {
                    for(i32 j = 0; j < structs[structName].size(); j++)
                    {
                        std::string uniform = uniformName + "[" + std::string(std::to_string(i)) + "]." + structs[structName][j].name;
                        if(!isStatic)
                        {
                            if(renderList.uniformsOffsets.find(uniform) != renderList.uniformsOffsets.end()) return;

                            renderList.uniformsOffsets[uniform] = renderList.uniformsOffsets.size();
                            renderList.uniforms.push_back({uniform, structs[structName][j].type});
                        }
                        else
                        {
                            if(renderList.uniformsStatic.find(uniform) != renderList.uniformsStatic.end()) return;

                            renderList.uniformsStatic[uniform] = {0,0};
                            renderList.uniformsStaticInfo[uniform] = {uniform, type};
                        }
                    }
                }
            }
            else
            {
                for(i32 i = 0; i < arraySize; i++)
                {
                    std::string arrayIndex = "[" + std::string(std::to_string(i)) + "]"; 
                    std::string indexedArray = uniformName + arrayIndex;

                    if(!isStatic)
                    {
                        if(renderList.uniformsOffsets.find(indexedArray) != renderList.uniformsOffsets.end()) return;

                        renderList.uniformsOffsets[indexedArray] = renderList.uniformsOffsets.size();
                        renderList.uniforms.push_back({indexedArray, type});
                    }
                    else
                    {
                        if(renderList.uniformsStatic.find(indexedArray) != renderList.uniformsStatic.end()) return;

                        renderList.uniformsStatic[indexedArray] = {0,0};
                        renderList.uniformsStaticInfo[indexedArray] = {indexedArray, type};
                    }
                }
            }
            
        };

        bool structSeekingMode = false;
        auto SetUniforms = [&](std::ifstream& code)
        {
            std::string line;
            std::string currentStructName;
            while(std::getline(code, line))
            {
                if(structSeekingMode)
                {
                    AddStructVariable(line, currentStructName);
                    if(line.find("}") != std::string::npos)
                    {
                        structSeekingMode = false;
                    }
                    continue;
                }

                //This could be optimised but it might not be needed
                if(line.find("uniform") != std::string::npos && line.find("layout(std140)") == std::string::npos)
                {
                    if(line.find("[") != std::string::npos)
                    {
                        AddUniformArrayToRenderList(line);
                    }
                    else
                    {
                        AddUniformToRenderList(line);
                    }
                }
                else if(line.find("struct") != std::string::npos)
                {
                    structSeekingMode = true;
                    currentStructName = AddStructName(line);
                }
                else if(line.find("#d") != std::string::npos) //#define
                {
                    AddPreprocessorInt(line);
                }
            }
        };

        if(vertexShaderCode.is_open())
        {
            SetUniforms(vertexShaderCode);
        }
        else
        {
            std::cerr<<"Unable to open vertex shader: "<<vertexPath<<std::endl;
        }

        if(fragmentShaderCode.is_open())
        {
            SetUniforms(fragmentShaderCode);

            /*
            std::string line;
            while(std::getline(fragmentShaderCode, line))
            {
                if(line.find("uniform") != std::string::npos && line.find("layout(std140)") == std::string::npos)
                {
                    if(line.find("[") != std::string::npos)
                    {
                        AddUniformArrayToRenderList(line);
                    }
                    else
                    {
                        AddUniformToRenderList(line);
                    }
                    //std::cout<<line<<std::endl;
                }
            }
            */
        }
        else
        {
            std::cerr<<"Unable to open vertex shader: "<<vertexPath<<std::endl;
        }

        /*
        for(auto& entry : renderList.uniforms)
        {
            std::cout<<"name: " << entry.name <<" type: " << uniformTypeString[entry.type] << std::endl;
        }
        */

        renderer.renderListOrder[fragmentShader.first] = renderer.renderListOrder.size();
        renderer.renderLists.push_back(renderList);
        vertexShaderCode.close();
        fragmentShaderCode.close();
    }

    
    for(auto& renderList : renderer.renderListOrder)
    {
        RenderList& renderListRef = renderer.renderLists[renderList.second]; 
        renderListRef.shader = shaders[renderList.first];
        renderListRef.materials.Init(renderListRef.uniforms.size(), 1000);
        renderListRef.models.Reserve(1000);
        //std::cout<<renderList.first << ": " << renderList.second << std::endl;
        //std::cout<<"STATIC UNIFORMS ----------- "<<std::endl;
        for(auto& entry : renderListRef.uniformsStaticInfo)
        {
            UniformInfo& uniformInfo = entry.second;
            //std::cout<<"name: " << uniformInfo.name <<" type: " << uniformTypeString[uniformInfo.type] << std::endl;
            uniformInfo.id = glGetUniformLocation(renderer.renderLists[renderList.second].shader.ID, uniformInfo.name.c_str());
        }

        //std::cout<<"UNIFORMS ------------------ "<<std::endl;
        for(i32 i = 0; i < renderer.renderLists[renderList.second].uniforms.size(); i++)
        {
            UniformInfo& uniformInfo = renderer.renderLists[renderList.second].uniforms[i]; 
            //std::cout<<"name: " << uniformInfo.name <<" type: " << uniformTypeString[uniformInfo.type] << " Offset: " << renderListRef.uniformsOffsets[uniformInfo.name] << std::endl;
            uniformInfo.id = glGetUniformLocation(renderer.renderLists[renderList.second].shader.ID, uniformInfo.name.c_str());
        }
    }
    

    /*
    shaders["ShadowDepth"] = Shader("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/shadow_depth_vs.glsl", "C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/shadow_depth_fs.glsl");
    shaders["Skybox"] = Shader("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/skybox_vs.glsl", "C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/skybox_fs.glsl");
    shaders["EquirectToCube"] = Shader("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/equirectangular_to_cubemap_vs.glsl", "C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/equirectangular_to_cubemap_fs.glsl");
    shaders["EquirectToCubeIrradiance"] = Shader("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/equirectangular_to_cubemap_vs.glsl", "C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/equirectangular_to_cubemap_irradiance_fs.glsl");
    
    shaders["Basic"] = Shader("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/basic_vs.glsl", "C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/basic_fs.glsl");
    shaders["BasicColor"] = Shader("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/basic_color_vs.glsl", "C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/basic_color_fs.glsl");
    shaders["BasicLight"] = Shader("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/basic_light_vs.glsl", "C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/basic_light_fs.glsl");
    shaders["ShadowDepth"] = Shader("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/shadow_depth_vs.glsl", "C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/shadow_depth_fs.glsl");
    shaders["Water"] = Shader("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/water_vs.glsl", "C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/water_fs.glsl");
    shaders["WaterPBR"] = Shader("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/water_pbr_vs.glsl", "C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/water_pbr_fs.glsl");
    shaders["Terrain"] = Shader("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/terrain_vs.glsl", "C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/terrain_fs.glsl");
    shaders["TerrainPBR"] = Shader("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/terrain_pbr_vs.glsl", "C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/terrain_pbr_fs.glsl");
    shaders["Skybox"] = Shader("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/skybox_vs.glsl", "C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/skybox_fs.glsl");
    shaders["EquirectToCube"] = Shader("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/equirectangular_to_cubemap_vs.glsl", "C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/equirectangular_to_cubemap_fs.glsl");
    shaders["EquirectToCubeIrradiance"] = Shader("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/equirectangular_to_cubemap_vs.glsl", "C:/VSC Projects/cpp/AcerolaGeneratorGJ/Shaders/equirectangular_to_cubemap_irradiance_fs.glsl");
    */
}

void Resources::InitMaterials()
{
    Material basic1 =
    { 
        glm::vec3(0.3),
        glm::vec3(0.65),
        glm::vec3(0.95),
        glm::vec3(0.1),
        4
    };

    Material test1 =
    { 
        glm::vec3(0.0),
        glm::vec3(0.25),
        glm::vec3(0.0),
        glm::vec3(0.0),
        8
    };

    materials["Basic1"] = basic1;
    materials["Test1"] = test1;
}

void Resources::InitMaterialsPBR()
{
    MaterialPBR basic1;
    basic1.albedo = glm::vec3(1.0f);
    basic1.ao = 0.9f;
    basic1.metallic = 0.5f;
    basic1.roughness = 0.5f;
    materialsPBR["Basic1"] = basic1;

    MaterialPBR basic2;
    basic2.albedo = glm::vec3(1.0f);
    basic2.ao = 1.0f;
    basic2.metallic = 0.4f;
    basic2.roughness = 0.8f;
    materialsPBR["Basic2"] = basic2;
}

Texture Resources::LoadTexture(std::string path, bool mipMap)
{
    u32 textureID = 0;
	glGenTextures(1, &textureID);
	glBindTexture(GL_TEXTURE_2D, textureID);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  if(mipMap) glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  else glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  if(mipMap) glGenerateMipmap(GL_TEXTURE_2D);
	i32 width, height, nrChannels;
	//stbi_set_flip_vertically_on_load(true);
	unsigned char* data = stbi_load(path.c_str(), &width, &height, &nrChannels, 0);
	if (data)
	{
		GLenum format;
		if (nrChannels == 1)
		{
			std::cout << path << ":" << "GL_RED" << std::endl;
			format = GL_RED;
		}
		else if (nrChannels == 3)
		{
			std::cout << path << ":" << "GL_RGB" << std::endl;
			format = GL_RGB;
		}
		else if (nrChannels == 4)
		{
			std::cout << path << ":" << "GL_RGBA" << std::endl;
			format = GL_RGBA;
		}
		
		glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
		glGenerateMipmap(GL_TEXTURE_2D);
	}
	else
	{
		std::cout << "Failed to load texture: "<< path << std::endl;
	}
	stbi_image_free(data); 
    return { textureID, 0, width, height };
}

Texture LoadTexture(unsigned char* textureData, size_t textureSize, bool mipMap)
{
    u32 textureID = 0;
	glGenTextures(1, &textureID);
	glBindTexture(GL_TEXTURE_2D, textureID);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  if(mipMap) glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  else glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  if(mipMap) glGenerateMipmap(GL_TEXTURE_2D);
	i32 width, height, nrChannels;
	//stbi_set_flip_vertically_on_load(true);

  unsigned char* data = stbi_load_from_memory(textureData, textureSize, &width, &height, &nrChannels, 4);

	if (data)
	{
		GLenum format;
		if (nrChannels == 1)
		{
			format = GL_RED;
		}
		else if (nrChannels == 3)
		{
			format = GL_RGB;
		}
		else if (nrChannels == 4)
		{
			format = GL_RGBA;
		}
		
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
		glGenerateMipmap(GL_TEXTURE_2D);
	}
	else
	{
		std::cout << "Failed to load cgltf texture. " << std::endl;
	}
	stbi_image_free(data); 
    return { textureID, 0, width, height };
}

CubeMap LoadCubeMap(std::vector<std::string>& faces)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);

    int width, height, nrChannels;
    for (unsigned int i = 0; i < faces.size(); i++)
    {
        unsigned char *data = stbi_load(faces[i].c_str(), &width, &height, &nrChannels, 0);
        if (data)
        {
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 
                         0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data
            );
            stbi_image_free(data);
        }
        else
        {
            std::cout << "Cubemap tex failed to load at path: " << faces[i] << std::endl;
            stbi_image_free(data);
        }
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    return {textureID};
}

CubeMap LoadCubeMap(std::string path)
{
    stbi_set_flip_vertically_on_load(true);
    int width, height, nrComponents;
    float *data = stbi_loadf(path.c_str(), &width, &height, &nrComponents, 0);
    unsigned int hdrTexture;
    if (data)
    {
        glGenTextures(1, &hdrTexture);
        glBindTexture(GL_TEXTURE_2D, hdrTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, width, height, 0, GL_RGB, GL_FLOAT, data); 
      
        //glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        //glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        //
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    }
    else
    {
        std::cout << "Failed to load HDR image." << std::endl;
    } 
    
    return {renderer.HDRToCubeMap(hdrTexture, width, height)};
}

void Resources::InitTextures()
{
    //textures["FileIcon"] = LoadTexture("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Textures/file_icon.png");
    textures["HeightModeIcon"] = LoadTexture("Textures/height_mode.png");
    textures["ObjectPlacementModeIcon"] = LoadTexture("Textures/object_placement_mode.png");
    textures["PaintModeIcon"] = LoadTexture("Textures/paint_mode.png");
    textures["SettingsModeIcon"] = LoadTexture("Textures/settings_mode.png");
    textures["WhiteNoise"] = LoadTexture("Textures/whiteNoise.png");
    textures["Grass"] = LoadTexture("Textures/grass02.png");

    textures["Layer1"] = LoadTexture("Textures/grass.jpg", true);
    textures["Layer2"] = LoadTexture("Textures/leafLitter.jpg", true);
    textures["Layer3"] = LoadTexture("Textures/rock.jpg", true);
    textures["Layer4"] = LoadTexture("Textures/sand.jpg", true);
    /*
    textures["Skybox1Back"] = LoadTexture("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Textures/back.jpg");
    textures["Skybox1Bottom"] = LoadTexture("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Textures/bottom.jpg");
    textures["Skybox1Front"] = LoadTexture("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Textures/front.jpg");
    textures["Skybox1Left"] = LoadTexture("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Textures/left.jpg");
    textures["Skybox1Right"] = LoadTexture("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Textures/right.jpg");
    textures["Skybox1Top"] = LoadTexture("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Textures/top.jpg");
    */
}

void Resources::InitCubeMaps()
{
  /*
    std::vector<std::string> faces = 
    {
        "C:/VSC Projects/cpp/AcerolaGeneratorGJ/Textures/right.jpg",
        "C:/VSC Projects/cpp/AcerolaGeneratorGJ/Textures/left.jpg",
        "C:/VSC Projects/cpp/AcerolaGeneratorGJ/Textures/bottom.jpg",
        "C:/VSC Projects/cpp/AcerolaGeneratorGJ/Textures/top.jpg",
        "C:/VSC Projects/cpp/AcerolaGeneratorGJ/Textures/front.jpg",
        "C:/VSC Projects/cpp/AcerolaGeneratorGJ/Textures/back.jpg"
    };

    cubeMaps["Skybox1"] = LoadCubeMap(faces);
    cubeMaps["Skybox2"] = LoadCubeMap("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Textures/qwantani_late_afternoon_puresky_1k.hdr");
    cubeMaps["Skybox3"] = LoadCubeMap("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Textures/citrus_orchard_road_puresky_1k.hdr");
    cubeMaps["Skybox4"] = LoadCubeMap("C:/VSC Projects/cpp/AcerolaGeneratorGJ/Textures/qwantani_dusk_1_puresky_1k.hdr");
    cubeMaps["Skybox4Irradiance"] = {renderer.HDRToCubeMapIrradiance(cubeMaps["Skybox4"].id, 0, 0)};
    */
}
