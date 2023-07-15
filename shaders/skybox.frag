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

vec3 accel(float hsquared, vec3 pos) {
    return -1.5 * hsquared / pow(length(pos), 5) * pos;
}

void main() {
    // Start at the beginning of the ray, which is the camera
    vec3 x = cameraPos;
    vec3 v = normalize(TexCoords);
    vec3 a = vec3(0.0);
    vec3 hvec = cross(x, v);
    float hsquared = dot(hvec, hvec);
    bool sign = x.y > 0;
    for (int i = 0; i < 256; i++) {
        float r = length(x);
        if (r < 1.0f) {
            FragColor = vec4(0.0, 0.0, 0.0, 1.0);
            return;
        } else if (r > 100 && dot(x, v) > 0) {
            FragColor = texture(skybox, v);
            return;
        } else if (x.y > 0 != sign) {
            if (r >= 3 && r <= 13) {
                FragColor = vec4(1.0, r / 13, 0.0, 1.0);
                return;
            }
            sign = !sign;
        }

        float h = r / 16;
        float h2=h/2;
        a = accel(hsquared, x);
        vec3 q1 = v + h2*a;
        vec3 k1 = accel(hsquared, x+h2*v);
        vec3 q2 = v + h2*k1;
        vec3 k2 = accel(hsquared, x+h2*q1);
        vec3 q3 = v + h*k2;
        vec3 k3 = accel(hsquared, x+h*q2);
        float h6 = h/6;
        // t = t + h;
        x = x + h*(v+h6*(a+k1+k2));
        v = v + h6*(a+2*k1+2*k2+k3);
    }

    FragColor = vec4(1.0, 0.0, 1.0, 1.0);  // Color if failed to terminate
}