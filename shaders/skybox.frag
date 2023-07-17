#version 330 core
out vec4 FragColor;

in vec3 TexCoords;

uniform vec3 cameraPos;
uniform vec3 diskNormal;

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

    vec3 intersect = normalize(cross(n_hat, diskNormal));  // the intersection between the photon plane and the disk
    float int_phi = acos(dot(intersect, z));  // angle between intersection and original phi
    if (dot(intersect, x) < 0 != dot(n_hat, y) < 0) {
        int_phi = 2 * PI - int_phi;  // need to adjust because acos doesn't know which quadrant we are in
    }
    int_phi += 2 * PI;
    while (int_phi > phi + PI) int_phi -= PI;

    float u = 0.0;  // initial u, integrate from infinity
    float u_prev = 0.0;  // previous u, for linear interpolation
    float v = 1.0 / b;  // initial v (u') at infinity

    bool absorbed = false;
    for (int i = 0; i < 256*4; i++) {
        if (u >= 1.0) {
            // FragColor = vec4(0.0, 0.0, 0.0, 1.0);  // Color if absorbed
            // return;  // for some reason, return here doesn't work, but break does
            absorbed = true;
            break;
        }
        if (u < 0.0) {
            // linearly interpolate phi depending on how much u overshot
            float phi2 = (phi + h * (u / (u_prev - u)));
            // These are in xyz coordinates
            vec3 fdir = vec3(sin(phi2), 0, -cos(phi2));
            mat3 rot = mat3(cos(gamma), -sin(gamma), 0,
                            sin(gamma), cos(gamma), 0,
                            0, 0, 1);
            // rotate fdir, then map to world coordinates (ie skybox)
            FragColor = texture(skybox, M * -rot * fdir);
            return;
        }
        if (phi >= int_phi && (phi - h) < int_phi) {
            float u2 = (u - (u - u_prev) * (phi - int_phi) / h);
            if (u2 <= 1.0/3 && u2 >= 1.0/13) {
                FragColor = vec4(1.0, 3.0 * u2, 0.0, 1.0);
                return;
            }
            int_phi += PI;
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