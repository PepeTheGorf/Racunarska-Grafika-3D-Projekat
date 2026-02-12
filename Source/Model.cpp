#define _CRT_SECURE_NO_WARNINGS
#include "../Header/Model.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cmath>
#include <cstring>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

Model::Model() : VAO(0), VBO(0), EBO(0), indexCount(0), vertexCount(0), hasIndices(false), minY(0), maxY(0) {}

Model::~Model() {
    if (VAO) glDeleteVertexArrays(1, &VAO);
    if (VBO) glDeleteBuffers(1, &VBO);
    if (EBO) glDeleteBuffers(1, &EBO);
}

bool Model::loadOBJ(const char* path) {
    std::vector<float> positions;
    std::vector<float> normals;
    std::vector<float> texcoords;
    std::vector<float> outVertices;
    std::vector<unsigned int> outIndices;

    std::ifstream file(path);
    if (!file.is_open()) {
        std::cout << "Failed to open OBJ: " << path << std::endl;
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream ss(line);
        std::string prefix;
        ss >> prefix;

        if (prefix == "v") {
            float x, y, z;
            ss >> x >> y >> z;
            positions.push_back(x);
            positions.push_back(y);
            positions.push_back(z);
        }
        else if (prefix == "vn") {
            float x, y, z;
            ss >> x >> y >> z;
            normals.push_back(x);
            normals.push_back(y);
            normals.push_back(z);
        }
        else if (prefix == "vt") {
            float u, v;
            ss >> u >> v;
            texcoords.push_back(u);
            texcoords.push_back(v);
        }
        else if (prefix == "f") {
            std::string vertStr;
            std::vector<unsigned int> faceIndices;
            while (ss >> vertStr) {
                int vi = 0, ti = 0, ni = 0;
                if (vertStr.find("//") != std::string::npos) {
                    sscanf(vertStr.c_str(), "%d//%d", &vi, &ni);
                }
                else if (vertStr.find('/') != std::string::npos) {
                    int count = 0;
                    for (char c : vertStr) if (c == '/') count++;
                    if (count == 2)
                        sscanf(vertStr.c_str(), "%d/%d/%d", &vi, &ti, &ni);
                    else
                        sscanf(vertStr.c_str(), "%d/%d", &vi, &ti);
                }
                else {
                    sscanf(vertStr.c_str(), "%d", &vi);
                }

                // pos
                float px = 0, py = 0, pz = 0;
                if (vi > 0 && (vi - 1) * 3 + 2 < (int)positions.size()) {
                    px = positions[(vi - 1) * 3];
                    py = positions[(vi - 1) * 3 + 1];
                    pz = positions[(vi - 1) * 3 + 2];
                }
                // normal
                float nx = 0, ny = 1, nz = 0;
                if (ni > 0 && (ni - 1) * 3 + 2 < (int)normals.size()) {
                    nx = normals[(ni - 1) * 3];
                    ny = normals[(ni - 1) * 3 + 1];
                    nz = normals[(ni - 1) * 3 + 2];
                }
                // texcoord
                float tu = 0, tv = 0;
                if (ti > 0 && (ti - 1) * 2 + 1 < (int)texcoords.size()) {
                    tu = texcoords[(ti - 1) * 2];
                    tv = texcoords[(ti - 1) * 2 + 1];
                }

                unsigned int idx = (unsigned int)(outVertices.size() / 8);
                outVertices.push_back(px);
                outVertices.push_back(py);
                outVertices.push_back(pz);
                outVertices.push_back(nx);
                outVertices.push_back(ny);
                outVertices.push_back(nz);
                outVertices.push_back(tu);
                outVertices.push_back(tv);
                faceIndices.push_back(idx);
            }
            // triangulate polygon and fix winding order to CCW
            for (size_t i = 1; i + 1 < faceIndices.size(); i++) {
                unsigned int i0 = faceIndices[0];
                unsigned int i1 = faceIndices[i];
                unsigned int i2 = faceIndices[i + 1];

                // Get positions (stride 8: px,py,pz,nx,ny,nz,tu,tv)
                float p0x = outVertices[i0 * 8 + 0], p0y = outVertices[i0 * 8 + 1], p0z = outVertices[i0 * 8 + 2];
                float p1x = outVertices[i1 * 8 + 0], p1y = outVertices[i1 * 8 + 1], p1z = outVertices[i1 * 8 + 2];
                float p2x = outVertices[i2 * 8 + 0], p2y = outVertices[i2 * 8 + 1], p2z = outVertices[i2 * 8 + 2];

                // Get average normal from OBJ
                float n0x = outVertices[i0 * 8 + 3], n0y = outVertices[i0 * 8 + 4], n0z = outVertices[i0 * 8 + 5];
                float n1x = outVertices[i1 * 8 + 3], n1y = outVertices[i1 * 8 + 4], n1z = outVertices[i1 * 8 + 5];
                float n2x = outVertices[i2 * 8 + 3], n2y = outVertices[i2 * 8 + 4], n2z = outVertices[i2 * 8 + 5];
                float avgNx = n0x + n1x + n2x;
                float avgNy = n0y + n1y + n2y;
                float avgNz = n0z + n1z + n2z;

                // Compute geometric normal via cross product of edges
                float e1x = p1x - p0x, e1y = p1y - p0y, e1z = p1z - p0z;
                float e2x = p2x - p0x, e2y = p2y - p0y, e2z = p2z - p0z;
                float cx = e1y * e2z - e1z * e2y;
                float cy = e1z * e2x - e1x * e2z;
                float cz = e1x * e2y - e1y * e2x;

                // If geometric normal points opposite to OBJ normal, swap winding
                float dotVal = cx * avgNx + cy * avgNy + cz * avgNz;
                if (dotVal < 0.0f) {
                    outIndices.push_back(i0);
                    outIndices.push_back(i2);
                    outIndices.push_back(i1);
                } else {
                    outIndices.push_back(i0);
                    outIndices.push_back(i1);
                    outIndices.push_back(i2);
                }
            }
        }
    }

    if (outVertices.empty()) return false;

    // Compute Y bounding box
    minY = 1e30f;
    maxY = -1e30f;
    for (size_t i = 0; i < outVertices.size(); i += 8) {
        float py = outVertices[i + 1];
        if (py < minY) minY = py;
        if (py > maxY) maxY = py;
    }

    indexCount = (int)outIndices.size();
    vertexCount = (int)(outVertices.size() / 8);
    hasIndices = !outIndices.empty();

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, outVertices.size() * sizeof(float), outVertices.data(), GL_STATIC_DRAW);

    if (hasIndices) {
        glGenBuffers(1, &EBO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, outIndices.size() * sizeof(unsigned int), outIndices.data(), GL_STATIC_DRAW);
    }

    // pos
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // normal
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    // texcoord
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
    return true;
}

void Model::invertWindingOrder() {
    if (!hasIndices || indexCount == 0) {
        return;
    }
    
    std::vector<unsigned int> indices(indexCount);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glGetBufferSubData(GL_ELEMENT_ARRAY_BUFFER, 0, indexCount * sizeof(unsigned int), indices.data());
    
    for (int i = 0; i < indexCount; i += 3) {
        std::swap(indices[i + 1], indices[i + 2]);
    }
    
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indexCount * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

void Model::draw(unsigned int shader, const float* model, float r, float g, float b, float a) {
    glUseProgram(shader);
    glUniformMatrix4fv(glGetUniformLocation(shader, "uModel"), 1, GL_FALSE, model);
    glUniform4f(glGetUniformLocation(shader, "uColor"), r, g, b, a);
    glUniform1i(glGetUniformLocation(shader, "uUseTexture"), 0);

    glBindVertexArray(VAO);
    if (hasIndices)
        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
    else
        glDrawArrays(GL_TRIANGLES, 0, vertexCount);
    glBindVertexArray(0);
}

static void addCuboidFace(std::vector<float>& v,
    float x0, float y0, float z0,
    float x1, float y1, float z1,
    float x2, float y2, float z2,
    float x3, float y3, float z3,
    float nx, float ny, float nz) {
    // tri 1
    v.insert(v.end(), { x0,y0,z0, nx,ny,nz, 0,0 });
    v.insert(v.end(), { x1,y1,z1, nx,ny,nz, 1,0 });
    v.insert(v.end(), { x2,y2,z2, nx,ny,nz, 1,1 });
    // tri 2
    v.insert(v.end(), { x0,y0,z0, nx,ny,nz, 0,0 });
    v.insert(v.end(), { x2,y2,z2, nx,ny,nz, 1,1 });
    v.insert(v.end(), { x3,y3,z3, nx,ny,nz, 0,1 });
}

void Model::createCuboid(Model& model, float w, float h, float d) {
    float hw = w / 2, hh = h / 2, hd = d / 2;
    std::vector<float> v;
    // front
    addCuboidFace(v, -hw,-hh,hd, hw,-hh,hd, hw,hh,hd, -hw,hh,hd, 0,0,1);
    // back
    addCuboidFace(v, hw,-hh,-hd, -hw,-hh,-hd, -hw,hh,-hd, hw,hh,-hd, 0,0,-1);
    // top
    addCuboidFace(v, -hw,hh,hd, hw,hh,hd, hw,hh,-hd, -hw,hh,-hd, 0,1,0);
    // bottom
    addCuboidFace(v, -hw,-hh,-hd, hw,-hh,-hd, hw,-hh,hd, -hw,-hh,hd, 0,-1,0);
    // right
    addCuboidFace(v, hw,-hh,hd, hw,-hh,-hd, hw,hh,-hd, hw,hh,hd, 1,0,0);
    // left
    addCuboidFace(v, -hw,-hh,-hd, -hw,-hh,hd, -hw,hh,hd, -hw,hh,-hd, -1,0,0);

    model.vertexCount = (int)(v.size() / 8);
    model.hasIndices = false;

    glGenVertexArrays(1, &model.VAO);
    glGenBuffers(1, &model.VBO);
    glBindVertexArray(model.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, model.VBO);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(float), v.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
}

void Model::createCylinder(Model& model, float radius, float height, int segments) {
    std::vector<float> v;
    float hh = height / 2.0f;

    for (int i = 0; i < segments; i++) {
        float a0 = 2.0f * (float)M_PI * i / segments;
        float a1 = 2.0f * (float)M_PI * (i + 1) / segments;
        float c0 = cosf(a0), s0 = sinf(a0);
        float c1 = cosf(a1), s1 = sinf(a1);

        // side
        float nx0 = c0, nz0 = s0;
        float nx1 = c1, nz1 = s1;

        v.insert(v.end(), { radius*c0, -hh, radius*s0, nx0,0,nz0, 0,0 });
        v.insert(v.end(), { radius*c1,  hh, radius*s1, nx1,0,nz1, 1,1 });
        v.insert(v.end(), { radius*c1, -hh, radius*s1, nx1,0,nz1, 1,0 });

        v.insert(v.end(), { radius*c0, -hh, radius*s0, nx0,0,nz0, 0,0 });
        v.insert(v.end(), { radius*c0,  hh, radius*s0, nx0,0,nz0, 0,1 });
        v.insert(v.end(), { radius*c1,  hh, radius*s1, nx1,0,nz1, 1,1 });

        // top cap
        v.insert(v.end(), { 0,hh,0, 0,1,0, 0.5f,0.5f });
        v.insert(v.end(), { radius*c1,hh,radius*s1, 0,1,0, 1,0 });
        v.insert(v.end(), { radius*c0,hh,radius*s0, 0,1,0, 0,0 });

        // bottom cap
        v.insert(v.end(), { 0,-hh,0, 0,-1,0, 0.5f,0.5f });
        v.insert(v.end(), { radius*c1,-hh,radius*s1, 0,-1,0, 1,0 });
        v.insert(v.end(), { radius*c0,-hh,radius*s0, 0,-1,0, 0,0 });
    }

    model.vertexCount = (int)(v.size() / 8);
    model.hasIndices = false;

    glGenVertexArrays(1, &model.VAO);
    glGenBuffers(1, &model.VBO);
    glBindVertexArray(model.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, model.VBO);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(float), v.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
}

void Model::createQuad(Model& model, float w, float h) {
    float hw = w / 2, hh = h / 2;
    float v[] = {
        -hw, 0, -hh,  0,1,0,  0,0,
         hw, 0, -hh,  0,1,0,  1,0,
         hw, 0,  hh,  0,1,0,  1,1,
        -hw, 0, -hh,  0,1,0,  0,0,
         hw, 0,  hh,  0,1,0,  1,1,
        -hw, 0,  hh,  0,1,0,  0,1,
    };

    model.vertexCount = 6;
    model.hasIndices = false;

    glGenVertexArrays(1, &model.VAO);
    glGenBuffers(1, &model.VBO);
    glBindVertexArray(model.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, model.VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
}

void Model::createTableWithLegs(Model& model, float topW, float topD, float topH, float legW, float legH) {
    std::vector<float> v;

    auto addBox = [&](float cx, float cy, float cz, float bw, float bh, float bd) {
        float hw = bw / 2, hh = bh / 2, hd = bd / 2;
        // front
        addCuboidFace(v, cx-hw,cy-hh,cz+hd, cx+hw,cy-hh,cz+hd, cx+hw,cy+hh,cz+hd, cx-hw,cy+hh,cz+hd, 0,0,1);
        // back
        addCuboidFace(v, cx+hw,cy-hh,cz-hd, cx-hw,cy-hh,cz-hd, cx-hw,cy+hh,cz-hd, cx+hw,cy+hh,cz-hd, 0,0,-1);
        // top
        addCuboidFace(v, cx-hw,cy+hh,cz+hd, cx+hw,cy+hh,cz+hd, cx+hw,cy+hh,cz-hd, cx-hw,cy+hh,cz-hd, 0,1,0);
        // bottom
        addCuboidFace(v, cx-hw,cy-hh,cz-hd, cx+hw,cy-hh,cz-hd, cx+hw,cy-hh,cz+hd, cx-hw,cy-hh,cz+hd, 0,-1,0);
        // right
        addCuboidFace(v, cx+hw,cy-hh,cz+hd, cx+hw,cy-hh,cz-hd, cx+hw,cy+hh,cz-hd, cx+hw,cy+hh,cz+hd, 1,0,0);
        // left
        addCuboidFace(v, cx-hw,cy-hh,cz-hd, cx-hw,cy-hh,cz+hd, cx-hw,cy+hh,cz+hd, cx-hw,cy+hh,cz-hd, -1,0,0);
    };

    // table top
    float topY = legH + topH / 2.0f;
    addBox(0, topY, 0, topW, topH, topD);

    // 4 legs
    float legCenterY = legH / 2.0f;
    float lx = topW / 2.0f - legW / 2.0f - 0.05f;
    float lz = topD / 2.0f - legW / 2.0f - 0.05f;
    addBox(-lx, legCenterY, -lz, legW, legH, legW);
    addBox( lx, legCenterY, -lz, legW, legH, legW);
    addBox(-lx, legCenterY,  lz, legW, legH, legW);
    addBox( lx, legCenterY,  lz, legW, legH, legW);

    model.vertexCount = (int)(v.size() / 8);
    model.hasIndices = false;

    glGenVertexArrays(1, &model.VAO);
    glGenBuffers(1, &model.VBO);
    glBindVertexArray(model.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, model.VBO);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(float), v.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
}

void Model::createStoveWithLegs(Model& model, float topW, float topH, float topD, float legW, float legH) {
    std::vector<float> v;

    auto addBox = [&](float cx, float cy, float cz, float bw, float bh, float bd) {
        float hw = bw / 2, hh = bh / 2, hd = bd / 2;
        // front
        addCuboidFace(v, cx-hw,cy-hh,cz+hd, cx+hw,cy-hh,cz+hd, cx+hw,cy+hh,cz+hd, cx-hw,cy+hh,cz+hd, 0,0,1);
        // back
        addCuboidFace(v, cx+hw,cy-hh,cz-hd, cx-hw,cy-hh,cz-hd, cx-hw,cy+hh,cz-hd, cx+hw,cy+hh,cz-hd, 0,0,-1);
        // top
        addCuboidFace(v, cx-hw,cy+hh,cz+hd, cx+hw,cy+hh,cz+hd, cx+hw,cy+hh,cz-hd, cx-hw,cy+hh,cz-hd, 0,1,0);
        // bottom
        addCuboidFace(v, cx-hw,cy-hh,cz-hd, cx+hw,cy-hh,cz-hd, cx+hw,cy-hh,cz+hd, cx-hw,cy-hh,cz+hd, 0,-1,0);
        // right
        addCuboidFace(v, cx+hw,cy-hh,cz+hd, cx+hw,cy-hh,cz-hd, cx+hw,cy+hh,cz-hd, cx+hw,cy+hh,cz+hd, 1,0,0);
        // left
        addCuboidFace(v, cx-hw,cy-hh,cz-hd, cx-hw,cy-hh,cz+hd, cx-hw,cy+hh,cz+hd, cx-hw,cy+hh,cz-hd, -1,0,0);
    };

    // Stove top (cooking surface)
    float topY = legH + topH / 2.0f;
    addBox(0, topY, 0, topW, topH, topD);

    // 4 legs
    float legCenterY = legH / 2.0f;
    float lx = topW / 2.0f - legW / 2.0f - 0.05f;
    float lz = topD / 2.0f - legW / 2.0f - 0.05f;
    addBox(-lx, legCenterY, -lz, legW, legH, legW);
    addBox( lx, legCenterY, -lz, legW, legH, legW);
    addBox(-lx, legCenterY,  lz, legW, legH, legW);
    addBox( lx, legCenterY,  lz, legW, legH, legW);

    model.vertexCount = (int)(v.size() / 8);
    model.hasIndices = false;

    glGenVertexArrays(1, &model.VAO);
    glGenBuffers(1, &model.VBO);
    glBindVertexArray(model.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, model.VBO);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(float), v.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
}

void Model::createBottle(Model& model, float bodyRadius, float bodyHeight, float nozzleRadius, float nozzleHeight, int segments) {
    std::vector<float> v;

    // Bottle is upside-down: nozzle (cone) at bottom pointing down, body (cylinder) on top
    float bodyBot = nozzleHeight;
    float bodyTop = nozzleHeight + bodyHeight;

    for (int i = 0; i < segments; i++) {
        float a0 = 2.0f * (float)M_PI * i / segments;
        float a1 = 2.0f * (float)M_PI * (i + 1) / segments;
        float c0 = cosf(a0), s0 = sinf(a0);
        float c1 = cosf(a1), s1 = sinf(a1);

        // Body side
        v.insert(v.end(), { bodyRadius*c0, bodyBot, bodyRadius*s0, c0,0,s0, 0,0 });
        v.insert(v.end(), { bodyRadius*c1, bodyTop, bodyRadius*s1, c1,0,s1, 1,1 });
        v.insert(v.end(), { bodyRadius*c1, bodyBot, bodyRadius*s1, c1,0,s1, 1,0 });
        v.insert(v.end(), { bodyRadius*c0, bodyBot, bodyRadius*s0, c0,0,s0, 0,0 });
        v.insert(v.end(), { bodyRadius*c0, bodyTop, bodyRadius*s0, c0,0,s0, 0,1 });
        v.insert(v.end(), { bodyRadius*c1, bodyTop, bodyRadius*s1, c1,0,s1, 1,1 });

        // Body top cap
        v.insert(v.end(), { 0, bodyTop, 0, 0,1,0, 0.5f,0.5f });
        v.insert(v.end(), { bodyRadius*c1, bodyTop, bodyRadius*s1, 0,1,0, 1,0 });
        v.insert(v.end(), { bodyRadius*c0, bodyTop, bodyRadius*s0, 0,1,0, 0,0 });

        // Nozzle cone: tip at (0,0,0), base at nozzleHeight with bodyRadius
        float coneLen = sqrtf(bodyRadius*bodyRadius + nozzleHeight*nozzleHeight);
        float ny = bodyRadius / coneLen;
        float nr = nozzleHeight / coneLen;
        float nx0 = nr * c0, nz0 = nr * s0;
        float nx1 = nr * c1, nz1 = nr * s1;

        v.insert(v.end(), { 0, 0, 0, 0,-1,0, 0.5f,0.5f });
        v.insert(v.end(), { bodyRadius*c0, nozzleHeight, bodyRadius*s0, nx0,-ny,nz0, 0,0 });
        v.insert(v.end(), { bodyRadius*c1, nozzleHeight, bodyRadius*s1, nx1,-ny,nz1, 1,0 });
    }

    model.vertexCount = (int)(v.size() / 8);
    model.hasIndices = false;
    model.minY = 0;
    model.maxY = bodyTop;

    glGenVertexArrays(1, &model.VAO);
    glGenBuffers(1, &model.VBO);
    glBindVertexArray(model.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, model.VBO);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(float), v.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
}
