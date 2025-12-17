#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

class Camera {
public:
    // Позиция и ориентация камеры
    glm::vec3 Position;
    glm::vec3 Front;
    glm::vec3 Up;
    glm::vec3 Right;
    glm::vec3 WorldUp;

    // Углы Эйлера
    float Yaw;
    float Pitch;

    // Параметры камеры
    float MovementSpeed;
    float MouseSensitivity;
    float Zoom;

    // Конструктор
    Camera(glm::vec3 position = glm::vec3(0.0f, 5.0f, 15.0f))
        : Front(glm::vec3(0.0f, 0.0f, -1.0f)),
        WorldUp(glm::vec3(0.0f, 1.0f, 0.0f)),
        Yaw(-90.0f),
        Pitch(0.0f),
        MovementSpeed(5.0f),
        MouseSensitivity(0.1f),
        Zoom(45.0f) {
        Position = position;
        updateCameraVectors();
    }

    // Получение матрицы вида
    glm::mat4 GetViewMatrix() {
        return glm::lookAt(Position, Position + Front, Up);
    }

    // Обработка клавиатуры
    void ProcessKeyboard(int direction, float deltaTime) {
        float velocity = MovementSpeed * deltaTime;
        float k = 5.0;

        if (direction == 0) // FORWARD (W)
            Position += Front * velocity * k;
        if (direction == 1) // BACKWARD (S)
            Position -= Front * velocity * k;
        if (direction == 2) // LEFT (A)
            Position -= Right * velocity * k;
        if (direction == 3) // RIGHT (D)
            Position += Right * velocity * k;
        if (direction == 4) // UP (Space)
            Position += Up * velocity * k;
        if (direction == 5) // DOWN (Shift)
            Position -= Up * velocity * k;
    }

    // Обработка мыши
    void ProcessMouseMovement(float xoffset, float yoffset, bool constrainPitch = true) {
        xoffset *= MouseSensitivity;
        yoffset *= MouseSensitivity;

        Yaw += xoffset;
        Pitch += yoffset;

        // Ограничение угла наклона
        if (constrainPitch) {
            if (Pitch > 89.0f) Pitch = 89.0f;
            if (Pitch < -89.0f) Pitch = -89.0f;
        }

        updateCameraVectors();
    }

    // Обработка колесика мыши
    void ProcessMouseScroll(float yoffset) {
        Zoom -= yoffset;
        if (Zoom < 1.0f) Zoom = 1.0f;
        if (Zoom > 45.0f) Zoom = 45.0f;
    }

private:
    // Обновление векторов камеры
    void updateCameraVectors() {
        glm::vec3 front;
        front.x = cos(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        front.y = sin(glm::radians(Pitch));
        front.z = sin(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        Front = glm::normalize(front);

        // Пересчитываем Right и Up векторы
        Right = glm::normalize(glm::cross(Front, WorldUp));
        Up = glm::normalize(glm::cross(Right, Front));
    }
};