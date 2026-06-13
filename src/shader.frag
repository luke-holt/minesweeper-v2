#version 330 core

out vec4 fColor;

in vec2 vPos;
in vec4 vColor;
in vec2 vTexCoord;
in float vType;
in float vRadius;
in float vLength;

uniform sampler2D fTexture; 

// bool use_texture(vec2 texcoord);

void main() {

    // solid quad
    if (vType == 0.0) {
        fColor = vColor;
    }

    // textured quad
    else if (vType == 1.0) {
        fColor = texture(fTexture, vTexCoord);
    }

    // circle
    else if (vType == 2.0) {
        float dist = length(vPos - vTexCoord);
        float v = 1.0 - smoothstep(vRadius * 0.95, vRadius, dist);
        fColor = vec4(vColor.rgb, vColor.a * v);
    }

    // line
    else if (vType == 3.0) {

        float l;

        // right
        if ((vLength - vRadius) < vTexCoord.x) {
            vec2 tmp = vTexCoord;
            tmp.x -= (vLength - vRadius);
            l = length(tmp);
        }

        // left
        else if (vRadius > vTexCoord.x) {
            vec2 tmp = vTexCoord;
            tmp.x = vRadius - tmp.x;
            l = length(tmp);
        }

        // center
        else {
            l = abs(vTexCoord.y);
        }

        float v = 1.0 - smoothstep(vRadius * 0.95, vRadius, l);

        fColor = vec4(vColor.rgb, vColor.a * v);
    }

    else discard;
}

