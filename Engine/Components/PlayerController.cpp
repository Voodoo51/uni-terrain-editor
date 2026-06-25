#include <PlayerController.h>

PlayerController::PlayerController(i32 x, i32 y)
{
    pos = glm::ivec2(x, y);
    playerMH = renderer.CreateModel("Cube", "basic_pbr", {false, false, false});

    Model& playerModel = renderer.GetModel(playerMH);
    playerModel.GetTransform().position.x = pos.x;
    playerModel.GetTransform().position.y = 1;
    playerModel.GetTransform().position.z = pos.y;
    playerModel.GetTransform().size = glm::vec3(1);
    playerModel.SetVec3("albedo", glm::vec3(1, 0, 0));
    playerModel.SetFloat("metallic", 0.5);
    playerModel.SetFloat("roughness", 0.5);
    playerModel.SetFloat("ao", 0.5);
    playerModel.SetMat4("model", playerModel.GetTransform().GetModelMatrix());
}

void PlayerController::Update()
{
    if(input.KeyPressedOnce(SDLK_UP) && world.IsWalkable(pos.x, pos.y + 1)) pos.y += 1;
    if(input.KeyPressedOnce(SDLK_DOWN) && world.IsWalkable(pos.x, pos.y - 1)) pos.y -= 1;
    if(input.KeyPressedOnce(SDLK_LEFT) && world.IsWalkable(pos.x + 1, pos.y)) pos.x += 1;
    if(input.KeyPressedOnce(SDLK_RIGHT) && world.IsWalkable(pos.x - 1, pos.y)) pos.x -= 1;
    
    /*
    if(input.KeyPressedOnce(SDLK_w) && world.IsWalkable(pos.x, pos.y + 1)) pos.y += 1;
    if(input.KeyPressedOnce(SDLK_s) && world.IsWalkable(pos.x, pos.y - 1)) pos.y -= 1;
    if(input.KeyPressedOnce(SDLK_a) && world.IsWalkable(pos.x + 1, pos.y)) pos.x += 1;
    if(input.KeyPressedOnce(SDLK_d) && world.IsWalkable(pos.x - 1, pos.y)) pos.x -= 1;
    */
    Model& playerModel = renderer.GetModel(playerMH);
    playerModel.GetTransform().position.x = pos.x;
    playerModel.GetTransform().position.z = pos.y;
    playerModel.SetMat4("model", playerModel.GetTransform().GetModelMatrix());
}