//camera.hpp
#pragma once

#include <glm/glm.hpp>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>


class camera {
    
    private:
    glm::vec3 position;
    glm::vec3 front;
    glm::vec3 up;
    float yaw;
    float pitch;
    float speed;
    float sensitivity;

    public:
    camera(glm::vec3 startPosition, glm::vec3 startUp, float startYaw, float startPitch);
    void processKeyboardInput(GLFWwindow* window, float deltaTime);
    void processMouseMovement(float xoffset, float yoffset);
    glm::mat4 getViewMatrix();

    // Position actuelle de la caméra
    glm::vec3 getPosition() const { return position; }

    // Zoom molette : avance/recule la caméra le long de sa direction de visée
    void processMouseScroll(float yoffset) {
        const float zoomStep = 4.5f;   // distance par cran de molette
        position += front * yoffset * zoomStep;
    }

};
