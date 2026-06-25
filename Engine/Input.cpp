#include "Input.h"
#include "Model.h"
#include "SDL3/SDL_scancode.h"
#include "Window.h"

Input input;
void Input::Init(const bool* state)
{
    keys = state;
    for(int k = 0; k < SDL_SCANCODE_COUNT; k++)
    {
        previousKeys[k] = false;
    }
}

bool Input::KeyPressed(int keycode)
{
    int scancode = SDL_GetScancodeFromKey(keycode, NULL);
    return keys[scancode];
}

bool Input::KeyPressedOnce(int keycode)
{
    int scancode = SDL_GetScancodeFromKey(keycode, NULL);
    if(scancode == SDL_SCANCODE_C)
    {
        //std::cout<<previousKeys[scancode] 
    }
    return (keys[scancode] && !previousKeys[scancode]);
}

/*
void Input::Init()
{
	for (int i = 0; i < 1024; i++)
	{
		keys.insert({ i, false });
		keysProcessed.insert({ i, false });
	}
}

bool Input::KeyPressed(int keycode)
{
	return keys[keycode];
}

bool Input::KeyPressedOnce(int keycode)
{
	if (keysProcessed[keycode] == false && keys[keycode] == true)
	{
		keysProcessed[keycode] = true;
		return true;
	}
	return false;
}
*/ 

void Input::SetPreviousKeys()
{
    for(int k = 0; k < SDL_SCANCODE_COUNT; k++)
    {
        previousKeys[k] = keys[k];
    }
}

bool Input::MousePressed(int button)
{
	if (button < 0 || button > 1) return false;

	return mouseButtons[button];
}

bool Input::MousePressedOnce(int button)
{
	if (button < 0 || button > 1) return false;

	if (mouseButtonProcessed[button] == 0 && mouseButtons[button] == 1)
	{
		mouseButtonProcessed[button] = true;
		return true;
	}

	return false;
}

void Input::GetMouseAxis(float& x, float& y)
{
	x = mouseX;
	y = mouseY;
}


