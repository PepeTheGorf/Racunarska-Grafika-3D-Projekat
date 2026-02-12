#pragma once
#include <GL/glew.h>

class Crosshair {
private:
    unsigned int VAO, VBO;
    float size;

public:
    Crosshair(float size = 0.02f);
    ~Crosshair();
    void draw(unsigned int shaderProgram);
};
