#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <DataStructures.h>

struct TransformHandle
{
	unsigned int index;
	unsigned int gen;
};

struct Transform
{
    Transform()
    {
        position = glm::vec3(0);
        rotation = glm::vec3(0);
        size = glm::vec3(1);
    }

    Transform(glm::vec3 position)
    {
        this->position = position;
        rotation = glm::vec3(0);
        size = glm::vec3(1);
    }

    Transform(glm::vec3 position, glm::vec3 rotation)
    {
        this->position = position;
        this->rotation = rotation;
        size = glm::vec3(1);
    }

    Transform(glm::vec3 position, glm::vec3 rotation, glm::vec3 size)
    {
        this->position = position;
        this->rotation = rotation;
        this->size = size;
    }

    glm::mat4 GetModelMatrix();

    glm::vec3 position;
    glm::vec3 rotation;
    glm::vec3 size;
};

extern Pool<Transform, TransformHandle> transforms;

