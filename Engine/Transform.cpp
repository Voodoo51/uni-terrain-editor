#include <Transform.h>
#include <glm/gtc/matrix_transform.hpp>

Pool<Transform, TransformHandle> transforms;

glm::mat4 Transform::GetModelMatrix()
{
    glm::mat4 model = glm::mat4(1.0);
    model = glm::translate(model, position);
    model = glm::rotate(model, rotation.x, glm::vec3(1, 0, 0));
    model = glm::rotate(model, rotation.y, glm::vec3(0, 1, 0));
    model = glm::rotate(model, rotation.z, glm::vec3(0, 0, 1));
    model = glm::scale(model, size);
    return model;
}