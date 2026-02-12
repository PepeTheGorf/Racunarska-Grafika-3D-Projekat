#pragma once
#include <GL/glew.h>
#include <vector>
#include <string>

class Model {
public:
    unsigned int VAO, VBO, EBO;
    int indexCount;
    int vertexCount;
    bool hasIndices;
    float minY, maxY;

    Model();
    ~Model();

    bool loadOBJ(const char* path);
    void invertWindingOrder();
    void draw(unsigned int shader, const float* model, float r, float g, float b, float a);

    static void createCuboid(Model& model, float w, float h, float d);
    static void createCylinder(Model& model, float radius, float height, int segments);
    static void createQuad(Model& model, float w, float h);
    static void createTableWithLegs(Model& model, float topW, float topD, float topH, float legW, float legH);
    static void createStoveWithLegs(Model& model, float topW, float topH, float topD, float legW, float legH);
    static void createBottle(Model& model, float bodyRadius, float bodyHeight, float nozzleRadius, float nozzleHeight, int segments);
};
