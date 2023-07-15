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
#include "camera.h"
#include "utils.h"

void framebuffer_size_callback(GLFWwindow *window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow *window);

// constexpr float PI = 3.141592653589793;

// settings
constexpr unsigned int SCR_WIDTH = 900;
constexpr unsigned int SCR_HEIGHT = 600;
constexpr float VERTICAL_FOV = 0.5f * PI;
constexpr float OBSERVER_DIST = 40.0f;
constexpr float DISK_INNER = 3;
constexpr float DISK_OUTER = 13;
constexpr float DISK_DELTA = PI / 2 - 0.08;

// camera
Camera camera(glm::vec3(0.0f, 5.0f, -OBSERVER_DIST), glm::vec3(0.0f, 1.0f, 0.0f), 90.0);
float lastX = (float)SCR_WIDTH / 2.0;
float lastY = (float)SCR_HEIGHT / 2.0;
bool firstMouse = true;

// timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;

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

std::pair<float, float> intersection_angle(float gamma, float delta) {
    gamma -= PI / 2;
    float sg = std::sinf(gamma);
    float sd = std::sinf(delta);
    float norm = std::sqrtf(1.0f - std::powf(sg * sd, 2));
    float phi = std::acosf(- std::cosf(gamma) * sd / norm);
    float theta = std::acosf(sg * std::cosf(delta) / norm);
    theta = gamma < PI / 2 ? 2 * PI - theta : theta;
    return std::make_pair(phi, theta);
}

int trace(float& phi, const float u0, const float b, const float h2 = 0.005, const float phi_max = 4*PI,
          float int_phi = 0, float disk_min = DISK_INNER, float disk_max = DISK_OUTER) {
    if (b == 0) return -1;  // direct impact
    float u = u0;
    float v = 1/b;
    float disk_u_max = 1 / disk_min;
    float disk_u_min = 1 / disk_max;
    int_phi -= PI;
    while (phi < phi_max) {
        float u0 = u;
        RK4(u, v, spherical_acc, h2);
        phi += 2 * h2;

        while (phi - int_phi >= PI) int_phi += PI;
        if ((int_phi <= phi) && (phi < int_phi + 2 * h2)) {
            if ((disk_u_min <= u) && (u <= disk_u_max)) return 3;  // intersected disk
            // if ((u0 < disk_u_min) && (u > disk_u_max)) return 3;
            // if ((u < disk_u_min) && (u0 > disk_u_max)) return 3;
        }
        if (u > 1) return 1;  // reached event horizon
        if (u < 0) return 2;  // reached infinity
    }
    return 0;  // reached integration limit
}

int main() {
    /*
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
    */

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
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    // tell GLFW to capture our mouse
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // glad: load all OpenGL function pointers
    // ---------------------------------------
    if (!gladLoadGLLoader((GLADloadproc) glfwGetProcAddress)) {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // configure global opengl state
    // -----------------------------
    glEnable(GL_DEPTH_TEST);

    // build and compile shaders
    ResourceManager::LoadShader("shaders/bhshader.vert", "shaders/bhshader.frag", nullptr, "bhshader");
    ResourceManager::GetShader("bhshader").Use();
    glm::vec2 scale = glm::vec2(SCR_HEIGHT, SCR_WIDTH) / (float) SCR_WIDTH;
    ResourceManager::GetShader("bhshader").SetVector2f("scale", scale);
    ResourceManager::GetShader("bhshader").SetFloat("vertical_fov", VERTICAL_FOV);
    ResourceManager::GetShader("bhshader").SetFloat("aspect_ratio", (float) SCR_WIDTH / SCR_HEIGHT);
    ResourceManager::GetShader("bhshader").SetFloat("observer_distance", OBSERVER_DIST);

    ResourceManager::LoadShader("shaders/eventhorizon.vert", "shaders/eventhorizon.frag", nullptr, "eventhorizon");
    ResourceManager::GetShader("eventhorizon").Use();
    ResourceManager::GetShader("eventhorizon").SetInteger("texture1", 0);

    ResourceManager::LoadShader("shaders/skybox.vert", "shaders/skybox.frag", nullptr, "skybox");
    ResourceManager::GetShader("skybox").Use();
    ResourceManager::GetShader("skybox").SetInteger("skybox", 0);

    // Load textures
    ResourceManager::LoadTexture("textures/eso0932a.png", false, "background");
    ResourceManager::LoadTexture("textures/container.jpg", false, "container");

    // Load skybox
    ResourceManager::LoadCubeMap({
                                         "textures/eso0932a_skybox/right.png",
                                         "textures/eso0932a_skybox/left.png",
                                         "textures/eso0932a_skybox/top.png",
                                         "textures/eso0932a_skybox/bottom.png",
                                         "textures/eso0932a_skybox/front.png",
                                         "textures/eso0932a_skybox/back.png"
                                 }, true, "skybox");

    /*
    std::vector<float> vertices;
    std::vector<unsigned short> indices;
    // n*r_step should be ~2pi, e.g. n=64, r_step=0.1
    make_radial_mesh_area(vertices, indices, 6, 1.0, 90.0f, 1.0f, (PI / 2 / 360));
    // make_radial_mesh_radius(vertices, indices, 64, 1.0f, 10.0f, 0.1f, std::asinf(1 / OBSERVER_DIST));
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
        auto [int_phi, _] = intersection_angle(vertices[i * 2 + 1], DISK_DELTA);
        int s = trace(phi, 0, b, 0.01, 4 * PI, int_phi);
        colors[i * 3] = phi;
        if (s == 3) {  // reached disk
            colors[i * 3 + 2] = 2;
        } else if (s == 1 || s == -1) {  // reached event horizon
            colors[i * 3 + 2] = 1;
        }
        // colors[i * 3] = vertices[i * 2] - 2 / b;

        colors[i * 3 + 1] = vertices[i * 2 + 1];  // gamma is still the same
    }

    // VAO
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
    */

    // set up vertex data (and buffer(s)) and configure vertex attributes
    // ------------------------------------------------------------------
    float squareVertices[] = {
        // positions
        -1.0f, -1.0f,
         1.0f, -1.0f,
         1.0f,  1.0f,
         1.0f,  1.0f,
        -1.0f,  1.0,
        -1.0f, -1.0f,
    };
    float skyboxVertices[] = {
        // positions
        -1.0f,  1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,
        -1.0f, -1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f,  1.0f,
        -1.0f, -1.0f,  1.0f,

         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,
        -1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f, -1.0f,  1.0f,
        -1.0f, -1.0f,  1.0f,

        -1.0f,  1.0f, -1.0f,
         1.0f,  1.0f, -1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
        -1.0f,  1.0f,  1.0f,
        -1.0f,  1.0f, -1.0f,

        -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f,  1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f,  1.0f,
         1.0f, -1.0f,  1.0f
    };

    // eventhorizon VAO
    unsigned int eventhorizonVAO, eventhorizonVBO;
    glGenVertexArrays(1, &eventhorizonVAO);
    glGenBuffers(1, &eventhorizonVBO);
    glBindVertexArray(eventhorizonVAO);
    glBindBuffer(GL_ARRAY_BUFFER, eventhorizonVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(squareVertices), &squareVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    // skybox VAO
    unsigned int skyboxVAO, skyboxVBO;
    glGenVertexArrays(1, &skyboxVAO);
    glGenBuffers(1, &skyboxVBO);
    glBindVertexArray(skyboxVAO);
    glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), &skyboxVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);

    // Enable blending
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // Wire frame mode
    // glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    // render loop
    while (!glfwWindowShouldClose(window)) {
        // per-frame time logic
        // --------------------
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // input
        // -----
        processInput(window);

        // render
        // ------
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // render the triangle - no need to rebind since we are only using one
        // ourShader.use();

        /*
        glActiveTexture(GL_TEXTURE0);
        // ResourceManager::GetTexture("background").Bind();
        ResourceManager::GetCubeMap("skybox").Bind();

        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_SHORT, nullptr);

        glBindVertexArray(0);
         */

        // draw scene components without transparency
        glm::mat4 view = camera.GetViewMatrix();
        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);

        // draw skybox (note: fragment culling plays poorly with transparency)
        glDepthFunc(GL_LEQUAL);  // change depth function so depth test passes when values are equal to depth buffer's content
        ResourceManager::GetShader("skybox").Use();
        ResourceManager::GetShader("skybox").SetMatrix4("view", glm::mat4(glm::mat3(view)));  // remove translation from the view matrix
        ResourceManager::GetShader("skybox").SetMatrix4("projection", projection);
        ResourceManager::GetShader("skybox").SetFloat("fov", VERTICAL_FOV);
        ResourceManager::GetShader("skybox").SetVector2f("scrSize", SCR_WIDTH, SCR_HEIGHT);
        ResourceManager::GetShader("skybox").SetVector3f("cameraPos", camera.Position);
        // skybox cube
        glBindVertexArray(skyboxVAO);
        glActiveTexture(GL_TEXTURE0);
        ResourceManager::GetCubeMap("skybox").Bind();
        glDrawArrays(GL_TRIANGLES, 0, 36);
        glBindVertexArray(0);
        glDepthFunc(GL_LESS); // set depth function back to default

        // draw scene components with transparency

        // event horizon
//        ResourceManager::GetShader("eventhorizon").Use();
//        ResourceManager::GetShader("eventhorizon").SetMatrix4("view", view);
//        ResourceManager::GetShader("eventhorizon").SetMatrix4("projection", projection);
//        ResourceManager::GetShader("eventhorizon").SetFloat("radius", 1.0f);
//        ResourceManager::GetShader("eventhorizon").SetVector3f("origin", 0.0f, 0.0f, 0.0f);
//        ResourceManager::GetShader("eventhorizon").SetVector3f("cameraPos", camera.Position);
//        ResourceManager::GetShader("eventhorizon").SetVector3f("cameraUp", camera.Up);
//        glBindVertexArray(eventhorizonVAO);
//        glDrawArrays(GL_TRIANGLES, 0, 6);
//        glBindVertexArray(0);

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
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.ProcessKeyboard(FORWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.ProcessKeyboard(BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.ProcessKeyboard(LEFT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.ProcessKeyboard(RIGHT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
        camera.ProcessKeyboard(UPWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
        camera.ProcessKeyboard(DOWNWARD, deltaTime);
}

// glfw: whenever the window size changed (by OS or user resize) this callback function executes
// ---------------------------------------------------------------------------------------------
void framebuffer_size_callback(GLFWwindow *window, int width, int height) {
    // make sure the viewport matches the new window dimensions; note that width and
    // height will be significantly larger than specified on retina displays.
    glViewport(0, 0, width, height);
}

// glfw: whenever the mouse moves, this callback is called
// -------------------------------------------------------
void mouse_callback(GLFWwindow *window, double xposIn, double yposIn) {
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);
    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // reversed since y-coordinates go from bottom to top

    lastX = xpos;
    lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
}

// glfw: whenever the mouse scroll wheel scrolls, this callback is called
// ----------------------------------------------------------------------
void scroll_callback(GLFWwindow *window, double xoffset, double yoffset) {
    camera.ProcessMouseScroll(static_cast<float>(yoffset));
}
