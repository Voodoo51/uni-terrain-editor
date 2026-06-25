#include <Fruit.h>

void Fruit::Start()
{
    transformH = entityManager.GetEntity(self).transformHandle;
    //self.GetTransform() = transforms.Get(transformH);
    //self.GetTransform().size = glm::vec3(0.1);
}

void Fruit::Update()
{
    t += timer.deltaTime / 1000.0f;

    if(t > 0.2)
    {
        readyToHarvest = true;
        transforms.Get(transformH).size = glm::vec3(0.25f);
    }
    else
    {
        transforms.Get(transformH).size = glm::mix(glm::vec3(0.1f), glm::vec3(0.25f), t/0.2f);
    }
}
