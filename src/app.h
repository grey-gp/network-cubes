#pragma once
#include <SDL3/SDL.h>
#include "enet.h"
#include "common.h"
#include "renderer.h"
#include <glm/gtc/quaternion.hpp>
#include "rtree.h"

class App
{
public:
    SDL_AppResult Init();
    SDL_AppResult Update();
    SDL_AppResult PollEvents(SDL_Event *);
    void Quit();

    SDL_Window *window;
    Renderer renderer;

    RTree *tree;

    std::vector<RenderObject> scene_objects;

    glm::vec3 camera_pos = glm::vec3(0.f, 1.f, 3.f);
    glm::quat camera_rotation{1.f, 0.f, 0.f, 0.f};

    float camera_yaw, camera_pitch;
    float mouse_sens = 0.1f;

    MVPUniform mvp;

    Entity entity;

    std::unordered_map<uint8_t, Entity> other_ents;
    ENetPeer *server = {0};
    ENetHost *client = {0};
};