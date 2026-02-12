#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "../Header/Util.h"
#include "../Header/Button.h"
#include "../Header/LoadingBar.h"
#include "../Header/Camera.h"
#include "../Header/Model.h"
#include "../Header/Crosshair.h"

#include <iostream>
#include <thread>
#include <chrono>
#include <cmath>
#include <cstring>


bool orderPlaced = false;
bool burgerDone = false;
bool lightOn = true;
bool depthTestEnabled = true;
bool cullFaceEnabled = true;

Button* orderButton = nullptr;
Button* student = nullptr;
Button* endMessage = nullptr;
LoadingBar* loadingBar = nullptr;
Crosshair* crosshair = nullptr;

Camera* camera = nullptr;
bool cameraLocked = true; 

float lastMouseX = 0.0f, lastMouseY = 0.0f;
bool firstMouse = true;

Model* stoveModel = nullptr;
Model* tableModel = nullptr;
Model* pattyModel = nullptr;
Model* sauceModel1 = nullptr;
Model* sauceModel2 = nullptr;
Model* spillQuad = nullptr;
Model* lightModel = nullptr;
Model* lightswitchModel = nullptr;
Model* ketchupBottle = nullptr;
Model* mustardBottle = nullptr;

float stoveLightX = 0.0f, stoveLightY = 2.2f, stoveLightZ = 2.0f;
float tableLightX = 0.0f, tableLightY = 3.0f, tableLightZ = 2.0f;

Model* bunBottomModel = nullptr;   
Model* bunTopModel = nullptr;    
Model* meatModel = nullptr;        
Model* tomatoModel = nullptr;     
Model* picklesModel = nullptr;     
Model* onionModel = nullptr;       
Model* lettuceModel = nullptr;     
Model* cheeseModel = nullptr;      
Model* sauce1Model = nullptr;      
Model* sauce2Model = nullptr;      

float pattyX = 2.0f, pattyY = 1.5f, pattyZ = 0.0f;
float ingredientX = 2.0f, ingredientZ = 0.0f;
float stackY = 1.05f; 

int currentIngredientIndex = 0;
bool pattyPlaced = false;

float fryPattyX = 0.0f, fryPattyY = 1.6f, fryPattyZ = 2.0f;
float fryProgress = 0.0f;
float pattyColorR = 0.92f, pattyColorG = 0.55f, pattyColorB = 0.6f;

struct IngredientInfo {
    Model* model;
    float r, g, b;
    float x, y, z;
    float scale;
    bool placed;
    bool isSauce;
    int sauceType; // 1=kecap, 2=senf
    bool activated; 
};

std::vector<IngredientInfo> ingredients;
std::vector<IngredientInfo> spills;

float moveSpeed = 1.5f;

GLFWcursor* cursor;

unsigned int shader3d, shaderHud;
unsigned int orderTexture, studentTexture, endMessageTex;
unsigned int stoveTexture, tableTexture;

static void makeTranslation(float* mat, float x, float y, float z) {
    Camera::identityMatrix(mat);
    mat[12] = x; mat[13] = y; mat[14] = z;
}

static void makeTranslationScale(float* mat, float x, float y, float z, float sx, float sy, float sz) {
    memset(mat, 0, 16 * sizeof(float));
    mat[0] = sx; mat[5] = sy; mat[10] = sz; mat[15] = 1.0f;
    mat[12] = x; mat[13] = y; mat[14] = z;
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    if (cameraLocked) {
        firstMouse = true;
        return;
    }
    if (firstMouse) {
        lastMouseX = (float)xpos;
        lastMouseY = (float)ypos;
        firstMouse = false;
        return;
    }
    float xoff = (float)xpos - lastMouseX;
    float yoff = lastMouseY - (float)ypos;
    lastMouseX = (float)xpos;
    lastMouseY = (float)ypos;
    camera->processMouse(xoff, yoff);
}

bool checkRaySwitchIntersection(float rayOriginX, float rayOriginY, float rayOriginZ,
                                 float rayDirX, float rayDirY, float rayDirZ,
                                 float switchX, float switchY, float switchZ, float switchScale) {
    // Much larger collision radius for easier clicking
    float switchRadius = 1.2f * switchScale;
    
    float ocX = rayOriginX - switchX;
    float ocY = rayOriginY - switchY;
    float ocZ = rayOriginZ - switchZ;
    
    float a = rayDirX * rayDirX + rayDirY * rayDirY + rayDirZ * rayDirZ;
    float b = 2.0f * (ocX * rayDirX + ocY * rayDirY + ocZ * rayDirZ);
    float c = (ocX * ocX + ocY * ocY + ocZ * ocZ) - (switchRadius * switchRadius);
    
    float discriminant = b * b - 4 * a * c;
    
    if (discriminant < 0) return false;
    
    float t = (-b - sqrtf(discriminant)) / (2.0f * a);
    return t > 0 && t < 20.0f;  // Increased max distance too
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);
        int width, height;
        glfwGetWindowSize(window, &width, &height);
        
        if (!orderPlaced) {
            if (orderButton && orderButton->checkClick(xpos, ypos, width, height)) {
                orderPlaced = true;
                cameraLocked = false;
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
            }
        } else if (!cameraLocked) {
            // Ray is from camera front direction (center of screen)
            float fx, fy, fz;
            camera->getFrontVector(fx, fy, fz);
            
            if (checkRaySwitchIntersection(camera->posX, camera->posY, camera->posZ,
                                          fx, fy, fz,
                                          -2.5f, 1.5f, 2.5f, 0.15f)) {
                lightOn = !lightOn;
                std::cout << "Light switched " << (lightOn ? "ON" : "OFF") << std::endl;
            }
        }
    }
}

void setupIngredients() {
    float baseY = 1.05f;  
    float spawnX = 1.0f; 
    float spawnZ = 2.0f;
    ingredients.push_back({ bunBottomModel, 0.87f, 0.72f, 0.53f, spawnX, baseY, spawnZ, 0.3f, false, false, 0, false });
    ingredients.push_back({ meatModel, 0.55f, 0.27f, 0.07f, spawnX, baseY, spawnZ, 0.3f, false, false, 0, false });
    ingredients.push_back({ tomatoModel, 0.9f, 0.2f, 0.2f, spawnX, baseY, spawnZ, 0.08f, false, false, 0, false });
    ingredients.push_back({ ketchupBottle, 0.8f, 0.1f, 0.1f, spawnX, baseY, spawnZ, 1.0f, false, true, 1, false });
    ingredients.push_back({ mustardBottle, 0.85f, 0.75f, 0.1f, spawnX, baseY, spawnZ, 1.0f, false, true, 2, false });
    ingredients.push_back({ picklesModel, 0.4f, 0.6f, 0.2f, spawnX, baseY, spawnZ, 0.3f, false, false, 0, false });
    ingredients.push_back({ picklesModel, 0.4f, 0.6f, 0.2f, spawnX, baseY, spawnZ, 0.3f, false, false, 0, false });
    ingredients.push_back({ picklesModel, 0.4f, 0.6f, 0.2f, spawnX, baseY, spawnZ, 0.3f, false, false, 0, false });
    ingredients.push_back({ onionModel, 0.9f, 0.85f, 0.8f, spawnX, baseY, spawnZ, 0.3f, false, false, 0, false });
    ingredients.push_back({ lettuceModel, 0.2f, 0.7f, 0.2f, spawnX, baseY, spawnZ, 0.3f, false, false, 0, false });
    ingredients.push_back({ cheeseModel, 1.0f, 0.85f, 0.2f, spawnX, baseY, spawnZ, 0.3f, false, false, 0, false });
    ingredients.push_back({ bunTopModel, 0.87f, 0.72f, 0.53f, spawnX, baseY, spawnZ, 0.3f, false, false, 0, false });
}

void drawModel3D(Model* model, unsigned int shader, float x, float y, float z, float scale, float r, float g, float b) {
    float mat[16];
    makeTranslationScale(mat, x, y, z, scale, scale, scale);
    model->draw(shader, mat, r, g, b, 1.0f);
}

int main()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWmonitor* primaryMonitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(primaryMonitor);

    GLFWwindow* window = glfwCreateWindow(mode->width, mode->height, "Brza Hrana 3D", primaryMonitor, NULL);
    if (!window) return endProgram("Prozor nije uspeo da se kreira.");
    glfwMakeContextCurrent(window);

    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetCursorPosCallback(window, mouse_callback);

    glfwSetKeyCallback(window, [](GLFWwindow* w, int key, int scancode, int action, int mods) {
        if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
            glfwSetWindowShouldClose(w, true);
        }
        if (key == GLFW_KEY_3 && action == GLFW_PRESS) {
            depthTestEnabled = !depthTestEnabled;
        }
        if (key == GLFW_KEY_4 && action == GLFW_PRESS) {
            cullFaceEnabled = !cullFaceEnabled;
        }
    });

    if (glewInit() != GLEW_OK) return endProgram("GLEW nije uspeo da se inicijalizuje.");

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);

    glClearColor(0.05f, 0.05f, 0.08f, 1.0f);

    // Shaders
    shader3d = createShader("Shaders/basic3d.vert", "Shaders/basic3d.frag");
    shaderHud = createShader("Shaders/hud.vert", "Shaders/hud.frag");

    // Textures
    preprocessTexture(orderTexture, "Resources/order.png");
    preprocessTexture(studentTexture, "Resources/student.png");
    preprocessTexture(endMessageTex, "Resources/end.png");

    // Cursor
    cursor = loadImageToCursor("Resources/cursor.png");
    glfwSetCursor(window, cursor);

    // Camera
    camera = new Camera(0.0f, 2.5f, 6.0f);

    stoveModel = new Model();
    Model::createStoveWithLegs(*stoveModel, 2.0f, 0.8f, 1.5f, 0.1f, 0.5f);

    tableModel = new Model();
    Model::createTableWithLegs(*tableModel, 2.5f, 1.8f, 0.1f, 0.12f, 0.9f);

    pattyModel = new Model();
    Model::createCylinder(*pattyModel, 0.3f, 0.08f, 24);

    spillQuad = new Model();
    Model::createCylinder(*spillQuad, 0.2f, 0.005f, 16);  // flat circular disc for spills

    lightModel = new Model();
    Model::createCuboid(*lightModel, 0.3f, 0.3f, 0.3f);

    lightswitchModel = new Model();
    lightswitchModel->loadOBJ("Resources/lightswitch.obj");

    ketchupBottle = new Model();
    Model::createBottle(*ketchupBottle, 0.12f, 0.45f, 0.04f, 0.15f, 16);

    mustardBottle = new Model();
    Model::createBottle(*mustardBottle, 0.12f, 0.45f, 0.04f, 0.15f, 16);

    bunBottomModel = new Model();
    bunBottomModel->loadOBJ("Resources/donja.obj");
    bunBottomModel->invertWindingOrder();

    bunTopModel = new Model();
    bunTopModel->loadOBJ("Resources/gornja.obj");

    meatModel = new Model();
    meatModel->loadOBJ("Resources/pljeskavica.obj");

    tomatoModel = new Model();
    tomatoModel->loadOBJ("Resources/paradajz.obj");

    picklesModel = new Model();
    picklesModel->loadOBJ("Resources/krastavcic.obj");

    onionModel = new Model();
    onionModel->loadOBJ("Resources/luk.obj");

    lettuceModel = new Model();
    lettuceModel->loadOBJ("Resources/salata.obj");

    cheeseModel = new Model();
    cheeseModel->loadOBJ("Resources/sir.obj");

    sauce1Model = new Model();
    sauce1Model->loadOBJ("Resources/sos1.obj");

    sauce2Model = new Model();
    sauce2Model->loadOBJ("Resources/sos2.obj");

    orderButton = new Button(0.0f, 0.0f, 0.2f, 0.2f);
    student = new Button(0.8f, 0.9f, 0.2f, 0.1f);
    loadingBar = new LoadingBar(0.0f, 1.0f - 0.05f, 0.6f, 0.05f);
    endMessage = new Button(0.0f, 0.5f, 1.5f, 1.0f);
    crosshair = new Crosshair(0.015f);

    setupIngredients();

    const float targetFPS = 75.0f;
    float frameTime = 1.0f / targetFPS;
    float lastFrame = (float)glfwGetTime();

    int frameCount = 0;
    float lastTimeFPS = (float)glfwGetTime();

    float aspect = (float)mode->width / (float)mode->height;

    float stoveX = 0.0f, stoveY = 0.0f, stoveZ = 2.0f;
    float tableX = 0.0f, tableY = 0.0f, tableZ = 2.0f;
    float tableTopY = 0.9f + 0.1f; 

    float tableHalfW = 2.5f / 2.0f;
    float tableHalfD = 1.8f / 2.0f;

    while (!glfwWindowShouldClose(window))
    {
        float frameStart = (float)glfwGetTime();
        float currentTime = (float)glfwGetTime();
        float deltaTime = currentTime - lastFrame;
        lastFrame = currentTime;

        if (depthTestEnabled) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
        if (cullFaceEnabled) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (!cameraLocked) {
            camera->processKeyboard(window, deltaTime);
        }

        float view[16], proj[16];
        camera->getViewMatrix(view);
        Camera::perspectiveMatrix(proj, 60.0f, aspect, 0.1f, 100.0f);

        glUseProgram(shader3d);
        glUniformMatrix4fv(glGetUniformLocation(shader3d, "uView"), 1, GL_FALSE, view);
        glUniformMatrix4fv(glGetUniformLocation(shader3d, "uProjection"), 1, GL_FALSE, proj);
        glUniform1i(glGetUniformLocation(shader3d, "uLightOn"), lightOn ? 1 : 0);
        float lightPosX, lightPosY, lightPosZ;
        float lightR, lightG, lightB;
        if (orderPlaced && fryProgress >= 1.0f) {
            lightPosX = tableLightX; lightPosY = tableLightY; lightPosZ = tableLightZ;
            lightR = 0.7f; lightG = 0.65f; lightB = 0.6f;
        } else {
            lightPosX = stoveLightX; lightPosY = stoveLightY; lightPosZ = stoveLightZ;
            lightR = 0.8f; lightG = 0.85f; lightB = 0.75f;
        }

        glUniform3f(glGetUniformLocation(shader3d, "uLightPos"), lightPosX, lightPosY, lightPosZ);
        glUniform3f(glGetUniformLocation(shader3d, "uLightColor"), lightR, lightG, lightB);
        glUniform3f(glGetUniformLocation(shader3d, "uViewPos"), camera->posX, camera->posY, camera->posZ);
        glUniform1i(glGetUniformLocation(shader3d, "uIsLightSource"), 0);

        {
            glUniform1i(glGetUniformLocation(shader3d, "uIsLightSource"), 1);
            float lmat[16];
            makeTranslation(lmat, lightPosX, lightPosY, lightPosZ);
            if (lightOn)
                lightModel->draw(shader3d, lmat, 1.0f, 0.95f, 0.7f, 1.0f);
            else
                lightModel->draw(shader3d, lmat, 0.2f, 0.2f, 0.2f, 1.0f);
            glUniform1i(glGetUniformLocation(shader3d, "uIsLightSource"), 0);
        }

        if (!orderPlaced) {
            glDisable(GL_DEPTH_TEST);
            glUseProgram(shaderHud);
            glUniform1i(glGetUniformLocation(shaderHud, "uTexture0"), 0);
            orderButton->draw(shaderHud, orderTexture);
            student->draw(shaderHud, studentTexture);
            if (depthTestEnabled) glEnable(GL_DEPTH_TEST);
        }
        else {
            if (fryProgress < 1.0f) {
                float stoveMat[16];
                makeTranslation(stoveMat, stoveY, stoveY, stoveZ);
                stoveModel->draw(shader3d, stoveMat, 0.3f, 0.3f, 0.35f, 1.0f);

                if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) fryPattyZ -= moveSpeed * deltaTime;
                if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) fryPattyZ += moveSpeed * deltaTime;
                if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) fryPattyX -= moveSpeed * deltaTime;
                if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) fryPattyX += moveSpeed * deltaTime;
                if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) fryPattyY += moveSpeed * deltaTime;
                if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) fryPattyY -= moveSpeed * deltaTime;

                float stoveHalfW = 1.0f;  
                float stoveHalfD = 0.75f;  

                float stoveTopY = stoveY + 0.5f + 0.8f;

                if (fryPattyY < stoveTopY + 0.1f) {
                    fryPattyY = stoveTopY + 0.1f;
                }
                float pattyR = 0.3f;
                if (fryPattyX - pattyR < stoveX - stoveHalfW)
                    fryPattyX = stoveX - stoveHalfW + pattyR;
                if (fryPattyX + pattyR > stoveX + stoveHalfW)
                    fryPattyX = stoveX + stoveHalfW - pattyR;
                if (fryPattyZ - pattyR < stoveZ - stoveHalfD)
                    fryPattyZ = stoveZ - stoveHalfD + pattyR;
                if (fryPattyZ + pattyR > stoveZ + stoveHalfD)
                    fryPattyZ = stoveZ + stoveHalfD - pattyR;
                if (fryPattyY > stoveTopY + 2.0f)
                    fryPattyY = stoveTopY + 2.0f;

                bool onStove = (fryPattyY <= stoveTopY + 0.2f);

                if (onStove) {
                    fryProgress += deltaTime * 0.15f;
                    if (fryProgress > 1.0f) fryProgress = 1.0f;

                    float rStart = 0.92f, gStart = 0.55f, bStart = 0.60f;
                    float rEnd = 0.30f, gEnd = 0.15f, bEnd = 0.05f;
                    pattyColorR = rStart + (rEnd - rStart) * fryProgress;
                    pattyColorG = gStart + (gEnd - gStart) * fryProgress;
                    pattyColorB = bStart + (bEnd - bStart) * fryProgress;
                }

                drawModel3D(pattyModel, shader3d, fryPattyX, fryPattyY, fryPattyZ, 1.0f, pattyColorR, pattyColorG, pattyColorB);

                float switchColor = lightOn ? 0.9f : 0.3f;
                drawModel3D(lightswitchModel, shader3d, -2.5f, 1.5f, 2.5f, 0.15f, switchColor, switchColor, switchColor);

                glDisable(GL_DEPTH_TEST);
                glUseProgram(shaderHud);
                glUniform1i(glGetUniformLocation(shaderHud, "uTexture0"), 0);
                loadingBar->progress = fryProgress;
                loadingBar->draw(shaderHud);
                if (depthTestEnabled) glEnable(GL_DEPTH_TEST);

            }
            else {
                burgerDone = true;

                float tableMat[16];
                makeTranslation(tableMat, tableX, tableY, tableZ);
                tableModel->draw(shader3d, tableMat, 0.6f, 0.4f, 0.25f, 1.0f);

                float switchColor = lightOn ? 0.9f : 0.3f;
                drawModel3D(lightswitchModel, shader3d, -2.5f, 1.5f, 2.5f, 0.15f, switchColor, switchColor, switchColor);

                float currentStackY = tableTopY;
                for (int i = 0; i < (int)ingredients.size(); i++) {
                    if (i >= currentIngredientIndex) break;
                    if (!ingredients[i].placed) continue;
                    if (ingredients[i].isSauce) continue;

                    if (ingredients[i].model == picklesModel) {
                        int pickleIdx = 0;
                        for (int j = 0; j < i; j++) {
                            if (ingredients[j].model == picklesModel && ingredients[j].placed && !ingredients[j].isSauce)
                                pickleIdx++;
                        }
                        
                        if (pickleIdx > 0) continue;
                        
                        float tri1X = tableX + 0.15f;
                        float tri1Z = tableZ + 0.12f;
                        float tri2X = tableX - 0.15f;
                        float tri2Z = tableZ + 0.12f;
                        float tri3X = tableX;
                        float tri3Z = tableZ - 0.15f;
                        
                        float modelMinScaled = ingredients[i].model->minY * ingredients[i].scale;
                        float drawY = currentStackY - modelMinScaled;
                        
                        drawModel3D(ingredients[i].model, shader3d, tri1X, drawY, tri1Z,
                            ingredients[i].scale, ingredients[i].r, ingredients[i].g, ingredients[i].b);
                        drawModel3D(ingredients[i].model, shader3d, tri2X, drawY, tri2Z,
                            ingredients[i].scale, ingredients[i].r, ingredients[i].g, ingredients[i].b);
                        drawModel3D(ingredients[i].model, shader3d, tri3X, drawY, tri3Z,
                            ingredients[i].scale, ingredients[i].r, ingredients[i].g, ingredients[i].b);
                        
                        float modelH = (ingredients[i].model->maxY - ingredients[i].model->minY) * ingredients[i].scale;
                        currentStackY += modelH;
                        continue;
                    }

                    float drawX = tableX;
                    float drawZ = tableZ;

                    float modelMinScaled = ingredients[i].model->minY * ingredients[i].scale;
                    float drawY = currentStackY - modelMinScaled;
                    drawModel3D(ingredients[i].model, shader3d,
                        drawX, drawY, drawZ,
                        ingredients[i].scale,
                        ingredients[i].r, ingredients[i].g, ingredients[i].b);
                    float modelH = (ingredients[i].model->maxY - ingredients[i].model->minY) * ingredients[i].scale;
                    currentStackY += modelH;
                }

                glDisable(GL_CULL_FACE);
                glUseProgram(shader3d);
                for (auto& s : spills) {
                    float mat[16];
                    makeTranslationScale(mat, s.x, s.y + 0.01f, s.z, 0.8f, 1.0f, 0.8f);
                    s.model->draw(shader3d, mat, s.r, s.g, s.b, 1.0f);
                }
                if (cullFaceEnabled) glEnable(GL_CULL_FACE);

                if (currentIngredientIndex < (int)ingredients.size()) {
                    auto& active = ingredients[currentIngredientIndex];

                    if (!active.activated) {
                        active.y = currentStackY;
                        active.x = tableX + 1.0f;
                        active.z = tableZ;
                        active.activated = true;
                    }

                    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) active.z -= moveSpeed * deltaTime;
                    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) active.z += moveSpeed * deltaTime;
                    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) active.x -= moveSpeed * deltaTime;
                    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) active.x += moveSpeed * deltaTime;
                    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) active.y += moveSpeed * deltaTime;
                    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) active.y -= moveSpeed * deltaTime;


                    if (active.isSauce) {
                        float sauceDrawY = active.y - active.model->minY * active.scale;
                        drawModel3D(active.model, shader3d,
                            active.x, sauceDrawY, active.z,
                            active.scale,
                            active.r, active.g, active.b);

                        static bool eWasPressed = false;
                        bool eNow = (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS);
                        if (eNow && !eWasPressed) {
                            float dist = sqrtf((active.x - tableX) * (active.x - tableX) +
                                (active.z - tableZ) * (active.z - tableZ));

                            IngredientInfo spill;
                            spill.model = spillQuad;
                            spill.r = active.r;
                            spill.g = active.g;
                            spill.b = active.b;
                            spill.scale = 1.0f;
                            spill.placed = true;
                            spill.isSauce = true;
                            spill.sauceType = active.sauceType;
                            spill.activated = true;

                            if (dist < 0.5f) {
                                float spillOffsetX = 0.0f;
                                float spillOffsetZ = 0.0f;
                                if (active.sauceType == 1) {
                                    spillOffsetX = -0.12f;
                                    spillOffsetZ = 0.08f;
                                } else if (active.sauceType == 2) {
                                    spillOffsetX = 0.12f;
                                    spillOffsetZ = -0.08f;
                                }
                                spill.x = tableX + spillOffsetX;
                                spill.y = currentStackY;
                                spill.z = tableZ + spillOffsetZ;
                                spills.push_back(spill);
                                active.placed = true;
                                currentIngredientIndex++;
                            } else {
                                bool onTable = (active.x >= tableX - tableHalfW && active.x <= tableX + tableHalfW &&
                                               active.z >= tableZ - tableHalfD && active.z <= tableZ + tableHalfD);
                                spill.x = active.x;
                                spill.y = onTable ? tableTopY : 0.0f;
                                spill.z = active.z;
                                spills.push_back(spill);
                            }
                        }
                        eWasPressed = eNow;
                    }
                    else if (currentIngredientIndex == 5 && active.model == picklesModel) {
                        float activeDrawY = active.y - active.model->minY * active.scale;
                        
                        float tri1X = active.x + 0.15f;
                        float tri1Z = active.z + 0.12f;
                        float tri2X = active.x - 0.15f;
                        float tri2Z = active.z + 0.12f;
                        float tri3X = active.x;
                        float tri3Z = active.z - 0.15f;
                        
                        drawModel3D(active.model, shader3d, tri1X, activeDrawY, tri1Z,
                            active.scale, active.r, active.g, active.b);
                        drawModel3D(active.model, shader3d, tri2X, activeDrawY, tri2Z,
                            active.scale, active.r, active.g, active.b);
                        drawModel3D(active.model, shader3d, tri3X, activeDrawY, tri3Z,
                            active.scale, active.r, active.g, active.b);
                    }
                    else {
                        float activeDrawY = active.y - active.model->minY * active.scale;
                        drawModel3D(active.model, shader3d,
                            active.x, activeDrawY, active.z,
                            active.scale,
                            active.r, active.g, active.b);
                    }
                    
                    if (!active.isSauce) {
                        float dist = sqrtf((active.x - tableX) * (active.x - tableX) +
                            (active.z - tableZ) * (active.z - tableZ));
                        if (dist < 0.3f) {
                            active.placed = true;
                            if (currentIngredientIndex == 5) {
                                if (currentIngredientIndex + 1 < (int)ingredients.size())
                                    ingredients[currentIngredientIndex + 1].placed = true;
                                if (currentIngredientIndex + 2 < (int)ingredients.size())
                                    ingredients[currentIngredientIndex + 2].placed = true;
                                currentIngredientIndex += 3;
                            } else {
                                currentIngredientIndex++;
                            }
                        }
                    }
                }
            }

            glDisable(GL_DEPTH_TEST);
            glUseProgram(shaderHud);
            glUniform1i(glGetUniformLocation(shaderHud, "uTexture0"), 0);
            student->draw(shaderHud, studentTexture);
            crosshair->draw(shaderHud);

            if (currentIngredientIndex >= (int)ingredients.size()) {
                endMessage->draw(shaderHud, endMessageTex);
                cameraLocked = true;
                glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            }

            if (depthTestEnabled) glEnable(GL_DEPTH_TEST);
        }

        // FPS counter
        frameCount++;
        double now = glfwGetTime();
        if (now - lastTimeFPS >= 1.0) {
            std::cout << "FPS: " << frameCount << std::endl;
            frameCount = 0;
            lastTimeFPS = (float)now;
        }

        glfwSwapBuffers(window);
        glfwPollEvents();

        // Frame limiter (75 FPS)
        double endFrame = glfwGetTime();
        double delta = endFrame - frameStart;
        while (delta < frameTime) {
            delta = glfwGetTime() - frameStart;
        }
    }

    delete orderButton;
    delete student;
    delete endMessage;
    delete loadingBar;
    delete crosshair;
    delete camera;
    delete stoveModel;
    delete tableModel;
    delete pattyModel;
    delete spillQuad;
    delete lightModel;
    delete lightswitchModel;
    delete ketchupBottle;
    delete mustardBottle;
    delete bunBottomModel;
    delete bunTopModel;
    delete meatModel;
    delete tomatoModel;
    delete picklesModel;
    delete onionModel;
    delete lettuceModel;
    delete cheeseModel;
    delete sauce1Model;
    delete sauce2Model;

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
