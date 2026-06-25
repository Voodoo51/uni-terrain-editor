#include "Input.h"
#include <Player.h>

void Player::Update()
{
    Transform& transform = transforms.Get(transformH);
    /*
    if (input.KeyPressed(SDLK_w))
        camera->ProcessKeyboard(FORWARD_DIR, timer.deltaTime / 1000);
    if (input.KeyPressed(SDLK_s))
        camera->ProcessKeyboard(BACKWARD_DIR, timer.deltaTime / 1000);
    if (input.KeyPressed(SDLK_a))
        camera->ProcessKeyboard(LEFT_DIR, timer.deltaTime / 1000);
    if (input.KeyPressed(SDLK_d))
        camera->ProcessKeyboard(RIGHT_DIR, timer.deltaTime / 1000);
    */
    glm::vec2 dir = glm::vec2(0);

    if(input.KeyPressed(SDLK_W)) dir.y = 1;
    if(input.KeyPressed(SDLK_S)) dir.y = -1;
    if(input.KeyPressed(SDLK_A)) dir.x = -1;
    if(input.KeyPressed(SDLK_D)) dir.x = 1;
    if(input.KeyPressed(SDLK_SPACE)) transform.position.y += currSpeed * timer.deltaTime / 1000.0f;
    if(input.KeyPressed(SDLK_LSHIFT)) transform.position.y -= currSpeed * timer.deltaTime / 1000.0f;

    if(input.KeyPressedOnce(SDLK_F)) currSpeed = fastSpeed;
    if(input.KeyPressedOnce(SDLK_G)) currSpeed = speed;

    /*
    if(input.KeyPressedOnce(SDLK_C)) 
    {
        cursorOn = !cursorOn;
        window.SetCursorVisible(cursorOn);
    }
    */

    if(dir.x != 0 || dir.y != 0)
    {
        dir = glm::normalize(dir);

        transform.position += glm::normalize(dir).x * glm::normalize(glm::vec3(camera->Right.x, 0, camera->Right.z)) * currSpeed * timer.deltaTime / 1000.0f; 
        transform.position += glm::normalize(dir).y * glm::normalize(glm::vec3(camera->Front.x, 0, camera->Front.z)) * currSpeed * timer.deltaTime / 1000.0f; 
    }

    if(!cursorOn)
    {
        //camera->ProcessMouseMovement((float)input.mouseX, (float)-input.mouseY);
    }

    camera->Position = transform.position;
}
