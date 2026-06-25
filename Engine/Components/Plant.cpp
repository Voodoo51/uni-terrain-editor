#include <Plant.h>

void Plant::Start()
{
    Entity entity;
    if(entityManager.FindEntityByName("Player", entity))
    {
        playerHandle = entity.transformHandle;
    }
    else
    {
        std::cout<<"Player entity not found"<<std::endl;
    }

    Transform selfT = entityManager.GetEntity(self).GetTransform();

    growPositions[0] = selfT.position + glm::vec3(0,0.8,0);
    growPositions[1] = selfT.position + glm::vec3(1,0.5,0);
    growPositions[2] = selfT.position + glm::vec3(-1,0.5,0);
    growPositions[3] = selfT.position + glm::vec3(0,0.5,0.7);
    growPositions[4] = selfT.position + glm::vec3(0,0.5,-0.7);

    for(i32 i = 0; i < 5; i++)
    {
        spotFree[i] = true;
    }

    t = 0;
}

void Plant::Update()
{
    if(input.KeyPressedOnce(SDLK_F))
    {
        Harvest();
    }

    if(input.KeyPressedOnce(SDLK_1))
    {
        
    }

    if(entities.size() >= 5) return;

    t += timer.deltaTime / 1000.0f;

    if(t >= cooldown)
    {
        SpawnNewFruit();
        t = 0;
    }
}

void Plant::SpawnNewFruit()
{
    entities.push_back(entityManager.CreateEntity("Fruit", Transform()));
    Entity& fruit = entityManager.GetEntity(entities[entities.size() - 1]);

    for(i32 i = 0; i < 5; i++)
    {
        if(spotFree[i] == true)
        {
            //NOTE(): Transform handling could use some polishing
            fruit.GetTransform().position = growPositions[i];
            fruit.GetTransform().size = glm::vec3(0.1);
            fruit.AddComponent(new Fruit(i));
            fruit.AddComponent(new MeshRenderer(renderer.CreateModel("Fruit", "BasicLight", useLight), fruit.transformHandle));
            renderer.SetMaterial("Basic1", fruit.GetComponent<MeshRenderer>()->GetModel());
            spotFree[i] = false;
            break;
        }
    }
}

void Plant::Harvest()
{
    //return;
    i32 indexToRemove = -1;
    for(i32 i = 0; i < entities.size(); i++)
    {
        i32 spotIndex = entityManager.GetEntity(entities[i]).GetComponent<Fruit>()->index;
        if(spotFree[spotIndex] == false)
        {
            indexToRemove = i;
            spotFree[spotIndex] = true;
            break;
        }
    }
    
    if(indexToRemove == -1) return;

    entityManager.RemoveEntity(entities[indexToRemove]);
    entities.erase(entities.begin() + indexToRemove);
}

Plant::~Plant()
{
    for(i32 i = 0; i < entities.size(); i++)
    {
        entityManager.RemoveEntity(entities[i]);
    }
}
