#version 450
layout(binding = 0) uniform sampler2D u_texture;
layout(location = 0) in vec2 v_uv;
layout(location = 1) in vec4 v_tint;
layout(location = 0) out vec4 o_color;

void main()
{
    vec4 texel = texture(u_texture, v_uv) * v_tint;
    if (texel.a < 0.5)
        discard;
    o_color = vec4(texel.rgb, 1.0);
}
