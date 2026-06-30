#pragma once
#include "glm/glm.hpp"

struct Vertex
{
    float x, y, z;
    float r, g, b, a;
    float u, v;
};

struct MVPUniform
{
    glm::mat4 view;
    glm::mat4 projection;
};

struct MeshAsset
{
    std::vector<Vertex> vertices;
    std::vector<uint16_t> indices;
};

struct Mesh
{
    uint32_t vertex_start;
    size_t vertex_count;
    uint32_t index_start;
    size_t index_count;
};

struct InstanceData
{
    glm::mat4 model;
    uint32_t texture_index;
};

struct RenderObject
{
    uint32_t mesh_id;
    uint32_t texture_index;
    uint8_t entity_id;
    glm::vec3 position;
    glm::vec3 bounding_volume;
    glm::vec3 rotation_axis;
    float pitch;
    float yaw;
    float rotation_angle;
    bool billboard;
    bool collision;
    bool solid;
};

struct RenderBatch
{
    uint32_t mesh_id;
    uint32_t first_instance;
    uint32_t instance_count;
};

enum class MessageType : uint8_t
{
    Message,
    NewConnection,
    PositionUpdate,
    Disconnect
};

struct Entity
{
    float x, z;
    float yaw, pitch;
    uint8_t entity_id;
};