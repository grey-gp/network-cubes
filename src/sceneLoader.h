#pragma once
#include <vector>
#include "common.h"
#include "SDL3/SDL.h"

void loadMap(const char *fileName, const int NUM_INSTANCES, glm::vec3 &camera_pos, std::vector<RenderObject> &scene_objects)
{
    size_t map_file_size;
    char *map_file = (char *)SDL_LoadFile(fileName, &map_file_size);
    float z_offset = 0.f;
    float x_offset = 0.f;
    glm::mat4 i_mat4 = glm::mat4(1.f);
    for (int i = 0; i < map_file_size; i++)
    {
        char c = map_file[i];
        if (c == '-' && i <= NUM_INSTANCES)
        {
            scene_objects.push_back({.mesh_id = 0,
                                     .texture_index = 1,
                                     .position = glm::vec3(x_offset, -1.f, z_offset),
                                     .rotation_axis = glm::vec3(0.f, 1.f, 0.f),
                                     .rotation_angle = 0.f,
                                     .billboard = false});
            x_offset--;
        }
        if (c == 'W' && i <= NUM_INSTANCES)
        {
            scene_objects.push_back({.mesh_id = 1,
                                     .texture_index = 2,
                                     .position = glm::vec3(x_offset, 1.f, z_offset),
                                     .rotation_axis = glm::vec3(0.f, 1.f, 0.f),
                                     .rotation_angle = 0.f,
                                     .bounding_volume = glm::vec3(0.5f, 2.f, 0.5f),
                                     .solid = true,
                                     .billboard = false,
                                     .collision = true});
            x_offset--;
        }
        if (c == 'I')
        {
            scene_objects.push_back({.mesh_id = 0,
                                     .texture_index = 1,
                                     .position = glm::vec3(x_offset, -1.f, z_offset),
                                     .rotation_axis = glm::vec3(0.f, 1.f, 0.f),
                                     .rotation_angle = 0.f,
                                     .billboard = false});
            scene_objects.push_back({.mesh_id = 2,
                                     .texture_index = 4,
                                     .position = glm::vec3(x_offset, 1.f, z_offset),
                                     .rotation_axis = glm::vec3(0.f, 1.f, 0.f),
                                     .bounding_volume = glm::vec3(0.5f, 2.f, 0.5f),
                                     .collision = true,
                                     .rotation_angle = 0.f,
                                     .billboard = true});
            x_offset--;
        }
        if (c == 'P')
        {
            camera_pos = glm::vec3(x_offset, 1.f, z_offset);
            scene_objects.push_back({.mesh_id = 0,
                                     .texture_index = 1,
                                     .position = glm::vec3(x_offset, -1.f, z_offset),
                                     .rotation_axis = glm::vec3(0.f, 1.f, 0.f),
                                     .rotation_angle = 0.f,
                                     .billboard = false});
            x_offset--;
        }
        if (c == ' ')
        {
            x_offset--;
            continue;
        }
        if (c == '\n')
        {
            x_offset = 0;
            z_offset--;
        }
        if (c == '0')
        {
            x_offset--;
            continue;
        }
    }

    glm::vec2 bounding_box_mins = glm::vec2(x_offset, z_offset);
    glm::vec2 bounding_box_maxs = glm::vec2(0.f, 0.f);
}