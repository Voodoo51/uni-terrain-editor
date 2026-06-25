#pragma once
#include <Entity.h>
#include <Model.h>
#include <Transform.h>
#include <Renderer.h>

class MeshRenderer : public Component
{
public:
    MeshRenderer() {};
    MeshRenderer(ModelHandle _modelHandle, TransformHandle transformHandle) : modelH(_modelHandle) 
    { 
        renderer.GetModel(modelH).transformHandle = transformHandle;
    }

    void Start() override;

    Model& GetModel()
    {
        return renderer.GetModel(modelH);
    }
    std::string GetName() override { return "MeshRenderer"; };

    ~MeshRenderer() override;
private:
    ModelHandle modelH;
};