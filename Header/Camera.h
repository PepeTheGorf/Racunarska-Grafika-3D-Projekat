#pragma once
#include <GL/glew.h>
#include <GLFW/glfw3.h>

class Camera {
public:
    float posX, posY, posZ;
    float yaw, pitch;
    float speed;
    float sensitivity;

    Camera(float x, float y, float z);

    void processKeyboard(GLFWwindow* window, float deltaTime);
    void processMouse(float xoffset, float yoffset);

    void getViewMatrix(float* mat) const;
    void getFrontVector(float& fx, float& fy, float& fz) const;

    static void perspectiveMatrix(float* mat, float fov, float aspect, float near, float far);
    static void identityMatrix(float* mat);
    static void multiplyMatrices(const float* a, const float* b, float* result);
};
