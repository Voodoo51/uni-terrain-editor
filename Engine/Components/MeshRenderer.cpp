#include <MeshRenderer.h>

void MeshRenderer::Start()
{
    renderer.GetModel(modelH).transformHandle = entityManager.GetEntity(self).transformHandle;
}

MeshRenderer::~MeshRenderer()
{
    renderer.RemoveModel(modelH);
}