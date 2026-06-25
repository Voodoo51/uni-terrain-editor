#pragma once
#include <Entity.h>
#include <Timer.h>
#include <Renderer.h>

struct Traits
{
    f32 size;
    f32 curviness;
    f32 length;
    f32 weirdness;
};


class Fruit : public Component
{
public:
    Fruit(i32 _index): index(_index) {t = 0; readyToHarvest = false;}
    void Start() override;
    void Update() override;
    std::string GetName() override { return "Fruit"; };

    float t;
    bool readyToHarvest;
    i32 index;
private:
    TransformHandle transformH;
};