#version 330 core
out vec4 FragColor;

in vec2 TexCoords;

// uniform sampler2D texture1;

void main() {
    if (dot(TexCoords, TexCoords) <= 1) {
        // FragColor = texture(texture1, TexCoords);
        FragColor = vec4(0.5, 0, 0, 1);
    } else {
        FragColor = vec4(0, 0, 0, 0);
    }
}