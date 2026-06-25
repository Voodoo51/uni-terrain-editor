#include <World.h>

World world;

void World::Generate()
{
    if(treeMaterialHandle.index != 0)
    {
        treeMaterialHandle = renderer.CreateMaterial("basic_pbr");
    }

    for(i32 t = 0; t < trees.size(); t++)
    {
        renderer.RemoveModel(trees[t]);
    }

    trees.clear();
    /*
    trees.push_back(renderer.CreateModel("Tree", "basic_pbr", Transform(glm::vec3(-5)), treeMaterialHandle, {false, false, false}));
    Model& tree = renderer.GetModel(trees[0]);
    tree.SetVec3("albedo", glm::vec3(1));
    tree.SetFloat("metallic", 0.5);
    tree.SetFloat("roughness", 0.5);
    tree.SetFloat("ao", 0.5);
    tree.SetMat4("model", tree.GetTransform().GetModelMatrix());
    */

    FastNoiseLite noise;
    noise.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
    noise.SetSeed(seed);
    
    f32 noiseData[WORLD_SIZE][WORLD_SIZE];
    f32 colorNoise[WORLD_SIZE][WORLD_SIZE];
    glm::vec2 center = glm::vec2(WORLD_SIZE/2.0f, WORLD_SIZE/2.0f);
    f32 maxDst = glm::distance(glm::vec2(0), center);
    auto GetNoise = [=, &noise](i32 x, i32 y)
    {
        f32 noiseHeight = 0.0;
        f32 amplitude = 1.0;
        f32 frequency = 1.0;

        for(i32 o = 0; o < octaves; o++)
        {   
            f32 sampleX = x / scale * frequency;
            f32 sampleY = y / scale * frequency; 

            noiseHeight += noise.GetNoise(sampleX, sampleY) * amplitude;

            amplitude *= persistence;
            frequency *= lacunarity;
        }

      

        f32 riverNoiseHeight = 0.0;
        amplitude = 1.0;
        frequency = 1.0;
        
        for(i32 o = 0; o < riverOctaves; o++)
        {   
            f32 sampleX = x / riverScale * frequency;
            f32 sampleY = y / riverScale * frequency; 

            riverNoiseHeight += noise.GetNoise(sampleX, sampleY) * amplitude;

            amplitude *= riverPersistence;
            frequency *= riverLacunarity;
        }

        if(riverNoiseHeight >= riverThreshold.x && riverNoiseHeight <= riverThreshold.y)
        {
            return 0.0f;
        }
        
        //Falloff
        f32 dst = glm::distance(glm::vec2(x,y), center)/maxDst;
        f32 dstPower = pow(dst, a);
        f32 fallOff = dstPower / (dstPower + pow(b - b * dst, a));
        fallOff = (1.0 - fallOff) * (-1) + fallOff * 1;
       // if(noiseHeight >= riverThreshold.x && noiseHeight <= riverThreshold.y)
       // {
       //     return 0.0f;
       // } 
        noiseHeight = (noiseHeight + 1)/2 - fallOff;

        return noiseHeight;
        //f32 noiseHeightPower = pow(noiseHeight, a);
        //return noiseHeightPower/(noiseHeightPower + pow(b - b*noiseHeight, 2));
    };

     auto GetColorNoise = [=, &noise](i32 x, i32 y)
    {
        f32 noiseHeight = 0.0;
        f32 amplitude = 1.0;
        f32 frequency = 1.0;

        for(i32 o = 0; o < colorOctaves; o++)
        {   
            f32 sampleX = x / colorScale * frequency;
            f32 sampleY = y / colorScale * frequency; 

            noiseHeight += noise.GetNoise(sampleX, sampleY) * amplitude;

            amplitude *= colorPersistence;
            frequency *= colorLacunarity;
        }
        
        return (noiseHeight + 1) / 2;
    };

    //Step 1: Generate noise and set tiles
    for(i32 x = 0; x < WORLD_SIZE; x++)
    {
        for(i32 y = 0; y < WORLD_SIZE; y++)
        {
            noiseData[x][y] = GetNoise(x, y);

            //Color is only required when tile is walkable
            if(noiseData[x][y] < waterThreshold)
            {
                tiles[x][y] = WATER;
            }
            else
            {
                f32 yPos;
                if(noiseData[x][y] < groundThreshold)
                {
                    tiles[x][y] = GROUND;
                    yPos = 0.5;
                }
                else
                {
                    tiles[x][y] = HIGHER_GROUND;
                    yPos = 1.5;
                }

                colorNoise[x][y] = GetColorNoise(x, y);
                if(colorNoise[x][y] > treeThreshold)
                {
                    f32 t = colorNoise[x][y] + 1;
                    trees.push_back(renderer.CreateModel("Tree", "basic_pbr_tree", Transform(glm::vec3(x, yPos, y), glm::vec3(0,rand()%360,0), glm::vec3(0.1f * (1.05f * noiseData[x][y]))), {false, false, false}));
                    Model& tree = renderer.GetModel(trees[trees.size() - 1]);
                    tree.SetVec3("albedo", glm::vec3(1));
                    tree.SetFloat("metallic", 0.5);
                    tree.SetFloat("roughness", 0.5);
                    tree.SetFloat("ao", 0.5);
                    tree.SetMat4("model", tree.GetTransform().GetModelMatrix());
                }
            }
        }
    }

    std::cout<<"Tree count: "<<trees.size()<<std::endl;
    if(trees.size() != 0)
    {
        Model& tree = renderer.GetModel(trees[0]);
        tree.SetVec3("albedo", glm::vec3(1));
        tree.SetFloat("metallic", 0.5);
        tree.SetFloat("roughness", 0.5);
        tree.SetFloat("ao", 0.5);
        tree.SetMat4("model", tree.GetTransform().GetModelMatrix());
    }

    std::vector<f32> vertexData;
    std::vector<u32> indices;
    glm::vec3 color = glm::vec3(0, 0.5f, 0);
    //Step 2: Create the mesh
    for(i32 x = 1; x < WORLD_SIZE - 1; x++)
    {
        for(i32 y = 1; y < WORLD_SIZE - 1; y++)
        {
            if(tiles[x][y] == WATER) continue;
            glm::vec3 offset = glm::vec3(x, 0, y);

            if(colorNoise[x][y] < colorThreshold.x)
            {
                color = glm::vec3(0, 0.9f, 0);
            }
            else if(colorNoise[x][y] < colorThreshold.y)
            {
                color = glm::vec3(0, 0.75f, 0);
            }
            else
            {
                color = glm::vec3(0, 0.5f, 0);
            }

            //color = glm::vec3(colorNoise[x][y]);


            if(tiles[x - 1][y] == WATER) AddFace(vertexData, Face::LEFT_FACE, color, offset);
            if(tiles[x + 1][y] == WATER) AddFace(vertexData, Face::RIGHT_FACE, color, offset);
            if(tiles[x][y - 1] == WATER) AddFace(vertexData, Face::BACK_FACE, color, offset);
            if(tiles[x][y + 1] == WATER) AddFace(vertexData, Face::FORWARD_FACE, color, offset);
            
            if(tiles[x][y] == HIGHER_GROUND)
            {                
                offset.y = 1;

                if(tiles[x - 1][y] == WATER) AddFace(vertexData, Face::LEFT_FACE, color, offset);
                if(tiles[x + 1][y] == WATER) AddFace(vertexData, Face::RIGHT_FACE, color, offset);
                if(tiles[x][y - 1] == WATER) AddFace(vertexData, Face::BACK_FACE, color, offset);
                if(tiles[x][y + 1] == WATER) AddFace(vertexData, Face::FORWARD_FACE, color, offset);
            

                if(tiles[x - 1][y] == GROUND) AddFace(vertexData, Face::LEFT_FACE, color, offset);
                if(tiles[x + 1][y] == GROUND) AddFace(vertexData, Face::RIGHT_FACE, color, offset);
                if(tiles[x][y - 1] == GROUND) AddFace(vertexData, Face::BACK_FACE, color, offset);
                if(tiles[x][y + 1] == GROUND) AddFace(vertexData, Face::FORWARD_FACE, color, offset);

                AddFace(vertexData, Face::TOP_FACE, color, offset);
            }
            else
            {
                AddFace(vertexData, Face::TOP_FACE, color, offset);
            }
        }
    }

    u32 indiceCount = (vertexData.size() / (11 * 2)) * 3;
	indices.reserve(indiceCount);

	i32 triIndex = 0;
    for (u32 i = 0; i < indiceCount / 6; i++)
	{
		indices.push_back(i + triIndex);
		indices.push_back(i + triIndex + 1);
		indices.push_back(i + triIndex + 2);

		indices.push_back(i + triIndex + 2);
		indices.push_back(i + triIndex + 3);
		indices.push_back(i + triIndex);

		triIndex += 3;
	}

    ModelData modelData;
    modelData.Create(vertexData, indices);

    if(resources.HasModel("World"))
    {
        resources.ChangeModelData(modelData, "World");
    }
    else
    {
        resources.AddModelData(modelData, "World");
    }
    
    if(renderer.HasModel(worldMH))
    {
        Model& worldModel = renderer.GetModel(worldMH);
        worldModel.SetVec3("albedo", glm::vec3(1));
        worldModel.SetFloat("metallic", 0.5);
        worldModel.SetFloat("roughness", 0.5);
        worldModel.SetFloat("ao", 0.5);
        worldModel.SetMat4("model", worldModel.GetTransform().GetModelMatrix());
    }
    else
    {
        worldMH = renderer.CreateModel("World", "basic_pbr", Transform(glm::vec3(0), glm::vec3(0), glm::vec3(1)),{false, false, false}); 
        Model& worldModel = renderer.GetModel(worldMH);
        worldModel.SetVec3("albedo", glm::vec3(1));
        worldModel.SetFloat("metallic", 0.5);
        worldModel.SetFloat("roughness", 0.5);
        worldModel.SetFloat("ao", 0.5);
        worldModel.SetMat4("model", worldModel.GetTransform().GetModelMatrix());
    }

}

bool World::IsWalkable(i32 x, i32 y)
{
    if(x < 0 || x >= WORLD_SIZE || y < 0 || y >= WORLD_SIZE) return false;
    return tiles[x][y] == GROUND;
}

void World::UpdateIMGUI()
{
    ImGui::Begin("World");
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4, 1)); // Tighten spacing
    ImGui::InputFloat("Lacunarity", &lacunarity, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("Persistence", &persistence, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("Scale", &scale, 0.0, 0.0, "%.6f");
    ImGui::InputInt("Octaves", &octaves);
    ImGui::InputInt("Seed", (i32*)&seed);
    ImGui::InputFloat("A", &a, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("B", &b, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("Water Threshold", &waterThreshold, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("Ground Threshold", &groundThreshold, 0.0, 0.0, "%.6f");

    ImGui::Text("Color");
    ImGui::InputFloat("Color Lacunarity", &colorLacunarity, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("Color Persistence", &colorPersistence, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("Color Scale", &colorScale, 0.0, 0.0, "%.6f");
    ImGui::InputInt("Color Octaves", &colorOctaves);
    ImGui::InputFloat2("Color Threshold", glm::value_ptr(colorThreshold));
    ImGui::InputFloat("Tree threshold", &treeThreshold, 0.0, 0.0, "%.6f");

    ImGui::Text("River");
    ImGui::InputFloat("River Lacunarity", &riverLacunarity, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("River Persistence", &riverPersistence, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("River Scale", &riverScale, 0.0, 0.0, "%.6f");
    ImGui::InputInt("River Octaves", &riverOctaves);
    ImGui::InputFloat2("Threshold", glm::value_ptr(riverThreshold));

    if(ImGui::Button("Generate"))
    {
        Generate();
    }

    ImGui::PopStyleVar();
    ImGui::End();
}