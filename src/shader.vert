#version 330 core

layout (location = 0) in vec2 aPos;
layout (location = 1) in vec4 aColor;
layout (location = 2) in vec2 aTexCoord;
layout (location = 3) in float aType;
layout (location = 4) in float aRadius;
layout (location = 5) in float aLength;

out vec2 vPos;
out vec4 vColor;
out vec2 vTexCoord;
out float vType;
out float vRadius;
out float vLength;

uniform vec2 uResolution;

void main() {

    float x = 2.0 * aPos.x / uResolution.x - 1.0;
    float y = 1.0 - 2.0 * aPos.y / uResolution.y;

    gl_Position = vec4(x, y, 1.0, 1.0);

    vPos = aPos;
    vColor = aColor;
    vTexCoord = aTexCoord;
    vType = aType;
    vRadius = aRadius;
    vLength = aLength;
}

