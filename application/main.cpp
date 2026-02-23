#if defined (__APPLE__)
#define GLFW_INCLUDE_GLCOREARB
#define GL_SILENCE_DEPRECATION
#else
#define GLEW_STATIC
#include <GL/glew.h>
#endif

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Window.h"
#include "Shader.hpp"
#include "Camera.hpp"
#include "Model3D.hpp"
#include "SkyBox.hpp"

#include <iostream>
#include <vector>

// window
gps::Window myWindow;
int retina_width, retina_height;
const unsigned int SHADOW_WIDTH = 4096;
const unsigned int SHADOW_HEIGHT = 4096;

// matrices
glm::mat4 model;
glm::mat4 view;
glm::mat4 projection;
glm::mat3 normalMatrix;

// light parameters
glm::vec3 lightDir;
glm::vec3 lightColor;
float lightAngle = 0.0f;
glm::mat4 lightRotation;

// shader uniform locations
GLint modelLoc;
GLint viewLoc;
GLint projectionLoc;
GLint normalMatrixLoc;
GLint lightDirLoc;
GLint lightColorLoc;
GLint lightSpaceMatrixLoc;
GLint shadowMapLoc;
GLint skyboxTimeLoc;
GLint skyboxLightColorLoc;
GLint fogColorLoc;
GLint pointLightPosLoc;
GLint pointLightColorLoc;
GLint spotLightPosLoc;
GLint spotLightDirLoc;
GLint spotLightColorLoc;

// shadow mapping
GLuint shadowMapFBO;
GLuint depthMapTexture;
bool showDepthMap = false;

// camera
gps::Camera myCamera(
    glm::vec3(0.0f, 125.0f, 200.0f),
    glm::vec3(0.0f, 0.0f, -10.0f),
    glm::vec3(0.0f, 1.0f, 0.0f));

GLfloat cameraSpeed = 25.0f;
GLboolean pressedKeys[1024];

// camera modes
enum CameraMode {
    FREE_CAM,      // WASD moves camera freely
    FIRST_PERSON,  // WASD moves Knight, Camera in head
    THIRD_PERSON   // WASD moves Knight, Camera behind
};

CameraMode cameraMode = FREE_CAM; // Start in free cam

// knight position
glm::vec3 characterPosition = glm::vec3(0.0f, 0.0f, 0.0f);
float characterRotation = 0.0f;

// mouse
bool firstMouse = true;
float yaw = -90.0f;
float pitch = 0.0f;
float sensitivity = 0.1f;
float lastX, lastY;

// 3d models
gps::Model3D islandMain;
gps::Model3D islandSmall;
gps::Model3D bridge;
gps::Model3D castleMain;
gps::Model3D dragon;
gps::Model3D island1;
gps::Model3D island2;
gps::Model3D portal;
gps::Model3D crystal;
gps::Model3D knight;

GLfloat angle = 0.0f;

// skybox
gps::SkyBox mySkyBox;

// shaders
gps::Shader myBasicShader;
gps::Shader depthMapShader;
gps::Shader skyboxShader;
gps::Shader lightShader;

// render mode
enum RenderMode {
    SOLID,
    WIREFRAME,
    POINTS
};

RenderMode renderMode = SOLID;

// animation
bool animationActive = false;
float animationTime = 0.0f;
float animationDuration = 30.0f;
float dragonAngle = 0.0f;
float islandTime = 0.0f;

std::vector<glm::vec3> cameraPath = {
    glm::vec3(0.0f, 125.0f, 200.0f),     // Start high in front of the castle
    glm::vec3(150.0f, 125.0f, 0.0f),     // Fly out to the far right
    glm::vec3(100.0f, 125.0f, -100.0f),  // Circle behind the castle
    glm::vec3(0.0f, 100.0f, -300.0f),   // Far back (high up)
    glm::vec3(-100.0f, 125.0f, -100.0f), // Circle round the left back
    glm::vec3(-150.0f, 125.0f, 0.0f),    // Fly out to the far left
    glm::vec3(0.0f, 125.0f, 200.0f)      // Return to start
};

GLenum glCheckError_(const char* file, int line)
{
    GLenum errorCode;
    while ((errorCode = glGetError()) != GL_NO_ERROR) {
        std::string error;
        switch (errorCode) {
        case GL_INVALID_ENUM: error = "INVALID_ENUM"; break;
        case GL_INVALID_VALUE: error = "INVALID_VALUE"; break;
        case GL_INVALID_OPERATION: error = "INVALID_OPERATION"; break;
        case GL_OUT_OF_MEMORY: error = "OUT_OF_MEMORY"; break;
        case GL_INVALID_FRAMEBUFFER_OPERATION: error = "INVALID_FRAMEBUFFER_OPERATION"; break;
        }
        std::cout << error << " | " << file << " (" << line << ")" << std::endl;
    }
    return errorCode;
}
#define glCheckError() glCheckError_(__FILE__, __LINE__)

glm::vec3 catmullRom(glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3, float t) {
    float t2 = t * t;
    float t3 = t2 * t;
    return 0.5f * (
        2.0f * p1 +
        (-p0 + p2) * t +
        (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2 +
        (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3
        );
}

glm::vec3 getPositionOnPath(float t) {
    int numPoints = cameraPath.size();
    float scaledT = t * (numPoints - 1);
    int segment = (int)scaledT;
    float localT = scaledT - segment;
    int p0 = (segment - 1 + numPoints) % numPoints;
    int p1 = segment % numPoints;
    int p2 = (segment + 1) % numPoints;
    int p3 = (segment + 2) % numPoints;
    return catmullRom(cameraPath[p0], cameraPath[p1], cameraPath[p2], cameraPath[p3], localT);
}

void updateCameraAnimation(float deltaTime) {
    if (animationActive) {
        animationTime += deltaTime;
        if (animationTime >= animationDuration) animationTime = 0.0f;
        float normalizedTime = animationTime / animationDuration;
        glm::vec3 newPosition = getPositionOnPath(normalizedTime);
        glm::vec3 center = glm::vec3(0.0f, 1.0f, 0.0f);
        myCamera.animateAlongPath(newPosition, center);
        view = myCamera.getViewMatrix();
        normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
    }
    dragonAngle += deltaTime * 10.0f;
    if (dragonAngle > 360.0f) dragonAngle -= 360.0f;
    islandTime += deltaTime;
}

void processMovement(float deltaTime) {
    if (animationActive) return;

    float crtSpeed = deltaTime * cameraSpeed;

	// free camera movement
    if (cameraMode == FREE_CAM) {
        if (pressedKeys[GLFW_KEY_W]) myCamera.move(gps::MOVE_FORWARD, crtSpeed);
        if (pressedKeys[GLFW_KEY_S]) myCamera.move(gps::MOVE_BACKWARD, crtSpeed);
        if (pressedKeys[GLFW_KEY_A]) myCamera.move(gps::MOVE_LEFT, crtSpeed);
        if (pressedKeys[GLFW_KEY_D]) myCamera.move(gps::MOVE_RIGHT, crtSpeed);
    }
	// first and third person camera movement
    else {
        glm::vec3 direction;
        direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        direction.y = 0.0f;
        direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
        glm::vec3 front = glm::normalize(direction);
        glm::vec3 right = glm::normalize(glm::cross(front, glm::vec3(0.0f, 1.0f, 0.0f)));

        glm::vec3 movement(0.0f);
        if (pressedKeys[GLFW_KEY_W]) movement += front;
        if (pressedKeys[GLFW_KEY_S]) movement -= front;
        if (pressedKeys[GLFW_KEY_A]) movement -= right;
        if (pressedKeys[GLFW_KEY_D]) movement += right;

        if (glm::length(movement) > 0.0f) {
            movement = glm::normalize(movement) * crtSpeed;
            characterPosition += movement;
        }
        characterRotation = -yaw - 90.0f;
    }

    if (pressedKeys[GLFW_KEY_Q]) {
        angle -= 1.0f;
        model = glm::rotate(glm::mat4(1.0f), glm::radians(angle), glm::vec3(0, 1, 0));
        normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
    }
    if (pressedKeys[GLFW_KEY_E]) {
        angle += 1.0f;
        model = glm::rotate(glm::mat4(1.0f), glm::radians(angle), glm::vec3(0, 1, 0));
        normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
    }
}

void updateCameraPosition() {
    if (animationActive) return;
    if (cameraMode == FREE_CAM) return;

    if (cameraMode == FIRST_PERSON) {
        glm::vec3 eyePos = characterPosition + glm::vec3(0.0f, 1.8f, 0.0f);
        myCamera.setPosition(eyePos);
    }
    else if (cameraMode == THIRD_PERSON) {
        float distance = 4.0f;
        float height = 2.0f;
        float charFacingAngle = -characterRotation - 90.0f;
        float offsetAngle = glm::radians(charFacingAngle + 180.0f);
        glm::vec3 offset = glm::vec3(
            cos(offsetAngle) * distance,
            height,
            sin(offsetAngle) * distance
        );

        glm::vec3 cameraPos = characterPosition + offset;
        myCamera.setPosition(cameraPos);

        glm::vec3 targetPos = characterPosition + glm::vec3(0.0f, 1.5f, 0.0f);
        myCamera.animateAlongPath(cameraPos, targetPos);
    }
}

void updateDayNightCycle() {
    lightAngle = (float)glfwGetTime() * 5.0f;

    glm::mat4 rotateLight = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 0.0f, 1.0f));
    lightDir = glm::vec3(rotateLight * glm::vec4(0.0f, 1.0f, 0.0f, 0.0f));
    lightDir = glm::normalize(lightDir);

    if (lightDir.y > 0.2f) {
        // Day
        lightColor = glm::vec3(0.85f, 0.85f, 1.0f);
    }
    else if (lightDir.y > -0.2f) {
        // Sunset
        lightColor = glm::vec3(0.9f, 0.2f, 0.8f);
    }
    else {
        // Night
        lightColor = glm::vec3(0.15f, 0.05f, 0.35f);
    }
}

void initShadowMapping() {
    glGenFramebuffers(1, &shadowMapFBO);
    glGenTextures(1, &depthMapTexture);
    glBindTexture(GL_TEXTURE_2D, depthMapTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMapTexture, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Shadow mapping FBO not complete!" << std::endl;
    }
}

glm::mat4 computeLightSpaceTrMatrix() {
    glm::vec3 rotatedLightDir = glm::inverseTranspose(glm::mat3(lightRotation)) * lightDir;
    glm::mat4 lightView = glm::lookAt(rotatedLightDir * 300.0f, glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 lightProjection = glm::ortho(-150.0f, 150.0f, -150.0f, 150.0f, 0.1f, 600.0f);
    return lightProjection * lightView;
}

void windowResizeCallback(GLFWwindow* window, int width, int height) {
    if (width == 0 || height == 0) return;
    retina_width = width;
    retina_height = height;
    glViewport(0, 0, width, height);
    projection = glm::perspective(glm::radians(45.0f), (float)width / (float)height, 0.1f, 100.0f);
    myBasicShader.useShaderProgram();
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
}

void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mode) {
    if (key == GLFW_KEY_LEFT_ALT && action == GLFW_PRESS) {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    }

    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GL_TRUE);
    }

    if (key == GLFW_KEY_C && action == GLFW_PRESS) {
        if (cameraMode == FREE_CAM) {
            cameraMode = FIRST_PERSON;
            std::cout << "Mode: First Person" << std::endl;
        }
        else if (cameraMode == FIRST_PERSON) {
            cameraMode = THIRD_PERSON;
            std::cout << "Mode: Third Person" << std::endl;
        }
        else {
            cameraMode = FREE_CAM;
            std::cout << "Mode: Free Camera" << std::endl;
        }
    }

    if (key == GLFW_KEY_0 && action == GLFW_PRESS) {
        animationActive = !animationActive;
        if (animationActive) animationTime = 0.0f;
    }

    if (key == GLFW_KEY_M && action == GLFW_PRESS) {
        showDepthMap = !showDepthMap;
    }

    if (action == GLFW_PRESS) {
        switch (key) {
        case GLFW_KEY_1: renderMode = SOLID; break;
        case GLFW_KEY_2: renderMode = WIREFRAME; break;
        case GLFW_KEY_3: renderMode = POINTS; break;
        }
    }

    if (key >= 0 && key < 1024) {
        if (action == GLFW_PRESS) pressedKeys[key] = true;
        else if (action == GLFW_RELEASE) pressedKeys[key] = false;
    }
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        firstMouse = true;
    }
}

void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
    if (animationActive) return;
    if (glfwGetInputMode(window, GLFW_CURSOR) != GLFW_CURSOR_DISABLED) return;
    if (firstMouse) { lastX = (float)xpos; lastY = (float)ypos; firstMouse = false; return; }
    float xoffset = (float)xpos - lastX;
    float yoffset = lastY - (float)ypos;
    lastX = (float)xpos;
    lastY = (float)ypos;
    xoffset *= sensitivity;
    yoffset *= sensitivity;
    yaw += xoffset;
    pitch += yoffset;
    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;
    myCamera.rotate(pitch, yaw);
    view = myCamera.getViewMatrix();
    normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
}

void initOpenGLWindow() {
    myWindow.Create(1024, 768, "OpenGL Project - Hanging Castle");
    retina_width = myWindow.getWindowDimensions().width;
    retina_height = myWindow.getWindowDimensions().height;
    glfwSetInputMode(myWindow.getWindow(), GLFW_CURSOR, GLFW_CURSOR_NORMAL);
}

void setWindowCallbacks() {
    glfwSetWindowSizeCallback(myWindow.getWindow(), windowResizeCallback);
    glfwSetKeyCallback(myWindow.getWindow(), keyboardCallback);
    glfwSetCursorPosCallback(myWindow.getWindow(), mouseCallback);
    glfwSetMouseButtonCallback(myWindow.getWindow(), mouseButtonCallback);
}

void initOpenGLState() {
    glClearColor(0.7f, 0.7f, 0.7f, 1.0f);
    glViewport(0, 0, myWindow.getWindowDimensions().width, myWindow.getWindowDimensions().height);
    glEnable(GL_FRAMEBUFFER_SRGB);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
}

void initModels() {
    islandMain.LoadModel("models/island_main/island_main.obj");
    islandSmall.LoadModel("models/island_small/island_small.obj");
    bridge.LoadModel("models/bridge/bridge.obj");
    castleMain.LoadModel("models/castle/castle.obj");
    crystal.LoadModel("models/crystal/crystal.obj");
    portal.LoadModel("models/portal/portal.obj");
    dragon.LoadModel("models/dragon/dragon.obj");
    island1.LoadModel("models/island1/island1.obj");
    island2.LoadModel("models/island2/island2.obj");
    knight.LoadModel("models/knight/knight.obj");
}

void initSkyBox() {
    std::vector<const GLchar*> faces;
    faces.push_back("skybox/px.png");
    faces.push_back("skybox/nx.png");
    faces.push_back("skybox/py.png");
    faces.push_back("skybox/ny.png");
    faces.push_back("skybox/pz.png");
    faces.push_back("skybox/nz.png");
    mySkyBox.Load(faces);
}

void initShaders() {
    myBasicShader.loadShader("shaders/basic.vert", "shaders/basic.frag");
    myBasicShader.useShaderProgram();
    depthMapShader.loadShader("shaders/depthMap.vert", "shaders/depthMap.frag");
    depthMapShader.useShaderProgram();
    skyboxShader.loadShader("shaders/skyboxShader.vert", "shaders/skyboxShader.frag");
    skyboxShader.useShaderProgram();
    lightShader.loadShader("shaders/lightCube.vert", "shaders/lightCube.frag");
    lightShader.useShaderProgram();
}

void initUniforms() {
    myBasicShader.useShaderProgram();

    model = glm::rotate(glm::mat4(1.0f), glm::radians(angle), glm::vec3(0.0f, 1.0f, 0.0f));
    modelLoc = glGetUniformLocation(myBasicShader.shaderProgram, "model");
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));

    view = myCamera.getViewMatrix();
    viewLoc = glGetUniformLocation(myBasicShader.shaderProgram, "view");
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

    normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
    normalMatrixLoc = glGetUniformLocation(myBasicShader.shaderProgram, "normalMatrix");
    glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrix));

    projection = glm::perspective(glm::radians(45.0f), (float)myWindow.getWindowDimensions().width / (float)myWindow.getWindowDimensions().height, 0.1f, 100.0f);
    projectionLoc = glGetUniformLocation(myBasicShader.shaderProgram, "projection");
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

    lightDir = glm::normalize(glm::vec3(1.0f, 1.0f, 1.0f));
    lightDirLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightDir");
    glUniform3fv(lightDirLoc, 1, glm::value_ptr(lightDir));

    lightColor = glm::vec3(1.0f, 1.0f, 1.0f);
    lightColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightColor");
    glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));

    lightSpaceMatrixLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightSpaceMatrix");
    shadowMapLoc = glGetUniformLocation(myBasicShader.shaderProgram, "shadowMap");
    fogColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "fogColor");

    pointLightPosLoc = glGetUniformLocation(myBasicShader.shaderProgram, "pointLightPos");
    pointLightColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "pointLightColor");

    spotLightPosLoc = glGetUniformLocation(myBasicShader.shaderProgram, "spotLightPos");
    spotLightDirLoc = glGetUniformLocation(myBasicShader.shaderProgram, "spotLightDir");
    spotLightColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "spotLightColor");

    skyboxShader.useShaderProgram();
    skyboxTimeLoc = glGetUniformLocation(skyboxShader.shaderProgram, "time");
    skyboxLightColorLoc = glGetUniformLocation(skyboxShader.shaderProgram, "lightColor");
}

void drawModel(gps::Model3D& modelObj, gps::Shader& shader, glm::mat4 modelMatrix) {
    glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(modelMatrix));
    if (shader.shaderProgram == myBasicShader.shaderProgram) {
        glm::mat3 normMat = glm::mat3(glm::inverseTranspose(view * modelMatrix));
        glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normMat));
    }
    modelObj.Draw(shader);
}

void drawSingleDragon(gps::Shader& shader, float angleOffset, float height, float radius) {
    glm::mat4 m = glm::mat4(1.0f);
    m = glm::rotate(m, glm::radians(dragonAngle + angleOffset), glm::vec3(0.0f, 1.0f, 0.0f));
    m = glm::translate(m, glm::vec3(0.0f, height, radius));
    m = glm::scale(m, glm::vec3(0.5f, 0.5f, 0.5f));
    m = glm::rotate(m, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    m = glm::rotate(m, glm::radians(15.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    drawModel(dragon, shader, m);
}

void renderAllModels(gps::Shader& shader) {
    glm::mat4 m = glm::mat4(1.0f);

    drawModel(islandMain, shader, m);
    drawModel(islandSmall, shader, m);
    drawModel(bridge, shader, m);
    drawModel(crystal, shader, m);
    drawModel(portal, shader, m);

    glDisable(GL_CULL_FACE);
    drawModel(castleMain, shader, m);
    glEnable(GL_CULL_FACE);

    //animation variables
    float floatAmplitude = 5.0f;
    float floatSpeed = 2.0f;
    float yOffset1 = sin(islandTime * floatSpeed) * floatAmplitude;
    float yOffset2 = sin((islandTime * floatSpeed) + 2.0f) * floatAmplitude;

	//island 1
    m = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -2.0f + yOffset1, 0.0f));
    m = glm::scale(m, glm::vec3(2.0f));
    drawModel(island1, shader, m);

	//island 2
    m = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, yOffset2, 0.0f));
    m = glm::scale(m, glm::vec3(2.0f));
    drawModel(island2, shader, m); 

	//bridge triggered dragon
    glm::vec3 bridgeTrigger = glm::vec3(0.0f, 0.0f, 190.0f);
    float distance = glm::length(characterPosition - bridgeTrigger);

    if (distance < 25.0f) {
        m = glm::mat4(1.0f);
        m = glm::translate(m, bridgeTrigger);
        m = glm::rotate(m, glm::radians(-90.0f), glm::vec3(0, 1, 0));

        m = glm::scale(m, glm::vec3(0.75f));
        drawModel(dragon, shader, m);
    }

	//knight character
    glDisable(GL_CULL_FACE);
    m = glm::mat4(1.0f);
    m = glm::translate(m, characterPosition);
    m = glm::rotate(m, glm::radians(characterRotation), glm::vec3(0.0f, 1.0f, 0.0f));
    drawModel(knight, shader, m);
    glEnable(GL_CULL_FACE);

	//flying dragons
    glDisable(GL_CULL_FACE);
    drawSingleDragon(shader, 0.0f, 56.0f, 63.0f);
    drawSingleDragon(shader, 120.0f, 58.0f, 65.0f);
    drawSingleDragon(shader, 240.0f, 54.0f, 67.0f);
    glEnable(GL_CULL_FACE);
}

void renderDepthMap() {
    depthMapShader.useShaderProgram();
    glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glClear(GL_DEPTH_BUFFER_BIT);

    glUniformMatrix4fv(glGetUniformLocation(depthMapShader.shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(glm::mat4(1.0f)));

    glm::mat4 lightSpaceMatrix = computeLightSpaceTrMatrix();
    glUniformMatrix4fv(glGetUniformLocation(depthMapShader.shaderProgram, "lightSpaceMatrix"), 1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));

    renderAllModels(depthMapShader);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void renderScene() {
    switch (renderMode) {
    case SOLID: glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); break;
    case WIREFRAME: glPolygonMode(GL_FRONT_AND_BACK, GL_LINE); break;
    case POINTS: glPolygonMode(GL_FRONT_AND_BACK, GL_POINT); break;
    }

    updateDayNightCycle();

    renderDepthMap();

    glViewport(0, 0, retina_width, retina_height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    myBasicShader.useShaderProgram();

    //send Day/Night Globals
    lightRotation = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f));
    glm::vec3 rotatedLightDir = glm::inverseTranspose(glm::mat3(lightRotation)) * lightDir;
    glUniform3fv(lightDirLoc, 1, glm::value_ptr(rotatedLightDir));
    glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));

    glm::vec3 fogCol = lightColor * 0.8f;
    glUniform3fv(fogColorLoc, 1, glm::value_ptr(fogCol));

    //portal light - spot light
    float floatAmplitude = 5.0f;
    float floatSpeed = 2.0f;
    float yOffset2 = sin((islandTime * floatSpeed) + 2.0f) * floatAmplitude;

    glm::vec3 portalPos = glm::vec3(1.47718f, 2.53682f, 5.48665f);

    glm::vec3 portalDir = glm::vec3(0.0f, -1.0f, 0.0f);
    glm::vec3 portalColor = glm::vec3(0.8f, 0.2f, 2.0f);

    glUniform3fv(spotLightPosLoc, 1, glm::value_ptr(portalPos));
    glUniform3fv(spotLightDirLoc, 1, glm::value_ptr(portalDir));
    glUniform3fv(spotLightColorLoc, 1, glm::value_ptr(portalColor));

	// crystal light - point light
    glm::vec3 crystalPos = glm::vec3(0.0f, 0.0f, 327.0f);

    float pulse = (sin(glfwGetTime() * 3.0f) * 0.5f) + 0.5f;
    glm::vec3 crystalColor = glm::vec3(1.0f, 1.0f, 1.0f) * (0.5f + pulse);

    glUniform3fv(pointLightPosLoc, 1, glm::value_ptr(crystalPos));
    glUniform3fv(pointLightColorLoc, 1, glm::value_ptr(crystalColor));

    // camera
    updateCameraPosition();
    view = myCamera.getViewMatrix();
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

    float currentFOV = (cameraMode == FREE_CAM) ? 60.0f : 45.0f;
    float currentFarPlane = 1000.0f;
    float currentNearPlane = (cameraMode == THIRD_PERSON) ? 0.01f : 0.1f;

    projection = glm::perspective(glm::radians(currentFOV),
        (float)myWindow.getWindowDimensions().width / (float)myWindow.getWindowDimensions().height,
        currentNearPlane, currentFarPlane);

    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

    glm::mat4 lightSpaceMatrix = computeLightSpaceTrMatrix();
    glUniformMatrix4fv(lightSpaceMatrixLoc, 1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));

    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, depthMapTexture);
    glUniform1i(shadowMapLoc, 3);

    renderAllModels(myBasicShader);

    skyboxShader.useShaderProgram();

    glUniform1f(skyboxTimeLoc, (float)glfwGetTime());
    glUniform3fv(skyboxLightColorLoc, 1, glm::value_ptr(lightColor));

    mySkyBox.Draw(skyboxShader, view, projection);

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
}

void cleanup() {
    glDeleteFramebuffers(1, &shadowMapFBO);
    glDeleteTextures(1, &depthMapTexture);
    myWindow.Delete();
}

void printControls() {
    std::cout << "\n===== CONTROLS =====" << std::endl;
    std::cout << "WASD         - Movement (Depends on mode)" << std::endl;
    std::cout << "Mouse        - Look around" << std::endl;
    std::cout << "C            - Cycle Modes (Free -> FPS -> TPS)" << std::endl;
    std::cout << "0            - Toggle camera animation path" << std::endl;
    std::cout << "ESC          - Exit" << std::endl;
}

int main(int argc, const char* argv[]) {
    try {
        initOpenGLWindow();
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    initOpenGLState();
    initShadowMapping();
    initModels();
    initSkyBox();
    initShaders();
    initUniforms();
    setWindowCallbacks();
    printControls();

    double lastFrameTime = glfwGetTime();

    while (!glfwWindowShouldClose(myWindow.getWindow())) {
        double currentFrameTime = glfwGetTime();
        float deltaTime = (float)(currentFrameTime - lastFrameTime);
        lastFrameTime = currentFrameTime;

        updateCameraAnimation(deltaTime);
        processMovement(deltaTime);

        renderScene();

        glfwPollEvents();
        glfwSwapBuffers(myWindow.getWindow());
        glCheckError();
    }
    cleanup();
    return EXIT_SUCCESS;
}