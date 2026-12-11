// Scene.cpp
#include "Scene.hpp"
#include <stdlib.h>
#include <vector>

// Rotation de l'objet (clic gauche maintenu + déplacement souris).
// Variables locales au fichier pour ne pas toucher à Scene.hpp.
static glm::mat4 g_modelRotation = glm::mat4(1.0f);
static glm::vec3 g_modelCenter   = glm::vec3(0.0f);

Scene::Scene() 
    : cam(glm::vec3(0.0f, 0.0f, 3.0f), glm::vec3(0.0f, 1.0f, 0.0f), -90.0f, 0.0f) {
    // Constructor implementation
}


void Scene::draw(std::vector<HalfEdge*> halfEdges, GLFWwindow* window) {
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);

    glShaderSource(vertexShader, 1, &vertexShaderSource, nullptr);
    glCompileShader(vertexShader);

    // Vérification compilation
    int success;
    char infoLog[512];

    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(vertexShader, 512, nullptr, infoLog);
        std::cerr << "Erreur vertex shader :\n" << infoLog << std::endl;
    }

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);

    glShaderSource(fragmentShader, 1, &fragmentShaderSource, nullptr);
    glCompileShader(fragmentShader);

    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(fragmentShader, 512, nullptr, infoLog);
        std::cerr << "Erreur fragment shader :\n" << infoLog << std::endl;
    }

    unsigned int shaderProgram = glCreateProgram();

    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success)
    {
        glGetProgramInfoLog(shaderProgram, 512, nullptr, infoLog);
        std::cerr << "Erreur linking shader :\n" << infoLog << std::endl;
    }

    // Les shaders individuels ne sont plus nécessaires
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // VAO / VBO
    unsigned int VAO;
    glGenVertexArrays(1, &VAO);

    unsigned int VBO;
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);

    std::vector<float> vertices;
    vertices.reserve(halfEdges.size() * 6); // 2 sommets par half-edge * 3 coordonnées

    for (HalfEdge* he : halfEdges)
    {
        if (he == nullptr)
            continue;

        Vertex* origin = he->Twin()->Target();
        Vertex* target = he->Target();

        if (origin == nullptr || target == nullptr)
            continue;

        Eigen::Vector3d posOrg = origin->getPosition();
        Eigen::Vector3d posTar = target->getPosition();

        // Point de départ
        vertices.push_back(static_cast<float>(posOrg[0]));
        vertices.push_back(static_cast<float>(posOrg[1]));
        vertices.push_back(static_cast<float>(posOrg[2]));

        // Point d'arrivée
        vertices.push_back(static_cast<float>(posTar[0]));
        vertices.push_back(static_cast<float>(posTar[1]));
        vertices.push_back(static_cast<float>(posTar[2]));
    }

    // Centre de la boite englobante : sert de pivot pour la rotation
    if (!vertices.empty())
    {
        glm::vec3 mn(vertices[0], vertices[1], vertices[2]);
        glm::vec3 mx = mn;
        for (size_t i = 0; i + 2 < vertices.size(); i += 3)
        {
            glm::vec3 p(vertices[i], vertices[i + 1], vertices[i + 2]);
            mn = glm::min(mn, p);
            mx = glm::max(mx, p);
        }
        g_modelCenter = (mn + mx) * 0.5f;
    }

    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        vertices.size() * sizeof(float),
        vertices.data(),
        GL_STATIC_DRAW
    );

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    float deltaTime = 0.0f;
    float lastFrame = 0.0f;

    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // Entrées clavier pour bouger la caméra principale de la scène
        cam.processKeyboardInput(window, deltaTime);

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shaderProgram);

        // Aspect ratio dynamique + far plane augmenté
        float aspect = (winHeight > 0)
            ? static_cast<float>(winWidth) / static_cast<float>(winHeight)
            : 1.0f;

        // Rotation autour du centre de l'objet
        glm::mat4 model = glm::translate(glm::mat4(1.0f), g_modelCenter)
                        * g_modelRotation
                        * glm::translate(glm::mat4(1.0f), -g_modelCenter);
        glm::mat4 view = cam.getViewMatrix();
        glm::mat4 projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 10000.0f);

        unsigned int modelLoc = glGetUniformLocation(shaderProgram, "model");
        unsigned int viewLoc  = glGetUniformLocation(shaderProgram, "view");
        unsigned int projLoc  = glGetUniformLocation(shaderProgram, "projection");

        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix4fv(viewLoc,  1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projLoc,  1, GL_FALSE, glm::value_ptr(projection));

        glBindVertexArray(VAO);
        glLineWidth(2.0f);

        glDrawArrays(
            GL_LINES,
            0,
            static_cast<GLsizei>(vertices.size() / 3)
        );

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Libération des ressources
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(shaderProgram);
}

void Scene::framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);

    Scene* sceneInstance = static_cast<Scene*>(glfwGetWindowUserPointer(window));
    if (sceneInstance && width > 0 && height > 0) {
        sceneInstance->winWidth  = width;
        sceneInstance->winHeight = height;
    }
}

void Scene::update() {
    // Update logic for the scene
}


GLFWwindow* Scene::getwindow() {
    return windowPtr;
}

void Scene::key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(window, true);
    }
}

void Scene::mouse_callback(GLFWwindow* window, double xposIn, double yposIn) {
    Scene* sceneInstance = static_cast<Scene*>(glfwGetWindowUserPointer(window));
    if (!sceneInstance) return;

    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (sceneInstance->firstMouse) {
        sceneInstance->lastX = xpos;
        sceneInstance->lastY = ypos;
        sceneInstance->firstMouse = false;
    }

    float xoffset = xpos - sceneInstance->lastX;
    float yoffset = ypos - sceneInstance->lastY;
    sceneInstance->lastX = xpos;
    sceneInstance->lastY = ypos;

    // Clic gauche maintenu : on fait tourner l'objet sur lui-même
    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
    {
        const float rotSpeed = 0.02f; // radians par pixel
        glm::mat4 rotY = glm::rotate(glm::mat4(1.0f), xoffset * rotSpeed, glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 rotX = glm::rotate(glm::mat4(1.0f), yoffset * rotSpeed, glm::vec3(1.0f, 0.0f, 0.0f));
        g_modelRotation = rotY * rotX * g_modelRotation;
    }
}

void Scene::scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    Scene* sceneInstance = static_cast<Scene*>(glfwGetWindowUserPointer(window));
    if (!sceneInstance) return;

    // Zoom = déplacement de la caméra le long de sa direction de visée
    sceneInstance->cam.processMouseScroll(static_cast<float>(yoffset));
}

void Scene::window(){
    //glfwInitHint(GLFW_WAYLAND_LIBDECOR, GLFW_WAYLAND_DISABLE_LIBDECOR);
    glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
    
    //std::cout << "Debug 1: Avant glfwInit" << std::endl;
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        return;
    }
    
    //std::cout << "Debug 2: Avant window hints" << std::endl;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    //std::cout << "Debug 3: Avant glfwCreateWindow" << std::endl;
    windowPtr = glfwCreateWindow(winWidth, winHeight, "3D Editor", nullptr, nullptr);

    if (!windowPtr) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return;
    }
    
    //std::cout << "Debug 4.1: Avant set window user pointer" << std::endl;
    glfwSetWindowUserPointer(windowPtr, this);

    //std::cout << "Debug 4.2: Avant set key callback" << std::endl;
    glfwSetKeyCallback(windowPtr, key_callback);

    //std::cout << "Debug 4.3: Avant set cursor pos callback" << std::endl;
    glfwSetCursorPosCallback(windowPtr, mouse_callback);

    glfwSetScrollCallback(windowPtr, scroll_callback);

    //std::cout << "Debug 4.4: Avant set framebuffer size callback" << std::endl;
    glfwSetFramebufferSizeCallback(windowPtr, framebuffer_size_callback);

    //glfwSetInputMode(windowPtr, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    //std::cout << "Debug 4.5: Avant make context current" << std::endl;
    glfwMakeContextCurrent(windowPtr);

    //std::cout << "Debug 5: Avant gladLoadGLLoader" << std::endl;
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD\n";
        glfwDestroyWindow(windowPtr);
        glfwTerminate();
        return;
    }
    std::cout<<glGetString(GL_RENDERER)<<std::endl;

    glEnable(GL_DEPTH_TEST);

    // Viewport initial correct (important sur écrans HiDPI)
    int fbW, fbH;
    glfwGetFramebufferSize(windowPtr, &fbW, &fbH);
    framebuffer_size_callback(windowPtr, fbW, fbH);

    std::cout << "Debug 6: Tout est initialise !" << std::endl;
}
