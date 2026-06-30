#version 460

layout (set = 2, binding = 0) uniform sampler2D albedo_texture;

layout (location = 0) in vec4 v_color;
layout (location = 1) in vec2 frag_uv;
layout (location = 0) out vec4 FragColor;

void main() {
//    vec4 tex = texture(albedo_texture, frag_uv);
//    FragColor = tex * v_color;
vec4 tex = texture(albedo_texture, frag_uv);
FragColor = vec4(tex.rgb, 1.0);
}
