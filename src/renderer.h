#include "SDL3/SDL.h"
#include "common.h"
#include "glm/glm.hpp"
#include "glm/geometric.hpp"
#include "glm/gtc/quaternion.hpp"
#include "glm/trigonometric.hpp"

static std::vector<Vertex> vertices = {
    {-0.5f, -0.5f, -0.5f, 1.f, 0.f, 0.f, 1.f, 0.f, 0.f},
    {0.5f, -0.5f, -0.5f, 0.7f, 0.35f, 0.1f, 1.f, 1.f, 0.f},
    {0.5f, 0.5f, -0.5f, 1.f, 1.f, 0.32f, 1.f, 1.f, 1.f},
    {-0.5f, 0.5f, -0.5f, 0.8f, 0.1f, 0.f, 1.f, 0.f, 1.f},
    {-0.5f, -0.5f, 0.5f, 0.f, 1.f, 0.f, 1.f, 0.f, 0.f},
    {0.5f, -0.5f, 0.5f, 0.f, 0.f, 0.7f, 1.f, 0.f, 0.f},
    {0.5f, 0.5f, 0.5f, 1.f, 1.f, 0.f, 1.f, 0.f, 0.f},
    {-0.5f, 0.5f, 0.5f, 1.f, 1.f, 0.f, 1.f, 0.f, 0.f},
};

static std::vector<Vertex> wall_verticies = {
    {
        -0.5f,
        -1.5f,
        -0.5f,
        1.f,
        0.f,
        0.f,
        1.f,
        1.f,
        0.f,
    },
    {0.5f, -1.5f, -0.5f, 0.7f, 0.35f, 0.1f, 1.f, 0.f, 0.5f},
    {0.5f, 1.5f, -0.5f, 1.f, 1.f, 0.32f, 1.f, 0.f, 1.f},
    {-0.5f, 1.5f, -0.5f, 0.8f, 0.1f, 0.f, 1.f, 1.f, 1.f},
    {-0.5f, -1.5f, 0.5f, 0.f, 1.f, 0.f, 1.f, 0.5f, 0.5f},
    {0.5f, -1.5f, 0.5f, 0.f, 0.f, 0.7f, 1.f, 0.f, 0.5f},
    {0.5f, 1.5f, 0.5f, 1.f, 1.f, 0.f, 1.f, 0.5f, 0.f},
    {-0.5f, 1.5f, 0.5f, 1.f, 1.f, 0.f, 1.f, 0.f, 0.5f},
};

static std::vector<Vertex> billboard_verticies = {
    {-0.5f, -0.5f, 0.f, 1.f, 1.f, 0.f, 1.f, 0.f, 0.f},
    {0.5f, -0.5f, 0.f, 1.f, 1.f, 0.f, 1.f, 0.f, 0.f},
    {0.5f, 0.5f, 0.f, 1.f, 1.f, 0.f, 1.f, 0.f, 0.f},
    {-0.5f, 0.5f, 0.f, 1.f, 1.f, 0.f, 1.f, 0.f, 0.f}};

static std::vector<Uint16> billboard_indices = {0, 1, 2, 0, 2, 3};

static std::vector<Uint16> indices = {
    0, 1, 2,
    0, 2, 3,

    4, 5, 6,
    4, 6, 7,

    0, 3, 7,
    0, 4, 7,

    1, 2, 6,
    1, 5, 6,

    0, 1, 5,
    0, 4, 5,

    2, 3, 6,
    3, 6, 7};

constexpr int NUM_INSTANCES = 5000;
class Renderer
{

private:
    SDL_GPUGraphicsPipeline *createPipeline(SDL_Window *window)
    {
        size_t vertexCodeSize;
        void *vertexCode = SDL_LoadFile("shaders/vertex.spv", &vertexCodeSize);

        SDL_GPUShaderCreateInfo vertexInfo{};
        vertexInfo.code = (Uint8 *)vertexCode;
        vertexInfo.code_size = vertexCodeSize;
        vertexInfo.entrypoint = "main";
        vertexInfo.format = SDL_GPU_SHADERFORMAT_SPIRV;
        vertexInfo.stage = SDL_GPU_SHADERSTAGE_VERTEX;
        vertexInfo.num_samplers = 0;
        vertexInfo.num_storage_buffers = 0;
        vertexInfo.num_storage_textures = 0;
        vertexInfo.num_uniform_buffers = 1;

        SDL_GPUShader *vertexShader = SDL_CreateGPUShader(device, &vertexInfo);
        SDL_free(vertexCode);

        size_t fragmentCodeSize;
        void *fragmentCode = SDL_LoadFile("shaders/fragment.spv", &fragmentCodeSize);

        SDL_GPUShaderCreateInfo fragmentInfo{};
        fragmentInfo.code = (Uint8 *)fragmentCode;
        fragmentInfo.code_size = fragmentCodeSize;
        fragmentInfo.entrypoint = "main";
        fragmentInfo.format = SDL_GPU_SHADERFORMAT_SPIRV;
        fragmentInfo.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
        fragmentInfo.num_samplers = 1;
        fragmentInfo.num_storage_buffers = 0;
        fragmentInfo.num_storage_textures = 0;
        fragmentInfo.num_uniform_buffers = 1;

        SDL_GPUShader *fragmentShader = SDL_CreateGPUShader(device, &fragmentInfo);
        SDL_free(fragmentCode);

        SDL_GPUGraphicsPipelineCreateInfo pipelineInfo{};
        pipelineInfo.vertex_shader = vertexShader;
        pipelineInfo.fragment_shader = fragmentShader;
        pipelineInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        pipelineInfo.depth_stencil_state.enable_depth_test = true;
        pipelineInfo.depth_stencil_state.enable_depth_write = true;
        pipelineInfo.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS;

        SDL_GPUVertexBufferDescription vertexBufferDesctiptions[2];
        vertexBufferDesctiptions[0].slot = 0;
        vertexBufferDesctiptions[0].input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
        vertexBufferDesctiptions[0].instance_step_rate = 0;
        vertexBufferDesctiptions[0].pitch = sizeof(Vertex);
        vertexBufferDesctiptions[1].slot = 1;
        vertexBufferDesctiptions[1].input_rate = SDL_GPU_VERTEXINPUTRATE_INSTANCE;
        vertexBufferDesctiptions[1].instance_step_rate = 0;
        vertexBufferDesctiptions[1].pitch = sizeof(InstanceData);

        pipelineInfo.vertex_input_state.num_vertex_buffers = 2;
        pipelineInfo.vertex_input_state.vertex_buffer_descriptions = vertexBufferDesctiptions;

        SDL_GPUVertexAttribute vertexAttributes[8];

        vertexAttributes[0].buffer_slot = 0;
        vertexAttributes[0].location = 0;
        vertexAttributes[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
        vertexAttributes[0].offset = 0;

        vertexAttributes[1].buffer_slot = 0;
        vertexAttributes[1].location = 1;
        vertexAttributes[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;
        vertexAttributes[1].offset = sizeof(float) * 3;

        vertexAttributes[2].buffer_slot = 0;
        vertexAttributes[2].location = 2;
        vertexAttributes[2].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
        vertexAttributes[2].offset = offsetof(Vertex, u);

        vertexAttributes[3].buffer_slot = 1;
        vertexAttributes[3].location = 3;
        vertexAttributes[3].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;
        vertexAttributes[3].offset = offsetof(InstanceData, model) + sizeof(glm::vec4) * 0;
        vertexAttributes[4].buffer_slot = 1;
        vertexAttributes[4].location = 4;
        vertexAttributes[4].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;
        vertexAttributes[4].offset = offsetof(InstanceData, model) + sizeof(glm::vec4) * 1;
        vertexAttributes[5].buffer_slot = 1;
        vertexAttributes[5].location = 5;
        vertexAttributes[5].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;
        vertexAttributes[5].offset = offsetof(InstanceData, model) + sizeof(glm::vec4) * 2;
        vertexAttributes[6].buffer_slot = 1;
        vertexAttributes[6].location = 6;
        vertexAttributes[6].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;
        vertexAttributes[6].offset = offsetof(InstanceData, model) + sizeof(glm::vec4) * 3;
        vertexAttributes[7].buffer_slot = 1;
        vertexAttributes[7].location = 7;
        vertexAttributes[7].format = SDL_GPU_VERTEXELEMENTFORMAT_UINT;
        vertexAttributes[7].offset = offsetof(InstanceData, model) + sizeof(glm::vec4) * 4;

        pipelineInfo.vertex_input_state.num_vertex_attributes = 8;
        pipelineInfo.vertex_input_state.vertex_attributes = vertexAttributes;

        SDL_GPUColorTargetDescription colorTargetDescriptions[1];
        colorTargetDescriptions[0] = {};
        colorTargetDescriptions[0].blend_state.enable_blend = true;
        colorTargetDescriptions[0].blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
        colorTargetDescriptions[0].blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
        colorTargetDescriptions[0].blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        colorTargetDescriptions[0].blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        colorTargetDescriptions[0].blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        colorTargetDescriptions[0].blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        colorTargetDescriptions[0].format = SDL_GetGPUSwapchainTextureFormat(device, window);

        pipelineInfo.target_info.num_color_targets = 1;
        pipelineInfo.target_info.color_target_descriptions = colorTargetDescriptions;
        pipelineInfo.target_info.depth_stencil_format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
        pipelineInfo.target_info.has_depth_stencil_target = true;

        graphicsPipeline = SDL_CreateGPUGraphicsPipeline(device, &pipelineInfo);

        if (graphicsPipeline == nullptr)
        {
            SDL_Log("Graphics pipeline creation failed: %s.\n", SDL_GetError());
            return nullptr;
        }

        SDL_ReleaseGPUShader(device, vertexShader);
        SDL_ReleaseGPUShader(device, fragmentShader);
        return graphicsPipeline;
    };

public:
    SDL_AppResult Init(SDL_Window *window)
    {

        device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, true, NULL);
        SDL_ClaimWindowForGPUDevice(device, window);
        SDL_SetWindowRelativeMouseMode(window, true);

        graphicsPipeline = createPipeline(window);

        SDL_Surface *texture_surface = SDL_LoadPNG("assets/texture_atlas.png");
        SDL_Log("surface: %dx%d\n", texture_surface->w, texture_surface->h);
        SDL_Surface *rgba_surface = SDL_ConvertSurface(texture_surface, SDL_PIXELFORMAT_RGBA32);
        SDL_Log("rgba surface: %dx%d\n", rgba_surface->w, rgba_surface->h);
        SDL_DestroySurface(texture_surface);
        SDL_GPUTextureCreateInfo atlas_info{};
        atlas_info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        atlas_info.width = rgba_surface->w;
        atlas_info.height = rgba_surface->h;
        atlas_info.type = SDL_GPU_TEXTURETYPE_2D;
        atlas_info.layer_count_or_depth = 1;
        atlas_info.num_levels = 1;
        atlas_info.sample_count = SDL_GPU_SAMPLECOUNT_1;
        atlas_info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
        atlas_texture = SDL_CreateGPUTexture(device, &atlas_info);
        Uint32 image_size = rgba_surface->w * rgba_surface->h * 4;
        SDL_GPUTransferBufferCreateInfo transfer_info{};

        transfer_info.size = image_size;
        transfer_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;

        SDL_GPUTransferBuffer *texture_transfer = SDL_CreateGPUTransferBuffer(device, &transfer_info);
        void *ptr = SDL_MapGPUTransferBuffer(device, texture_transfer, false);
        SDL_memcpy(ptr, rgba_surface->pixels, image_size);
        SDL_UnmapGPUTransferBuffer(device, texture_transfer);

        Uint32 mesh_vert_size = 0;
        Uint32 mesh_index_size = 0;
        Uint32 vert_offset = 0;
        Uint32 index_offset = 0;
        std::vector<MeshAsset> assets = {{vertices, indices}, {wall_verticies, indices}, {billboard_verticies, billboard_indices}};
        for (auto &asset : assets)
        {
            mesh_vert_size += asset.vertices.size() * sizeof(Vertex);
            mesh_index_size += asset.indices.size() * sizeof(Uint16);
            meshes.push_back({.vertex_count = asset.vertices.size(), .vertex_start = vert_offset, .index_count = asset.indices.size(), .index_start = index_offset});
            vert_offset += asset.vertices.size();
            index_offset += asset.indices.size();
        }

        SDL_GPUBufferCreateInfo bufferInfo{};
        bufferInfo.size = mesh_vert_size;
        bufferInfo.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
        vertexBuffer = SDL_CreateGPUBuffer(device, &bufferInfo);

        SDL_GPUBufferCreateInfo indexInfo{};
        indexInfo.size = mesh_index_size;
        indexInfo.usage = SDL_GPU_BUFFERUSAGE_INDEX;
        indexBuffer = SDL_CreateGPUBuffer(device, &indexInfo);

        SDL_GPUBufferCreateInfo instance_info{};
        instance_info.size = sizeof(InstanceData) * NUM_INSTANCES;
        instance_info.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
        instance_buffer = SDL_CreateGPUBuffer(device, &instance_info);

        SDL_GPUTransferBufferCreateInfo transferInfo{};
        transferInfo.size = mesh_vert_size + mesh_index_size + sizeof(InstanceData) * NUM_INSTANCES;
        transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        transferBuffer = SDL_CreateGPUTransferBuffer(device, &transferInfo);

        uint8_t *raw = (uint8_t *)SDL_MapGPUTransferBuffer(device, transferBuffer, false);
        Vertex *vertexData = (Vertex *)raw;
        Uint16 *indexData = (Uint16 *)(raw + mesh_vert_size);
        InstanceData *instanceData = (InstanceData *)(raw + mesh_vert_size + mesh_index_size);

        Uint32 vertexOffset = 0;
        for (auto &mesh : assets)
        {
            SDL_memcpy(
                vertexData + vertexOffset,
                mesh.vertices.data(),
                mesh.vertices.size() * sizeof(Vertex));

            vertexOffset += mesh.vertices.size();
        }

        Uint32 indexOffset = 0;
        for (auto &mesh : assets)
        {
            SDL_memcpy(
                indexData + indexOffset,
                mesh.indices.data(),
                mesh.indices.size() * sizeof(Uint16));

            indexOffset += mesh.indices.size();
        }

        SDL_memcpy(
            instanceData,
            instances,
            sizeof(instances));
        SDL_UnmapGPUTransferBuffer(device, transferBuffer);

        SDL_GPUTextureCreateInfo depth_info = {
            .type = SDL_GPU_TEXTURETYPE_2D,
            .width = 960,
            .height = 540,
            .layer_count_or_depth = 1,
            .num_levels = 1,
            .sample_count = SDL_GPU_SAMPLECOUNT_1,
            .usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
            .format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT};
        depth_texture = SDL_CreateGPUTexture(device, &depth_info);

        SDL_GPUCommandBuffer *commandBuffer = SDL_AcquireGPUCommandBuffer(device);
        SDL_GPUCopyPass *copyPass = SDL_BeginGPUCopyPass(commandBuffer);

        SDL_GPUTransferBufferLocation location{};
        location.transfer_buffer = transferBuffer;
        location.offset = 0;
        SDL_GPUBufferRegion region{};
        region.buffer = vertexBuffer;
        region.size = mesh_vert_size;
        region.offset = 0;
        SDL_UploadToGPUBuffer(copyPass, &location, &region, false);

        SDL_GPUTransferBufferLocation index_location{};
        index_location.transfer_buffer = transferBuffer;
        index_location.offset = mesh_vert_size;
        SDL_GPUBufferRegion index_region{};
        index_region.buffer = indexBuffer;
        index_region.size = mesh_index_size;
        SDL_UploadToGPUBuffer(copyPass, &index_location, &index_region, false);

        SDL_GPUTransferBufferLocation instance_location{};
        instance_location.transfer_buffer = transferBuffer;
        instance_location.offset = mesh_index_size + mesh_vert_size;
        SDL_GPUBufferRegion instance_region{};
        instance_region.buffer = instance_buffer;
        instance_region.size = sizeof(InstanceData) * NUM_INSTANCES;
        SDL_UploadToGPUBuffer(copyPass, &instance_location, &instance_region, false);

        SDL_GPUTextureTransferInfo texture_location{};
        texture_location.transfer_buffer = texture_transfer;
        texture_location.offset = 0;
        SDL_GPUTextureRegion texture_region{};
        texture_region.texture = atlas_texture;
        texture_region.w = rgba_surface->w;
        texture_region.h = rgba_surface->h;
        texture_region.x = 0;
        texture_region.y = 0;
        texture_region.z = 0;
        texture_region.layer = 0;
        texture_region.d = 1;
        SDL_UploadToGPUTexture(copyPass, &texture_location, &texture_region, false);
        SDL_Log("Uploaded to texture: %s\n", SDL_GetError());

        SDL_EndGPUCopyPass(copyPass);
        SDL_SubmitGPUCommandBuffer(commandBuffer);

        SDL_GPUSamplerCreateInfo sampler_info{};
        sampler_info.min_filter = SDL_GPU_FILTER_NEAREST;
        sampler_info.mag_filter = SDL_GPU_FILTER_NEAREST;
        sampler_info.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
        sampler_info.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
        sampler_info.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
        atlas_sampler = SDL_CreateGPUSampler(device, &sampler_info);

        return SDL_APP_CONTINUE;
    };

    SDL_AppResult Render(SDL_Window *window, std::unordered_map<uint64_t, std::vector<RenderObject *>> groupedObj, glm::quat camera_rotation, glm::vec3 camera_pos, MVPUniform *mvp)
    {
        glm::vec3 camera_front = glm::normalize(camera_rotation * glm::vec3(0.f, 0.f, -1.f));
        glm::vec3 camera_up = glm::normalize(camera_rotation * glm::vec3(0.f, 1.f, 0.f));
        glm::vec3 camera_right = glm::normalize(camera_rotation * glm::vec3(1.f, 0.f, 0.f));

        mvp->view = glm::lookAt(camera_pos, camera_pos + camera_front, camera_up);
        SDL_GPUCommandBuffer *commandBuffer = SDL_AcquireGPUCommandBuffer(device);
        SDL_GPUTexture *swapchainTexture;
        Uint32 width, height;
        SDL_WaitAndAcquireGPUSwapchainTexture(commandBuffer, window, &swapchainTexture, &width, &height);

        if (swapchainTexture == NULL)
        {
            SDL_SubmitGPUCommandBuffer(commandBuffer);
            return SDL_APP_CONTINUE;
        }

        SDL_GPUColorTargetInfo colorTargetInfo{};
        colorTargetInfo.clear_color = {240 / 255.0f, 240 / 255.0f, 240 / 255.0f, 255 / 255.0f};
        colorTargetInfo.load_op = SDL_GPU_LOADOP_CLEAR;
        colorTargetInfo.store_op = SDL_GPU_STOREOP_STORE;
        colorTargetInfo.texture = swapchainTexture;

        SDL_GPUDepthStencilTargetInfo depthStencilTargetInfo = {0};
        depthStencilTargetInfo.texture = depth_texture;
        depthStencilTargetInfo.layer = 0;
        depthStencilTargetInfo.clear_depth = 1;
        depthStencilTargetInfo.clear_stencil = 0;
        depthStencilTargetInfo.load_op = SDL_GPU_LOADOP_CLEAR;
        depthStencilTargetInfo.store_op = SDL_GPU_STOREOP_STORE;
        depthStencilTargetInfo.stencil_load_op = SDL_GPU_LOADOP_CLEAR;
        depthStencilTargetInfo.stencil_store_op = SDL_GPU_STOREOP_STORE;
        Uint32 instance_count = 0;
        std::vector<RenderBatch> draw_batches;
        draw_batches.clear();
        Uint32 first_instance = 0;
        for (auto &[key, objects] : groupedObj)
        {

            Uint32 mesh_id = Uint32(key >> 32);
            Uint32 texture_index = Uint32(key & 0xFFFFFFFF);

            RenderBatch batch{};
            batch.mesh_id = mesh_id;
            batch.first_instance = first_instance;
            batch.instance_count = objects.size();

            draw_batches.push_back(batch);

            for (auto &object : objects)
            {
                glm::mat4 model(1.0f);
                model = glm::translate(model, object->position);

                if (object->entity_id)
                {
                    glm::quat yaw_rotation = glm::angleAxis(glm::radians(object->yaw), glm::vec3(0.f, -1.f, 0.f));
                    glm::quat pitch_rotation = glm::angleAxis(glm::radians(object->pitch), glm::vec3(1.f, 0.f, 0.f));
                    glm::quat ent_rotation = yaw_rotation * pitch_rotation;
                    model *= glm::mat4_cast(ent_rotation);
                }

                if (object->billboard)
                {
                    glm::vec3 forward = camera_pos - object->position;
                    forward.y = 0.0f;
                    forward = glm::normalize(forward);
                    glm::vec3 right = glm::normalize(glm::cross(camera_up, forward));
                    glm::vec3 up = camera_up;
                    glm::mat4 billboard_rotation(1.0f);

                    billboard_rotation[0] = glm::vec4(right, 0.0f);
                    billboard_rotation[1] = glm::vec4(up, 0.0f);
                    billboard_rotation[2] = glm::vec4(forward, 0.0f);
                    model *= billboard_rotation;
                }

                instances[instance_count].model = model;
                instances[instance_count].texture_index = texture_index;
                instance_count++;
            }
            first_instance += objects.size();
        }

        size_t instance_size = instance_count * sizeof(InstanceData);
        SDL_GPUCopyPass *copyPass = SDL_BeginGPUCopyPass(commandBuffer);
        void *data = SDL_MapGPUTransferBuffer(device, transferBuffer, false);
        SDL_memcpy(data, instances, instance_size);
        SDL_UnmapGPUTransferBuffer(device, transferBuffer);

        SDL_GPUTransferBufferLocation src{
            .transfer_buffer = transferBuffer,
            .offset = 0};
        SDL_GPUBufferRegion instance_dst{};
        instance_dst.buffer = instance_buffer;
        instance_dst.size = instance_size;
        instance_dst.offset = 0;
        SDL_UploadToGPUBuffer(copyPass, &src, &instance_dst, false);
        SDL_EndGPUCopyPass(copyPass);

        Uint32 index_offset = 0;
        Sint32 vertex_offset = 0;
        SDL_GPUBufferBinding buffer_binding[2];
        buffer_binding[0].buffer = vertexBuffer,
        buffer_binding[0].offset = 0;
        buffer_binding[1].buffer = instance_buffer;
        buffer_binding[1].offset = 0;
        SDL_GPUBufferBinding index_binding = {.buffer = indexBuffer, .offset = 0};

        SDL_GPUTextureSamplerBinding binding{};
        binding.texture = atlas_texture;
        binding.sampler = atlas_sampler;

        SDL_GPURenderPass *renderPass = SDL_BeginGPURenderPass(commandBuffer, &colorTargetInfo, 1, &depthStencilTargetInfo);
        SDL_BindGPUGraphicsPipeline(renderPass, graphicsPipeline);

        SDL_BindGPUVertexBuffers(renderPass, 0, buffer_binding, 2);
        SDL_BindGPUIndexBuffer(renderPass, &index_binding, SDL_GPU_INDEXELEMENTSIZE_16BIT);
        SDL_BindGPUFragmentSamplers(renderPass, 0, &binding, 1);

        for (auto &batch : draw_batches)
        {
            Mesh &mesh = meshes[batch.mesh_id];
            SDL_PushGPUVertexUniformData(commandBuffer, 0, mvp, sizeof(MVPUniform));
            SDL_DrawGPUIndexedPrimitives(renderPass, mesh.index_count, batch.instance_count, mesh.index_start, mesh.vertex_start, batch.first_instance);
        }
        SDL_EndGPURenderPass(renderPass);
        SDL_SubmitGPUCommandBuffer(commandBuffer);

        return SDL_APP_CONTINUE;
    };

    void cleanup()
    {
        // release buffers
        SDL_ReleaseGPUBuffer(device, vertexBuffer);
        SDL_ReleaseGPUTransferBuffer(device, transferBuffer);

        // release the pipeline
        SDL_ReleaseGPUGraphicsPipeline(device, graphicsPipeline);

        // destroy the GPU device
        SDL_DestroyGPUDevice(device);
    };

    SDL_GPUDevice *device;
    SDL_GPUGraphicsPipeline *graphicsPipeline;
    SDL_GPUBuffer *vertexBuffer;
    SDL_GPUBuffer *indexBuffer;
    SDL_GPUBuffer *instance_buffer;
    SDL_GPUTransferBuffer *transferBuffer;
    SDL_GPUTexture *depth_texture;
    SDL_GPUTexture *atlas_texture;
    SDL_GPUSampler *atlas_sampler;

    InstanceData instances[NUM_INSTANCES];
    std::vector<Mesh> meshes;
};