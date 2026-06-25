#include "Resources.h"
#include <cstring>
#define CGLTF_IMPLEMENTATION
#include <Model.h>
#include <cgltf.h>

LightingSettings useLight = {true, false, false};
LightingSettings useLightWithShadow = {true, true, false};
LightingSettings noLight = {false, false, false};
LightingSettings useLightPBR = {true, false, true};

std::vector<DataDescriptor> base = {Vec3, Vec3, Vec3, Vec2};

glm::vec3 faceVerticePos[6][4] = 
{ 
{glm::vec3(-0.5,0.5,-0.5), glm::vec3(-0.5,0.5,0.5), glm::vec3(0.5,0.5,0.5), glm::vec3(0.5,0.5,-0.5)}, //TOP
{glm::vec3(0.5,-0.5,-0.5), glm::vec3(0.5,-0.5,0.5), glm::vec3(-0.5,-0.5,0.5), glm::vec3(-0.5,-0.5,-0.5)}, //BOTTOM
{glm::vec3(-0.5,-0.5,0.5), glm::vec3(-0.5,0.5,0.5), glm::vec3(-0.5,0.5,-0.5), glm::vec3(-0.5,-0.5,-0.5)}, //LEFT
{glm::vec3(0.5,-0.5,-0.5), glm::vec3(0.5,0.5,-0.5), glm::vec3(0.5,0.5,0.5), glm::vec3(0.5,-0.5,0.5)}, //RIGHT
{glm::vec3(0.5,-0.5,0.5), glm::vec3(0.5,0.5,0.5), glm::vec3(-0.5,0.5,0.5), glm::vec3(-0.5,-0.5,0.5)}, //FORWARD
{glm::vec3(-0.5,-0.5,-0.5), glm::vec3(-0.5,0.5,-0.5), glm::vec3(0.5,0.5,-0.5), glm::vec3(0.5,-0.5,-0.5)}  //BACKWARD
};

glm::vec3 faceNormal[6] =
{
	glm::vec3(0, 1, 0),
	glm::vec3(0, -1, 0),
	glm::vec3(-1, 0, 0),
	glm::vec3(1, 0, 0),
	glm::vec3(0, 0, 1),
	glm::vec3(0, 0, -1),
};

glm::vec2 faceUV[4] = 
{
    glm::vec2(0,0),
    glm::vec2(0,1),
    glm::vec2(1,1),
    glm::vec2(1,0)
};

void AddFace(std::vector<glm::f32>& vertexData, u32 face, glm::vec3 color)
{
	for (int i = 0; i < 4; i++)
	{
		vertexData.push_back(faceVerticePos[face][i].x);
		vertexData.push_back(faceVerticePos[face][i].y);
		vertexData.push_back(faceVerticePos[face][i].z);

		vertexData.push_back(faceNormal[face].x);
		vertexData.push_back(faceNormal[face].y);
		vertexData.push_back(faceNormal[face].z);

		vertexData.push_back(color.r);
		vertexData.push_back(color.g);
		vertexData.push_back(color.b);

		vertexData.push_back(faceUV[i].x);
		vertexData.push_back(faceUV[i].y);
	}
}

void AddFace(std::vector<glm::f32>& vertexData, u32 face, glm::vec3 color, glm::vec3 offset)
{
	for (int i = 0; i < 4; i++)
	{
		vertexData.push_back(faceVerticePos[face][i].x + offset.x);
		vertexData.push_back(faceVerticePos[face][i].y + offset.y);
		vertexData.push_back(faceVerticePos[face][i].z + offset.z);

		vertexData.push_back(faceNormal[face].x);
		vertexData.push_back(faceNormal[face].y);
		vertexData.push_back(faceNormal[face].z);

		vertexData.push_back(color.r);
		vertexData.push_back(color.g);
		vertexData.push_back(color.b);

		vertexData.push_back(faceUV[i].x);
		vertexData.push_back(faceUV[i].y);
	}
}



//NOTE(): Icoshpere's uv coords are not setup properly
ModelData::ModelData(Primitive primitive)
{    
    std::vector<glm::f32> vertexData;
    std::vector<glm::u32> indices;
 
    if(primitive == Primitive::CUBE)
    {
        for(int i = 0; i < 6; i++)
        {
            AddFace(vertexData, i, glm::vec3(1));
        }
    }
    else if(primitive == Primitive::PLANE)
    {
        //0 is Top face
        AddFace(vertexData, 0, glm::vec3(1));
        
        //Top face is at y=1 so we change it to 0
        vertexData[1] = 0;
        vertexData[12] = 0;
        vertexData[23] = 0;
        vertexData[34] = 0;
    }
    else if(primitive == Primitive::ICOSPHERE)
    {
        /*
        f32 phi = (1.0f + sqrt(5.0f)) * 0.5f; // golden ratio
        f32 a = 1.0f;
        f32 b = 1.0f / phi;
        auto v1  = glm::vec3(0, b, -a);
        auto v2  = glm::vec3(b, a, 0);
        auto v3  = glm::vec3(-b, a, 0);
        auto v4  = glm::vec3(0, b, a);
        auto v5  = glm::vec3(0, -b, a);
        auto v6  = glm::vec3(-a, 0, b);
        auto v7  = glm::vec3(0, -b, -a);
        auto v8  = glm::vec3(a, 0, -b);
        auto v9  = glm::vec3(a, 0, b);
        auto v10 = glm::vec3(-a, 0, -b);
        auto v11 = glm::vec3(b, -a, 0);
        auto v12 = glm::vec3(-b, -a, 0);

        v1 = (1.0f/glm::l1Norm(v1)) * v1;
        v2 = (1.0f/glm::l1Norm(v2)) * v2;
        v3 = (1.0f/glm::l1Norm(v3)) * v3;
        v4 = (1.0f/glm::l1Norm(v4)) * v4;
        v5 = (1.0f/glm::l1Norm(v5)) * v5;
        v6 = (1.0f/glm::l1Norm(v6)) * v6;
        v7 = (1.0f/glm::l1Norm(v7)) * v7;
        v8 = (1.0f/glm::l1Norm(v8)) * v8;
        v9 = (1.0f/glm::l1Norm(v9)) * v9;
        v10 = (1.0f/glm::l1Norm(v10)) * v10;
        v11 = (1.0f/glm::l1Norm(v11)) * v11;
        v12 = (1.0f/glm::l1Norm(v12)) * v12;

        std::vector<glm::vec3> temp;
        temp.push_back(v1);
        temp.push_back(v2);
        temp.push_back(v3);
        temp.push_back(v4);
        temp.push_back(v5);
        temp.push_back(v6);
        temp.push_back(v7);
        temp.push_back(v8);
        temp.push_back(v9);
        temp.push_back(v10);
        temp.push_back(v11);
        temp.push_back(v12);

        indices.push_back(2);
        indices.push_back(1);
        indices.push_back(0);
        
        indices.push_back(1);
        indices.push_back(2);
        indices.push_back(3);

        indices.push_back(5);
        indices.push_back(4);
        indices.push_back(3);

        indices.push_back(4);
        indices.push_back(8);
        indices.push_back(3);

        indices.push_back(7);
        indices.push_back(6);
        indices.push_back(0);

        indices.push_back(6);
        indices.push_back(9);
        indices.push_back(0);

        indices.push_back(11);
        indices.push_back(10);
        indices.push_back(4);

        indices.push_back(10);
        indices.push_back(11);
        indices.push_back(6);

        indices.push_back(9);
        indices.push_back(5);
        indices.push_back(2);

        indices.push_back(5);
        indices.push_back(9);
        indices.push_back(11);

        indices.push_back(8);
        indices.push_back(7);
        indices.push_back(1);

        indices.push_back(7);
        indices.push_back(8);
        indices.push_back(10);

        indices.push_back(2);
        indices.push_back(5);
        indices.push_back(3);

        indices.push_back(8);
        indices.push_back(1);
        indices.push_back(3);

        indices.push_back(9);
        indices.push_back(2);
        indices.push_back(0);

        indices.push_back(1);
        indices.push_back(7);
        indices.push_back(0);

        indices.push_back(11);
        indices.push_back(9);
        indices.push_back(6);

        indices.push_back(7);
        indices.push_back(10);
        indices.push_back(6);

        indices.push_back(5);
        indices.push_back(11);
        indices.push_back(4);

        indices.push_back(10);
        indices.push_back(8);
        indices.push_back(4);


        for(i32 i = 0; i < indices.size(); i+=3)
        {            
            glm::vec3 vn1 = temp[indices[i + 1]] - temp[indices[i]];
            glm::vec3 vn2 = temp[indices[i + 2]] - temp[indices[i]];
            glm::vec3 normal = glm::cross(vn1, vn2);

            i32 index = i/3;
            std::cout<<"INDEX: "<<index<<std::endl;
            vertexData.push_back(temp[index].x);
            vertexData.push_back(temp[index].y);
            vertexData.push_back(temp[index].z);

            vertexData.push_back(normal.x);
            vertexData.push_back(normal.y);
            vertexData.push_back(normal.z);

            vertexData.push_back(1.0f);
            vertexData.push_back(1.0f);
            vertexData.push_back(1.0f);

            vertexData.push_back(0);
            vertexData.push_back(0);
        }
        */

        const float X=.525731112119133606f;
        const float Z=.850650808352039932f;
        const float N=0.f;
        
        const std::vector<glm::vec3> vertices=
        {
        glm::vec3(-X,N,Z), glm::vec3(X,N,Z), glm::vec3(-X,N,-Z), glm::vec3(X,N,-Z),
        glm::vec3(N,Z,X), glm::vec3(N,Z,-X), glm::vec3(N,-Z,X), glm::vec3(N,-Z,-X),
        glm::vec3(Z,X,N), glm::vec3(-Z,X, N), glm::vec3(Z,-X,N), glm::vec3(-Z,-X, N)
        };

        std::vector<glm::uvec3> triangles=
        {
        glm::uvec3(0,4,1),glm::uvec3(0,9,4),glm::uvec3(9,5,4),glm::uvec3(4,5,8),glm::uvec3(4,8,1),
        glm::uvec3(8,10,1),glm::uvec3(8,3,10),glm::uvec3(5,3,8),glm::uvec3(5,2,3),glm::uvec3(2,7,3),
        glm::uvec3(7,10,3),glm::uvec3(7,6,10),glm::uvec3(7,11,6),glm::uvec3(11,0,6),glm::uvec3(0,1,6),
        glm::uvec3(6,1,10),glm::uvec3(9,0,11),glm::uvec3(9,11,2),glm::uvec3(9,2,5),glm::uvec3(7,2,11)
        };
        
        indices=
        {
        0,4,1,0,9,4,9,5,4,4,5,8,4,8,1,
        8,10,1,8,3,10,5,3,8,5,2,3,2,7,3,
        7,10,3,7,6,10,7,11,6,11,0,6,0,1,6,
        6,1,10,9,0,11,9,11,2,9,2,5,7,2,11
        };
        //Technically this could get hardcoded but it shouldn't matter
        std::reverse(indices.begin(), indices.end());

        for(i32 i = 0; i < vertices.size(); i++)
        {
            vertexData.push_back(vertices[i].x);
            vertexData.push_back(vertices[i].y);
            vertexData.push_back(vertices[i].z);

            glm::vec3 normal = glm::normalize(vertices[i]);

            vertexData.push_back(normal.x);
            vertexData.push_back(normal.y);
            vertexData.push_back(normal.z);

            vertexData.push_back(1.0f);
            vertexData.push_back(1.0f);
            vertexData.push_back(1.0f);

            vertexData.push_back(0.0f);
            vertexData.push_back(0.0f);
        }

        SetupBuffers(vertexData, indices, base);
        return;
    }
    else if(primitive == ICOSPHERE_SUB)
    {
        const float X=.525731112119133606f;
        const float Z=.850650808352039932f;
        const float N=0.f;
        
        std::vector<glm::vec3> vertices=
        {
        glm::vec3(-X,N,Z), glm::vec3(X,N,Z), glm::vec3(-X,N,-Z), glm::vec3(X,N,-Z),
        glm::vec3(N,Z,X), glm::vec3(N,Z,-X), glm::vec3(N,-Z,X), glm::vec3(N,-Z,-X),
        glm::vec3(Z,X,N), glm::vec3(-Z,X, N), glm::vec3(Z,-X,N), glm::vec3(-Z,-X, N)
        };

        std::vector<glm::uvec3> triangles=
        {
        glm::uvec3(0,4,1),glm::uvec3(0,9,4),glm::uvec3(9,5,4),glm::uvec3(4,5,8),glm::uvec3(4,8,1),
        glm::uvec3(8,10,1),glm::uvec3(8,3,10),glm::uvec3(5,3,8),glm::uvec3(5,2,3),glm::uvec3(2,7,3),
        glm::uvec3(7,10,3),glm::uvec3(7,6,10),glm::uvec3(7,11,6),glm::uvec3(11,0,6),glm::uvec3(0,1,6),
        glm::uvec3(6,1,10),glm::uvec3(9,0,11),glm::uvec3(9,11,2),glm::uvec3(9,2,5),glm::uvec3(7,2,11)
        };
        
        indices=
        {
        0,4,1,0,9,4,9,5,4,4,5,8,4,8,1,
        8,10,1,8,3,10,5,3,8,5,2,3,2,7,3,
        7,10,3,7,6,10,7,11,6,11,0,6,0,1,6,
        6,1,10,9,0,11,9,11,2,9,2,5,7,2,11
        };
        //Technically this could get hardcoded but it shouldn't matter
        std::reverse(indices.begin(), indices.end());

        i32 subdivisions = 1;

        for(i32 s = 0; s < subdivisions; s++)
        {
            std::vector<glm::vec3> outVertices;
            std::vector<u32> outIndices;
            i32 triIndex = 0;
            for(i32 i = 0; i < indices.size(); i+=3)
            {
                glm::vec3 v1 = vertices[indices[i]];
                glm::vec3 v2 = vertices[indices[i + 1]];
                glm::vec3 v3 = vertices[indices[i + 2]];

                glm::vec3 p1 = (v2 - v1)/2.0f;
                glm::vec3 p2 = (v2 - v3)/2.0f;
                glm::vec3 p3 = (v3 - v1)/2.0f;

                outVertices.push_back(v1); //0
                outVertices.push_back(p1); //1
                outVertices.push_back(p3); //2
                outVertices.push_back(v2); //3
                outVertices.push_back(p2); //4
                outVertices.push_back(v3); //5

                outIndices.push_back(triIndex);
                outIndices.push_back(triIndex + 1);
                outIndices.push_back(triIndex + 2);

                outIndices.push_back(triIndex + 1);
                outIndices.push_back(triIndex + 2);
                outIndices.push_back(triIndex + 4);

                outIndices.push_back(triIndex + 1);
                outIndices.push_back(triIndex + 3);
                outIndices.push_back(triIndex + 4);
             
                outIndices.push_back(triIndex + 2);
                outIndices.push_back(triIndex + 4);
                outIndices.push_back(triIndex + 5);

                triIndex += 6;
            }
            
            vertices = outVertices;
            indices = outIndices;
        }

        for(i32 i = 0; i < indices.size(); i++)
        {
            glm::vec3 normal = glm::normalize(vertices[indices[i]]);

            vertexData.push_back(normal.x);
            vertexData.push_back(normal.y);
            vertexData.push_back(normal.z);

            vertexData.push_back(normal.x);
            vertexData.push_back(normal.y);
            vertexData.push_back(normal.z);

            vertexData.push_back(1.0f);
            vertexData.push_back(1.0f);
            vertexData.push_back(1.0f);

            vertexData.push_back(0.0f);
            vertexData.push_back(0.0f);
        }

        SetupBuffers(vertexData, indices, base);
        return;
    }

    u32 indiceCount = (vertexData.size() / (11 * 2)) * 3;
	indices.reserve(indiceCount);

	int triIndex = 0;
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

    SetupBuffers(vertexData, indices, base);
}

void* accessor_at(const cgltf_accessor* accessor, const void* buffer_begin, cgltf_size i) {
    assert(i < accessor->count);
    assert(accessor->buffer_view);

    uint8_t* buffer_view_begin = (uint8_t*)buffer_begin + accessor->buffer_view->offset;
    uint8_t* accessor_begin = buffer_view_begin + accessor->offset;
    cgltf_size stride = accessor->stride;
    if(stride == 0) {
        stride = cgltf_calc_size(accessor->type, accessor->component_type);
    }
    void* attribute_ptr = accessor_begin + i * stride;
    return attribute_ptr;
}

uint32_t* parse_indices(const cgltf_primitive* primitive, uint32_t* indices_count) {
    assert(primitive);
    assert(primitive->indices);


    const cgltf_accessor* indices_ax = primitive->indices;
    assert(indices_ax->buffer_view);
    assert(indices_ax->buffer_view->buffer);
    assert(indices_ax->buffer_view->buffer->data);
    const void* buffer_data = indices_ax->buffer_view->buffer->data;
    cgltf_size data_size = indices_ax->buffer_view->size;

    uint32_t out_indices_count = indices_ax->count;
    uint32_t* out_indices = (uint32_t*)malloc(sizeof(uint32_t) * out_indices_count);

    switch(indices_ax->component_type) {
        case cgltf_component_type_r_8:
            {
                for(cgltf_size i = 0; i < out_indices_count; i ++) {
                    out_indices[i] = *(int8_t*)accessor_at(indices_ax, buffer_data, i);
                }
            }
            break;
        case cgltf_component_type_r_8u:
            {
                for(cgltf_size i = 0; i < out_indices_count; i ++) {
                    out_indices[i] = *(uint8_t*)accessor_at(indices_ax, buffer_data, i);
                }
            }
            break;
        case cgltf_component_type_r_16:
            {
                for(cgltf_size i = 0; i < out_indices_count; i ++) {
                    out_indices[i] = *(int16_t*)accessor_at(indices_ax, buffer_data, i);
                }
            }
            break;
        case cgltf_component_type_r_16u:
            {
                for(cgltf_size i = 0; i < out_indices_count; i ++) {
                    out_indices[i] = *(uint16_t*)accessor_at(indices_ax, buffer_data, i);
                }
            }
            break;
        case cgltf_component_type_r_32u:
            {
                for(cgltf_size i = 0; i < out_indices_count; i ++) {
                    out_indices[i] = *(uint32_t*)accessor_at(indices_ax, buffer_data, i);
                }
            }
            break;
        default:
            assert(0 && "invalid index format");
            break;

    }

    *indices_count = out_indices_count;
    return out_indices;
}

AMesh::AMesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices, std::vector<Texture> textures)
{
    this->vertices = vertices;
    this->indices = indices;
    this->textures = textures;

    // now that we have all the required data, set the vertex buffers and its attribute pointers.
    SetupMesh();
}

void AMesh::SetupMesh()
{
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);
  
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), &vertices[0], GL_STATIC_DRAW);  

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), 
                 &indices[0], GL_STATIC_DRAW);

    // vertex positions
    glEnableVertexAttribArray(0);	
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    // vertex normals
    glEnableVertexAttribArray(1);	
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));
    // vertex texture coords
    glEnableVertexAttribArray(2);	
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));

    glBindVertexArray(0);
}

void AMesh::Draw() 
{
    unsigned int diffuseNr = 1;
    unsigned int specularNr = 1;
    for(unsigned int i = 0; i < textures.size(); i++)
    {
        //glActiveTexture(GL_TEXTURE0 + i); // activate proper texture unit before binding
        // retrieve texture number (the N in diffuse_textureN)
        /*
        string number;
        string name = textures[i].type;
        if(name == "texture_diffuse")
            number = std::to_string(diffuseNr++);
        else if(name == "texture_specular")
            number = std::to_string(specularNr++);

        shader.setInt(("material." + name + number).c_str(), i);
        glBindTexture(GL_TEXTURE_2D, textures[i].id);
        */
    }
    //glActiveTexture(GL_TEXTURE0);

    // draw mesh
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void AModel::Bind()
{
    glBindVertexArray(meshes[0].VAO);
}

void AModel::Draw()
{
    for(unsigned int i = 0; i < meshes.size(); i++)
        meshes[i].Draw();
}

std::vector<Texture> AModel::LoadMaterialTextures(aiMaterial *mat, aiTextureType type, std::string typeName)
{
    std::vector<Texture> textures;
    std::vector<std::string> loaded;
    for(unsigned int i = 0; i < mat->GetTextureCount(type); i++)
    {
        aiString str;
        mat->GetTexture(type, i, &str);
        // check if texture was loaded before and if so, continue to next iteration: skip loading a new texture
        bool skip = false;
        for(unsigned int j = 0; j < textures_loaded.size(); j++)
        {
            
            if(std::strcmp(textures_loaded[j].first.c_str(), str.C_Str()) == 0)
            {
                textures.push_back(textures_loaded[j].second);
                skip = true; // a texture with the same filepath has already been loaded, continue to next one. (optimization)
                break;
            }
            
        }
        if(!skip)
        {   // if texture hasn't been loaded already, load it
            Texture texture = resources.LoadTexture(std::string(str.C_Str()));
            //texture.id = TextureFromFile(str.C_Str(), this->directory);
            //texture.type = typeName;
            //texture.path = str.C_Str();
            textures.push_back(texture);
            textures_loaded.push_back(std::pair(str.C_Str(), texture));  // store it as texture loaded for entire model, to ensure we won't unnecessary load duplicate textures.
        }
    }
    return textures;
}

AMesh AModel::ProcessMesh(aiMesh *mesh, const aiScene *scene, std::vector<Texture>& diffuse)
{
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<Texture> textures;
    // walk through each of the mesh's vertices
    for(unsigned int i = 0; i < mesh->mNumVertices; i++)
    {
        Vertex vertex;
        glm::vec3 vector; // we declare a placeholder vector since assimp uses its own vector class that doesn't directly convert to glm's vec3 class so we transfer the data to this placeholder glm::vec3 first.
                          // positions
        vector.x = mesh->mVertices[i].x;
        vector.y = mesh->mVertices[i].y;
        vector.z = mesh->mVertices[i].z;
        vertex.Position = vector;
        // normals
        if (mesh->HasNormals())
        {
            vector.x = mesh->mNormals[i].x;
            vector.y = mesh->mNormals[i].y;
            vector.z = mesh->mNormals[i].z;
            vertex.Normal = vector;
        }
        // texture coordinates
        if(mesh->mTextureCoords[0]) // does the mesh contain texture coordinates?
        {
            glm::vec2 vec;
            // a vertex can contain up to 8 different texture coordinates. We thus make the assumption that we won't 
            // use models where a vertex can have multiple texture coordinates so we always take the first set (0).
            vec.x = mesh->mTextureCoords[0][i].x; 
            vec.y = mesh->mTextureCoords[0][i].y;
            vertex.TexCoords = vec;
            /*
            // tangent
            vector.x = mesh->mTangents[i].x;
            vector.y = mesh->mTangents[i].y;
            vector.z = mesh->mTangents[i].z;
            vertex.Tangent = vector;
            // bitangent
            vector.x = mesh->mBitangents[i].x;
            vector.y = mesh->mBitangents[i].y;
            vector.z = mesh->mBitangents[i].z;
            vertex.Bitangent = vector;
            */
        }
        else
            vertex.TexCoords = glm::vec2(0.0f, 0.0f);

        vertices.push_back(vertex);
    }
    // now wak through each of the mesh's faces (a face is a mesh its triangle) and retrieve the corresponding vertex indices.
    for(unsigned int i = 0; i < mesh->mNumFaces; i++)
    {
        aiFace face = mesh->mFaces[i];
        // retrieve all indices of the face and store them in the indices vector
        for(unsigned int j = 0; j < face.mNumIndices; j++)
            indices.push_back(face.mIndices[j]);        
    }
    // process materials
    aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];    
    // we assume a convention for sampler names in the shaders. Each diffuse texture should be named
    // as 'texture_diffuseN' where N is a sequential number ranging from 1 to MAX_SAMPLER_NUMBER. 
    // Same applies to other texture as the following list summarizes:
    // diffuse: texture_diffuseN
    // specular: texture_specularN
    // normal: texture_normalN

    // 1. diffuse maps
    std::vector<Texture> diffuseMaps = LoadMaterialTextures(material, aiTextureType_DIFFUSE, "texture_diffuse");
    
    for(i32 i = 0; i < diffuseMaps.size(); i++)
    {
        diffuse.push_back(diffuseMaps[i]);
    }
    textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());
    // 2. specular maps
    std::vector<Texture> specularMaps = LoadMaterialTextures(material, aiTextureType_SPECULAR, "texture_specular");
    textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());
    // 3. normal maps
    std::vector<Texture> normalMaps = LoadMaterialTextures(material, aiTextureType_HEIGHT, "texture_normal");
    textures.insert(textures.end(), normalMaps.begin(), normalMaps.end());
    // 4. height maps
    std::vector<Texture> heightMaps = LoadMaterialTextures(material, aiTextureType_AMBIENT, "texture_height");
    textures.insert(textures.end(), heightMaps.begin(), heightMaps.end());

    // return a mesh object created from the extracted mesh data
    return AMesh(vertices, indices, textures);
} 

void AModel::ProcessNode(aiNode *node, const aiScene *scene, std::vector<Texture>& diffuse)
{
    // process all the node's meshes (if any)
    for(unsigned int i = 0; i < node->mNumMeshes; i++)
    {
        aiMesh *mesh = scene->mMeshes[node->mMeshes[i]]; 
        meshes.push_back(ProcessMesh(mesh, scene, diffuse));			
    }
    // then do the same for each of its children
    for(unsigned int i = 0; i < node->mNumChildren; i++)
    {
        ProcessNode(node->mChildren[i], scene, diffuse);
    }
}

void AModel::LoadModel(std::string path, std::vector<Texture>& diffuse)
{
    Assimp::Importer import;
    const aiScene *scene = import.ReadFile(path, aiProcess_Triangulate | aiProcess_FlipUVs);	

    if(!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) 
    {
        std::cout << "ERROR::ASSIMP::" << import.GetErrorString() << std::endl;
        return;
    }
    directory = path.substr(0, path.find_last_of('/'));

    ProcessNode(scene->mRootNode, scene, diffuse);
}

ModelData::ModelData(const char* path, unsigned char** textureData, size_t* textureSize)
{
    cgltf_options options = {};
    cgltf_data* data = NULL;
    cgltf_result result = cgltf_parse_file(&options, path, &data);

    if(result == cgltf_result_file_not_found)
    {
        std::cout<<"File not found at: " << path<<std::endl;
        return;
    }

    cgltf_result load_buffers = cgltf_load_buffers(&options, data, path);
    if(load_buffers != cgltf_result_success)
    {
        std::cout<<"Error loading buffers."<<std::endl;
    }

    std::vector<f32> vertexData;
    std::vector<u32> indices;

    std::vector<glm::vec3> positions;
    std::vector<glm::vec3> normals;
    std::vector<glm::vec3> colors;
    std::vector<glm::vec2> uvs;

    if (result == cgltf_result_success)
    {
        //Add multiple mesh support
        for(i32 i = 0; i < data->meshes_count; i++)
        {

            for(i32 j = 0; j < data->meshes[i].primitives_count; j++)
            {        
                u32* indicesData = nullptr;
                u32 indiceCount = 0;
                cgltf_primitive& primitive = data->meshes[i].primitives[j];
                cgltf_material* material = primitive.material;
                cgltf_texture* colorTex;
                glm::vec3 baseColor = glm::vec3(1.0f);
                bool hasBaseColor = false;

                if(material)
                {
                    cgltf_pbr_metallic_roughness& pbr = material->pbr_metallic_roughness;
                    colorTex = pbr.base_color_texture.texture;

                        std::cout << "Mat found!\n";
                    if(colorTex && colorTex->image)
                    {
                        cgltf_image* image = colorTex->image;

                        std::cout << "Texture found!\n";

                        // GLB embedded image
                        if(image->buffer_view)
                        {
                            cgltf_buffer_view* bv = image->buffer_view;
                            cgltf_buffer* buffer = bv->buffer;

                            unsigned char* imageData =
                                (unsigned char*)buffer->data +
                                bv->offset;

                            size_t imageSize = bv->size;
                            
                            *textureData = new unsigned char[imageSize];
                            memcpy(*textureData, imageData, imageSize);
                            *textureSize = imageSize;
                            // imageData now contains PNG/JPEG bytes
                        }
                    }

                    baseColor = glm::vec3(pbr.base_color_factor[0], pbr.base_color_factor[1], pbr.base_color_factor[2]);
                    hasBaseColor = true;
                }
                //indicesData = parse_indices(&data->meshes[i].primitives[j], &indiceCount);
                indicesData = parse_indices(&primitive, &indiceCount);

                for(i32 in = 0; in < indiceCount; in++)
                {
                    indices.push_back(indicesData[in]);
                }

                free(indicesData);

                for(i32 k = 0; k < data->meshes[i].primitives[j].attributes_count; k++)
                {
                    cgltf_primitive* primitive = &data->meshes[i].primitives[j];
                    cgltf_attribute& attrib = primitive->attributes[k]; //attribute
                    cgltf_accessor* attrib_ax = attrib.data; //attribute accessor
                    assert(attrib_ax && attrib_ax->buffer_view && attrib_ax->buffer_view->buffer && attrib_ax->buffer_view->buffer->data);
                    void* buffer_data = attrib_ax->buffer_view->buffer->data;
                    uint32_t pos_num = attrib_ax->count;
                    
                    switch(attrib.type) 
                    {
                        case cgltf_attribute_type_position: 
                        { 
                            for(cgltf_size p = 0; p < pos_num; ++p) 
                            {
                                float* vert_data = (float*)accessor_at(attrib_ax, buffer_data, p);
                                positions.push_back(glm::vec3(vert_data[0], vert_data[1], vert_data[2]));
                                if(hasBaseColor) colors.push_back(baseColor);
                            }
                        }
                        break;

                        case cgltf_attribute_type_normal: 
                        { 
                            for(cgltf_size p = 0; p < pos_num; ++p) 
                            {
                                float* vert_data = (float*)accessor_at(attrib_ax, buffer_data, p);
                                normals.push_back(glm::vec3(vert_data[0], vert_data[1], vert_data[2]));
                            }
                        }
                        break;
                        
                        case cgltf_attribute_type_color: 
                        { 
                            if(attrib_ax->component_type ==  cgltf_component_type_r_16u)
                            {
                                for(cgltf_size p = 0; p < pos_num; ++p) 
                                {
                                    u16* vert_data = (u16*)accessor_at(attrib_ax, buffer_data, p);
                                    if(hasBaseColor) continue;
                                    colors.push_back(glm::vec3(vert_data[0], vert_data[1], vert_data[2]));
                                    colors[colors.size() - 1] /= 65535.0;
                                }
                            }
                            else if(attrib_ax->component_type == cgltf_component_type_r_8u)
                            {
                                for(cgltf_size p = 0; p < pos_num; ++p) 
                                {
                                    u8* vert_data = (u8*)accessor_at(attrib_ax, buffer_data, p);
                                    colors.push_back(glm::vec3(vert_data[0], vert_data[1], vert_data[2]));
                                    colors[colors.size() - 1] /= 255.0;
                                }
                            }
                            //assert(attrib_ax->component_type == cgltf_component_type_r_32f && "colors are only supported as floats");
                        }
                        break;

                        case cgltf_attribute_type_texcoord:
                        {
                            for(cgltf_size p = 0; p < pos_num; ++p) 
                            {
                                float* vert_data = (float*)accessor_at(attrib_ax, buffer_data, p);
                                uvs.push_back(glm::vec2(vert_data[0], vert_data[1]));
                            }
                        }

                        break;
                    }
                }
            }

            u32 halfColorSize = 0;//colors.size()/2;
            std::cout<<"P: "<<positions.size() << "  N: "<<normals.size()<< "  C: "<<colors.size()<< "  U: "<<uvs.size()<<std::endl;
            for(int i = 0; i < positions.size(); i++)
            {
                vertexData.push_back(positions[i].x);
                vertexData.push_back(positions[i].y);
                vertexData.push_back(positions[i].z);

                if(uvs.size() != 0)
                {
                    vertexData.push_back(uvs[i].x);
                    vertexData.push_back(uvs[i].y);
                }
                else
                {
                    vertexData.push_back(0.0f);
                    vertexData.push_back(0.0f);
                }
                
                /*
                if(normals.size() != 0)
                {
                    vertexData.push_back(normals[i].x);
                    vertexData.push_back(normals[i].y);
                    vertexData.push_back(normals[i].z);
                }

                //Sometimes it's needed and sometimes it's not ???
                if(colors.size() != 0)
                {
                    vertexData.push_back(colors[i + halfColorSize].x);
                    vertexData.push_back(colors[i + halfColorSize].y);
                    vertexData.push_back(colors[i + halfColorSize].z);
                }
                else
                {
                    vertexData.push_back(1.0f);
                    vertexData.push_back(1.0f);
                    vertexData.push_back(1.0f);
                } 
                */
            }
            //SetupBuffers(vertexData, indices, base);//hehhehhe
            std::vector<DataDescriptor> treelmao = {Vec3, Vec2};
            SetupBuffers(vertexData, indices, treelmao);

            positions.clear();
            normals.clear();
            colors.clear();
            uvs.clear();
        }
    	cgltf_free(data);
    }   

 

    //SetupBuffers(vertexData, indices, base);
}

ModelData::ModelData(std::vector<f32>& vertexData, std::vector<u32>& indices)
{
    SetupBuffers(vertexData, indices, base);
}

void ModelData::Create(std::vector<f32>& vertexData, std::vector<u32>& indices)
{
    SetupBuffers(vertexData, indices, base);
}

void ModelData::Create(std::vector<f32>& vertexData, std::vector<u32>& indices, std::vector<DataDescriptor>& dataLayout)
{
    SetupBuffers(vertexData, indices, dataLayout);
}

void ModelData::Free()
{
    for(i32 i = 0; i < VAO.size(); i++)
    {
        glDeleteBuffers(1, &(VBO[i]));
        glDeleteBuffers(1, &(EBO[i]));
        glDeleteVertexArrays(1, &(VAO[i]));
        indiceCounts[i] = 0;
    }

    VAO.clear();
    VBO.clear();
    EBO.clear();

    indiceCounts.clear();
}

void ModelData::SetupBuffers(std::vector<f32>& vertexData, std::vector<u32>& indices, std::vector<DataDescriptor>& dataLayout)
{
    indiceCounts.push_back(indices.size());

    VAO.push_back(0);
    VBO.push_back(0);
    EBO.push_back(0);

    u32 lastIndex = VAO.size() - 1;

    glGenVertexArrays(1, &(VAO[lastIndex]));
    glGenBuffers(1, &(VBO[lastIndex]));
    glGenBuffers(1, &(EBO[lastIndex]));
    glBindVertexArray(VAO[lastIndex]);

    glBindBuffer(GL_ARRAY_BUFFER, VBO[lastIndex]);
    glBufferData(GL_ARRAY_BUFFER, vertexData.size() * sizeof(f32), vertexData.data(), GL_STATIC_DRAW);
    
    i32 sum = 0;

    for(i32 i = 0; i < dataLayout.size(); i++)
    {
        if(dataLayout[i] == DataDescriptor::Vec3)
        {
            sum += 3;
        }
        else if(dataLayout[i] == DataDescriptor::Vec2)
        {
            sum += 2;
        }
    }

    i32 stride = 0; 

    for(i32 i = 0; i < dataLayout.size(); i++)
    {
        i32 elementCount = 0;
        if(dataLayout[i] == DataDescriptor::Vec3) elementCount = 3;
        else if(dataLayout[i] == DataDescriptor::Vec2) elementCount = 2;

        glVertexAttribPointer(i, elementCount, GL_FLOAT, GL_FALSE, sum * sizeof(f32), (void*)(stride * sizeof(f32)));
        glEnableVertexAttribArray(i);
        stride += elementCount;
    }

    /*
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 11 * sizeof(f32), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 11 * sizeof(f32), (void*)(3 * sizeof(f32)));
    glEnableVertexAttribArray(1);

    glVertexAttribPointer(2, 3, GL_FLOAT, GL_TRUE, 11 * sizeof(f32), (void*)(6 * sizeof(f32)));
    glEnableVertexAttribArray(2);

    glVertexAttribPointer(3, 2, GL_FLOAT, GL_TRUE, 11 * sizeof(f32), (void*)(9 * sizeof(f32)));
    glEnableVertexAttribArray(3);

    */
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO[lastIndex]);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(u32), indices.data(), GL_STATIC_DRAW);
}

Model::Model(ModelDataHandle modelDataHandle,  MaterialHandle materialHandle, Transform transform, LightingSettings lightingSettings)
{
    this->modelDataHandle = modelDataHandle;
    this->materialHandle = materialHandle;
    //this->shader = shader;
    transformHandle = transforms.Append(transform);
    this->lightingSettings = lightingSettings;
}

Model::Model(ModelDataHandle modelDataHandle,  MaterialHandle materialHandle, TransformHandle transformHandle, LightingSettings lightingSettings)
{
    this->modelDataHandle = modelDataHandle;
    this->materialHandle = materialHandle;
    //this->shader = shader;
    this->transformHandle = transformHandle;
    this->lightingSettings = lightingSettings;
}

void Model::SetMat4(std::string name, mat4 mat)
{
    RenderList& renderList = renderer.renderLists[materialHandle.renderListIndex]; 
    
    bool hasUniform, hasStaticUniform;
    CheckUniform(name, V_MAT4, hasUniform, hasStaticUniform);

    if(hasUniform)
    {
        UniformHandle& uniformHandle = renderList.materials.Get(materialHandle, renderList.uniformsOffsets[name]);
        if(uniformHandle.index == 0)
            uniformHandle = renderer.AddMat4(mat);
        else
            renderer.mat4Uniforms.Get(uniformHandle) = mat;
    }
    else if(hasStaticUniform)
    {
        UniformHandle& uniformHandle = renderList.uniformsStatic[name];
        if(uniformHandle.index == 0)
            uniformHandle = renderer.AddMat4(mat);
        else
            renderer.mat4Uniforms.Get(uniformHandle) = mat;
    }
}

void Model::SetMat3(std::string name, mat3 mat)
{
    RenderList& renderList = renderer.renderLists[materialHandle.renderListIndex]; 
    
    bool hasUniform, hasStaticUniform;
    CheckUniform(name, V_MAT3, hasUniform, hasStaticUniform);

    if(hasUniform)
    {
        UniformHandle& uniformHandle = renderList.materials.Get(materialHandle, renderList.uniformsOffsets[name]);
        if(uniformHandle.index == 0)
            uniformHandle = renderer.AddMat3(mat);
        else
            renderer.mat3Uniforms.Get(uniformHandle) = mat;
    }
    else if(hasStaticUniform)
    {
        UniformHandle& uniformHandle = renderList.uniformsStatic[name];
        if(uniformHandle.index == 0)
            uniformHandle = renderer.AddMat3(mat);
        else
            renderer.mat3Uniforms.Get(uniformHandle) = mat;
    }
}

void Model::SetMat2(std::string name, mat2 mat)
{
    RenderList& renderList = renderer.renderLists[materialHandle.renderListIndex]; 
    
    bool hasUniform, hasStaticUniform;
    CheckUniform(name, V_MAT2, hasUniform, hasStaticUniform);

    if(hasUniform)
    {
        UniformHandle& uniformHandle = renderList.materials.Get(materialHandle, renderList.uniformsOffsets[name]);
        if(uniformHandle.index == 0)
            uniformHandle = renderer.AddMat2(mat);
        else
            renderer.mat2Uniforms.Get(uniformHandle) = mat;
    }
    else if(hasStaticUniform)
    {
        UniformHandle& uniformHandle = renderList.uniformsStatic[name];
        if(uniformHandle.index == 0)
            uniformHandle = renderer.AddMat2(mat);
        else
            renderer.mat2Uniforms.Get(uniformHandle) = mat;
    }
}

void Model::SetVec4(std::string name, vec4 vec)
{
    RenderList& renderList = renderer.renderLists[materialHandle.renderListIndex]; 
    
    bool hasUniform, hasStaticUniform;
    CheckUniform(name, V_VEC4, hasUniform, hasStaticUniform);

    if(hasUniform)
    {
        UniformHandle& uniformHandle = renderList.materials.Get(materialHandle, renderList.uniformsOffsets[name]);
        if(uniformHandle.index == 0)
            uniformHandle = renderer.AddVec4(vec);
        else
            renderer.vec4Uniforms.Get(uniformHandle) = vec;
    }
    else if(hasStaticUniform)
    {
        UniformHandle& uniformHandle = renderList.uniformsStatic[name];
        if(uniformHandle.index == 0)
            uniformHandle = renderer.AddVec4(vec);
        else
            renderer.vec4Uniforms.Get(uniformHandle) = vec;
    }
}

void Model::SetVec3(std::string name, vec3 vec)
{
    RenderList& renderList = renderer.renderLists[materialHandle.renderListIndex]; 
    
    bool hasUniform, hasStaticUniform;
    CheckUniform(name, V_VEC3, hasUniform, hasStaticUniform);

    if(hasUniform)
    {
        UniformHandle& uniformHandle = renderList.materials.Get(materialHandle, renderList.uniformsOffsets[name]);
        if(uniformHandle.index == 0)
            uniformHandle = renderer.AddVec3(vec);
        else
            renderer.vec3Uniforms.Get(uniformHandle) = vec;
    }
    else if(hasStaticUniform)
    {
        UniformHandle& uniformHandle = renderList.uniformsStatic[name];
        if(uniformHandle.index == 0)
            uniformHandle = renderer.AddVec3(vec);
        else
            renderer.vec3Uniforms.Get(uniformHandle) = vec;
    }
}

void Model::SetVec2(std::string name, vec2 vec)
{
    RenderList& renderList = renderer.renderLists[materialHandle.renderListIndex]; 
    
    bool hasUniform, hasStaticUniform;
    CheckUniform(name, V_VEC2, hasUniform, hasStaticUniform);

    if(hasUniform)
    {
        UniformHandle& uniformHandle = renderList.materials.Get(materialHandle, renderList.uniformsOffsets[name]);
        if(uniformHandle.index == 0)
            uniformHandle = renderer.AddVec2(vec);
        else
            renderer.vec2Uniforms.Get(uniformHandle) = vec;
    }
    else if(hasStaticUniform)
    {
        UniformHandle& uniformHandle = renderList.uniformsStatic[name];
        if(uniformHandle.index == 0)
            uniformHandle = renderer.AddVec2(vec);
        else
            renderer.vec2Uniforms.Get(uniformHandle) = vec;
    }
}

void Model::SetFloat(std::string name, f32 floatVal)
{
    RenderList& renderList = renderer.renderLists[materialHandle.renderListIndex]; 
    
    bool hasUniform, hasStaticUniform;
    CheckUniform(name, V_FLOAT, hasUniform, hasStaticUniform);

    if(hasUniform)
    {
        UniformHandle& uniformHandle = renderList.materials.Get(materialHandle, renderList.uniformsOffsets[name]);
        if(uniformHandle.index == 0)
            uniformHandle = renderer.AddFloat(floatVal);
        else
            renderer.floatUniforms.Get(uniformHandle) = floatVal;
    }
    else if(hasStaticUniform)
    {
        UniformHandle& uniformHandle = renderList.uniformsStatic[name];
        if(uniformHandle.index == 0)
            uniformHandle = renderer.AddFloat(floatVal);
        else
            renderer.floatUniforms.Get(uniformHandle) = floatVal;
    }
}

void Model::SetInt(std::string name, i32 intVal)
{
    RenderList& renderList = renderer.renderLists[materialHandle.renderListIndex]; 
    
    bool hasUniform, hasStaticUniform;
    CheckUniform(name, V_INT, hasUniform, hasStaticUniform);

    if(hasUniform)
    {
        UniformHandle& uniformHandle = renderList.materials.Get(materialHandle, renderList.uniformsOffsets[name]);
        if(uniformHandle.index == 0)
            uniformHandle = renderer.AddInt(intVal);
        else
            renderer.intUniforms.Get(uniformHandle) = intVal;
    }
    else if(hasStaticUniform)
    {
        UniformHandle& uniformHandle = renderList.uniformsStatic[name];
        if(uniformHandle.index == 0)
            uniformHandle = renderer.AddInt(intVal);
        else
            renderer.intUniforms.Get(uniformHandle) = intVal;
    }
}

void Model::SetTexture(std::string name, Texture texture)
{
    RenderList& renderList = renderer.renderLists[materialHandle.renderListIndex]; 
    
    bool hasUniform, hasStaticUniform;
    CheckUniform(name, V_TEXTURE, hasUniform, hasStaticUniform);

    if(hasUniform)
    {
        UniformHandle& uniformHandle = renderList.materials.Get(materialHandle, renderList.uniformsOffsets[name]);
        if(uniformHandle.index == 0)
            uniformHandle = renderer.AddTexture(texture);
        else
            renderer.textureUniforms.Get(uniformHandle) = texture;
    }
    else if(hasStaticUniform)
    {
        UniformHandle& uniformHandle = renderList.uniformsStatic[name];
        if(uniformHandle.index == 0)
            uniformHandle = renderer.AddTexture(texture);
        else
            renderer.textureUniforms.Get(uniformHandle) = texture;
    }
}

void Model::SetCubeMap(std::string name, CubeMap cubeMap)
{
    RenderList& renderList = renderer.renderLists[materialHandle.renderListIndex]; 
    
    bool hasUniform, hasStaticUniform;
    CheckUniform(name, V_CUBEMAP, hasUniform, hasStaticUniform);

    if(hasUniform)
    {
        UniformHandle& uniformHandle = renderList.materials.Get(materialHandle, renderList.uniformsOffsets[name]);
        if(uniformHandle.index == 0)
            uniformHandle = renderer.AddCubeMap(cubeMap);
        else
            renderer.cubeMapUniforms.Get(uniformHandle) = cubeMap;
    }
    else if(hasStaticUniform)
    {
        UniformHandle& uniformHandle = renderList.uniformsStatic[name];
        if(uniformHandle.index == 0)
            uniformHandle = renderer.AddCubeMap(cubeMap);
        else
            renderer.cubeMapUniforms.Get(uniformHandle) = cubeMap;
    }
    /*
    if(CheckUniform(name, CUBEMAP))
    {
        UniformHandle& uniformHandle = renderList.materials.Get(materialHandle, renderList.uniformsOffsets[name]);
        if(uniformHandle.index == 0)
            uniformHandle = renderer.AddCubeMap(cubeMap);
        else
            renderer.cubeMapUniforms.Get(uniformHandle) = cubeMap;
    }
    else if(CheckStaticUniform(name, CUBEMAP))
    {
        UniformHandle& uniformHandle = renderList.uniformsStatic[name];
        if(uniformHandle.index == 0)
            uniformHandle = renderer.AddCubeMap(cubeMap);
        else
            renderer.cubeMapUniforms.Get(uniformHandle) = cubeMap;
    }
    */
}

void Model::CheckUniform(std::string& name, UniformType givenType, bool& hasUniform, bool& hasStaticUniform)
{
    RenderList& renderList = renderer.renderLists[materialHandle.renderListIndex]; 

    hasUniform = renderList.uniformsOffsets.find(name) != renderList.uniformsOffsets.end();
    bool typeMismatch = false;
    if(hasUniform)
    {
        UniformType uniformType = renderList.uniforms[renderList.uniformsOffsets[name]].type; 
        if(uniformType != givenType)
        {
            std::cout<<"Shader: " << renderList.shader.name << " type mismatch for uniform: " << name << ". Expected " << uniformTypeString[uniformType] <<" but got " << uniformTypeString[givenType] << "."<<std::endl; 
            hasUniform = false;
            typeMismatch = true;
        }
    }

    hasStaticUniform = renderList.uniformsStatic.find(name) != renderList.uniformsStatic.end();
    if(hasStaticUniform)
    {
        UniformType uniformType = renderList.uniformsStaticInfo[name].type; 
        if(uniformType != givenType)
        {
            std::cout<<"Shader: " << renderList.shader.name << " type mismatch for static uniform: " << name << ". Expected " <<  uniformTypeString[uniformType] <<" but got " << uniformTypeString[givenType] << "."<<std::endl; 
            hasStaticUniform = false;
            typeMismatch = true;
        }
    }

    if(!hasUniform && !hasStaticUniform && !typeMismatch)
    {
        std::cout<<"Shader: "<<renderList.shader.name <<" doesn't have uniform: " << name << " of type " << uniformTypeString[givenType] << "." << std::endl; 
    }
}

bool Model::CheckStaticUniform(std::string& name, UniformType expectedType)
{
    RenderList& renderList = renderer.renderLists[materialHandle.renderListIndex]; 

    bool foundGlobalUniform = renderList.uniformsStatic.find(name) != renderList.uniformsStatic.end();


    if(!foundGlobalUniform)
    {
        std::cout<<"Shader: "<<renderList.shader.name <<" doesn't have global uniform: " << name << " of type " << uniformTypeString[expectedType] << "." << std::endl; 
        return false;
    }

    if(foundGlobalUniform)
    {
        UniformType uniformType = renderList.uniformsStaticInfo[name].type; 
        if(uniformType != expectedType)
        {
            std::cout<<"Shader: " << renderList.shader.name << " type mismatch for global uniform: " << name << ". Expected " << uniformTypeString[expectedType] <<" but got " << uniformTypeString[uniformType] << "."<<std::endl; 
            return false;
        }
    }

    return true;
}

//TODO(): If object is stationary, calculate the modelMatrix once and be done with it
void Model::Draw()
{
    /*
    for(auto& uniform: uniformVec3)
    {
        shader.setVec3(uniform.first, uniform.second);
    }

    for(auto& uniform: uniformF32)
    {
        shader.setFloat(uniform.first, uniform.second);
    }

    for(auto& uniform: uniformInt)
    {
        shader.setInt(uniform.first, uniform.second);
    }

    for(auto& uniform: uniformInt)
    {
        shader.setInt(uniform.first, uniform.second);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, uniform.second);
    }
    
    Transform& transform = GetTransform();
    glm::mat4 modelMatrix = glm::mat4(1.0);
    modelMatrix = glm::translate(modelMatrix, transform.position);
    modelMatrix = glm::rotate(modelMatrix, transform.rotation.x, glm::vec3(1, 0, 0));
    modelMatrix = glm::rotate(modelMatrix, transform.rotation.y, glm::vec3(0, 1, 0));
    modelMatrix = glm::rotate(modelMatrix, transform.rotation.z, glm::vec3(0, 0, 1));
    modelMatrix = glm::scale(modelMatrix, transform.size);
    shader.setMat4("model", modelMatrix);
    
    DO THIS IN THE RENDERER
    for(i32 i = 0; i < modelData.VAO.size(); i++)
    {
        glBindVertexArray(modelData.VAO[i]);
        glDrawElements(GL_TRIANGLES, modelData.indiceCounts[i], GL_UNSIGNED_INT, 0);
    }
    */

    const ModelData& modelData = resources.GetModelData(modelDataHandle);
    for(i32 i = 0; i < modelData.VAO.size(); i++)
    {
        glBindVertexArray(modelData.VAO[i]);
        glDrawElements(GL_TRIANGLES, modelData.indiceCounts[i], GL_UNSIGNED_INT, 0);
    }
}

void Model::Draw(Shader customShader)
{
    /*
    for(auto& uniform: uniformVec3)
    {
        shader.setVec3(uniform.first, uniform.second);
    }

    for(auto& uniform: uniformF32)
    {
        shader.setFloat(uniform.first, uniform.second);
    }

    for(auto& uniform: uniformInt)
    {
        shader.setInt(uniform.first, uniform.second);
    }

    Transform& transform = GetTransform();
    glm::mat4 modelMatrix = glm::mat4(1.0);
    modelMatrix = glm::translate(modelMatrix, transform.position);
    modelMatrix = glm::rotate(modelMatrix, transform.rotation.x, glm::vec3(1, 0, 0));
    modelMatrix = glm::rotate(modelMatrix, transform.rotation.y, glm::vec3(0, 1, 0));
    modelMatrix = glm::rotate(modelMatrix, transform.rotation.z, glm::vec3(0, 0, 1));
    modelMatrix = glm::scale(modelMatrix, transform.size);
    customShader.setMat4("model", modelMatrix);

    for(i32 i = 0; i < modelData.VAO.size(); i++)
    {
        glBindVertexArray(modelData.VAO[i]);
        glDrawElements(GL_TRIANGLES, modelData.indiceCounts[i], GL_UNSIGNED_INT, 0);
    }
    */
}

