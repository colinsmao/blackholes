#version 330 core
layout (location = 0) in vec2 aPos;
// layout (location = 1) in vec2 aTexCoords;

out vec2 TexCoords;

uniform float radius;
uniform vec3 origin;
uniform vec3 cameraPos;
uniform vec3 cameraUp;

uniform mat4 view;
uniform mat4 projection;

void main() {
    // note: directions of look/right/up are not accurate, but it doesnt matter since the event horizon is spherical
    vec3 look = normalize(cameraPos - origin);
    vec3 right = cross(look, cameraUp);
    vec3 up = cross(right, look);
    vec3 vertexPosition = origin + up * aPos.x * radius + right * aPos.y * radius;
    gl_Position = projection * view * vec4(vertexPosition, 1.0);

    TexCoords = aPos;
}