#include <TestComponent.h>

void TestComponent::Start()
{
    MeshRenderer* meshRenderer = entityManager.GetEntity(self).GetComponent<MeshRenderer>();
    
    if(meshRenderer)
    {
        //meshRenderer->GetModel().uniformVec3["uColor"] = glm::vec3(0, 0, 1);
    }
    
}

void TestComponent::Update()
{
    transforms.Get(transformHandle).size = glm::vec3(abs(sin(timer.time/1000)) + 0.5);
    Model& model = renderer.GetModel(modelHandle);
    model.GetTransform().size = glm::vec3(abs(sin(timer.time/1000)) + 0.5);
    model.SetMat4("model", model.GetTransform().GetModelMatrix());
}