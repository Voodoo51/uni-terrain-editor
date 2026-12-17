
#include <Camera.h>
#include <Entity.h>
#include <Generator.h>
#include <MeshRenderer.h>
#include <Plant.h>
#include <Player.h>
#include <PlayerController.h>
#include <Renderer.h>
#include <Resources.h>
#include <Terrain.h>
#include <TestComponent.h>
#include <Timer.h>
#include <Window.h>
#include <World.h>
#include <iostream>
#include <memory>
/*
Player player;
Plant plant;

MeshRenderer meshRenderer;
*/
Camera camera;
ModelHandle testCubeH, testCubeH2, testCubeH3, testCubeH4;
 

void InitEntities();

int main(int argc, char *argv[]) {
  timer.Init(60);
  
  window.Init(1920 / 1.25, 1080 / 1.25, "Terrain Editor");
  resources.Init();
  renderer.Init(&camera);
  srand(time(NULL));

  // ModelHandle cubeH = renderer.CreateModel(resources.models["Cube"],
  // resources.shaders["basic_color"], {glm::vec3(-2, 0, 0), glm::vec3(0),
  // glm::vec3(0.1)}, noLight); ModelHandle planeH =
  // renderer.CreateModelRender(Resources::models["Plane"],
  // Resources::shaders["BasicColor"], {glm::vec3(0, 0, 0), glm::vec3(0),
  // glm::vec3(2)}, noLight); ModelHandle treeH =
  // renderer.CreateModelRender(Resources::models["Tree"],
  // Resources::shaders["BasicLight"], {glm::vec3(0, 0, 0), glm::vec3(0),
  // glm::vec3(0.25)}, useLight); ModelHandle houseH =
  // renderer.CreateModelRender(Resources::models["House"],
  // Resources::shaders["BasicLight"], {glm::vec3(-10, 0, 0), glm::vec3(0),
  // glm::vec3(0.1)}, useLight); ModelHandle terrainH =
  // renderer.CreateModelRender(Resources::models["Terrain"],
  // Resources::shaders["BasicLight"], {glm::vec3(0, 0, 0), glm::vec3(0),
  // glm::vec3(10.0)}, useLight); ModelHandle snowTreeH =
  // renderer.CreateModel(Resources::models["SnowTree"],
  // Resources::shaders["BasicColor"], {glm::vec3(-2, 0, 0), glm::vec3(0),
  // glm::vec3(0.1)}, noLight);
  //
  /*
  testCubeH = renderer.CreateModel("Cube", "basic_color",
                                   Transform(vec3(-1), vec3(0), vec3(0.2)),
                                   {false, false, false});
  testCubeH2 = renderer.CreateModel("Cube", "basic_color",
                                    Transform(vec3(1), vec3(0), vec3(0.2)),
                                    {false, false, false});

  Model &testCube = renderer.GetModel(testCubeH);
  testCube.SetVec3("uColor", glm::vec3(1.0, 0.0, 0.0));
  testCube.SetVec3("mixColor", glm::vec3(0.0, 1.0, 0.0));
  testCube.SetMat4("model", testCube.GetTransform().GetModelMatrix());

  Model &testCube2 = renderer.GetModel(testCubeH2);
  testCube2.SetVec3("uColor", glm::vec3(0.0, 0.0, 1.0));
  testCube2.SetMat4("model", testCube.GetTransform().GetModelMatrix());

  testCubeH3 = renderer.CreateModel("Cube", "basic_color",
                                    Transform(vec3(-2), vec3(0), vec3(1.2)),
                                    {false, false, false});
  Model &testCube3 = renderer.GetModel(testCubeH3);
  testCube3.SetVec3("uColor", glm::vec3(0, 1, 0));
  testCube3.SetMat4("model", testCube3.GetTransform().GetModelMatrix());

  PointLightHandle pointLightHandle;
  renderer.AddPointLight({glm::vec3(0), glm::vec3(1), 1.0f}, &pointLightHandle);

  testCubeH4 = renderer.CreateModel("Cube", "basic", Transform(glm::vec3(0)),
                                    {false, false, false});
  Model &testCube4 = renderer.GetModel(testCubeH4);
  testCube4.SetVec3("uColor", glm::vec3(0, 1, 0));
  world.Generate();
  */
  InitEntities();

  // Model& cubeR = renderer.GetModel(cubeH);
  // Model& planeR = renderer.GetModelRender(planeH);
  // Model& treeR = renderer.GetModelRender(treeH);
  // Model& houseR = renderer.GetModelRender(houseH);
  // Model& terrainR = renderer.GetModelRender(terrainH);

  // cubeR.uniformVec3["uColor"] = glm::vec3(1.0, 0.0, 0.0);
  // planeR.uniformVec3["uColor"] = glm::vec3(0.0, 1.0, 0.0);

  // renderer.SetMaterial("Basic1", treeR);
  // renderer.SetMaterial("Basic1", houseH);
  // renderer.SetMaterial("Basic1", terrainH);

  f32 t = 0;
  bool add = false;

  entityManager.Start();

  while (window.quit == false) {
    window.PollEvents();
    timer.Tick();

    if (input.KeyPressed(SDLK_ESCAPE)) {
      window.quit = true;
    }

    if (timer.CanUpdate()) {
    }
    renderer.SetupImguiFrame();
    //testCube.SetVec3("mixColor", glm::vec3(sin(timer.time / 1000)));

    entityManager.Update();

    Entity player;
    if (entityManager.FindEntityByName("Player", player)) {
      /*
      renderer.UpdatePointLight(
          {player.GetTransform().position, glm::vec3(1), 1.0},
          pointLightHandle);
          */
      // renderer.pointLights[0].position = player.GetTransform().position +
      // glm::vec3(1,1,0); cubeR.GetTransform().position =
      // renderer.pointLights[0].position;
    }
    renderer.Draw();
    //world.UpdateIMGUI();
    entityManager.PostRenderUpdate();
    renderer.EndImguiFrame();

    t += timer.deltaTime;
    window.SwapWindow();
  }

  window.DeleteContext();
  return 0;
}

void InitEntities() {
  EntityHandle playerH = entityManager.CreateEntity("Player", Transform());
  Entity &playerE = entityManager.GetEntity(playerH);
  playerE.AddComponent(new Player(&camera, playerE.transformHandle, 1.5));

  /*
  EntityHandle testH =
      entityManager.CreateEntity("Test", Transform(glm::vec3(5, 0, 0)));
  Entity &testE = entityManager.GetEntity(testH);
  testE.AddComponent(new TestComponent(testE.transformHandle, testCubeH));

  EntityHandle testH2 =
      entityManager.CreateEntity("Test", Transform(glm::vec3(5, 0, 0)));
  Entity &testE2 = entityManager.GetEntity(testH);
  testE2.AddComponent(new TestComponent(testE2.transformHandle, testCubeH2));
  */ 

  EntityHandle terrainEditorH = entityManager.CreateEntity(
      "Terrain Editor", Transform(glm::vec3(0, 0, 0)));
  Entity &terrainEditor = entityManager.GetEntity(terrainEditorH);
  terrainEditor.AddComponent(new Terrain(playerE.GetComponent<Player>()));

  /*
  EntityHandle testH = entityManager.CreateEntity("Test",
  Transform(glm::vec3(5,0,0))); Entity& testE = entityManager.GetEntity(testH);
  //testE.AddComponent(new MeshRenderer(renderer.CreateModel("Icosphere",
  "BasicColor", noLight), testE.transformHandle)); ModelHandle testM =
  renderer.CreateModel("Icosphere_Sub", "BasicLight", useLight);
  renderer.SetMaterial("Basic1", testM);
  testE.AddComponent(new MeshRenderer(testM, testE.transformHandle));
  testE.AddComponent(new TestComponent(testE.transformHandle));

  EntityHandle plantH = entityManager.CreateEntity("Plant",
  Transform(glm::vec3(5,0.5,3))); Entity& plantE =
  entityManager.GetEntity(plantH); plantE.AddComponent(new Plant(0.25f));
  plantE.AddComponent(new MeshRenderer(renderer.CreateModel("Bush",
  "BasicLight", useLight), plantE.transformHandle));
  */
}
