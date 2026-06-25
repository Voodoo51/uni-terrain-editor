#pragma once
#include <glm/glm.hpp>
#include <DataStructures.h>
#include <Transform.h>
#include <vector>
#include <string>
#include <iostream>
#include <memory>
#include <deque>
#include <utility>
#include <type_traits>

using namespace glm;

struct EntityHandle
{
	unsigned int index;
	unsigned int gen;
};

class Entity;

class Component
{
public:
    Component() 
    {
        id = idCounter;
        idCounter++;
    }

    virtual void Start() {};
    virtual void Update() {};
    virtual void PostRenderUpdate() {};
    virtual std::string GetName() { return "Component"; };
    virtual ~Component() {};

    EntityHandle self;
private:
    friend class Entity;
    friend class EntityManager;

    static u64 idCounter;
    u64 id;
};



class EntityManager
{
public:
    void Start();
    void Update();
    void PostRenderUpdate();

    EntityHandle CreateEntity(std::string name);
    EntityHandle CreateEntity(std::string name, Transform transform);
    EntityHandle CreateEntity(std::string name, TransformHandle transformHandle);

    void RemoveEntity(EntityHandle entityHandle);
    Entity& GetEntity(EntityHandle& entityHandle);

    bool FindEntityByName(std::string name, Entity& outEntity);

private:
    friend class Entity;
    Pool<Entity, EntityHandle> entities;

    std::vector<std::pair<Entity*, Component*>> componentsToBeDestroyed;
    std::vector<std::pair<EntityHandle, Component*>> componentsToBeCreated;
};

extern EntityManager entityManager;

class Entity
{
public:
    Entity() {}
    Entity(std::string name);
    Entity(std::string name, Transform transform);
    Entity(std::string name, TransformHandle transformHandle);
    
    inline Transform& GetTransform()
    {
        return transforms.Get(transformHandle);
    }

    //Used for dynamic entities
    template<typename T>
    void AddComponent(T* t) 
    {
        entityManager.componentsToBeCreated.push_back(std::make_pair(self, t));
        t->self = self;
        t->Start();
        //t->Update();
        //Possibly do that differently 
        defferedComponents.push_back(t);
        
    }

    //Used for static entities
    template<typename T>
    void AddComponentImmediate(T* t) 
    {
        components.push_back(t);
        t->self = self;
    }

    template<typename T>
    T* GetComponent() 
    {
        for (auto comp : components) 
        {
            if (auto casted = dynamic_cast<T*>(comp))
            {
                return casted;
            }
        }

        for (auto comp : defferedComponents) 
        {
            if (auto casted = dynamic_cast<T*>(comp))
            {
                return casted;
            }
        }

        return nullptr;
    }

    std::string name;
    TransformHandle transformHandle;
private:
    friend class EntityManager;
    std::vector<Component*> components;
    std::vector<Component*> defferedComponents;
    EntityHandle self;

    //This is called only by EntityManager, that's why it's fine to directly remove elements from components vector
    void RemoveComponentByID(u64 id)
    {
        i32 index = -1;

        for(i32 i = 0; i < components.size(); i++)
        {
            if(components[i]->id == id)
            {
                index = i;
                break;
            }
        }

        assert(index != -1);

        delete components[index];
        components.erase(components.begin() + index);
    }
};
