#pragma once
#include <Window.h>
#include <World.h>
#include <Entity.h>

class PlayerController : public Component
{
public:
    PlayerController(i32 x, i32 y);
    void Update() override;
    std::string GetName() override { return "PlayerController"; };
private:
    ModelHandle playerMH;
    glm::ivec2 pos;
};