#include <Generator.h>

//IMPORTANT NOTE(): CURRENT IMPLEMENTATION WAS SUTIED FOR OLDER DESING OF THE ENGINE, THINGS WON'T WORK UNLESS THEY"RE PORTED.

Generator::Generator(NoiseSettings noiseSettings, GeneratorSettings generatorSettings, ErosionSettings erosionSettings, WaterSettings waterSettings, GenerationType generationType)
{
    this->noiseSettings = noiseSettings;
    this->generatorSettings = generatorSettings;
    this->erosionSettings = erosionSettings;
    this->waterSettings = waterSettings;
    generated = false;
    waterGenerated = false;
    fileIcon = resources.textures["FileIcon"];
    memset(filename, 0, 50);

    //Needs fixing
    LoadSettings();
    if(waterSettings.generate)
    {
        GenerateWater();
    }

    switch (generationType)
    {

    case GenerationType::SIMPLE_2D:
        GenerateSimple2D2();
        //GenerateSimple2D();
        break;

    case GenerationType::SUB_CUBE_3D:
        GenerateSubCube3D();
        break;
    }
}


void Generator::GenerateSimple2D()
{
    std::vector<glm::vec3> positions;
    std::vector<glm::vec3> normals;
    std::vector<glm::vec3> colors;
    std::vector<u32> indices;

    std::vector<f32> vertexData;

    FastNoiseLite noise;
    noise.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
    noise.SetSeed(noiseSettings.seed);



    auto EvalNoise =  [=](i32 x, i32 y)
    {
        f32 frequency = 1;  
        f32 amplitude = 1;
        
        f32 noiseHeight = 0;

        for(i32 o = 0; o < noiseSettings.octaves; o++)
        {
            f32 sampleX = ((x / noiseSettings.scale) * frequency + noiseSettings.seed);
            f32 sampleY = ((y / noiseSettings.scale) * frequency + noiseSettings.seed);

            noiseHeight += noise.GetNoise(sampleX, sampleY) * amplitude;
            amplitude *= noiseSettings.persistence;
            frequency *= noiseSettings.lacunarity;
        }

        //i32 terrace = 4;
        //noiseHeight = round(noiseHeight * terrace) / terrace;
        return noiseHeight * noiseSettings.heightScale;
    };

    f32* noiseData = new f32[(generatorSettings.size + 1) * (generatorSettings.size + 1)];
    f32* waterData = new f32[(generatorSettings.size + 1) * (generatorSettings.size + 1)];

    for(i32 x = 0; x < generatorSettings.size + 1; x++)
    {
        for(i32 y = 0; y < generatorSettings.size + 1; y++)
        {
            noiseData[x + y * (generatorSettings.size + 1)] = EvalNoise(x, y);
            waterData[x + y * (generatorSettings.size + 1)] = 0;
        }
    }

    f32 cellDistance = 1.0f;
    i32 erosionIterationCount = 5;
    for(i32 e = 0; e < erosionIterationCount; e++)
    {
        for(i32 x = 0; x < generatorSettings.size + 1; x++)
        {
            for(i32 y = 0; y < generatorSettings.size + 1; y++)
            {
                waterData[x + y * (generatorSettings.size + 1)] += (rand()%100)/1000.0f;
            }
        }
    }
    
    

    auto GetNoise = [=](i32 x, i32 y)
    {
        return noiseData[x + y * generatorSettings.size];
    };

    i32 triIndex = 0;
    for(i32 x = 0; x < generatorSettings.size; x++)
    {
        for(i32 y = 0; y < generatorSettings.size; y++)
        {
            //resized X
            f32 rX = x * generatorSettings.width;
            //resized y
            f32 rY = y * generatorSettings.width;
            //resized 1
            f32 oneR = generatorSettings.width;

            f32 h1 = noiseData[x + y * (generatorSettings.size + 1)];
            f32 h2 = noiseData[x + 1 + y * (generatorSettings.size + 1)];
            f32 h3 = noiseData[x + 1 + ((y + 1) * (generatorSettings.size + 1))];
            f32 h4 = noiseData[x + ((y + 1) * (generatorSettings.size + 1))];
            
            /*
            f32 h1 = EvalNoise(x, y);
            f32 h2 = EvalNoise(x + 1, y);
            f32 h3 = EvalNoise(x + 1, y + 1);
            f32 h4 = EvalNoise(x, y + 1);
            */

            glm::vec3 p1 = glm::vec3(rX, h1, rY);
            glm::vec3 p2 = glm::vec3(rX + oneR, h2, rY);
            glm::vec3 p3 = glm::vec3(rX + oneR, h3, rY + oneR);
            glm::vec3 p4 = glm::vec3(rX, h4, rY + oneR);

            positions.push_back(p1);
            positions.push_back(p2);
            positions.push_back(p3);
            positions.push_back(p4);

            //p4 -- p3
            //|     |
            //p1 -- p2
            /*
            f32 epsilon = 0.01;
            f32 hn1 = EvalNoise(x + epsilon, y);
            f32 hn2 = EvalNoise(x, y + epsilon);
            glm::vec3 n1 = glm::cross(glm::vec3(rX + epsilon, hn1, rY) - p1, glm::vec3(rX, hn2, rY + epsilon) - p1);


            hn1 = EvalNoise(x + oneR + epsilon, y);
            hn2 = EvalNoise(x + oneR, y + epsilon);
            glm::vec3 n2 = glm::cross(glm::vec3(rX + oneR + epsilon, hn1, rY) - p2, glm::vec3(rX + oneR, hn2, rY + epsilon) - p2);


            hn1 = EvalNoise(x + oneR + epsilon, y + oneR);
            hn2 = EvalNoise(x + oneR, y + oneR + epsilon);
            glm::vec3 n3 = glm::cross(glm::vec3(rX + oneR + epsilon, hn1, rY + oneR) - p3, glm::vec3(rX + oneR, hn2, rY + oneR + epsilon) - p3);

            
            hn1 = EvalNoise(x + epsilon, y + oneR);
            hn2 = EvalNoise(x, y + oneR + epsilon);
            glm::vec3 n4 = glm::cross(glm::vec3(rX + epsilon, hn1, rY + oneR) - p4, glm::vec3(rX, hn2, rY + oneR + epsilon) - p4);
            */
            
            glm::vec3 n1 = glm::cross(p2 - p1, p4 - p1);
            //glm::vec3 n2 = glm::cross(p3 - p2, p1 - p2);
            //glm::vec3 n3 = glm::cross(p4 - p3, p2 - p3);
            //glm::vec3 n4 = glm::cross(p1 - p4, p3 - p4);
            
            normals.push_back(glm::normalize(n1));
            normals.push_back(glm::normalize(n1));
            normals.push_back(glm::normalize(n1));
            normals.push_back(glm::normalize(n1));
            /*
            normals.push_back(glm::normalize(n1));
            normals.push_back(glm::normalize(n2));
            normals.push_back(glm::normalize(n3));
            normals.push_back(glm::normalize(n4));
            */
            //normals.push_back(glm::normalize(glm::cross(glm::vec3(rX, h4, rY + oneR) - glm::vec3(rX, h1, rY), glm::vec3(rX + oneR, h2, rY) - glm::vec3(rX, h1, rY))));
            //normals.push_back(glm::normalize(glm::cross(glm::vec3(rX, 0, rY + oneR) - glm::vec3(rX + oneR, 0, rY + oneR), glm::vec3(rX + oneR, 0, rY) - glm::vec3(rX + oneR, 0, rY + oneR))));

            colors.push_back(glm::vec3(1));
            colors.push_back(glm::vec3(1));
            colors.push_back(glm::vec3(1));
            colors.push_back(glm::vec3(1));

            if(x != generatorSettings.size - 1 && y != generatorSettings.size - 1)
            {
                indices.push_back(triIndex + 2);
                indices.push_back(triIndex + 1);
                indices.push_back(triIndex);

                indices.push_back(triIndex);
                indices.push_back(triIndex + 3);
                indices.push_back(triIndex + 2);

                triIndex += 4;
            }
        }           
    }

    for(i32 i = 0; i < positions.size(); i++)
    {
        vertexData.push_back(positions[i].x);
        vertexData.push_back(positions[i].y);
        vertexData.push_back(positions[i].z);
        
        vertexData.push_back(normals[i].x);
        vertexData.push_back(normals[i].y);
        vertexData.push_back(normals[i].z);

        vertexData.push_back(colors[i].r);
        vertexData.push_back(colors[i].g);
        vertexData.push_back(colors[i].b);

        //UV, to be done later!
        vertexData.push_back(1.0);
        vertexData.push_back(1.0);
    }

    std::cout<<"Terrain Generated."<<std::endl;
    //ModelHandle modelH = renderer.CreateModel(ModelData(vertexData, indices), "BasicLight", Transform(), useLight);
    renderer.SetMaterial("Basic1", modelH);
}

struct Outflow
{
    f32 fluxRight;
    f32 fluxLeft;
    f32 fluxUp;
    f32 fluxDown;
};

void Generator::GenerateSimple2D2()
{
    std::vector<glm::vec3> positions;
    std::vector<glm::vec3> normals;
    std::vector<glm::vec3> colors;
    std::vector<u32> indices;

    positions.reserve(generatorSettings.size * generatorSettings.size);
    normals.reserve(generatorSettings.size * generatorSettings.size);
    colors.reserve(generatorSettings.size * generatorSettings.size);
    indices.reserve((generatorSettings.size * generatorSettings.size)/4 * 6);
    std::vector<f32> vertexData;

    FastNoiseLite noise;
    noise.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
    noise.SetSeed(noiseSettings.seed);



    auto EvalNoise =  [=](i32 x, i32 y)
    {
        f32 frequency = 1;  
        f32 amplitude = 1;
        
        f32 noiseHeight = 0;

        for(i32 o = 0; o < noiseSettings.octaves; o++)
        {
            f32 sampleX = ((x / noiseSettings.scale) * frequency + noiseSettings.seed);
            f32 sampleY = ((y / noiseSettings.scale) * frequency + noiseSettings.seed);

            noiseHeight += noise.GetNoise(sampleX, sampleY) * amplitude;
            amplitude *= noiseSettings.persistence;
            frequency *= noiseSettings.lacunarity;
        }

        //i32 terrace = 4;
        //noiseHeight = round(noiseHeight * terrace) / terrace;
        return noiseHeight * noiseSettings.heightScale;
    };

    f32* noiseData = new f32[(generatorSettings.size + 2) * (generatorSettings.size + 2)];
    f32* water = new f32[(generatorSettings.size + 2) * (generatorSettings.size + 2)];
    f32* sediment = new f32[(generatorSettings.size + 2) * (generatorSettings.size + 2)];
    Outflow* outflow = new Outflow[(generatorSettings.size + 2) * (generatorSettings.size + 2)];
    glm::vec2* velocityField = new glm::vec2[(generatorSettings.size + 2) * (generatorSettings.size + 2)];
    glm::vec3* terrainNormals = new glm::vec3[(generatorSettings.size + 2) * (generatorSettings.size + 2)];

    f32 maxDst = glm::length(glm::vec2((generatorSettings.size + 2)/2.0f, (generatorSettings.size + 2)/2.0f));
    glm::vec2 center = glm::vec2((generatorSettings.size + 2)/2.0f, (generatorSettings.size + 2)/2.0f);

    for(i32 y = 0; y < generatorSettings.size + 2; y++)
    {
        for(i32 x = 0; x < generatorSettings.size + 2; x++)
        {
            noiseData[x + y * (generatorSettings.size + 2)] = EvalNoise(x,y);
            water[x + y * (generatorSettings.size + 2)] = 0;
            sediment[x + y * (generatorSettings.size + 2)] = 0;
            outflow[x + y * (generatorSettings.size + 2)] = {0.0f, 0.0f, 0.0f, 0.0f};
            velocityField[x + y * (generatorSettings.size + 2)] = glm::vec2(0);

            f32 h1 = EvalNoise(x + 1, y);
            f32 h2 = EvalNoise(x, y + 1);
            f32 h3 = EvalNoise(x - 1, y);
            f32 h4 = EvalNoise(x, y - 1);

            glm::vec3 n = glm::normalize(glm::vec3(h3 - h1, 2.0f * 0.05f, h4 - h2));
            terrainNormals[x + (y * generatorSettings.size + 2)] = n;
        }
    }
    
    f32 cellDistance = erosionSettings.cellDistance;
    i32 erosionIterationCount =  erosionSettings.erosionIterationCount;

    const f32 crossAreaSize = erosionSettings.crossAreaSize;
    const f32 pipeLength = erosionSettings.pipeLength;
    const f32 g = erosionSettings.g;
    const f32 distanceBetween = erosionSettings.distanceBetween;
    const f32 sedimentCapacity = erosionSettings.sedimentCapacity;
    const f32 dissolving = erosionSettings.dissolving;
    const f32 evaporation = erosionSettings.evaporation;
    /*
    f32 cellDistance = 0.001f;
    i32 erosionIterationCount = 5 * 60;

    const f32 crossAreaSize = 0.00001f;
    const f32 pipeLength = 0.00005f;
    const f32 g = 9.8f/8;
    const f32 distanceBetween = 0.005f;
    const f32 sedimentCapacity = 0.05f;
    const f32 dissolving = 0.005f;
    const f32 evaporation = 0.5f;
    */
    auto GetNormal = [=](i32 x, i32 y)
    {
        return terrainNormals[(x + 1) + (y + 1) * (generatorSettings.size + 2)];
    };

    auto AddNoise = [=](i32 x, i32 y, f32 noise)
    {
        return noiseData[(x + 1) + (y + 1) * (generatorSettings.size + 2)] += noise;
    };

    auto GetNoise = [=](i32 x, i32 y)
    {
        return noiseData[(x + 1) + (y + 1) * (generatorSettings.size + 2)];
    };

    auto AddWater = [=](i32 x, i32 y, f32 waterValue)
    {
        water[(x + 1) + (y + 1) * (generatorSettings.size + 2)] += waterValue;
    };

    auto MultiplyWater = [=](i32 x, i32 y, f32 waterValue)
    {
        water[(x + 1) + (y + 1) * (generatorSettings.size + 2)] *= waterValue;
    };

    auto GetOutflow = [=](i32 x, i32 y)
    {
        return outflow[(x + 1) + (y + 1) * (generatorSettings.size + 2)];
    };

    auto SetOutflow = [=](i32 x, i32 y, Outflow newOutflow)
    {
        outflow[(x + 1) + (y + 1) * (generatorSettings.size + 2)] = newOutflow;
    };

    auto GetVelocityField = [=](i32 x, i32 y)
    {
        return velocityField[(x + 1) + (y + 1) * (generatorSettings.size + 2)];
    };

    auto SetVelocityField = [=](i32 x, i32 y, glm::vec2 v)
    {
        velocityField[(x + 1) + (y + 1) * (generatorSettings.size + 2)] = v;
    };

    auto GetSediment = [=](i32 x, i32 y)
    {
        return sediment[(x + 1) + (y + 1) * (generatorSettings.size + 2)];
    };

    auto SetSediment = [=](i32 x, i32 y, f32 newSediment)
    {
        sediment[(x + 1) + (y + 1) * (generatorSettings.size + 2)] = newSediment;
    };

    auto AddSediment = [=](i32 x, i32 y, f32 newSediment)
    {
        sediment[(x + 1) + (y + 1) * (generatorSettings.size + 2)] += newSediment;
    };


    for(i32 e = 0; e < erosionIterationCount; e++)
    {
        //Water Increment
        for(i32 x = 0; x < generatorSettings.size; x++)
        {
            for(i32 y = 0; y < generatorSettings.size; y++)
            {
                switch (erosionSettings.erosionWaterMode)
                {
                    case ErosionWaterMode::Everywhere:
                        water[x + y * (generatorSettings.size + 2)] += erosionSettings.waterIncrementAmount; //(rand()%100)/1000.0f;
                        break;

                    case ErosionWaterMode::HeightAndNormal:
                        glm::vec3 n = GetNormal(x,y);
                        if(GetNoise(x,y)/noiseSettings.heightScale > 0.6f && glm::dot(n, glm::vec3(0,1,0)) < 0.2)
                        {
                            water[x + y * (generatorSettings.size + 2)] += erosionSettings.waterIncrementAmount;
                        }
                        break;
                }
            }
        }

        //Outflow Flux Computation
        for(i32 x = 0; x < generatorSettings.size; x++)
        {
            for(i32 y = 0; y < generatorSettings.size; y++)
            {
                f32 height = GetNoise(x, y); 
                f32 deltaHL = height - GetNoise(x + 1, y);
                f32 deltaHR = height - GetNoise(x - 1, y);
                f32 deltaHU = height - GetNoise(x, y + 1);
                f32 deltaHD = height - GetNoise(x, y - 1);

                Outflow outflow = GetOutflow(x, y);

                f32 outflowRight = max(0.0f, outflow.fluxRight + crossAreaSize * (g * deltaHR)/pipeLength);
                f32 outflowLeft = max(0.0f, outflow.fluxLeft + crossAreaSize * (g * deltaHL)/pipeLength);
                f32 outflowUp = max(0.0f, outflow.fluxUp + crossAreaSize * (g * deltaHU)/pipeLength);
                f32 outflowDown = max(0.0f, outflow.fluxDown + crossAreaSize * (g * deltaHD)/pipeLength);
                f32 k = max(1.0f, (cellDistance * cellDistance)/(outflowRight + outflowLeft + outflowUp + outflowDown));
                
                if(isinf(k))
                {
                    k = 1.0f;
                }
                SetOutflow(x, y, {k * outflowRight, k * outflowLeft, k * outflowUp, k * outflowDown});
            }
        }

        //Water Surface and Velocity Field Update
        for(i32 x = 0; x < generatorSettings.size; x++)
        {
            for(i32 y = 0; y < generatorSettings.size; y++)
            {
                Outflow outflow = GetOutflow(x, y);

                f32 fluxOut = outflow.fluxRight + outflow.fluxLeft + outflow.fluxUp + outflow.fluxDown;
                f32 fluxIn = GetOutflow(x - 1, y).fluxRight + GetOutflow(x + 1, y).fluxLeft + GetOutflow(x, y - 1).fluxUp + GetOutflow(x, y + 1).fluxDown;

                AddWater(x, y, (fluxIn - fluxOut)/(distanceBetween * distanceBetween));
                f32 wX = GetOutflow(x - 1, y).fluxRight - outflow.fluxLeft + outflow.fluxRight - GetOutflow(x + 1, y).fluxLeft;
                f32 wY = GetOutflow(x, y - 1).fluxUp - outflow.fluxDown + outflow.fluxUp - GetOutflow(x, y + 1).fluxDown;
                /*
                //MAYBE NOT
                if(wX > 1.0) wX = 1.0f;
                else if(wX < -1.0) wX = -1.0f;

                if(wY > 1.0) wY = 1.0;
                else if(wY < -1.0f) wY = -1.0;
                //
                */
                SetVelocityField(x, y, glm::vec2(wX, wY));
            }
        }

        //Erosion and Deposition
        for(i32 x = 0; x < generatorSettings.size; x++)
        {
            for(i32 y = 0; y < generatorSettings.size; y++)
            {
                
                f32 h1 = GetNoise(x + 1, y);
                f32 h2 = GetNoise(x, y + 1);
                f32 h3 = GetNoise(x - 1, y);
                f32 h4 = GetNoise(x, y - 1);
                                
                //0.05 might need to be changed
                glm::vec3 n = glm::normalize(glm::vec3(h3 - h1, 2.0f * 0.05f, h4 - h2));
                f32 c = sedimentCapacity * sin(cos(glm::dot(n, glm::vec3(0,1,0)))) * glm::length(GetVelocityField(x, y));
                //f32 c = sedimentCapacity * (1.0f - sin(cos(glm::dot(n, glm::vec3(0,1,0))))) * glm::length(GetVelocityField(x, y));

                f32 currentSediment = GetSediment(x,y);
                if(c > currentSediment)
                {
                    AddNoise(x,y, -dissolving * (c - currentSediment));
                    AddSediment(x, y, dissolving * (c - currentSediment));
                }
                else
                {
                    AddNoise(x,y, dissolving * (c - currentSediment));
                    AddSediment(x, y, -dissolving * (c - currentSediment));
                }
            }
        }

        //Sediment Transportation
        for(i32 x = 0; x < generatorSettings.size; x++)
        {
            for(i32 y = 0; y < generatorSettings.size; y++)
            {
                glm::vec2 v = GetVelocityField(x, y);
                //std::cout<<"VX: "<< v.x<< " VY: "<< v.y <<std::endl;
                //std::cout<<"X: "<< (i32)(x - v.x) << "  Y: "<< (i32)(y - v.y)<<std::endl;
                if((i32)(x - v.x) < 0 || (i32)(x - v.x) > generatorSettings.size  || (i32)(y - v.y) < 0 || (i32)(y - v.y) > generatorSettings.size )
                {
                    continue;
                } 
                else
                {
                    SetSediment((i32)(x - v.x), (i32)(y - v.y), GetSediment(x,y));
                }
            }
        }
        //Evaporation
        for(i32 x = 0; x < generatorSettings.size; x++)
        {
            for(i32 y = 0; y < generatorSettings.size; y++)
            {
                MultiplyWater(x, y, 1.0 - evaporation);
            }
        }

        //std::cout<< 100.0f * e/erosionIterationCount<<"%"<<std::endl;
    }

    glm::vec3 grassColor = glm::vec3(generatorSettings.grassColor[0], generatorSettings.grassColor[1], generatorSettings.grassColor[2]);
    glm::vec3 rockColor = glm::vec3(generatorSettings.rockColor[0], generatorSettings.rockColor[1], generatorSettings.rockColor[2]);

    i32 triIndex = 0;
    for(i32 y = 0; y < generatorSettings.size; y++)
    {
        for(i32 x = 0; x < generatorSettings.size; x++)
        {
            //resized X
            f32 rX = x * generatorSettings.width;
            //resized y
            f32 rY = y * generatorSettings.width;
            //resized 1
            f32 oneR = generatorSettings.width;
            
            f32 epsilon = 0.1;
            f32 h = GetNoise(x, y);//EvalNoise(x, y);
            glm::vec3 p = glm::vec3(rX, h, rY);
            positions.push_back(p);
            
            f32 h1 = GetNoise(x + 1, y);
            f32 h2 = GetNoise(x, y + 1);
            f32 h3 = GetNoise(x - 1, y);
            f32 h4 = GetNoise(x, y - 1);
            /*
            if(x >= generatorSettings.size - 1) h1 = EvalNoise(x + 1, y);
            else h1 = GetNoise(x + 1, y);

            if(x <= 0) h3 = EvalNoise(x - 1, y);
            else h3 = GetNoise(x - 1, y);

            if(y >= generatorSettings.size - 1) h2 = EvalNoise(x, y + 1);
            else h2 = GetNoise(x, y + 1);

            if(y <= 0) h4 = EvalNoise(x, y - 1);
            else h4 = GetNoise(x, y - 1);
            */
            /*
            f32 h2 = EvalNoise(x, y + 1);
            f32 h3 = EvalNoise(x - 1, y);
            f32 h4 = EvalNoise(x, y - 1);
            */

            //glm::vec3 n = -glm::normalize(glm::cross(n1 - p, n2 - p));

            
            glm::vec3 n = glm::normalize(glm::vec3(h3 - h1, 2.0f * 0.05f, h4 - h2));
            normals.push_back(n);
            /*
            f32 a = generatorSettings.a;
            f32 b = generatorSettings.b;
            //f32 a = 3;
            //f32 b = 3.3*16;
            f32 t = max(glm::dot(glm::vec3(0, 1, 0), n), 0.0f);
            f32 evaluedT = pow(t, a)/(pow(t, a) + pow(b - b * t, a)); 
            //glm::vec3 color = glm::mix(glm::vec3(101,83,83), glm::vec3(65,152,10), evaluedT); 
            //glm::vec3 color = glm::mix(glm::vec3(101,83,83), glm::vec3(255,255,255), evaluedT); 
            //glm::vec3 color = glm::mix(grassColor, rockColor, evaluedT); 
            glm::vec3 color = glm::mix(rockColor, grassColor, evaluedT); 
            //colors.push_back(color/255.0f);
            colors.push_back(color);
            */
            //colors.push_back(n);
            

        }    
    }
    std::cout<<"VERTEX COUNT: "<<positions.size()<<std::endl;
    i32 counter = 0;
    for(i32 i = 0; i < (generatorSettings.size - 1) * (generatorSettings.size - 1); i++)
    {
        if(counter == generatorSettings.size - 1)
        {
            counter = 0;
            continue;
        }

        indices.push_back(i + 1 + generatorSettings.size);
        indices.push_back(i + 1);
        indices.push_back(i);

        indices.push_back(i);
        indices.push_back(i + generatorSettings.size);
        indices.push_back(i + 1 + generatorSettings.size);

        counter++;
       
    }

    for(i32 i = 0; i < positions.size(); i++)
    {
        vertexData.push_back(positions[i].x);
        vertexData.push_back(positions[i].y);
        vertexData.push_back(positions[i].z);
        
        vertexData.push_back(normals[i].x);
        vertexData.push_back(normals[i].y);
        vertexData.push_back(normals[i].z);

        //vertexData.push_back(colors[i].r);
        //vertexData.push_back(colors[i].g);
        //vertexData.push_back(colors[i].b);

        //UV, to be done later!
        //vertexData.push_back(1.0);
        //vertexData.push_back(1.0);
    }

    delete[] noiseData;
    delete[] water;
    delete[] outflow;
    delete[] velocityField;
    delete[] sediment;
    delete[] terrainNormals;

    /*
    modelData.Create(vertexData, indices);
    modelH = renderer.CreateModel(modelData, "BasicLight", Transform(), useLightWithShadow);
    */

    std::vector<DataDescriptor> dataLayout = { Vec3, Vec3 };

    std::cout<<"Terrain Generated."<<std::endl;
    generated = true;

    modelData.Create(vertexData, indices, dataLayout);
    //modelH = renderer.CreateModel(modelData, "TerrainPBR", Transform(), useLightPBR);
    renderer.SetMaterialPBR("Basic1", modelH);
    /*
    modelData.Create(vertexData, indices, dataLayout);
    modelH = renderer.CreateModel(modelData, "Terrain", Transform(), useLightWithShadow);
    
    renderer.SetMaterial("Basic1", modelH);
    */
    //renderer.GetModel(modelH).uniformVec3["rockColor"] = glm::vec3(generator)
}

void Generator::GenerateSubCube3D()
{
    for(i32 i = 0; i < 6; i++)
    {
        for(i32 j = 0; j < 4; j++)
        {
            //Generally this should be avoided when using this engine
            faceVerticePos[i][j].x *= generatorSettings.width;
            faceVerticePos[i][j].y *= generatorSettings.width;
            faceVerticePos[i][j].z *= generatorSettings.width;
        }
    }

    bool* blockData = new bool[generatorSettings.size * generatorSettings.ySize * generatorSettings.size];
    //#define GetIndex(x, y, z) ((x) + ((CHUNK_WIDTH) * (y)) + ((CHUNK_WIDTH) * (CHUNK_HEIGHT) * (z)))

    auto SetBlock = [=](i32 x, i32 y, i32 z, bool val)
    {
        blockData[x + (generatorSettings.size * y) + (generatorSettings.size * generatorSettings.ySize * z)] = val;
    };

    auto GetBlock = [=](i32 x, i32 y, i32 z)
    {
        return blockData[x + (generatorSettings.size * y) + (generatorSettings.size * generatorSettings.ySize * z)];
    };


    FastNoiseLite noise;
    noise.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
    noise.SetSeed(noiseSettings.seed);

    auto EvalNoise = [=](i32 x, i32 y, i32 z)
    {
        f32 frequency = 1;  
        f32 amplitude = 1;
        
        f32 noiseHeight = 0;

        for(i32 o = 0; o < noiseSettings.octaves; o++)
        {
            f32 sampleX = (x + noiseSettings.seed) / noiseSettings.scale * frequency;
            f32 sampleY = (y + noiseSettings.seed) / noiseSettings.scale * frequency;
            f32 sampleZ = (z + noiseSettings.seed) / noiseSettings.scale * frequency;

            noiseHeight += noise.GetNoise(sampleX, sampleY, sampleZ) * amplitude;

            amplitude *= noiseSettings.persistence;
            frequency *= noiseSettings.lacunarity;
        }
        f32 t = y / (f32)generatorSettings.ySize;
		f32 squashingFactorUp = 0.25;
		f32 squashingFactorDown = -0.5;

		f32 squashValue = ((1 - t) * (squashingFactorUp)) + t * squashingFactorDown;
        noiseHeight += squashValue;
        return noiseHeight;
    };

    for(i32 z = 0; z < generatorSettings.size; z++)
    {
        for(i32 y = 0; y < generatorSettings.ySize; y++)
        {
            for(i32 x = 0; x < generatorSettings.size; x++)
            {
                if(EvalNoise(x,y,z) > -0.1f)
                {
                    SetBlock(x, y, z, true);
                }
                else
                {
                    SetBlock(x, y, z, false);
                }
            }
        }
    }

    std::vector<f32> vertexData;
    std::vector<u32> indices;

    for(i32 z = 0; z < generatorSettings.size; z++)
    {
        for(i32 y = 0; y < generatorSettings.ySize; y++)
        {
            for(i32 x = 0; x < generatorSettings.size; x++)
            {
                if(!GetBlock(x, y, z)) continue;

                f32 xO = x * generatorSettings.width;
                f32 yO = y * generatorSettings.width;
                f32 zO = z * generatorSettings.width;
                if(x - 1 >= 0) if(GetBlock(x - 1, y, z) == false) AddFace(vertexData, LEFT_FACE, glm::vec3(1.0f), glm::vec3(xO, yO, zO));
                if(x + 1 < generatorSettings.size) if(GetBlock(x + 1, y, z) == false) AddFace(vertexData, RIGHT_FACE, glm::vec3(1.0f), glm::vec3(xO, yO, zO));

                if(y - 1 >= 0) if(GetBlock(x, y - 1, z) == false) AddFace(vertexData, BOTTOM_FACE, glm::vec3(1.0f), glm::vec3(xO, yO, zO));
                if(y + 1 < generatorSettings.ySize) 
                {
                    if(GetBlock(x, y + 1, z) == false) AddFace(vertexData, TOP_FACE, glm::vec3(1.0f), glm::vec3(xO, yO, zO));
                }
                else if(y == generatorSettings.ySize - 1) AddFace(vertexData, TOP_FACE, glm::vec3(1.0f), glm::vec3(xO, yO, zO));

                if(z - 1 >= 0) if(GetBlock(x, y, z - 1) == false) AddFace(vertexData, BACK_FACE, glm::vec3(1.0f), glm::vec3(xO, yO, zO));
                if(z + 1 < generatorSettings.size) if(GetBlock(x, y, z + 1) == false) AddFace(vertexData, FORWARD_FACE, glm::vec3(1.0f), glm::vec3(xO, yO, zO));
            }
        }

        std::cout<<"PROGRESS: "<<  100 * z / (f32)generatorSettings.size << "%" <<std::endl;
    }

    
    indices.reserve(vertexData.size() / 12 * 6);
    u32 triIndex = 0;
    for(i32 i = 0; i < (vertexData.size() / 11) / 4; i++)
    {
       	indices.push_back(i + triIndex);
		indices.push_back(i + triIndex + 1);
		indices.push_back(i + triIndex + 2);

		indices.push_back(i + triIndex + 2);
		indices.push_back(i + triIndex + 3);
		indices.push_back(i + triIndex);

		triIndex += 3;
    }
    

    std::vector<glm::vec3> positions;
    u32 max = 0;
    for(i32 i = 0; i < indices.size(); i++)
    {
        if(max < indices[i])
        {
            max = indices[i];
        }
    }
    //std::cout<<"MAX INDICE: "<<max<<std::endl;
    //std::cout<<"VERTEX DATA SIZE: "<<vertexData.size()/11<<std::endl;
    for(i32 i = 0; i < vertexData.size(); i+=11)
    {
        positions.push_back(glm::vec3(vertexData[i], vertexData[i + 1], vertexData[i+2]));
    }

    std::vector<glm::vec3> newPositions;

    i32 subdivisions = 6;
    for(i32 s = 0; s < subdivisions; s++)
    {
        Subdivide(positions, indices);
    }

    std::vector<glm::vec3> normals;
    
    for(i32 i = 0; i < indices.size(); i+=6)
    {
        glm::vec3 v1 = positions[indices[i]];
        glm::vec3 v2 = positions[indices[i + 1]];
        glm::vec3 v3 = positions[indices[i + 2]];

        glm::vec3 normal = glm::cross(v1 - v2, v3 - v2);
        normal = glm::normalize(normal);
        normals.push_back(normal);
        normals.push_back(normal);
        normals.push_back(normal);
        normals.push_back(normal);
    }
    
    std::cout<<"HERE 2"<<std::endl;

    vertexData.clear();
    for(i32 i = 0; i < positions.size(); i++)
    {
        vertexData.push_back(positions[i].x);
        vertexData.push_back(positions[i].y);
        vertexData.push_back(positions[i].z);

        vertexData.push_back(normals[i].x);
        vertexData.push_back(normals[i].y);
        vertexData.push_back(normals[i].z);

        vertexData.push_back(1.0f);
        vertexData.push_back(1.0f);
        vertexData.push_back(1.0f);

        //UV BAD
        vertexData.push_back(0.0f);
        vertexData.push_back(1.0f);
    }
    std::cout<<"HERE 3"<<std::endl;
    /*
    triIndex = 0;
    std::vector<SubdivisionData> subdivisionData;
    std::vector<glm::vec3> facePoints;
    for(i32 i = 0; i < positions.size(); i+=4)
    {
        glm::vec3 avg = (positions[i] + positions[i + 1] + positions[i + 2] + positions[i + 3]);
        avg /= 4;
        subdivisionData.push_back({avg, triIndex + 0, triIndex + 1});
        subdivisionData.push_back({avg, triIndex + 1, triIndex + 2});
        subdivisionData.push_back({avg, triIndex + 2, triIndex + 3});
        subdivisionData.push_back({avg, triIndex + 3, triIndex + 0});
        triIndex += 3;
        //facePoints.push_back(avg);
    }

    for(i32 i = 0; i < subdivisionData.size(); i++)
    {
        for(i32 j = 0; j < subdivisionData.size(); j++)
        {
            if(i == j) continue;

            if()
        }
    }
    */
    glPolygonMode( GL_FRONT_AND_BACK, GL_LINE );
    std::cout<<vertexData.size()<<std::endl;
    std::cout<<"Terrain Generated."<<std::endl;
    //ModelHandle modelH = renderer.CreateModel(ModelData(vertexData, indices), "BasicLight", Transform(), useLight);
    renderer.SetMaterial("Basic1", modelH);
}

void Generator::Subdivide(std::vector<glm::vec3>& positions, std::vector<u32>& indices)
{
    std::vector<glm::vec3> newPositions;
    newPositions.reserve(indices.size()/6 * 9);
    for(i32 i = 0; i < indices.size(); i+=6)
    {
        i32 i0 = indices[i + 0];
        i32 i1 = indices[i + 1];
        i32 i2 = indices[i + 2];
        i32 i3 = indices[i + 4];

        glm::vec3 avg = (positions[i0] + positions[i1] + positions[i2] + positions[i3]);
        avg /= 4;

        glm::vec3 e1 = positions[i0] + positions[i1]; 
        glm::vec3 e2 = positions[i1] + positions[i2]; 
        glm::vec3 e3 = positions[i2] + positions[i3]; 
        glm::vec3 e4 = positions[i3] + positions[i0]; 
        newPositions.push_back(positions[i0]); //0 v1
        newPositions.push_back(positions[i1]); //1 v2
        newPositions.push_back(positions[i2]); //2 v3 
        newPositions.push_back(positions[i3]); //3 v4
        newPositions.push_back(e1/2.0f); //4
        newPositions.push_back(e2/2.0f); //5
        newPositions.push_back(e3/2.0f); //6     
        newPositions.push_back(e4/2.0f); //7
        newPositions.push_back(avg); //8 v5
    }
    /*
    for(i32 i = 0; i < positions.size(); i+=4)
    {
        glm::vec3 avg = (positions[i] + positions[i + 1] + positions[i + 2] + positions[i + 3]);
        avg /= 4;

        glm::vec3 e1 = positions[i + 0] + positions[i + 1]; 
        glm::vec3 e2 = positions[i + 1] + positions[i + 2]; 
        glm::vec3 e3 = positions[i + 2] + positions[i + 3]; 
        glm::vec3 e4 = positions[i + 3] + positions[i + 0]; 
        newPositions.push_back(positions[i + 0]); //0 v1
        newPositions.push_back(positions[i + 1]); //1 v2
        newPositions.push_back(positions[i + 2]); //2 v3 
        newPositions.push_back(positions[i + 3]); //3 v4
        newPositions.push_back(e1/2.0f); //4
        newPositions.push_back(e2/2.0f); //5
        newPositions.push_back(e3/2.0f); //6     
        newPositions.push_back(e4/2.0f); //7
        newPositions.push_back(avg); //8 v5
    }
    */
    // v4---e3---v3
    // | f4 | f3 |
    // e4---v5---e2
    // | f1 | f2 |
    // v1---e1---v2
    positions = newPositions;
    indices.clear();
    i32 triIndex = 0;
    for(i32 i = 0; i < newPositions.size(); i+=9)
    {
        //F1
        indices.push_back(triIndex + 0);
        indices.push_back(triIndex + 4);
        indices.push_back(triIndex + 8);

        indices.push_back(triIndex + 8);
        indices.push_back(triIndex + 7);
        indices.push_back(triIndex + 0);

        //F2
        indices.push_back(triIndex + 4);
        indices.push_back(triIndex + 1);
        indices.push_back(triIndex + 5);

        indices.push_back(triIndex + 5);
        indices.push_back(triIndex + 8);
        indices.push_back(triIndex + 4);

        //F3
        indices.push_back(triIndex + 8);
        indices.push_back(triIndex + 5);
        indices.push_back(triIndex + 2);

        indices.push_back(triIndex + 2);
        indices.push_back(triIndex + 6);
        indices.push_back(triIndex + 8);

        //F4
        indices.push_back(triIndex + 7);
        indices.push_back(triIndex + 8);
        indices.push_back(triIndex + 6);

        indices.push_back(triIndex + 6);
        indices.push_back(triIndex + 3);
        indices.push_back(triIndex + 7);

        triIndex += 9;
    }
}

void Generator::GenerateWater()
{
    std::vector<f32> vertexData;
    std::vector<u32> indices;

    for(i32 x = 0; x < generatorSettings.size; x++)
    {
        for(i32 y = 0; y < generatorSettings.size; y++)
        {
            //resized X
            f32 rX = x * generatorSettings.width;
            //resized y
            f32 rY = y * generatorSettings.width;
            //resized 1
            f32 oneR = generatorSettings.width;
            
            vertexData.push_back(rX);
            vertexData.push_back(waterSettings.yOffset);
            vertexData.push_back(rY);

            vertexData.push_back(0);
            vertexData.push_back(1);
            vertexData.push_back(0);

            vertexData.push_back(0.11);
            vertexData.push_back(0.64);
            vertexData.push_back(0.93);

            vertexData.push_back(0);
            vertexData.push_back(0);
        }
    }

    i32 counter = 0;
    for(i32 i = 0; i < (generatorSettings.size - 1) * (generatorSettings.size - 1); i++)
    {
        if(counter == generatorSettings.size - 1)
        {
            counter = 0;
            continue;
        }

        indices.push_back(i);
        indices.push_back(i + 1);
        indices.push_back(i + 1 + generatorSettings.size);

        indices.push_back(i + 1 + generatorSettings.size);
        indices.push_back(i + generatorSettings.size);
        indices.push_back(i);

        counter++;
       
    }

    std::cout<<"Water Generated."<<std::endl;
    waterGenerated = true;
    waterModelData.Create(vertexData, indices);
    //waterModelH = renderer.CreateModel(waterModelData, "Water", Transform(), useLightWithShadow);
    //waterModelH = renderer.CreateModel(waterModelData, "WaterPBR", Transform(), useLightPBR);

    Material waterMaterial =
    { 
        glm::vec3(0.5),
        glm::vec3(0.65),
        glm::vec3(0.95),
        glm::vec3(0.1),
        1
    };

    //renderer.SetMaterial(waterMaterial, waterModelH);
    renderer.SetMaterialPBR("Basic2", waterModelH);
    
    Model& waterModel = renderer.GetModel(waterModelH);
    std::vector<glm::vec2> dirs;
    for(i32 i = 0; i < waterSettings.octaves; i++)
    {
        f32 x = 0;
        f32 y = 0;

        while(x == 0 && y == 0)
        {
            x = rand()%200 - 100;
            y = rand()%200 - 100;
        }

        glm::vec3 v = glm::normalize(glm::vec3(x,y,0));
        std::string text = "dirs["+std::to_string(i)+"]"; 
        //waterModel.uniformVec3[text] = v;
    }
    /*
    waterModel.uniformF32["lacunarity"] = waterSettings.lacunarity;
    waterModel.uniformF32["persistence"] = waterSettings.persistence;
    waterModel.uniformF32["scale"] = waterSettings.scale;
    waterModel.uniformInt["octaves"] = waterSettings.octaves;
    waterModel.uniformF32["heightScale"] = waterSettings.heightScale;
    waterModel.uniformF32["foamMin"] = waterSettings.foamMin;
    waterModel.uniformF32["foamMax"] = waterSettings.foamMax;
    waterModel.uniformF32["time"] = 0.0f;
    */
}

void Generator::Update()
{
    DrawSettings();
    DrawSettingsFiles();

    /*
    Model& terrainModel = renderer.GetModel(modelH); 
    terrainModel.uniformVec3["rockColor"] = glm::vec3(generatorSettings.rockColor[0], generatorSettings.rockColor[1], generatorSettings.rockColor[2]);
    terrainModel.uniformVec3["grassColor"] = glm::vec3(generatorSettings.grassColor[0], generatorSettings.grassColor[1], generatorSettings.grassColor[2]);
    terrainModel.uniformF32["a"] = generatorSettings.a;
    terrainModel.uniformF32["b"] = generatorSettings.b;
    terrainModel.uniformF32["ao"] = generatorSettings.materialPBR.ao;
    terrainModel.uniformF32["metallic"] = generatorSettings.materialPBR.metallic;
    terrainModel.uniformF32["roughness"] = generatorSettings.materialPBR.roughness;

    if(waterGenerated)
    {
        renderer.GetModel(waterModelH).uniformF32["time"] = timer.time/1000 * waterSettings.timeScale;
        Model& waterModel = renderer.GetModel(waterModelH);

        waterModel.uniformF32["foamMin"] = waterSettings.foamMin;
        waterModel.uniformF32["foamMax"] = waterSettings.foamMax;
        waterModel.uniformF32["ao"] = generatorSettings.materialPBR.ao;
        waterModel.uniformF32["metallic"] = generatorSettings.materialPBR.metallic;
        waterModel.uniformF32["roughness"] = generatorSettings.materialPBR.roughness;
    }
    */
}

void Generator::DrawSettings()
{
    ImGui::Begin("Generator");
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4, 1)); // Tighten spacing

    ImGui::Text("Noise Settings");
    ImGui::InputFloat("Lacunarity", &noiseSettings.lacunarity, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("Persistence", &noiseSettings.persistence, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("Scale", &noiseSettings.scale, 0.0, 0.0, "%.6f");
    ImGui::InputInt("octaves", &noiseSettings.octaves);
    ImGui::InputFloat("heightScale", &noiseSettings.heightScale, 0.0, 0.0, "%.6f");

    ImGui::NewLine();

    ImGui::Text("Mesh Generation Settings");
    ImGui::InputInt("Size", &generatorSettings.size);
    ImGui::InputFloat("Width", &generatorSettings.width, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("A", &generatorSettings.a, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("B", &generatorSettings.b, 0.0, 0.0, "%.6f");
    ImGui::DragFloat("AO", &generatorSettings.materialPBR.ao, 0.01, 0.0, 0.0, "%.6f");
    ImGui::DragFloat("Metallic", &generatorSettings.materialPBR.metallic, 0.01, 0.0, 0.0, "%.6f");
    ImGui::DragFloat("Roughness", &generatorSettings.materialPBR.roughness, 0.01, 0.0, 0.0, "%.6f");
    ImGui::ColorPicker3("Rock Color", generatorSettings.rockColor);
    ImGui::ColorPicker3("Grass Color", generatorSettings.grassColor);

    ImGui::NewLine();

    ImGui::Text("Erosion Settings");
    ImGui::InputInt("Iteration Count", &erosionSettings.erosionIterationCount);
    ImGui::InputFloat("Water Increment Amount", &erosionSettings.waterIncrementAmount, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("Cell Distance", &erosionSettings.cellDistance, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("Cross Area Size", &erosionSettings.crossAreaSize, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("Pipe Length", &erosionSettings.pipeLength, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("Gravity", &erosionSettings.g, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("Distance Between", &erosionSettings.distanceBetween, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("Sediment Capacity", &erosionSettings.sedimentCapacity, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("Dissolving", &erosionSettings.dissolving, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("Evaporation", &erosionSettings.evaporation, 0.0, 0.0, "%.6f");

    ImGui::Text("Water Increment Modes");
    if(erosionSettings.erosionWaterMode == ErosionWaterMode::Everywhere)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(255, 0, 0, 255));
        if(ImGui::Button("Everywhere"))
        {
            erosionSettings.erosionWaterMode = ErosionWaterMode::Everywhere;
        }
        ImGui::PopStyleColor();
    }
    else
    {
        if(ImGui::Button("Everywhere"))
        {
            erosionSettings.erosionWaterMode = ErosionWaterMode::Everywhere;
        }
    }

    if(erosionSettings.erosionWaterMode == ErosionWaterMode::HeightAndNormal)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(255, 0, 0, 255));
        if(ImGui::Button("Height And Normal"))
        {
            erosionSettings.erosionWaterMode = ErosionWaterMode::HeightAndNormal;
        }
        ImGui::PopStyleColor();
    }
    else
    {
        if(ImGui::Button("Height And Normal"))
        {
            erosionSettings.erosionWaterMode = ErosionWaterMode::HeightAndNormal;
        }
    }
    
    ImGui::NewLine();

    if(ImGui::Button("Generate"))
    {
        if(generated)
        {
            renderer.RemoveModel(modelH);
            modelData.Free();
            generated = false;
        }
        
        if(waterGenerated)
        {
            renderer.RemoveModel(waterModelH);
            waterModelData.Free();
            waterGenerated = false;
        }

        if(waterSettings.generate)
        {
            GenerateWater();
        }

        GenerateSimple2D2();
    }

    ImGui::NewLine();
    
    ImGui::InputText("File Name", filename, 50);

    if(ImGui::Button("Save Settings") && strlen(filename) > 2 && strlen(filename) < 46)
    {
        SaveSettings();
    }

    ImGui::PopStyleVar();
    ImGui::End();


    ImGui::Begin("Water Settings");
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4, 1)); // Tighten spacing

    ImGui::InputFloat("Lacunarity", &waterSettings.lacunarity, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("Persistence", &waterSettings.persistence, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("Scale", &waterSettings.scale, 0.0, 0.0, "%.6f");
    ImGui::InputInt("Octaves", &waterSettings.octaves);
    ImGui::InputFloat("Height Scale", &waterSettings.heightScale, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("Y offset", &waterSettings.yOffset, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("Time Scale", &waterSettings.timeScale, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("Foam Min", &waterSettings.foamMin, 0.0, 0.0, "%.6f");
    ImGui::InputFloat("Foam Max", &waterSettings.foamMax, 0.0, 0.0, "%.6f");
    ImGui::Checkbox("Generate", &waterSettings.generate);
    ImGui::DragFloat("AO", &waterSettings.materialPBR.ao, 0.01, 0.0, 0.0, "%.6f");
    ImGui::DragFloat("Metallic", &waterSettings.materialPBR.metallic, 0.01, 0.0, 0.0, "%.6f");
    ImGui::DragFloat("Roughness", &waterSettings.materialPBR.roughness, 0.01, 0.0, 0.0, "%.6f");

    if(ImGui::Button("Generate Water"))
    {
        if(waterGenerated)
        {
            renderer.RemoveModel(waterModelH);
            waterModelData.Free();
            waterGenerated = false;
        }

        if(waterSettings.generate)
        {
            GenerateWater();
        }
    }

    ImGui::PopStyleVar();
    ImGui::End();
}

void Generator::DrawSettingsFiles()
{
    ImGui::Begin("Settings Files");
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4, 1)); // Tighten spacing

    i32 maxHorizontalElements = 3;

    for(i32 i = 0; i < settingsFiles.size(); i++)
    {
        
        ImGui::BeginGroup();
        ImGui::PushID(i);
        ImGui::AlignTextToFramePadding();
        ImGui::Text(settingsFiles[i].filename.c_str());
        ImGui::Image(fileIcon.id, ImVec2(64, 64));
        if(ImGui::Button("Load"))
        {
            noiseSettings = settingsFiles[i].noiseSettings;
            generatorSettings = settingsFiles[i].generatorSettings;
            erosionSettings = settingsFiles[i].erosionSettings;
        }

        ImGui::PopID();
        ImGui::EndGroup();

        if((i + 1) % maxHorizontalElements != 0)
        {
            ImGui::SameLine();
        }
        else
        {
            ImGui::NewLine();
        }
    }

    ImGui::PopStyleVar();
    ImGui::End();
}

void Generator::LoadSettings()
{
    std::string path = "GeneratorSettings/";
    for (const auto & entry : std::filesystem::directory_iterator(path))
    {
        std::ifstream settingsFile(entry.path(), std::ios::binary);
        SettingsFile settings {};
        settingsFile.read(reinterpret_cast<char*>(&settings), sizeof(SettingsFile));
        settingsFile.close();
        settingsFiles.push_back(settings);
    }
}

void Generator::SaveSettings()
{
    std::string filenameString(filename);
    filenameString = "GeneratorSettings/" + (filenameString + ".bin");
    std::ofstream file(filenameString, std::ios::out | std::ios::binary);

    SettingsFile settingsFile;
    settingsFile.filename = std::string(filename) + ".bin";
    settingsFile.noiseSettings = noiseSettings;
    settingsFile.generatorSettings = generatorSettings;
    settingsFile.erosionSettings = erosionSettings;
    file.write(reinterpret_cast<const char*>(&settingsFile), sizeof SettingsFile);
    file.close();

    for(i32 i = 0; i < settingsFiles.size(); i++)
    {
        if(settingsFile.filename.compare(settingsFiles[i].filename) == 0)
        {
            settingsFiles[i] = settingsFile;
            return;
        }
    }

    settingsFiles.push_back(settingsFile);
}