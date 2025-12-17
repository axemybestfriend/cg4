// stadium_with_goals.cpp
// Собранный полный пример: поле + дорожка + трибуны + ворота с реалистичной сеткой
// Требует: glad, glfw3, glm, Camera, Shader (lighting.vert / lighting.frag)

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "camera.h"
#include "shader.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <vector>
#include <cmath>

// Экран
const unsigned int SCR_WIDTH = 1200;
const unsigned int SCR_HEIGHT = 800;

// Поле (метры, стандарт FIFA)
const float FIELD_LENGTH = 105.0f;
const float FIELD_WIDTH = 68.0f;

// Параметры стадиона
const float TRACK_WIDTH = 6.0f;        // ширина беговой дорожки
const float TRACK_OFFSET = 4.0f;       // расстояние от поля до дорожки
const float STAND_OFFSET = 12.0f;      // расстояние от дорожки до трибун
const float STAND_HEIGHT = 15.0f;      // высота трибун
const float STAND_DEPTH = 10.0f;       // глубина трибун

// Камера
Camera camera(glm::vec3(0.0f, 30.0f, 80.0f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

// Тайминг
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// Свет
glm::vec3 lightPos(0.0f, 50.0f, 0.0f);

// VBO/VAO
unsigned int cubeVAO = 0, cubeVBO = 0;
unsigned int fieldVAO = 0, fieldVBO = 0, fieldEBO = 0;
unsigned int trackVAO = 0, trackVBO = 0, trackEBO = 0;
unsigned int groundVAO = 0, groundVBO = 0, groundEBO = 0;
unsigned int standVAO = 0, standVBO = 0, standEBO = 0; // Для трибун
unsigned int fieldTexture = 0;

// Для ворот
unsigned int goalNetVAO = 0, goalNetVBO = 0, goalNetEBO = 0; // Сетка ворот
unsigned int goalNetVertexCount = 0;
unsigned int goalNetIndexCount = 0;

// Параметры ворот (стандарт FIFA)
const float GOAL_WIDTH = 7.32f;
const float GOAL_HEIGHT = 2.44f;
const float GOAL_DEPTH = 1.5f; // глубина от перекладины назад
const float GOAL_POST_THICKNESS = 0.12f; // толщина профиля (метры)
const float NET_CELL_SIZE = 0.2f; // Размер ячейки сетки (метры)

// Примитивный куб (позиции + нормали)
float cubeVertices[] = {
    // pos                // normal
    -0.5f,-0.5f,-0.5f,     0.0f,0.0f,-1.0f,
     0.5f,-0.5f,-0.5f,     0.0f,0.0f,-1.0f,
     0.5f, 0.5f,-0.5f,     0.0f,0.0f,-1.0f,
     0.5f, 0.5f,-0.5f,     0.0f,0.0f,-1.0f,
    -0.5f, 0.5f,-0.5f,     0.0f,0.0f,-1.0f,
    -0.5f,-0.5f,-0.5f,     0.0f,0.0f,-1.0f,

    -0.5f,-0.5f, 0.5f,     0.0f,0.0f,1.0f,
     0.5f,-0.5f, 0.5f,     0.0f,0.0f,1.0f,
     0.5f, 0.5f, 0.5f,     0.0f,0.0f,1.0f,
     0.5f, 0.5f, 0.5f,     0.0f,0.0f,1.0f,
    -0.5f, 0.5f, 0.5f,     0.0f,0.0f,1.0f,
    -0.5f,-0.5f, 0.5f,     0.0f,0.0f,1.0f,

    -0.5f, 0.5f, 0.5f,    -1.0f,0.0f,0.0f,
    -0.5f, 0.5f,-0.5f,    -1.0f,0.0f,0.0f,
    -0.5f,-0.5f,-0.5f,    -1.0f,0.0f,0.0f,
    -0.5f,-0.5f,-0.5f,    -1.0f,0.0f,0.0f,
    -0.5f,-0.5f, 0.5f,    -1.0f,0.0f,0.0f,
    -0.5f, 0.5f, 0.5f,    -1.0f,0.0f,0.0f,

     0.5f, 0.5f, 0.5f,     1.0f,0.0f,0.0f,
     0.5f, 0.5f,-0.5f,     1.0f,0.0f,0.0f,
     0.5f,-0.5f,-0.5f,     1.0f,0.0f,0.0f,
     0.5f,-0.5f,-0.5f,     1.0f,0.0f,0.0f,
     0.5f,-0.5f, 0.5f,     1.0f,0.0f,0.0f,
     0.5f, 0.5f, 0.5f,     1.0f,0.0f,0.0f,

    -0.5f,-0.5f,-0.5f,     0.0f,-1.0f,0.0f,
     0.5f,-0.5f,-0.5f,     0.0f,-1.0f,0.0f,
     0.5f,-0.5f, 0.5f,     0.0f,-1.0f,0.0f,
     0.5f,-0.5f, 0.5f,     0.0f,-1.0f,0.0f,
    -0.5f,-0.5f, 0.5f,     0.0f,-1.0f,0.0f,
    -0.5f,-0.5f,-0.5f,     0.0f,-1.0f,0.0f,

    -0.5f, 0.5f,-0.5f,     0.0f,1.0f,0.0f,
     0.5f, 0.5f,-0.5f,     0.0f,1.0f,0.0f,
     0.5f, 0.5f, 0.5f,     0.0f,1.0f,0.0f,
     0.5f, 0.5f, 0.5f,     0.0f,1.0f,0.0f,
    -0.5f, 0.5f, 0.5f,     0.0f,1.0f,0.0f,
    -0.5f, 0.5f,-0.5f,     0.0f,1.0f,0.0f
};

// Прототипы
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow* window);
void renderScene(Shader& shader);
void renderCube();
void renderField(Shader& shader);
void renderTrack(Shader& shader);
void renderGround(Shader& shader);

unsigned int createFieldTexture();

// Ворота
void initGoalNetMesh();  // Инициализация меша для сетки ворот
void renderGoals(Shader& shader);

// Инициализация примитивов
void initCube();
void initFieldPlane();
void initTrackMesh();
void initGroundMesh();
void initStandMesh();  // НОВОЕ: инициализация меша для трибун

// ========== MAIN ==========
int main() {
    if (!glfwInit()) { std::cerr << "GLFW init failed\n"; return -1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Stadium with Proper Goals", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) { std::cerr << "GLAD init failed\n"; return -1; }

    glEnable(GL_DEPTH_TEST);

    // Шейдер
    Shader lightingShader("lighting.vert", "lighting.frag");

    // Инициализация геометрии
    initCube();
    initFieldPlane();
    initTrackMesh();
    initGroundMesh();
    initStandMesh();  // Инициализируем трибуны
    initGoalNetMesh();   // Инициализируем сетку ворот (РЕАЛИСТИЧНАЯ)

    // Текстура поля
    fieldTexture = createFieldTexture();

    while (!glfwWindowShouldClose(window)) {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        glClearColor(0.12f, 0.14f, 0.16f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        lightingShader.use();
        // Настройка источника света
        lightingShader.setVec3("light.position", lightPos);
        lightingShader.setVec3("light.ambient", 0.25f, 0.25f, 0.25f);
        lightingShader.setVec3("light.diffuse", 0.9f, 0.9f, 0.9f);
        lightingShader.setVec3("light.specular", 1.0f, 1.0f, 1.0f);
        lightingShader.setVec3("viewPos", camera.Position);

        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom),
            (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 500.0f);
        glm::mat4 view = camera.GetViewMatrix();
        lightingShader.setMat4("projection", projection);
        lightingShader.setMat4("view", view);

        // Рендер сцены
        renderScene(lightingShader);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // очистка
    glDeleteVertexArrays(1, &cubeVAO);
    glDeleteBuffers(1, &cubeVBO);
    glDeleteVertexArrays(1, &fieldVAO);
    glDeleteBuffers(1, &fieldVBO);
    glDeleteBuffers(1, &fieldEBO);
    glDeleteVertexArrays(1, &trackVAO);
    glDeleteBuffers(1, &trackVBO);
    glDeleteBuffers(1, &trackEBO);
    glDeleteVertexArrays(1, &groundVAO);
    glDeleteBuffers(1, &groundVBO);
    glDeleteBuffers(1, &groundEBO);
    glDeleteVertexArrays(1, &standVAO);
    glDeleteBuffers(1, &standVBO);
    glDeleteBuffers(1, &standEBO);
    if (goalNetVAO) {
        glDeleteVertexArrays(1, &goalNetVAO);
        glDeleteBuffers(1, &goalNetVBO);
        glDeleteBuffers(1, &goalNetEBO);
    }
    glDeleteTextures(1, &fieldTexture);

    glfwTerminate();
    return 0;
}

// ========== ИНИЦИАЛИЗАЦИИ ==========
void initCube() {
    glGenVertexArrays(1, &cubeVAO);
    glGenBuffers(1, &cubeVBO);
    glBindVertexArray(cubeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVertices), cubeVertices, GL_STATIC_DRAW);
    // позиция
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // нормаль
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
}

void initFieldPlane() {
    // плоскость 1x1
    float verts[] = {
        // pos               // normal        // tex
        -0.5f, 0.0f, -0.5f,   0.0f,1.0f,0.0f,  0.0f, 0.0f,
         0.5f, 0.0f, -0.5f,   0.0f,1.0f,0.0f,  1.0f, 0.0f,
         0.5f, 0.0f,  0.5f,   0.0f,1.0f,0.0f,  1.0f, 1.0f,
        -0.5f, 0.0f,  0.5f,   0.0f,1.0f,0.0f,  0.0f, 1.0f
    };
    unsigned int inds[] = { 0,1,2, 2,3,0 };
    glGenVertexArrays(1, &fieldVAO);
    glGenBuffers(1, &fieldVBO);
    glGenBuffers(1, &fieldEBO);
    glBindVertexArray(fieldVAO);
    glBindBuffer(GL_ARRAY_BUFFER, fieldVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, fieldEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(inds), inds, GL_STATIC_DRAW);
    // pos
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // normal
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    // tex
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}

void initTrackMesh() {
    // Генерация овального кольца
    const int segments = 128;
    const float halfLen = FIELD_LENGTH / 2.0f;
    const float innerR = FIELD_WIDTH / 2.0f + TRACK_OFFSET;
    const float outerR = innerR + TRACK_WIDTH;

    std::vector<glm::vec3> innerPts;
    std::vector<glm::vec3> outerPts;

    // Верхний полукруг
    for (int i = 0; i <= segments / 2; ++i) {
        float t = (float)i / (segments / 2);
        float theta = glm::pi<float>() * t;
        float x = innerR * cos(theta);
        float z = halfLen + innerR * sin(theta);
        innerPts.push_back(glm::vec3(x, 0.02f, z));

        x = outerR * cos(theta);
        z = halfLen + outerR * sin(theta);
        outerPts.push_back(glm::vec3(x, 0.02f, z));
    }

    // Нижний полукруг
    for (int i = 0; i <= segments / 2; ++i) {
        float t = (float)i / (segments / 2);
        float theta = glm::pi<float>() + glm::pi<float>() * t;
        float x = innerR * cos(theta);
        float z = -halfLen + innerR * sin(theta);
        innerPts.push_back(glm::vec3(x, 0.02f, z));

        x = outerR * cos(theta);
        z = -halfLen + outerR * sin(theta);
        outerPts.push_back(glm::vec3(x, 0.02f, z));
    }

    size_t N = innerPts.size();
    std::vector<float> verts;
    verts.reserve(N * 2 * 6);

    for (size_t i = 0; i < N; ++i) {
        // outer
        verts.push_back(outerPts[i].x); verts.push_back(outerPts[i].y); verts.push_back(outerPts[i].z);
        verts.push_back(0.0f); verts.push_back(1.0f); verts.push_back(0.0f);
        // inner
        verts.push_back(innerPts[i].x); verts.push_back(innerPts[i].y); verts.push_back(innerPts[i].z);
        verts.push_back(0.0f); verts.push_back(1.0f); verts.push_back(0.0f);
    }

    std::vector<unsigned int> indices;
    indices.reserve(2 * N + 2);
    for (unsigned int i = 0; i < (unsigned int)(2 * N); ++i) indices.push_back(i);
    indices.push_back(0);
    indices.push_back(1);

    glGenVertexArrays(1, &trackVAO);
    glGenBuffers(1, &trackVBO);
    glGenBuffers(1, &trackEBO);
    glBindVertexArray(trackVAO);
    glBindBuffer(GL_ARRAY_BUFFER, trackVBO);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, trackEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
}

void initGroundMesh() {
    float groundSize = 300.0f;
    float yPos = -0.1f;

    float verts[] = {
        -groundSize, yPos, -groundSize,   0.0f,1.0f,0.0f,  0.0f, 0.0f,
         groundSize, yPos, -groundSize,   0.0f,1.0f,0.0f,  1.0f, 0.0f,
         groundSize, yPos,  groundSize,   0.0f,1.0f,0.0f,  1.0f, 1.0f,
        -groundSize, yPos,  groundSize,   0.0f,1.0f,0.0f,  0.0f, 1.0f
    };

    unsigned int inds[] = { 0,1,2, 2,3,0 };

    glGenVertexArrays(1, &groundVAO);
    glGenBuffers(1, &groundVBO);
    glGenBuffers(1, &groundEBO);

    glBindVertexArray(groundVAO);
    glBindBuffer(GL_ARRAY_BUFFER, groundVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, groundEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(inds), inds, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
}

// НОВАЯ ФУНКЦИЯ: Инициализация меша для трибун (с наклоном)
void initStandMesh() {
    // Создаем наклонную плоскость для трибун
    float verts[] = {
        // Позиции (с наклоном)      // Нормали (вертикальные)   // Текстурные координаты
        // Передняя нижняя точка
        -0.5f, 0.0f, -0.5f,          0.0f, 0.8f, 0.2f,          0.0f, 0.0f,
        // Задняя верхняя точка
        -0.5f, 1.0f,  0.5f,          0.0f, 0.8f, 0.2f,          0.0f, 1.0f,
        // Передняя нижняя точка справа
         0.5f, 0.0f, -0.5f,          0.0f, 0.8f, 0.2f,          1.0f, 0.0f,
         // Задняя верхняя точка справа
          0.5f, 1.0f,  0.5f,          0.0f, 0.8f, 0.2f,          1.0f, 1.0f
    };

    unsigned int inds[] = {
        0, 1, 2,   // первый треугольник
        2, 1, 3    // второй треугольник
    };

    glGenVertexArrays(1, &standVAO);
    glGenBuffers(1, &standVBO);
    glGenBuffers(1, &standEBO);

    glBindVertexArray(standVAO);
    glBindBuffer(GL_ARRAY_BUFFER, standVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, standEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(inds), inds, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
}

// НОВАЯ ФУНКЦИЯ: Инициализация сетки ворот в виде линий (проволочная сетка)
void initGoalNetMesh() {
    float halfW = GOAL_WIDTH / 2.0f;

    // Размер ячейки сетки (стандарт для футбольных ворот)
    const float cellSize = NET_CELL_SIZE;

    // Количество ячеек по ширине и высоте
    int cellsX = (int)(GOAL_WIDTH / cellSize);
    int cellsY = (int)(GOAL_HEIGHT / cellSize);
    int cellsZ = (int)(GOAL_DEPTH / cellSize);

    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    // Функция для добавления линии
    auto addLine = [&](glm::vec3 start, glm::vec3 end) {
        unsigned int baseIndex = vertices.size() / 6;

        // Стартовая точка
        vertices.push_back(start.x);
        vertices.push_back(start.y);
        vertices.push_back(start.z);
        vertices.push_back(0.0f); // нормаль не важна для линий
        vertices.push_back(0.0f);
        vertices.push_back(0.0f);

        // Конечная точка
        vertices.push_back(end.x);
        vertices.push_back(end.y);
        vertices.push_back(end.z);
        vertices.push_back(0.0f);
        vertices.push_back(0.0f);
        vertices.push_back(0.0f);

        indices.push_back(baseIndex);
        indices.push_back(baseIndex + 1);
        };

    // 1. Задняя плоскость (там, куда залетает мяч)
    // Вертикальные линии задней плоскости
    for (int ix = 0; ix <= cellsX; ix++) {
        float x = -halfW + (float)ix / cellsX * GOAL_WIDTH;
        glm::vec3 start(x, 0.0f, -GOAL_DEPTH);
        glm::vec3 end(x, GOAL_HEIGHT, -GOAL_DEPTH);
        addLine(start, end);
    }
    // Горизонтальные линии задней плоскости
    for (int iy = 0; iy <= cellsY; iy++) {
        float y = (float)iy / cellsY * GOAL_HEIGHT;
        glm::vec3 start(-halfW, y, -GOAL_DEPTH);
        glm::vec3 end(halfW, y, -GOAL_DEPTH);
        addLine(start, end);
    }

    // 2. Боковые плоскости
    // Левая боковая плоскость
    for (int iz = 0; iz <= cellsZ; iz++) {
        float z = -GOAL_DEPTH + (float)iz / cellsZ * GOAL_DEPTH;
        // Вертикальные линии
        glm::vec3 start(-halfW, 0.0f, z);
        glm::vec3 end(-halfW, GOAL_HEIGHT, z);
        addLine(start, end);
    }
    for (int iy = 0; iy <= cellsY; iy++) {
        float y = (float)iy / cellsY * GOAL_HEIGHT;
        // Горизонтальные линии
        glm::vec3 start(-halfW, y, -GOAL_DEPTH);
        glm::vec3 end(-halfW, y, 0.0f);
        addLine(start, end);
    }

    // Правая боковая плоскость
    for (int iz = 0; iz <= cellsZ; iz++) {
        float z = -GOAL_DEPTH + (float)iz / cellsZ * GOAL_DEPTH;
        glm::vec3 start(halfW, 0.0f, z);
        glm::vec3 end(halfW, GOAL_HEIGHT, z);
        addLine(start, end);
    }
    for (int iy = 0; iy <= cellsY; iy++) {
        float y = (float)iy / cellsY * GOAL_HEIGHT;
        glm::vec3 start(halfW, y, -GOAL_DEPTH);
        glm::vec3 end(halfW, y, 0.0f);
        addLine(start, end);
    }

    // 3. Верхняя плоскость
    for (int ix = 0; ix <= cellsX; ix++) {
        float x = -halfW + (float)ix / cellsX * GOAL_WIDTH;
        glm::vec3 start(x, GOAL_HEIGHT, -GOAL_DEPTH);
        glm::vec3 end(x, GOAL_HEIGHT, 0.0f);
        addLine(start, end);
    }
    for (int iz = 0; iz <= cellsZ; iz++) {
        float z = -GOAL_DEPTH + (float)iz / cellsZ * GOAL_DEPTH;
        glm::vec3 start(-halfW, GOAL_HEIGHT, z);
        glm::vec3 end(halfW, GOAL_HEIGHT, z);
        addLine(start, end);
    }

    goalNetVertexCount = vertices.size() / 6; // 6 компонент на вершину
    goalNetIndexCount = indices.size();

    glGenVertexArrays(1, &goalNetVAO);
    glGenBuffers(1, &goalNetVBO);
    glGenBuffers(1, &goalNetEBO);

    glBindVertexArray(goalNetVAO);

    // Заполняем VBO
    glBindBuffer(GL_ARRAY_BUFFER, goalNetVBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    // Заполняем EBO
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, goalNetEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    // Устанавливаем атрибуты вершин
    // Позиция
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // Нормаль (не используется для линий, но оставим)
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}

// ========== РЕНДЕРИНГ ==========
void renderScene(Shader& shader) {
    // 1) Поверхность основания
    renderGround(shader);

    // 2) Поле
    renderField(shader);

    // 2.1) Ворота (находятся на гранях поля)
    renderGoals(shader);

    // 3) Беговая дорожка
    renderTrack(shader);
}

void renderGround(Shader& shader) {
    shader.use();
    shader.setVec3("material.ambient", 0.15f, 0.25f, 0.1f);
    shader.setVec3("material.diffuse", 0.25f, 0.4f, 0.15f);
    shader.setVec3("material.specular", 0.05f, 0.05f, 0.05f);
    shader.setFloat("material.shininess", 4.0f);

    glm::mat4 model = glm::mat4(1.0f);
    shader.setMat4("model", model);

    glBindVertexArray(groundVAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void renderField(Shader& shader) {
    shader.use();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, fieldTexture);
    shader.setInt("material.diffuseMap", 0);

    shader.setVec3("material.ambient", 0.1f, 0.3f, 0.1f);
    shader.setVec3("material.diffuse", 0.2f, 0.6f, 0.2f);
    shader.setVec3("material.specular", 0.05f, 0.05f, 0.05f);
    shader.setFloat("material.shininess", 8.0f);

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::scale(model, glm::vec3(FIELD_WIDTH, 1.0f, FIELD_LENGTH));
    shader.setMat4("model", model);

    glBindVertexArray(fieldVAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void renderTrack(Shader& shader) {
    shader.use();
    shader.setVec3("material.ambient", 0.25f, 0.15f, 0.1f);
    shader.setVec3("material.diffuse", 0.4f, 0.25f, 0.15f);
    shader.setVec3("material.specular", 0.02f, 0.02f, 0.02f);
    shader.setFloat("material.shininess", 4.0f);

    glm::mat4 model = glm::mat4(1.0f);
    shader.setMat4("model", model);

    glBindVertexArray(trackVAO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, trackEBO);
    GLint size = 0;
    glGetBufferParameteriv(GL_ELEMENT_ARRAY_BUFFER, GL_BUFFER_SIZE, &size);
    GLsizei count = size / sizeof(unsigned int);
    glDrawElements(GL_TRIANGLE_STRIP, count, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

// Рендер куба
void renderCube() {
    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);
}

// ========== ВОРОТА: реализация ==========

void renderGoals(Shader& shader) {
    shader.use();

    // Материал для белых профилей ворот (стойки и перекладина)
    shader.setVec3("material.ambient", 0.95f, 0.95f, 0.95f);
    shader.setVec3("material.diffuse", 1.0f, 1.0f, 1.0f);
    shader.setVec3("material.specular", 0.3f, 0.3f, 0.3f);
    shader.setFloat("material.shininess", 64.0f);

    // Функция для рисования стойки/перекладины как куба
    auto drawPost = [&](glm::vec3 pos, glm::vec3 scale) {
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, pos);
        model = glm::scale(model, scale);
        shader.setMat4("model", model);
        renderCube();
        };

    float halfW = GOAL_WIDTH / 2.0f;

    // Для обеих сторон поля: side = +1 => север (z positive), side = -1 => юг (z negative)
    for (int side = -1; side <= 1; side += 2) {
        float sign = (float)side;
        float baseZ = sign * (FIELD_LENGTH / 2.0f); // размещаем ворота на грани поля

        // 1. Стойки (вертикальные)
        glm::vec3 leftPos = glm::vec3(-halfW, GOAL_HEIGHT / 2.0f, baseZ);
        glm::vec3 rightPos = glm::vec3(halfW, GOAL_HEIGHT / 2.0f, baseZ);
        glm::vec3 postScale = glm::vec3(GOAL_POST_THICKNESS, GOAL_HEIGHT, GOAL_POST_THICKNESS);

        drawPost(leftPos, postScale);
        drawPost(rightPos, postScale);

        // 2. Перекладина (горизонтальная)
        glm::vec3 crossbarPos = glm::vec3(0.0f, GOAL_HEIGHT, baseZ);
        glm::vec3 crossbarScale = glm::vec3(GOAL_WIDTH, GOAL_POST_THICKNESS, GOAL_POST_THICKNESS);
        drawPost(crossbarPos, crossbarScale);


        // 4. Реалистичная сетка ворот (проволочная)
        if (goalNetVAO != 0 && goalNetIndexCount > 0) {
            // Материал для сетки (белый)
            shader.setVec3("material.ambient", 0.8f, 0.8f, 0.8f);
            shader.setVec3("material.diffuse", 1.0f, 1.0f, 1.0f);
            shader.setVec3("material.specular", 0.1f, 0.1f, 0.1f);
            shader.setFloat("material.shininess", 16.0f);

            glm::mat4 model = glm::mat4(1.0f);

            // Позиционируем сетку относительно ворот
            float netOffset = 0.05f; // 5 см от штанг внутрь

            model = glm::translate(model, glm::vec3(0.0f, 0.0f, baseZ));

            // Для северных ворот (смотрят на юг) поворачиваем сетку
            if (sign > 0.0f) {
                model = glm::rotate(model, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
            }

            // Смещаем сетку внутрь ворот
            model = glm::translate(model, glm::vec3(0.0f, 0.0f, sign * netOffset));

            shader.setMat4("model", model);

            // Устанавливаем толщину линий
            glLineWidth(1.5f);

            // Рисуем сетку линиями
            glBindVertexArray(goalNetVAO);
            glDrawElements(GL_LINES, goalNetIndexCount, GL_UNSIGNED_INT, 0);
            glBindVertexArray(0);
        }
    }
}

// ========== Вспомогательные функции / callbacks ==========
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    if (firstMouse) { lastX = (float)xpos; lastY = (float)ypos; firstMouse = false; }
    float xoffset = (float)xpos - lastX;
    float yoffset = lastY - (float)ypos;
    lastX = (float)xpos; lastY = (float)ypos;
    camera.ProcessMouseMovement(xoffset, yoffset);
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    camera.ProcessMouseScroll((float)yoffset);
}

void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camera.ProcessKeyboard(0, deltaTime * 5);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camera.ProcessKeyboard(1, deltaTime * 5);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camera.ProcessKeyboard(2, deltaTime * 5);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camera.ProcessKeyboard(3, deltaTime * 5);
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) camera.ProcessKeyboard(4, deltaTime * 5);
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) camera.ProcessKeyboard(5, deltaTime * 5);

    // управление светом
    float ls = 10.0f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) lightPos.z -= ls;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) lightPos.z += ls;
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) lightPos.x -= ls;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) lightPos.x += ls;
    if (glfwGetKey(window, GLFW_KEY_PAGE_UP) == GLFW_PRESS) lightPos.y += ls;
    if (glfwGetKey(window, GLFW_KEY_PAGE_DOWN) == GLFW_PRESS) lightPos.y -= ls;
}

// ========== Заглушка для текстуры поля (2x2) ==========
unsigned int createFieldTexture() {
    unsigned int tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    unsigned char data[12] = { 0,150,0,   0,100,0,   0,100,0,   0,150,0 };
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 2, 2, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return tex;
}