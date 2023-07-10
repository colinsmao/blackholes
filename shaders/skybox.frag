#version 330 core
out vec4 FragColor;

in vec3 TexCoords;

uniform float fov;
uniform vec2 scrSize;
uniform vec3 cameraPos;

uniform samplerCube skybox;

float sphereSDF(vec3 samplePoint, vec3 sphereCenter, float sphereRadius) {
    return length(samplePoint - sphereCenter) - sphereRadius;
}

vec3 rayDirection(float fieldOfView, vec2 size, vec2 fragCoord) {
    vec2 xy = fragCoord - size / 2.0;
    float z = size.y / tan(fieldOfView / 2.0);
    return normalize(vec3(xy, -z));
}

void main() {
    // vec3 dir = rayDirection(fov, scrSize, gl_FragCoord.xy);
    vec3 dir = normalize(TexCoords);
    const float maxDst = 100.0;  // Maximum raymarching distance

    // Start at the beginning of the ray, which is the camera
    float dst = 0.0;
    vec3 samplePoint = cameraPos;
    for (int i = 0; i < 64; i++) {  // Maximum of 64 steps
        // For two spheres, use the minimum distance since it will hit that sphere first
        float step1 = sphereSDF(samplePoint, vec3(-2.0, 0.0, 0.0), 0.5);
        float step2 = sphereSDF(samplePoint, vec3(2.0, 0.0, 0.0), 0.3);
        float step = min(step1, step2);

        // If the sample point is inside (or very close to) the sphere
        if (step < 0.001) {
            // Color the spheres differently
            if (step == step1) {
                FragColor = vec4(0.0, 0.5, 0.0, 1.0);
            } else {
                FragColor = vec4(0.0, 0.0, 0.5, 1.0);
            }
            return;
        }

        // March along the ray
        samplePoint += dir * step;
        dst += step;

        // If we have raymarched for too far, assume no intersection, return skybox color
        if (dst > maxDst) {
            FragColor = texture(skybox, TexCoords);
            return;
        }
    }

    FragColor = vec4(1.0, 0.0, 1.0, 1.0);  // Color if failed to terminate
}