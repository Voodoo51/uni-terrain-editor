#pragma once
#include <Resources.h>
#include <Entity.h>
#include <Timer.h>
#include <Fruit.h>
#include <MeshRenderer.h>

class Plant : public Component
{
public:
    Plant(float _cooldown) : cooldown(_cooldown) {}
    void Start() override; 
    void Update() override;
    std::string GetName() override { return "Plant"; };
    ~Plant() override;
    std::vector<EntityHandle> entities;
private:
    void SpawnNewFruit();
    void Harvest();
    glm::vec3 growPositions[5];
    TransformHandle playerHandle;
    bool spotFree[5];
    float t;
    float cooldown;
};