#version 330 core
out vec4 FragColor;

uniform float vertical_fov;
uniform float aspect_ratio;  // width / height, usually >= 1
uniform float observer_distance;
uniform sampler2D background;
uniform samplerCube skybox;

in vec2 rPos;
in vec2 xPos;
in vec3 direction;
in vec3 vColor;

const float PI = 3.1415926535;
const vec2 bgscale = vec2(2, 1);

void main() {
    // FragColor = texture(skybox, vec3(xPos, 1));
    if (vColor.z == 1) {
        FragColor = vec4(0, 0, 0, 1);
    } else if (vColor.z == 2) {
        FragColor = vec4(1, 0, 0, 1);
    } else {
        FragColor = texture(skybox, direction);
    }
    // FragColor = vec4(1, 0, 0, 1);
    /*
    vec2 center = vec2(0.2, 0.5);
    vec2 aspect = vec2(aspect_ratio, 1);
    bool quad = cos(rPos[0]) < 0;
    float polar = acos(sin(rPos[0]) * sin(rPos[1]));
    float azim = atan(tan(rPos[0]) * cos(rPos[1])) + int(quad) * PI;
    vec2 coord = vec2(azim, polar) / vertical_fov / bgscale;
    FragColor = texture(background, coord + center);
    */
    // FragColor = texture(background, xPos / 2 * (vertical_fov / PI) / aspect + center);
    // FragColor = vec4(vColor, 1);
    // FragColor = vec4(1, 0, 0, 1);

    /*
    vec3 color3;
    // vec3(sin(rPos[1]), sin(rPos[1] + 2 * PI / 3), sin(rPos[1] + 4 * PI / 3))
    if (true) {
        if (rPos[0] < 1) {
            color3 = vec3(1);
        } else {
            color3.r = sin(rPos[1]);
            color3.g = sin(rPos[1] + 2.0f * PI / 3.0f);
            color3.b = sin(rPos[1] + 4.0f * PI / 3.0f);
            color3 = (color3 + 1.0f) / 2.0f;
            // color3 = color3 * rPos[0];
            color3 = color3 * 0.5;
        }
    } else {
        color3 = vec3(1);
    }

    // FragColor = vec4(color3, 0.5f);
    float grid = 0.2f;
    if ((mod(xPos.x, 2 * grid) < grid) != (mod(xPos.y / aspect_ratio, 2 * grid) < grid)) {
        FragColor = vec4(color3, 0.5f);
    } else {
        FragColor = vec4(color3, 1.0f);
    }
    */
}