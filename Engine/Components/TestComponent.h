#pragma once
#include <Entity.h>
#include <Timer.h>
#include <MeshRenderer.h>

class TestComponent : public Component
{
public:
    TestComponent(TransformHandle transformHandle, ModelHandle modelHandle) { this->transformHandle = transformHandle; this->modelHandle = modelHandle; };
    void Start() override;
    void Update() override;
    TransformHandle transformHandle;
    ModelHandle modelHandle;
};