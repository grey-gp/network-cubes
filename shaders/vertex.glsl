#version 460

layout (location = 0) in vec3 a_position;
layout (location = 1) in vec4 a_color;
layout (location = 2) in vec2 a_tex_coord;
layout (location = 3) in vec4 model0;
layout (location = 4) in vec4 model1;
layout (location = 5) in vec4 model2;
layout (location = 6) in vec4 model3;
layout (location = 7) in uint texture_index;
layout (location = 0) out vec4 v_color;
layout (location = 1) out vec2 frag_uv;

mat4 model = mat4(model0, model1, model2, model3);
uint tile_x = texture_index % 4;
uint tile_y = texture_index / 4;

vec2 tile_offset = vec2(float(tile_x)/4.0, float(tile_y)/4.0);
vec2 atlas_uv = tile_offset + a_tex_coord * vec2(1.0/4.0, 1.0/4.0);

layout (std140, set = 1, binding = 0) uniform UniformBlock {
    mat4 view;
    mat4 projection;
};

void main() {
    gl_Position = projection * view * model * vec4(a_position, 1.0);
    v_color = a_color;
    frag_uv = atlas_uv;
}
