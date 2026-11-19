#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>  // Basic include for GLM
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <SOIL2/SOIL2.h>  // For SOIL2
#include <iostream>
#include <string>
#include <fstream>
#include <stack> // For std::stack
#include <cstdlib>
#include <ctime>
#include "object_light.hpp"

Object shrimp;
Object cauldron;
Object hat;
Object wand;
Object bubble1;
Object bubble2;
Object bubble3;
Object bubble4;
Object magic;
Object ground;

int windowWidth = 800;
int windowHeight = 600;
float aspect = (float)windowWidth / (float)windowHeight;

float yaw = -90.f;
float pitch = 0.0f;

float lastX = windowWidth / 2.0f;
float lastY = windowHeight / 2.0f;

bool firstMouse = true;
const float mouseSensitivity = 0.1f;

bool mouseLookEnabled = false;

bool paused = false;
double pauseStartTime = 0.0f;
double totalPausedTime = 0.0f;

glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 3.0f);
glm::vec3 cameraDirection = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);

float deltaTime = 0.0f;
float lastFrame = 0.0f;

glm::mat4 proj;

// UBO IDs
GLuint cameraUBO = 0;
GLuint lightUBO = 0;

const int NUM_LIGHTS = 2;

// Light colors
glm::vec3 lightColor1 = glm::vec3(0.31f, 1.0f, 0.31f); // Green-ish
glm::vec3 lightColor2 = glm::vec3(0.875f, 0.0f, 1.0f); // Purple-ish

// Shrimp dance
bool isShrimpRising = false;
float shrimpYMin = 2.25f;
float shrimpYPos = shrimpYMin;
float shrimpYSpeed = 30.0f;

// For matrix stack
float bubbleOffsetX = 0.0f;
float bubbleOffsetZ = 0.0f;

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    // Avoid a divide-by-zero error if the window is minimized
    if (height == 0) {
        return;
    }

    // Update all our window size globals
    windowWidth = width;
    windowHeight = height;
    aspect = (float)width / (float)height;

    // Tell OpenGL the new dimensions
    glViewport(0, 0, width, height);

    //Calculate our new projection matrix
    proj = glm::perspective(
        glm::radians(45.0f),              // FOV
        aspect,                           // aspect ratio (hard-coded for now)
        0.1f,                             // near plane
        100.0f                            // far plane
    );
}

void togglePause() {
    if (!paused) {
        paused = true;
        std::cout << "PAUSED" << std::endl;
		pauseStartTime = glfwGetTime();
    }
    else {
        paused = false;
        std::cout << "UNPAUSED" << std::endl;
		totalPausedTime += glfwGetTime() - pauseStartTime;
    }
}

void randomizeLighting() {
    lightColor1 = glm::vec3(
        static_cast<float>(rand()) / (static_cast<float>(RAND_MAX) / (1.0f - 0.0f)),
        static_cast<float>(rand()) / (static_cast<float>(RAND_MAX) / (1.0f - 0.0f)),
        static_cast<float>(rand()) / (static_cast<float>(RAND_MAX) / (1.0f - 0.0f))
    );

    // Flip values for second light color
    lightColor2 = glm::vec3(
        1.0f - lightColor1[0],
        1.0f - lightColor1[1],
        1.0f - lightColor1[2]
    );
}

void updateCameraDirection()
{
    cameraDirection.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraDirection.y = sin(glm::radians(pitch));
    cameraDirection.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraDirection = glm::normalize(cameraDirection);
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS) {
        if (key == GLFW_KEY_P) {
            togglePause();
        }
        if (key == GLFW_KEY_M) {
            mouseLookEnabled = !mouseLookEnabled;

            if (mouseLookEnabled) {
                std::cout << "Mouse-look: ENABLED" << std::endl;
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
                firstMouse = true;   // prevent jump when re-enabling
            }
            else {
				std::cout << "Mouse-look: DISABLED" << std::endl;
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            }
        }
        if (key == GLFW_KEY_L) {
            randomizeLighting();
        }
        if (key == GLFW_KEY_SPACE) {
            isShrimpRising = true;
        }
    }
    else if (action == GLFW_RELEASE) {
        if (key == GLFW_KEY_SPACE) {
            isShrimpRising = false;
        }
    }
}

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
	if (!mouseLookEnabled) {
        return;
    }
    
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;   // reversed
    lastX = xpos;
    lastY = ypos;

    xoffset *= mouseSensitivity;
    yoffset *= mouseSensitivity;

    yaw += xoffset;
    pitch += yoffset;

    // Constrain pitch
    if (pitch > 89.0f)  pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;

    updateCameraDirection();
}

void processInput(GLFWwindow* window)
{
    const float cameraSpeed = 10.0f * deltaTime;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        cameraPos += cameraSpeed * cameraDirection;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        cameraPos -= cameraSpeed * cameraDirection;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cameraPos -= glm::normalize(glm::cross(cameraDirection, cameraUp)) * cameraSpeed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cameraPos += glm::normalize(glm::cross(cameraDirection, cameraUp)) * cameraSpeed;

    // Move camera up or down (uses world up not camera up)
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
        cameraPos += cameraSpeed * cameraUp;
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
        cameraPos -= cameraSpeed * cameraUp;
}

void updateCameraUBO(GLuint cameraUBO, const glm::mat4& view, const glm::mat4& projection)
{
    glBindBuffer(GL_UNIFORM_BUFFER, cameraUBO); // Which buffer to modify

    // Fill view
    glBufferSubData(GL_UNIFORM_BUFFER,
        0,
        sizeof(glm::mat4),
        glm::value_ptr(view));

    // Fill projection
    glBufferSubData(GL_UNIFORM_BUFFER,
        sizeof(glm::mat4),
        sizeof(glm::mat4),
        glm::value_ptr(projection));
    glBindBuffer(GL_UNIFORM_BUFFER, 0); // Unbind buffer
}

void updateLightUBO(GLuint lightUBO, Light* lights[], const glm::mat4& view)
{
    glBindBuffer(GL_UNIFORM_BUFFER, lightUBO);

    // Send all lights into the buffer
    for (int i = 0; i < NUM_LIGHTS; i++) {
        LightUBO data;
        data.lightPosition = glm::vec3(view * glm::vec4(lights[i]->position, 1.0f));
        data.lightAmbient = lights[i]->ambient;
        data.lightDiffuse = lights[i]->diffuse;
        data.lightSpecular = lights[i]->specular;
        data.lightAttenuation = lights[i]->attenuation;
        data.lightColor = lights[i]->color;
        glBufferSubData(GL_UNIFORM_BUFFER, sizeof(LightUBO) * i, sizeof(LightUBO), &data);
    }

    glBindBuffer(GL_UNIFORM_BUFFER, 0);
}

void init_object(
    Object &target,
    std::string shaderFileName,
    std::string objFileName,
    std::string textureFileNameExt)
{
    if (!target.init(shaderFileName + ".vert", shaderFileName + ".frag", objFileName + ".obj")) {
        std::cerr << "Failed to load " + objFileName + ".obj" << std::endl;
    }
    if (!target.loadTexture(textureFileNameExt)) {
        std::cerr << "Failed to load " + textureFileNameExt << std::endl;
    }
}

void init(GLFWwindow* window)
{
    // Shrimp model and texture via https://skfb.ly/oKoOB
    init_object(shrimp, "phon_blinn", "shrimp", "shrimp.jpg");
    shrimp.setShininess(8.0f);

    // Cauldron model and texture via https://skfb.ly/opIpQ
    init_object(cauldron, "phon_blinn", "cauldron", "cauldron.png");

    // Hat model and texture via https://skfb.ly/prTxL
    init_object(hat, "phon_blinn", "hat", "hat.png");
    hat.setShininess(8.0f);

    // Wand model and texture via https://skfb.ly/6yNsv
    init_object(wand, "phon_blinn", "wand", "wand.png");
    wand.setShininess(8.0f);

    // Sphere via course materials
    // Bubble texture via https://unsplash.com/photos/purple-and-blue-abstract-painting-ZLnbclqnwIE
    init_object(bubble1, "trippy", "sphere", "bubble.jpg");
    bubble1.setShininess(8.0f);

    // Spheres via course materials
    init_object(bubble2, "phon_blinn", "sphere", "green.png");
    bubble2.setShininess(8.0f);
    init_object(bubble3, "phon_blinn", "sphere", "green.png");
    bubble3.setShininess(8.0f);
    init_object(bubble4, "phon_blinn", "sphere", "green.png");
    bubble4.setShininess(8.0f);
    init_object(magic, "phon_blinn", "sphere", "green.png");
    magic.setShininess(8.0f);

    // Stone texture via https://opengameart.org/content/handpainted-stone-floor-texture
    // This should be tiled
    init_object(ground, "phon_blinn", "plane", "stone.png");
    ground.setShininess(8.0f);

    proj = glm::perspective(
        glm::radians(45.0f),              // FOV
        aspect,                  // aspect ratio (hard-coded for now)
        0.1f,                             // near plane
        100.0f                            // far plane
    );
	glEnable(GL_DEPTH_TEST);
}

void display(GLFWwindow* window, double currentTime) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    float zDist = -25.0f;

    // Define light source(s)
    Light light;
    light.position = glm::vec3(10.0f, 25.0f, zDist - 10.0f);
    light.ambient = glm::vec3(0.25f);
    light.diffuse = glm::vec3(1.0f);
    light.specular = glm::vec3(1.0f);
    light.attenuation = glm::vec3(1.0f, 0.015f, 0.0005f);
    light.color = lightColor1;

    Light light2;
    light2.position = glm::vec3(-10.0f, 25.0f, zDist + 10.0f);
    light2.ambient = glm::vec3(0.25f);
    light2.diffuse = glm::vec3(1.0f);
    light2.specular = glm::vec3(1.0f);
    light2.attenuation = glm::vec3(1.0f, 0.015f, 0.0005f);
    light2.color = lightColor2;

    Light* lights[] = {&light, &light2}; // Pointers so no copying

    glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraDirection, cameraUp);
    updateCameraUBO(cameraUBO, view, proj);
    updateLightUBO(lightUBO, lights, view);

    ground.resetTransform();
    ground.setPosition(glm::vec3(0.0f, 0.0f, zDist));
    ground.scale(glm::vec3(25.0f));
    ground.draw(currentTime);

    float shrimpSpin = currentTime * 50.0f;
    float bubbleSpin = currentTime * 25.0f;
    float bubbleOrbit = currentTime * 100.0f;
    float bubbleSpeed = 2.0f;
    float bubbleMaxHeight = 15.0f;
    float magicSpeed = 3.0f;
    float magicMaxOffset = 4.0f;

    // Set up Matrix Stack
    std::stack<glm::mat4> modelStack;
    modelStack.push(glm::mat4(1.0f)); // Start with identity matrix

    // Move the hierarchy root to starting position
    modelStack.top() = glm::translate(modelStack.top(), glm::vec3(0.0f, 0.0f, zDist));

    // Level 1
    modelStack.push(modelStack.top());
    {
        cauldron.resetTransform();
        cauldron.scale(glm::vec3(0.1f));
        cauldron.draw(modelStack.top(), currentTime);

        // Level 2A
        modelStack.push(modelStack.top());
        {
            if (isShrimpRising)
                shrimpYPos += shrimpYSpeed * deltaTime;
            else if (!isShrimpRising && shrimpYPos > shrimpYMin)
                shrimpYPos -= shrimpYSpeed * deltaTime;

            modelStack.top() = glm::rotate(modelStack.top(), glm::radians(shrimpSpin), glm::vec3(0.0f, 1.0f, 0.0f));
            modelStack.top() = glm::translate(modelStack.top(), glm::vec3(15.0f, shrimpYPos, 0.0f));

            shrimp.resetTransform();
            shrimp.scale(glm::vec3(2.0f));
            shrimp.rotate(shrimpSpin, glm::vec3(0.0f, 1.0f, 0.0f));
            shrimp.draw(modelStack.top(), currentTime);

            // Level 3A
            modelStack.push(modelStack.top());
            {
                modelStack.top() = glm::rotate(modelStack.top(), glm::radians(shrimpSpin), glm::vec3(0.0f, 1.0f, 0.0f));
                modelStack.top() = glm::rotate(modelStack.top(), glm::radians(30.0f), glm::vec3(1.0f, 0.0f, 0.0f));
                modelStack.top() = glm::translate(modelStack.top(), glm::vec3(0.0f, -4.0f, 0.0f));

                hat.resetTransform();
                hat.setPosition(glm::vec3(0.0f, 2.0f + (0.5 * sin(currentTime * 5.0f * glm::pi<float>())), 0.0f));
                hat.draw(modelStack.top(), currentTime);
            } modelStack.pop();

            // Level 3A
            modelStack.push(modelStack.top());
            {
                modelStack.top() = glm::rotate(modelStack.top(), glm::radians(shrimpSpin), glm::vec3(0.0f, 1.0f, 0.0f));
                modelStack.top() = glm::rotate(modelStack.top(), glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
                modelStack.top() = glm::translate(modelStack.top(), glm::vec3(-3.0f, 0.0f, -1.0f));

                wand.resetTransform();
                wand.scale(glm::vec3(0.2f));
                wand.draw(modelStack.top(), currentTime);

                // Level 4A
                modelStack.push(modelStack.top());
                {
                    float cycleDuration = magicMaxOffset / magicSpeed;                      // Cycle duration in seconds
                    float cycleProgress = fmod(currentTime, cycleDuration) / cycleDuration; // Elapsed time in cycle divided by the duration = percent of way through cycle
                    float magicOffset = -(cycleProgress * magicMaxOffset) - 4.5f;           // Start at -4.5f and move further away from that point, resetting when cycle finishes
                    float magicScale = 0.5f * (1.0f - cycleProgress);                       // Start at 0.5f and shrink to nothing, resetting when cycle finishes

                    modelStack.top() = glm::translate(modelStack.top(), glm::vec3(magicOffset, 0.0f, 0.0f));

                    magic.resetTransform();
                    magic.scale(glm::vec3(magicScale));
                    magic.draw(modelStack.top(), currentTime);
                } modelStack.pop();
            } modelStack.pop();
        } modelStack.pop();

        // Level 2B
        modelStack.push(modelStack.top());
        {
            float cycleDuration = bubbleMaxHeight / bubbleSpeed;                    // Cycle duration in seconds
            float cycleProgress = fmod(currentTime, cycleDuration) / cycleDuration; // Elapsed time in cycle divided by the duration = percent of way through cycle
            float bubbleHeight = (cycleProgress * bubbleMaxHeight) + 2.0f;          // Start at 2.0f and move up, resetting when cycle finishes
            float bubbleScale = 1.5f * (1.0f - cycleProgress);                      // Start at 1.5f and shrink to nothing, resetting when cycle finishes

            modelStack.top() = glm::translate(modelStack.top(), glm::vec3(0.0f, bubbleHeight, 0.0f));

            bubble1.resetTransform();
            bubble1.scale(glm::vec3(bubbleScale));
            bubble1.draw(modelStack.top(), currentTime);

            // Level 3B
            modelStack.push(modelStack.top());
            {
                float bubbleScale = 0.5f * (1.0f - cycleProgress); // Start at 0.5f and shrink to nothing, resetting when cycle finishes

                modelStack.top() = glm::rotate(modelStack.top(), glm::radians(bubbleOrbit), glm::vec3(1.0f, 1.0f, 1.0f));
                modelStack.top() = glm::translate(modelStack.top(), glm::vec3(2.0f, 0.0f, 0.0f));

                bubble2.resetTransform();
                bubble2.scale(glm::vec3(bubbleScale));
                bubble2.draw(modelStack.top(), currentTime);
            } modelStack.pop();

            // Level 3B
            modelStack.push(modelStack.top());
            {
                float bubbleScale = 0.75f * (1.0f - cycleProgress); // Start at 0.75f and shrink to nothing, resetting when cycle finishes

                modelStack.top() = glm::rotate(modelStack.top(), glm::radians(bubbleOrbit * 3.0f), glm::vec3(-1.0f, -1.0f, -1.0f));
                modelStack.top() = glm::translate(modelStack.top(), glm::vec3(2.5f, 0.0f, 0.0f));

                bubble4.resetTransform();
                bubble4.scale(glm::vec3(bubbleScale));
                bubble4.draw(modelStack.top(), currentTime);
            } modelStack.pop();
        } modelStack.pop();

        // Level 2C
        modelStack.push(modelStack.top());
        {
            float cycleDuration = bubbleMaxHeight / (bubbleSpeed + 2.0f);           // Cycle duration in seconds. Extra 2.0f so it moves faster than the 2B bubble.
            float cycleProgress = fmod(currentTime, cycleDuration) / cycleDuration; // Elapsed time in cycle divided by the duration = percent of way through cycle
            float bubbleHeight = (cycleProgress * bubbleMaxHeight) + 2.0f;          // Start at 2.0f and move up, resetting when cycle finishes
            float bubbleScale = 0.5f * (1.0f - cycleProgress);                      // Start at 0.5f and shrink to nothing, resetting when cycle finishes

            // Apply a random offset to this bubble each cycle inside the cauldron.
            // Check if <= 2.01f instead of == 2.0f in case of floating point math weirdness.
            // Yes this fires multiple times, but  .
            if (cycleProgress <= 0.01f) {
                bubbleOffsetX = -2.0f + static_cast<float>(rand()) / (static_cast<float>(RAND_MAX) / (2.0f - (-2.0f)));
                bubbleOffsetZ = -2.0f + static_cast<float>(rand()) / (static_cast<float>(RAND_MAX) / (2.0f - (-2.0f)));
            }

            modelStack.top() = glm::translate(modelStack.top(), glm::vec3(bubbleOffsetX, bubbleHeight, bubbleOffsetZ));

            bubble3.resetTransform();
            bubble3.scale(glm::vec3(bubbleScale));
            bubble3.draw(modelStack.top(), currentTime);

        } modelStack.pop();
    } modelStack.pop();
    modelStack.pop();
}

void createUBOs()
{
    // Camera UBO
    glGenBuffers(1, &cameraUBO);
    glBindBuffer(GL_UNIFORM_BUFFER, cameraUBO);
    glBufferData(GL_UNIFORM_BUFFER,
        2 * sizeof(glm::mat4),
        nullptr, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER,
        CAMERA_BINDING_POINT,
        cameraUBO);

    // Light UBO
    glGenBuffers(1, &lightUBO);
    glBindBuffer(GL_UNIFORM_BUFFER, lightUBO);
    glBufferData(GL_UNIFORM_BUFFER,
        NUM_LIGHTS * sizeof(LightUBO), // Handle multiple light sources
        nullptr, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER,
        LIGHT_BINDING_POINT,
        lightUBO);

    glBindBuffer(GL_UNIFORM_BUFFER, 0);  // Unbind buffers
}

int main() {
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); //Needed for MacOS
    GLFWwindow* window = glfwCreateWindow(windowWidth, windowHeight, "Final Project", NULL, NULL);
    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        return -1;
    }

    glfwMakeContextCurrent(window);

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetKeyCallback(window, key_callback);
    glfwSetCursorPosCallback(window, mouse_callback);

    glewExperimental = GL_TRUE;  // Ensures all extensions are loaded including Core Profiles
    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW" << std::endl;
        return -1;
    }

    glfwSwapInterval(1);  // enables Vsync3

    init(window);
    createUBOs();
    srand(static_cast<unsigned>(time(0))); // Seed random values

    double animationTime = 0.0f;
    while (!glfwWindowShouldClose(window)) {
		if (!paused) {
            animationTime = glfwGetTime() - totalPausedTime;
        }
		float currentFrame = static_cast<float>(glfwGetTime());
		deltaTime = currentFrame - lastFrame;
		lastFrame = currentFrame;
        processInput(window);
        display(window, animationTime);
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    shrimp.cleanup();
    cauldron.cleanup();
    hat.cleanup();
    wand.cleanup();
    bubble1.cleanup();
    bubble2.cleanup();
    bubble3.cleanup();
    bubble4.cleanup();
    magic.cleanup();
    ground.cleanup();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
