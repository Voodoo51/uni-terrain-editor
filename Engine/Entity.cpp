#include <Entity.h>

u64 Component::idCounter = 0;
EntityManager entityManager;

Entity::Entity(std::string name)
{
    this->name = name;
    transformHandle = transforms.Append(Transform());
}

Entity::Entity(std::string name, Transform transform)
{
    this->name = name;
    transformHandle = transforms.Append(transform);
}

Entity::Entity(std::string name, TransformHandle transformHandle)
{
    this->name = name;
    this->transformHandle = transformHandle;
}

void EntityManager::Start()
{
    entities.Reserve(1000);

    for(i32 i = 0; i < entities.data.size(); i++)
    {
        for(i32 c = 0; c < entities.data[i].components.size(); c++)
        {
            entities.data[i].components[c]->Start();
        }
    }
}

void EntityManager::Update()
{
    //Needed in case of dynamic creation of entites

    for(i32 i = 0; i < componentsToBeCreated.size(); i++)
    {
        entities.Get(componentsToBeCreated[i].first).components.push_back(componentsToBeCreated[i].second);
        //componentsToBeCreated[i].second->Start();
    }

    //It's a bit unoptimised to this like that but it shouldn't matter
    for(i32 i = 0; i < componentsToBeCreated.size(); i++)
    {
        entities.Get(componentsToBeCreated[i].first).defferedComponents.clear();
        //entities.Get(componentsToBeCreated[i].first).defferedComponents.clear();
    }

    for(i32 i = 0; i < componentsToBeDestroyed.size(); i++)
    {
        componentsToBeDestroyed[i].first->RemoveComponentByID(componentsToBeDestroyed[i].second->id);
    }

    for(i32 i = 0; i < componentsToBeDestroyed.size(); i++)
    {
        transforms.Remove(componentsToBeDestroyed[i].first->transformHandle);
        entities.Remove(componentsToBeDestroyed[i].first->self);
    }

   
    componentsToBeDestroyed.clear();
    componentsToBeCreated.clear();


    for(i32 i = 0; i < entities.data.size(); i++)
    {
        if(!entities.HasIndex(i)) continue;
        for(i32 c = 0; c < entities.data[i].components.size(); c++)
        {
            entities.data[i].components[c]->Update();
        }
    }

}

void EntityManager::PostRenderUpdate()
{
    //Needed in case of dynamic creation of entites

    for(i32 i = 0; i < componentsToBeCreated.size(); i++)
    {
        entities.Get(componentsToBeCreated[i].first).components.push_back(componentsToBeCreated[i].second);
        //componentsToBeCreated[i].second->Start();
    }

    //It's a bit unoptimised to this like that but it shouldn't matter
    for(i32 i = 0; i < componentsToBeCreated.size(); i++)
    {
        entities.Get(componentsToBeCreated[i].first).defferedComponents.clear();
        //entities.Get(componentsToBeCreated[i].first).defferedComponents.clear();
    }

    for(i32 i = 0; i < componentsToBeDestroyed.size(); i++)
    {
        componentsToBeDestroyed[i].first->RemoveComponentByID(componentsToBeDestroyed[i].second->id);
    }

    for(i32 i = 0; i < componentsToBeDestroyed.size(); i++)
    {
        transforms.Remove(componentsToBeDestroyed[i].first->transformHandle);
        entities.Remove(componentsToBeDestroyed[i].first->self);
    }

   
    componentsToBeDestroyed.clear();
    componentsToBeCreated.clear();


    for(i32 i = 0; i < entities.data.size(); i++)
    {
        if(!entities.HasIndex(i)) continue;
        for(i32 c = 0; c < entities.data[i].components.size(); c++)
        {
            entities.data[i].components[c]->PostRenderUpdate();
        }
    }
}

EntityHandle EntityManager::CreateEntity(std::string name)
{
    EntityHandle entityHandle = entities.Append(Entity(name, Transform())); 
    GetEntity(entityHandle).self = entityHandle;
    return entityHandle;
}

EntityHandle EntityManager::CreateEntity(std::string name, Transform transform)
{
    EntityHandle entityHandle = entities.Append(Entity(name, transform)); 
    GetEntity(entityHandle).self = entityHandle;
    return entityHandle;
}

EntityHandle EntityManager::CreateEntity(std::string name, TransformHandle transformHandle)
{
    EntityHandle entityHandle = entities.Append(Entity(name, transformHandle)); 
    GetEntity(entityHandle).self = entityHandle;
    return entityHandle;
}

//Weird things might happen if entity is added and removed in the same frame
void EntityManager::RemoveEntity(EntityHandle entityHandle)
{
    Entity& entity = GetEntity(entityHandle);
    for(i32 i = 0; i < entity.components.size(); i++)
    {
        componentsToBeDestroyed.push_back(std::make_pair(&GetEntity(entityHandle), entity.components[i]));
    }
}

Entity& EntityManager::GetEntity(EntityHandle& entityHandle)
{
    return entities.Get(entityHandle);
}

bool EntityManager::FindEntityByName(std::string name, Entity& outEntity)
{
    for(i32 i = 0; i < entities.data.size(); i++)
    {
        if(entities.data[i].name.compare(name) == 0)
        {
            outEntity = entities.data[i];
            return true; 
        } 
    }

    return false;
}
