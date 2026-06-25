#pragma once
#include <Entity.h>
#include <Renderer.h>
#include <Timer.h>
#include <Input.h>

class Player : public Component
{
public:
    //Used for private members
    Player(Camera* _camera, TransformHandle _transformHandle, f32 _speed) : camera(_camera), transformH(_transformHandle), speed(_speed) 
    {
        cursorOn = false;
        currSpeed = speed;
        fastSpeed = speed * 3;
    }
    void Update() override;
    TransformHandle transformH;
    Camera* camera;
    bool cursorOn;
private:
    f32 speed;
    f32 fastSpeed;
    f32 currSpeed;
};
