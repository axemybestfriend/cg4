// cg4_updated_v2.cpp
// Adds sunShadowsEnabled uniform and sets it correctly every frame after stadiumShader.use().
// Keys: N = day/night, L = toggle floodlights

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <array>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>

#include "camera.h"
#include "shader.h"
#include "stb_image.h"
#include "Model.h"

const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 800;

Camera camera;
float lastX = SCR_WIDTH * 0.5f;
float lastY = SCR_HEIGHT * 0.5f;
bool firstMouse = true;

float deltaTime = 0.0f;
float lastFrame = 0.0f;

float fieldLength = 100.0f;
float fieldWidth = 60.0f;
float gap = 10.0f;

bool isNight = false;
bool spotLightsEnabled = true;

void framebuffer_size_callback(GLFWwindow*, int w, int h) { glViewport(0, 0, w, h); }

void mouse_callback(GLFWwindow*, double xpos, double ypos)
{
    if (firstMouse) { lastX = (float)xpos; lastY = (float)ypos; firstMouse = false; }
    float xoffset = (float)xpos - lastX;
    float yoffset = lastY - (float)ypos;
    lastX = (float)xpos; lastY = (float)ypos;
    camera.ProcessMouseMovement(xoffset, yoffset);
}
void scroll_callback(GLFWwindow*, double, double yoffset) { camera.ProcessMouseScroll((float)yoffset); }

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camera.ProcessKeyboard(0, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camera.ProcessKeyboard(1, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camera.ProcessKeyboard(2, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camera.ProcessKeyboard(3, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) camera.ProcessKeyboard(4, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) camera.ProcessKeyboard(5, deltaTime);

    static bool nPressed = false;
    if (glfwGetKey(window, GLFW_KEY_N) == GLFW_PRESS && !nPressed) { isNight = !isNight; nPressed = true; }
    if (glfwGetKey(window, GLFW_KEY_N) == GLFW_RELEASE) nPressed = false;

    static bool lPressed = false;
    if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS && !lPressed) { spotLightsEnabled = !spotLightsEnabled; lPressed = true; }
    if (glfwGetKey(window, GLFW_KEY_L) == GLFW_RELEASE) lPressed = false;
}

unsigned int LoadTexture(const char* path)
{
    unsigned int tex; glGenTextures(1, &tex);
    int w, h, ch;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path, &w, &h, &ch, 0);
    if (!data) { std::cout << "Failed texture: " << path << "\n"; return 0; }

    GLenum format = (ch == 3) ? GL_RGB : GL_RGBA;
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(data);
    return tex;
}

static glm::mat4 BuildGroundFix(const Model& m)
{
    glm::vec3 center = m.getCenter();
    glm::vec3 bmin = m.aabbMin;

    glm::mat4 Tcenter = glm::translate(glm::mat4(1.0f), -center);
    float minY_after_center = (bmin.y - center.y);
    glm::mat4 Tlift = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -minY_after_center, 0.0f));

    return Tlift * Tcenter;
}

static glm::mat4 MakeLookAtRotation(const glm::vec3& from, const glm::vec3& to, const glm::vec3& worldUp = glm::vec3(0, 1, 0))
{
    glm::vec3 f = glm::normalize(to - from);          // forward (куда смотрим)
    glm::vec3 r = glm::normalize(glm::cross(worldUp, f)); // right
    glm::vec3 u = glm::cross(f, r);                   // corrected up

    glm::mat4 R(1.0f);
    // Важно: в GLM колонки — это базисные векторы
    R[0] = glm::vec4(r, 0.0f);
    R[1] = glm::vec4(u, 0.0f);
    R[2] = glm::vec4(f, 0.0f);
    return R;
}


int main()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Stadium", nullptr, nullptr);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return -1;

    glEnable(GL_DEPTH_TEST);

    Shader stadiumShader("C:/Users/Олег/source/repos/cg4/stadium.vert",
        "C:/Users/Олег/source/repos/cg4/stadium.frag");
    Shader shadowShader("C:/Users/Олег/source/repos/cg4/shadow.vert",
        "C:/Users/Олег/source/repos/cg4/shadow.frag");

    Model tribune("C:/data/stands/tribune.glb");
    if (!tribune.loaded) { std::cout << "Tribune not loaded\n"; return -1; }

    Model goal("C:/data/stands/football_goal.glb");
    if (!goal.loaded) { std::cout << "Goal not loaded\n"; return -1; }

    Model lightModel("C:/data/stands/low_poly_reflector.glb");

    glm::mat4 tribFix = BuildGroundFix(tribune);
    glm::mat4 goalFix = BuildGroundFix(goal);
    glm::mat4 lightFix = lightModel.loaded ? BuildGroundFix(lightModel) : glm::mat4(1.0f);

    glm::mat4 lightAxisFix = glm::rotate(glm::mat4(1.0f), -glm::half_pi<float>(), glm::vec3(0, 1, 0));


    glm::mat4 rot90Y = glm::rotate(glm::mat4(1.0f), glm::half_pi<float>(), glm::vec3(0, 1, 0));
    tribFix = rot90Y * tribFix;
    goalFix = rot90Y * goalFix;
    lightFix = rot90Y * lightFix;

    glm::vec3 tribSize = tribune.getSize();
    glm::vec3 goalSize = goal.getSize();
    float tribDepth = tribSize.z;
    float goalDepth = goalSize.z;

    unsigned int grassTex = LoadTexture("C:/Users/Олег/source/repos/cg4/grass.png");
    unsigned int asphaltTex = LoadTexture("C:/Users/Олег/source/repos/cg4/beton.jpg");
    unsigned int trackTex = LoadTexture("C:/Users/Олег/source/repos/cg4/track.jpg");

    float groundX = 320.f;
    float groundZ = 260.f;

    float planeVertices[] = {
        -groundX, 0.f, -groundZ,  0,1,0,   0,0,
         groundX, 0.f, -groundZ,  0,1,0,  25,0,
         groundX, 0.f,  groundZ,  0,1,0,  25,25,
        -groundX, 0.f, -groundZ,  0,1,0,   0,0,
         groundX, 0.f,  groundZ,  0,1,0,  25,25,
        -groundX, 0.f,  groundZ,  0,1,0,   0,25
    };

    unsigned int planeVAO, planeVBO;
    glGenVertexArrays(1, &planeVAO);
    glGenBuffers(1, &planeVBO);
    glBindVertexArray(planeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, planeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(planeVertices), planeVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    const unsigned int SHADOW_SIZE = 2048;
    unsigned int depthFBO; glGenFramebuffers(1, &depthFBO);
    unsigned int depthMap; glGenTextures(1, &depthMap);
    glBindTexture(GL_TEXTURE_2D, depthMap);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_SIZE, SHADOW_SIZE, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float border[] = { 1,1,1,1 }; glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);

    glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMap, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    glm::vec3 lightDir(-0.3f, -1.0f, -0.2f);
    glm::mat4 lightProjection = glm::ortho(-250.f, 250.f, -250.f, 250.f, 1.f, 400.f);
    glm::mat4 lightView = glm::lookAt(-lightDir * 120.f, glm::vec3(0), glm::vec3(0, 1, 0));
    glm::mat4 lightSpaceMatrix = lightProjection * lightView;

    glm::vec3 spotPos[4] = {
        {  70, 35,  45 }, { -70, 35,  45 }, {  70, 35, -45 }, { -70, 35, -45 }
    };

    auto BuildTribunes = [&]() {
        std::array<glm::mat4, 2> M;
        float zOff = fieldWidth * 0.5f + gap + tribDepth * 0.5f;
        M[0] = glm::translate(glm::mat4(1.0f), glm::vec3(0, 0, +zOff)) * tribFix;
        M[1] = glm::translate(glm::mat4(1.0f), glm::vec3(0, 0, -zOff))
            * glm::rotate(glm::mat4(1.0f), glm::pi<float>(), glm::vec3(0, 1, 0)) * tribFix;
        return M;
        };

    auto BuildGoals = [&]() {
        std::array<glm::mat4, 2> M;
        float xOff = fieldLength * 0.5f + goalDepth * 0.5f - 0.10f;
        M[0] = glm::translate(glm::mat4(1.0f), glm::vec3(+xOff, 0, 0))
            * glm::rotate(glm::mat4(1.0f), glm::pi<float>(), glm::vec3(0, 1, 0)) * goalFix;
        M[1] = glm::translate(glm::mat4(1.0f), glm::vec3(-xOff, 0, 0)) * goalFix;
        return M;
        };

    auto BuildLights = [&]() {
        std::array<glm::mat4, 4> M;

        glm::vec3 target(0.0f, 0.0f, 0.0f); // центр поля
        glm::mat4 lightAxisFix = glm::mat4(1.0f); 

        for (int i = 0; i < 4; i++) {
            glm::mat4 R = MakeLookAtRotation(spotPos[i], target);

            glm::vec3 basePos(spotPos[i].x, 0.0f, spotPos[i].z);

            M[i] = glm::translate(glm::mat4(1.0f), basePos)
                * R
                * lightAxisFix
                * lightFix;   
        }
        return M;
        };


    while (!glfwWindowShouldClose(window))
    {
        float current = (float)glfwGetTime();
        deltaTime = current - lastFrame;
        lastFrame = current;

        processInput(window);

        // PASS 1: SHADOW MAP (always render it)
        glViewport(0, 0, SHADOW_SIZE, SHADOW_SIZE);
        glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
        glClear(GL_DEPTH_BUFFER_BIT);

        shadowShader.use();
        stadiumShader.setFloat("spotIntensityMul", (spotLightsEnabled && isNight) ? 8.0f : 1.0f);
        shadowShader.setMat4("lightSpaceMatrix", lightSpaceMatrix);

        shadowShader.setMat4("model", glm::mat4(1.0f));
        glBindVertexArray(planeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        for (auto& M : BuildTribunes()) { shadowShader.setMat4("model", M); tribune.Draw(shadowShader); }
        for (auto& M : BuildGoals()) { shadowShader.setMat4("model", M); goal.Draw(shadowShader); }

        if (lightModel.loaded) {
            for (auto& M : BuildLights()) { shadowShader.setMat4("model", M); lightModel.Draw(shadowShader); }
        }

        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        // PASS 2: COLOR
        glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
        if (isNight) glClearColor(0.02f, 0.02f, 0.08f, 1.0f);
        else         glClearColor(0.55f, 0.7f, 0.9f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        stadiumShader.use();
        stadiumShader.setFloat("spotIntensityMul", (spotLightsEnabled && isNight) ? 8.0f : 1.0f);

        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom),
            (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 500.f);

        stadiumShader.setMat4("projection", projection);
        stadiumShader.setMat4("view", camera.GetViewMatrix());
        stadiumShader.setMat4("lightSpaceMatrix", lightSpaceMatrix);

        stadiumShader.setVec3("viewPos", camera.Position);
        stadiumShader.setVec3("dirLight.direction", lightDir);

        if (isNight) stadiumShader.setVec3("dirLight.color", glm::vec3(0.05f));
        else         stadiumShader.setVec3("dirLight.color", glm::vec3(1.0f));

        stadiumShader.setInt("sunShadowsEnabled", isNight ? 0 : 1);

        stadiumShader.setFloat("fieldLength", fieldLength);
        stadiumShader.setFloat("fieldWidth", fieldWidth);
        stadiumShader.setFloat("trackWidth", 10.0f);
        stadiumShader.setFloat("laneWidth", 1.22f);
        stadiumShader.setFloat("lineWidth", 0.15f);
        stadiumShader.setFloat("fieldToTrackGap", 15.0f);

        stadiumShader.setInt("spotEnabled", (spotLightsEnabled && isNight) ? 1 : 0);

        for (int i = 0; i < 4; i++) {
            glm::vec3 dir = glm::normalize(glm::vec3(0.0f, 0.0f, 0.0f) - spotPos[i]);
            stadiumShader.setVec3("spotLights[" + std::to_string(i) + "].position", spotPos[i]);
            stadiumShader.setVec3("spotLights[" + std::to_string(i) + "].direction", dir);
            stadiumShader.setVec3("spotLights[" + std::to_string(i) + "].color", glm::vec3(1.0f, 1.0f, 0.95f));
            stadiumShader.setFloat("spotLights[" + std::to_string(i) + "].cutOff", glm::cos(glm::radians(15.0f)));
            stadiumShader.setFloat("spotLights[" + std::to_string(i) + "].outerCutOff", glm::cos(glm::radians(24.0f)));
            stadiumShader.setFloat("spotLights[" + std::to_string(i) + "].constant", 1.0f);
            stadiumShader.setFloat("spotLights[" + std::to_string(i) + "].linear", 0.045f);
            stadiumShader.setFloat("spotLights[" + std::to_string(i) + "].quadratic", 0.009f);
        }

        stadiumShader.setInt("grassTex", 0);
        stadiumShader.setInt("asphaltTex", 1);
        stadiumShader.setInt("trackTex", 2);
        stadiumShader.setInt("shadowMap", 3);

        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, grassTex);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, asphaltTex);
        glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, trackTex);
        glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D, depthMap);

        stadiumShader.setMat4("model", glm::mat4(1.0f));
        glBindVertexArray(planeVAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        for (auto& M : BuildTribunes()) { stadiumShader.setMat4("model", M); tribune.Draw(stadiumShader); }
        for (auto& M : BuildGoals()) { stadiumShader.setMat4("model", M); goal.Draw(stadiumShader); }

        if (lightModel.loaded) {
            for (auto& M : BuildLights()) { stadiumShader.setMat4("model", M); lightModel.Draw(stadiumShader); }
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
