#include "../Header/Camera.h"
#include <cmath>
#include <cstring>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

Camera::Camera(float x, float y, float z)
    : posX(x), posY(y), posZ(z), yaw(-90.0f), pitch(-20.0f), speed(3.0f), sensitivity(0.1f)
{
}

void Camera::processKeyboard(GLFWwindow* window, float deltaTime) {
    float fx, fy, fz;
    getFrontVector(fx, fy, fz);

    float rightX = fz;
    float rightZ = -fx;
    float len = sqrtf(rightX * rightX + rightZ * rightZ);
    if (len > 0.0001f) { rightX /= len; rightZ /= len; }

    float vel = speed * deltaTime;

    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) {
        posX += fx * vel;
        posZ += fz * vel;
    }
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) {
        posX -= fx * vel;
        posZ -= fz * vel;
    }
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) {
        posX += rightX * vel;
        posZ += rightZ * vel;
    }
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) {
        posX -= rightX * vel;
        posZ -= rightZ * vel;
    }
}

void Camera::processMouse(float xoffset, float yoffset) {
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw += xoffset;
    pitch += yoffset;

    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;
}

void Camera::getFrontVector(float& fx, float& fy, float& fz) const {
    float radYaw = yaw * (float)M_PI / 180.0f;
    float radPitch = pitch * (float)M_PI / 180.0f;
    fx = cosf(radYaw) * cosf(radPitch);
    fy = sinf(radPitch);
    fz = sinf(radYaw) * cosf(radPitch);
    float len = sqrtf(fx * fx + fy * fy + fz * fz);
    if (len > 0.0001f) { fx /= len; fy /= len; fz /= len; }
}

void Camera::getViewMatrix(float* mat) const {
    float fx, fy, fz;
    getFrontVector(fx, fy, fz);

    float upX = 0.0f, upY = 1.0f, upZ = 0.0f;

    // right = front x up
    float rX = fy * upZ - fz * upY;
    float rY = fz * upX - fx * upZ;
    float rZ = fx * upY - fy * upX;
    float rLen = sqrtf(rX * rX + rY * rY + rZ * rZ);
    if (rLen > 0.0001f) { rX /= rLen; rY /= rLen; rZ /= rLen; }

    // true up = right x front
    float uX = rY * fz - rZ * fy;
    float uY = rZ * fx - rX * fz;
    float uZ = rX * fy - rY * fx;

    // column-major
    mat[0] = rX;    mat[4] = rY;    mat[8]  = rZ;    mat[12] = -(rX * posX + rY * posY + rZ * posZ);
    mat[1] = uX;    mat[5] = uY;    mat[9]  = uZ;    mat[13] = -(uX * posX + uY * posY + uZ * posZ);
    mat[2] = -fx;   mat[6] = -fy;   mat[10] = -fz;   mat[14] = fx * posX + fy * posY + fz * posZ;
    mat[3] = 0.0f;  mat[7] = 0.0f;  mat[11] = 0.0f;  mat[15] = 1.0f;
}

void Camera::perspectiveMatrix(float* mat, float fov, float aspect, float nearP, float farP) {
    float tanHalfFov = tanf(fov * (float)M_PI / 360.0f);
    memset(mat, 0, 16 * sizeof(float));
    mat[0] = 1.0f / (aspect * tanHalfFov);
    mat[5] = 1.0f / tanHalfFov;
    mat[10] = -(farP + nearP) / (farP - nearP);
    mat[11] = -1.0f;
    mat[14] = -(2.0f * farP * nearP) / (farP - nearP);
}

void Camera::identityMatrix(float* mat) {
    memset(mat, 0, 16 * sizeof(float));
    mat[0] = mat[5] = mat[10] = mat[15] = 1.0f;
}

void Camera::multiplyMatrices(const float* a, const float* b, float* result) {
    float temp[16];
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            temp[j * 4 + i] = 0.0f;
            for (int k = 0; k < 4; k++) {
                temp[j * 4 + i] += a[k * 4 + i] * b[j * 4 + k];
            }
        }
    }
    memcpy(result, temp, 16 * sizeof(float));
}
