#include <vector>
#include <map>
#include <cmath>
#include <iostream>
#include <functional>

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

// #include "render/shader_s.h"
#include "render/resource_manager.h"
#include "render/sprite_renderer.h"


void framebuffer_size_callback(GLFWwindow *window, int width, int height);

void processInput(GLFWwindow *window);

constexpr float PI = 3.141592653589793;

// settings
constexpr unsigned int SCR_WIDTH = 900;
constexpr unsigned int SCR_HEIGHT = 600;
constexpr float VERTICAL_FOV = 0.5f * PI;
constexpr float OBSERVER_DIST = 40.0f;

void make_radial_mesh(std::vector<float> &pts, std::vector<unsigned short> &idx, unsigned short n= 32,
                      float r_min= 1.0f, float r_max= 6.0f, float r_step= 0.2f, float r_scale= 1.0f) {
    if (r_min < 1.0f) throw std::invalid_argument("r_min must be >= 1.0");
    pts.insert(pts.end(), {0, 0});
    float offset = 0;
    float r = r_min;
    unsigned short n1 = n * std::floor(r);
    unsigned short i1 = 0;
    unsigned short n0, i0;
    std::vector<int> tmp;  // C++ doesn't like adding unsigned shorts in initializer lists

    while (r <= r_max) {
        n0 = n1;  // previous n
        i0 = i1;  // start of previous n
        n1 = n * std::pow(2.0, std::floor(std::log2(r)));  // current n
        i1 = pts.size() / 2;  // start of current n
        if (n0 == n1) {
            offset += PI / n1;  // offset the next ring if n's are the same
        }
        for (unsigned short p = 0; p < n1; p++) {  // generate the ring by incrementing gamma
            float g = 2 * PI * p / n1 + offset;    // gamma
            // while (g >= 2 * PI) { g -= 2 * PI; }
            pts.insert(pts.end(), {r * r_scale, g});

            if (i0 == 0) {  // inner ring
                if (p != 0) {
                    // previous point, this point, and origin
                    tmp.insert(tmp.end(), {i1 + p - 1, i1 + p, 0});
                }
                if (p == n1 - 1) {
                    // this point, first point, and origin
                    tmp.insert(tmp.end(), {i1 + p, i1, 0});
                }
            } else {
                if (n0 == n1) {  // if equal points, offset triangle strip
                    if (p != 0) {  // for non-first point
                        // previous point, this point, and one from inner ring
                        tmp.insert(tmp.end(), {i1 + p - 1, i1 + p, i0 + p});
                    }
                    if (p != n1 - 1) {  // for non-last point
                        // this point, and two from inner ring
                        tmp.insert(tmp.end(), {i1 + p, i0 + p, i0 + 1 + p});
                    } else {  // for last point (close the loop)
                        // this point, and two from inner ring, but wrapped around
                        tmp.insert(tmp.end(), {i1 + p, i0 + p, i0});
                        // this point, first point, and one from inner ring
                        tmp.insert(tmp.end(), {i1 + p, i1, i0});
                    }
                } else {  // extra points added centered above the previous ring
                    if (p % 2 == 0) {  // centered, this & (next or prev), plus inner
                        if (p != 0) {
                            tmp.insert(tmp.end(), {i0 + p / 2, i1 + p - 1, i1 + p});  // prev & this
                        } else {
                            tmp.insert(tmp.end(), {i0 + p / 2, i1 + p, i1 + n1 - 1});  // this & prev, but wrapped
                        }
                        if (p != n1-1) {
                            tmp.insert(tmp.end(), {i0 + p / 2, i1 + p, i1 + p + 1});  // this & next
                        }
                    } else {  // offset, this, plus two from inner
                        if (p == n1 - 1) {
                            tmp.insert(tmp.end(), {i0, i0 + p / 2, i1 + p});  // wrap inner
                        } else {
                            tmp.insert(tmp.end(), {i0 + p / 2, i0 + p / 2 + 1, i1 + p});
                        }
                    }
                }
            }
        }
        r += r_step;
    }
    for (auto i : tmp) { idx.push_back(i); }
}

void RK4(float& x, float& v, const std::function<float (float)>& f, const float h2) {
    // single RK4 step, with time independent function f
    float k0 = f(x);
    float k1 = f(x +   h2* v);
    float k2 = f(x +   h2*(v + h2*k0));
    float k3 = f(x + 2*h2*(v + h2*k1));
    x += 2*h2*(v + h2/3*(k0 + k1 + k2));
    v += h2/3*(k0 + 2*k1 + 2*k2 + k3);
}

float spherical_acc(float u) { return 1.5f * u * u - u; }

int trace(float& phi, const float u0, const float b, const float h2 = 0.005, const float phi_max = 4*PI) {
    if (b == 0) return -1;
    float u = u0;
    float v = 1/b;
    while (phi < phi_max) {
        RK4(u, v, spherical_acc, h2);
        phi += 2 * h2;
        // std::cout << u << " ";
        if (u > 1) {
            return 1;
        }
        if (u < 0) {
            return 2;
        }
    }
    return 0;
}

std::pair<float, float> intersection_angle(float gamma, float delta) {
    float sg = std::sinf(gamma);
    float sd = std::sinf(delta);
    float norm = std::sqrtf(1.0f - std::powf(sg * sd, 2));
    float phi = std::acosf(- std::cosf(gamma) * sd / norm);
    float theta = std::acosf(sg * std::cosf(delta) / norm);
    theta = gamma < PI / 2 ? 2 * PI - theta : theta;
    return std::make_pair(phi, theta);
}

int main() {
    std::vector<float> bs = {0.5, 1, 2.5, 2.59, 2.6, 2.61, 2.65, 3};
    for (auto b : bs) {
        std::cout << "----" << std::endl << b << std::endl;
        float phi = 0;
        int s = trace(phi, 0, b);
        switch (s) {
            case 0:
                std::cout << std::endl << "reached integration limit" << std::endl;
                break;
            case 1:
                std::cout << std::endl << "reached event horizon" << std::endl;
                break;
            case 2:
                std::cout << std::endl << "reached infinity" << std::endl;
                break;

            default:
                break;
        }
        std::cout << "(" << s << ") " << phi << " " << phi/2/PI << std::endl;
    }

    // glfw: initialize and configure
    // ------------------------------
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // glfw window creation
    // --------------------
    GLFWwindow *window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "BH", NULL, NULL);
    if (window == NULL) {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // glad: load all OpenGL function pointers
    // ---------------------------------------
    if (!gladLoadGLLoader((GLADloadproc) glfwGetProcAddress)) {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // build and compile our shader program
    ResourceManager::LoadShader("shaders/bhshader.vert", "shaders/bhshader.frag", nullptr, "bhshader");

    // set up vertex data (and buffer(s)) and configure vertex attributes
    // ------------------------------------------------------------------
//    float vertices[] = {
//            // positions        // colors
//            -0.5f, +0.5f, 0.0f, 0.0f, 0.0f, 1.0f,  // top left
//            +0.5f, +0.5f, 0.0f, 0.0f, 0.0f, 1.0f,  // top right
//            +0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 0.0f,  // bottom right
//            -0.5f, -0.5f, 0.0f, 0.0f, 1.0f, 0.0f   // bottom left
//    };
    std::vector<float> vertices2 = {
            1, 0,
            1, PI/2,
            1, PI,
            1, 3*PI/2
    };
    std::vector<unsigned short> indices2 = {
            0, 1, 3,   // first triangle
            1, 2, 3    // second triangle
    };

    std::vector<float> vertices;
    std::vector<unsigned short> indices;
    // n*r_step should be ~2pi, e.g. n=64, r_step=0.1
    // make_radial_mesh(vertices, indices, 32, 1.0, 5.5, 0.2f);
    make_radial_mesh(vertices, indices, 12, 1.0f, 45.0f, 0.5f, (PI / 180.0f));
    std::cout << vertices.size() << " " << vertices.size() * 3 << " " << indices.size() << std::endl;
    for (int i = 0; i < 10; i++) {
        std::cout << vertices[i] << " ";
    }
    // std::copy(vertices.begin(), vertices.end(), std::ostream_iterator<float>(std::cout, " "));
    std::vector<float> colors(vertices.size() * 3, 0.0f);
    for (int i = 0; i < colors.size() / 3; i++) {
        // vertices[i * 2] == alpha, vertices[i * 2 + 1] == gamma
        // colors[i * 3    ] = vertices[i * 2    ];
        float phi = - vertices[i * 2];  // alpha
        float b = OBSERVER_DIST * std::sinf(vertices[i * 2]);
        int s = trace(phi, 0, b, 0.01);
        colors[i * 3] = phi;
        if (s != 2) {
            colors[i * 3 + 2] = 1;
        }
        // colors[i * 3] = vertices[i * 2] - 2 / b;

        colors[i * 3 + 1] = vertices[i * 2 + 1];  // gamma is still the same
    }

//    vertices.clear();
//    vertices = {3, PI/4, 3, 3*PI/4, 3, 5*PI/4, 3, 7*PI/4};
//    indices.clear();
//    indices = {0, 1, 3, 1, 2, 3};

    ResourceManager::GetShader("bhshader").Use();
    glm::vec2 scale = glm::vec2(SCR_HEIGHT, SCR_WIDTH) / (float) SCR_WIDTH;
    ResourceManager::GetShader("bhshader").SetVector2f("scale", scale);
    ResourceManager::GetShader("bhshader").SetFloat("vertical_fov", VERTICAL_FOV);
    ResourceManager::GetShader("bhshader").SetFloat("aspect_ratio", (float) SCR_WIDTH / SCR_HEIGHT);
    ResourceManager::GetShader("bhshader").SetFloat("observer_distance", OBSERVER_DIST);

    // load background texture
    ResourceManager::LoadTexture("textures/eso0932a.png", false, "background");

    // Load skybox
    ResourceManager::LoadCubeMap({
        "textures/eso0932a_skybox/right.png",
        "textures/eso0932a_skybox/left.png",
        "textures/eso0932a_skybox/top.png",
        "textures/eso0932a_skybox/bottom.png",
        "textures/eso0932a_skybox/front.png",
        "textures/eso0932a_skybox/back.png"
    }, true, "skybox");

    unsigned int VAO, VBO, EBO, CBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);
    glGenBuffers(1, &CBO);

    // 1. bind Vertex Array Object
    glBindVertexArray(VAO);
    // 2. copy our vertices array in a vertex buffer for OpenGL to use
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * vertices.size(), &vertices[0], GL_STATIC_DRAW);
    // 3. copy our index array in an element buffer for OpenGL to use. The VBO also saves this EBO
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(unsigned short) * indices.size(), &indices[0], GL_STATIC_DRAW);
    // 4. then set the vertex attributes pointers
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void *) 0);
    glEnableVertexAttribArray(0);

    // Color data in buffer
    glBindBuffer(GL_ARRAY_BUFFER, CBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * colors.size(), &colors[0], GL_STATIC_DRAW);  // GL_DYNAMIC_DRAW
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *) 0);
    glEnableVertexAttribArray(1);

//    // position attribute
//    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *) 0);
//    glEnableVertexAttribArray(0);
//    // color attribute
//    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void *) (3 * sizeof(float)));
//    glEnableVertexAttribArray(1);

    // You can unbind the VAO afterwards so other VAO calls won't accidentally modify this VAO, but this rarely happens. Modifying other
    // VAOs requires a call to glBindVertexArray anyways so we generally don't unbind VAOs (nor VBOs) when it's not directly necessary.
    // glBindVertexArray(0);

    // Enable blending
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // Wire frame mode
    // glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    // render loop
    while (!glfwWindowShouldClose(window)) {
        // input
        // -----
        processInput(window);

        // render
        // ------
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // render the triangle - no need to rebind since we are only using one
        // ourShader.use();

        glActiveTexture(GL_TEXTURE0);
        // ResourceManager::GetTexture("background").Bind();
        ResourceManager::GetCubeMap("skybox").Bind();

        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_SHORT, nullptr);

        glBindVertexArray(0);
        // glfw: swap buffers and poll IO events (keys pressed/released, mouse moved etc.)
        // -------------------------------------------------------------------------------
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // glfw: terminate, clearing all previously allocated GLFW resources.
    // ------------------------------------------------------------------
    glfwTerminate();
    return 0;
}

// process all input: query GLFW whether relevant keys are pressed/released this frame and react accordingly
// ---------------------------------------------------------------------------------------------------------
void processInput(GLFWwindow *window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

// glfw: whenever the window size changed (by OS or user resize) this callback function executes
// ---------------------------------------------------------------------------------------------
void framebuffer_size_callback(GLFWwindow *window, int width, int height) {
    // make sure the viewport matches the new window dimensions; note that width and
    // height will be significantly larger than specified on retina displays.
    glViewport(0, 0, width, height);
}
