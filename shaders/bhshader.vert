#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec3 aCol;

uniform vec2 scale;
uniform float vertical_fov;
uniform float aspect_ratio;  // width / height, usually >= 1
uniform float observer_distance;

out vec2 rPos;
out vec2 xPos;
out vec3 direction;
out vec3 vColor;

const float PI = 3.1415926535;

void main() {
    rPos = aPos;
    // rPos.x = observer_distance * tan(aPos.x) * vertical_fov / 2 / PI;
    // rPos.y = aPos.y;
    // xPos = rPos.x * scale * vec2(cos(rPos.y), sin(rPos.y));

    // tan(vertical_fov / 2) = x_max / observer_distance;
    // x_max = observer_distance * tan(vertical_fov / 2)

    // xPos.x = aPos[0] * cos(aPos[1]) / observer_distance / tan(vertical_fov / 2) / aspect_ratio;
    // xPos.y = aPos[0] * sin(aPos[1]) / observer_distance / tan(vertical_fov / 2);

    xPos.x = sin(aPos[0]) / sin(vertical_fov / 2) * cos(aPos[1]);
    xPos.y = sin(aPos[0]) / sin(vertical_fov / 2 / aspect_ratio) * sin(aPos[1]);

    // direction.x = aPos[0] * cos(aPos[1]);
    // direction.y = aPos[0] * sin(aPos[1]);
    // direction.z = observer_distance;

    direction.x = sin(PI - aCol[0]) * cos(aCol[1]);
    direction.y = sin(PI - aCol[0]) * sin(aCol[1]);
    direction.z = 1;

    gl_Position = vec4(xPos, 0, 1);
    vColor = aCol;
}