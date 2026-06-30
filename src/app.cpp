#include "app.h"
#include "sceneLoader.h"
#include "glm/glm.hpp"
#include "glm/geometric.hpp"
#include "glm/trigonometric.hpp"
#define GLM_ENABLE_EXPERIMENTAL
#include "glm/gtx/string_cast.hpp"
#include <algorithm>

SDL_AppResult App::Init()
{
    if (enet_initialize() != 0)
    {
        printf("Failed to initialize enet\n");
        return SDL_APP_FAILURE;
    }

    client = enet_host_create(NULL, 1, 2, 0, 0);
    if (client == nullptr)
    {
        printf("Failed to creaet client\n");
        return SDL_APP_FAILURE;
    }

    ENetAddress address = {0};
    ENetEvent event;

    enet_address_set_host(&address, "127.0.0.1");
    address.port = 7431;
    server = enet_host_connect(client, &address, 2, 0);
    if (server == nullptr)
    {
        printf("Failed to create connection to server\n");
        return SDL_APP_FAILURE;
    }

    if (enet_host_service(client, &event, 5000) > 0 && event.type == ENET_EVENT_TYPE_CONNECT)
    {
        enet_host_flush(client);
        printf("Connection to server completed\n");
        event = {};
        if (enet_host_service(client, &event, 5000) > 0 && event.type == ENET_EVENT_TYPE_RECEIVE)
        {
            uint8_t *data = event.packet->data;
            MessageType type = (MessageType)data[0];
            if (type == MessageType::NewConnection)
            {
                data++;
                std::memcpy(&entity.entity_id, data, sizeof(entity.entity_id));
                printf("New entity id assigned from server: %i\n", entity.entity_id);
            }
        }
    }
    else
    {
        enet_peer_reset(server);
        printf("Could not connect to server in time.");
        return SDL_APP_FAILURE;
    }

    loadMap("assets/level0.txt", NUM_INSTANCES, camera_pos, scene_objects);

    mvp.view = glm::mat4(1.f);
    mvp.view = glm::translate(mvp.view, glm::vec3(0.f, -1.f, -3.f));
    mvp.projection = glm::perspective(glm::radians(45.f), 960.f / 540.f, 0.1f,
                                      100.f);

    window = SDL_CreateWindow("Hello, Triangle!", 960, 540,
                              SDL_WINDOW_RESIZABLE);
    SDL_SetHint(SDL_HINT_VULKAN_LIBRARY,
                "/Users/grahampennington/Dev/Vulkan/macOS/lib/libMoltenVK.dylib");

    std::vector<RenderObject> filtered;
    filtered.reserve(scene_objects.size());
    std::copy_if(scene_objects.begin(), scene_objects.end(),
                 std::back_inserter(filtered), [](const RenderObject object)
                 { return object.collision; });
    tree = new RTree(filtered);
    printf("Tree overall bounding volume: minx%f minz%f maxx%f maxz%f\n",
           tree->root->bounding_volume.x, tree->root->bounding_volume.y,
           tree->root->bounding_volume.z, tree->root->bounding_volume.w);
    return renderer.Init(window);
}

SDL_AppResult App::Update()
{

    ENetEvent event;
    while (enet_host_service(client, &event, 0) > 0)
    {
        if (event.type == ENET_EVENT_TYPE_RECEIVE)
        {
            uint8_t *data = event.packet->data;
            MessageType type = (MessageType)data[0];
            if (type == MessageType::PositionUpdate)
            {
                Entity other_ent;
                data++;
                memcpy(&other_ent.entity_id, data, sizeof(other_ent.entity_id));
                data += sizeof(other_ent.entity_id);
                memcpy(&other_ent.x, data, sizeof(other_ent.x));
                data += sizeof(other_ent.x);
                memcpy(&other_ent.z, data, sizeof(other_ent.z));
                data += sizeof(other_ent.z);
                memcpy(&other_ent.pitch, data, sizeof(other_ent.pitch));
                data += sizeof(other_ent.pitch);
                memcpy(&other_ent.yaw, data, sizeof(other_ent.yaw));
                if (other_ent.entity_id != entity.entity_id)
                {
                    other_ents.insert_or_assign(other_ent.entity_id, other_ent);
                }
            }
        }
    }

    for (auto &[key, ent] : other_ents)
    {
        auto it = std::find_if(scene_objects.begin(), scene_objects.end(),
                               [key](RenderObject scene_object)
                               {
                                   return key == scene_object.entity_id;
                               });
        if (it != scene_objects.end())
        {
            it->position = glm::vec3(ent.x, 1.f, ent.z);
            it->pitch = ent.pitch;
            it->yaw = ent.yaw;
        }
        else
        {
            scene_objects.push_back({.entity_id = key,
                                     .mesh_id = 2,
                                     .pitch = ent.pitch,
                                     .yaw = ent.yaw,
                                     .texture_index = 4,
                                     .rotation_axis = glm::vec3(0.f, 1.f, 0.f),
                                     .rotation_angle = 0.f,
                                     .collision = true});
        }
    }

    std::unordered_map<uint64_t, std::vector<RenderObject *>> groupedObj;
    for (auto &scn_obj : scene_objects)
    {
        uint64_t key = (uint64_t(scn_obj.mesh_id) << 32) |
                       scn_obj.texture_index;
        groupedObj[key].push_back(&scn_obj);
    }
    renderer.Render(window, groupedObj, camera_rotation, camera_pos, &mvp);

    return SDL_APP_CONTINUE;
}

SDL_AppResult App::PollEvents(SDL_Event *event)
{

    // close the window on request
    if (event->type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
    {
        return SDL_APP_SUCCESS;
    }

    if (event->type == SDL_EVENT_MOUSE_MOTION)
    {
        camera_yaw += event->motion.xrel * mouse_sens;
        camera_pitch -= event->motion.yrel * mouse_sens;

        if (camera_pitch > 89.0)
            camera_pitch = 89.0f;
        if (camera_pitch < -89.0)
            camera_pitch = -89.0f;
        glm::quat yaw_rotation =
            glm::angleAxis(
                glm::radians(camera_yaw),
                glm::vec3(0.f, -1.f, 0.f));

        glm::quat pitch_rotation =
            glm::angleAxis(
                glm::radians(camera_pitch),
                glm::vec3(1.f, 0.f, 0.f));

        camera_rotation = yaw_rotation * pitch_rotation;
    }

    if (event->type == SDL_EVENT_KEY_DOWN)
    {

        if (event->key.key == SDLK_ESCAPE)
        {
            return SDL_APP_SUCCESS;
        }

        bool pos_changed = false;
        glm::vec3 camera_front =
            glm::normalize(camera_rotation * glm::vec3(0.f, 0.f, -1.f));

        glm::vec3 camera_up = glm::normalize(camera_rotation * glm::vec3(0.f,
                                                                         1.f, 0.f));
        glm::vec3
            camera_right =
                glm::normalize(camera_rotation *
                               glm::vec3(1.f, 0.f, 0.f));
        glm::vec3
            world_forward =
                glm::normalize(glm::cross(camera_up,
                                          camera_right));

        glm::vec3 new_pos = camera_pos;
        if (event->key.key == SDLK_W)
        {
            new_pos += world_forward;
            pos_changed = true;
        }
        if (event->key.key == SDLK_S)
        {
            new_pos -= world_forward;
            pos_changed = true;
        }
        if (event->key.key == SDLK_A)
        {
            new_pos -= camera_right;
            pos_changed = true;
        }
        if (event->key.key == SDLK_D)
        {
            new_pos += camera_right;
            pos_changed = true;
        }
        new_pos.y = 1.f;

        bool collides = false;
        bool solid = false;

        glm::vec4 player_bounding = glm::vec4(new_pos.x - 0.25f, new_pos.z - 0.25f, new_pos.x + 0.25f, new_pos.z + 0.25f);
        std::vector<RenderObject *> collision_results;
        tree->rangeQuery(tree->root, player_bounding, collision_results);

        for (auto collision : collision_results)
        {
            collides = true;
            if (collision->solid)
            {
                solid = true;
            }
        }

        if (collides && solid)
        {
            new_pos = camera_pos;
        }

        camera_pos = new_pos;
        entity.x = new_pos.x;
        entity.z = new_pos.z;
        entity.pitch = camera_pitch;
        entity.yaw = camera_yaw;

        if (pos_changed)
        {
            std::vector<uint8_t>
                buffer;

            buffer.push_back(static_cast<uint8_t>(MessageType::PositionUpdate));

            buffer.insert(buffer.end(), (uint8_t *)&entity.entity_id, (uint8_t *)&entity.entity_id + sizeof(entity.entity_id));
            buffer.insert(buffer.end(), (uint8_t *)&entity.x, (uint8_t *)&entity.x + sizeof(entity.x));
            buffer.insert(buffer.end(), (uint8_t *)&entity.z, (uint8_t *)&entity.z + sizeof(entity.z));
            buffer.insert(buffer.end(), (uint8_t *)&entity.pitch, (uint8_t *)&entity.pitch + sizeof(entity.pitch));
            buffer.insert(buffer.end(), (uint8_t *)&entity.yaw, (uint8_t *)&entity.yaw + sizeof(entity.yaw));

            ENetPacket *packet = enet_packet_create(buffer.data(), sizeof(buffer), ENET_PACKET_FLAG_RELIABLE);
            enet_peer_send(server, 0, packet);
            enet_host_flush(client);
        }
    }

    return SDL_APP_CONTINUE;
}

void App::Quit()
{

    std::array<uint8_t, sizeof(MessageType)> buf;
    MessageType type = MessageType::Disconnect;
    memcpy(buf.data(), &type, sizeof(MessageType));
    ENetPacket *packet = enet_packet_create(buf.data(), sizeof(buf), ENET_PACKET_FLAG_RELIABLE);
    enet_peer_send(server, 0, packet);
    enet_host_flush(client);

    enet_peer_disconnect(server, 0);
    enet_host_destroy(client);
    enet_deinitialize();
    SDL_DestroyWindow(window);
}
