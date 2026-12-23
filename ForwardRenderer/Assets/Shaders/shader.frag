#version 450

layout(location = 0) out vec4 outColor;

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec2 fragTexCoord;

layout(binding = 2) uniform sampler2D texSampler;

vec3 linearToSRGB(vec3 color) 
{
    vec3 cutoff = vec3(0.0031308);
    vec3 higher = 1.055 * pow(max(color, vec3(0.0)), vec3(1.0 / 2.4)) - 0.055;
    vec3 lower  = color * 12.92;
    return mix(higher, lower, lessThan(color, cutoff));
}

vec4 linearToSRGB(vec4 color) 
{
    return vec4(linearToSRGB(color.rgb), color.a);
}


void main() 
{
    outColor = texture(texSampler, fragTexCoord);
    outColor = linearToSRGB(outColor);
}