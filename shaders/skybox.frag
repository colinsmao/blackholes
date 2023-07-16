#version 330 core
out vec4 FragColor;

in vec3 TexCoords;

uniform float fov;
uniform vec2 scrSize;
uniform vec3 cameraPos;

uniform samplerCube skybox;

const float PI = 3.141592653589793;
const float h = PI / 256;
const float h2 = h / 2;

float accel(float u) {
    return 1.5 * u * u - u;
}

void main() {
    // define a new xyz coordinate system with the camera at (0, 0, +z), and y pointing maximally upward
    vec3 z = normalize(cameraPos);  // toward the camera
    vec3 x = normalize(cross(vec3(0, 1, 0), z));  // horizontal, orthogonal to z
    vec3 y = cross(z, x);  // orthogonal to both of the above
    mat3 M;
    M[0] = x;
    M[1] = y;
    M[2] = z;
    // M = transpose(M);  // do I need to transpose? It seems to look the same

    vec3 dir = normalize(TexCoords);  // initial direction of photon
    vec3 n = cross(cameraPos, dir);  // normal vector of photon plane
    float b = length(n);  // impact parameter if the photon is not deflected
    vec3 n_hat = normalize(n);  // normalized normal vector of photon plane
    float gamma = acos(dot(y, n_hat));  // inclination of photon plane, above the xz-plane, rotated about z-axis
    if (dot(n_hat, x) > 0) {
        gamma = 2 * PI - gamma;  // need to adjust because acos doesn't know which quadrant we are in
    }
    float phi = -acos(-dot(z, dir));  // initial integration angle

    float u = 0.0;  // initial u, integrate from infinity
    float v = 1.0 / b;  // initial v (u') at infinity

    bool absorbed = false;
    float u_prev = u;
    for (int i = 0; i < 256*4; i++) {
        if (u >= 1.0) {
            // FragColor = vec4(0.0, 0.0, 0.0, 1.0);  // Color if absorbed
            // return;  // for some reason, return here doesn't work, but break does
            absorbed = true;
            break;
        } else if (u < 0.0) {
            // linearly interpolate phi depending on how much u overshot
            float phi_int = (phi + h * (u / (u_prev - u)));
            // These are in xyz coordinates
            vec3 fdir = vec3(sin(phi_int), 0, -cos(phi_int));
            mat3 rot = mat3(cos(gamma), -sin(gamma), 0,
                            sin(gamma), cos(gamma), 0,
                            0, 0, 1);
            FragColor = texture(skybox, M * -rot * fdir);
            return;
        }

        float k0 = accel(u);
        float k1 = accel(u +   h2* v);
        float k2 = accel(u +   h2*(v + h2*k0));
        float k3 = accel(u + 2*h2*(v + h2*k1));
        u_prev = u;
        u += 2*h2*(v + h2/3*(k0 + k1 + k2));
        v += h2/3*(k0 + 2*k1 + 2*k2 + k3);
        phi += h;

//        if (phi0 + (i-1) * h < PI != phi0 + i * h < PI) {
//            if (u > 1/3 && u < 1/13) {
//                FragColor = vec4(1.0, 1 / u / 13, 0.0, 1.0);
//                return;
//            }
//        }

    }

    if (absorbed) {
        FragColor = vec4(0.0, 0.0, 0.0, 1.0);  // Color if absorbed
    } else {
        FragColor = vec4(1.0, 0.0, 1.0, 1.0);  // Color if failed to terminate
    }
    return;
}