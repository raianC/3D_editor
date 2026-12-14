// Scene.cpp
#include "Scene.hpp"
#include <stdlib.h>
#include <vector>
#include <unordered_set>
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <iostream>
#include <ToolBox.hpp>

// ---------------------------------------------------------------------------
// Variables locales au fichier (pour ne pas toucher à Scene.hpp)
// ---------------------------------------------------------------------------

// Rotation de l'objet (clic gauche maintenu + déplacement souris)
static glm::mat4 g_modelRotation = glm::mat4(1.0f);
static glm::vec3 g_modelCenter   = glm::vec3(0.0f);

// Sélection par la souris (clic droit)
static glm::mat4 g_mvp(1.0f);              // projection * view * model de la dernière frame
static std::vector<Vertex*> g_vertices;    // sommets uniques du mesh affiché
static ToolBox  g_defaultToolbox;          // ToolBox par défaut (si l'éditeur n'en fournit pas)
static ToolBox* g_toolbox = &g_defaultToolbox;   // la sélection vit dans la ToolBox

// Raccourcis clavier (remplacent l'ancienne barre d'outils)
struct KeyBinding {
    int                   key;                 // GLFW_KEY_xxx
    std::string           label;
    std::function<void()> action;
    int                   requiredSelection;   // nb de sommets requis, -1 = toujours actif
};
static std::vector<KeyBinding> g_bindings;
static std::string g_status;               // affiché dans le titre de la fenêtre

// Mise en évidence (résultat des algorithmes)
static std::vector<Vertex*>   g_hlVertices;
static std::vector<HalfEdge*> g_hlEdges;

// Fragment shader des surcouches (sélection, mise en évidence) : couleur uniforme
static const char* overlayFragmentSource = R"(
#version 330 core
out vec4 FragColor;
uniform vec3 uColor;
void main()
{
    FragColor = vec4(uColor, 1.0);
}
)";

// Shaders des faces : position + normale, éclairage simple lié à la caméra, couleur uniforme (beige)
static const char* faceVertexSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 normalMatrix;   // transpose(inverse(mat3(view * model)))

out vec3 vNormal;           // normale en repère caméra

void main()
{
    vNormal = normalize(normalMatrix * aNormal);
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)";

static const char* faceFragmentSource = R"(
#version 330 core
in vec3 vNormal;
out vec4 FragColor;

uniform vec3 uColor;

void main()
{
    vec3 n    = normalize(vNormal);
    vec3 key  = normalize(vec3( 0.3,  0.5, 1.0));   // lumière principale (vient de la caméra)
    vec3 fill = normalize(vec3(-0.6, -0.2, 0.4));   // lumière d'appoint
    // abs() : les deux côtés d'une face sont éclairés (orientation du maillage non garantie)
    float diff = abs(dot(n, key)) * 0.65 + abs(dot(n, fill)) * 0.20;
    vec3 color = uColor * (0.25 + diff);            // 0.25 = lumière ambiante
    FragColor = vec4(min(color, vec3(1.0)), 1.0);
}
)";

static const glm::vec3 BEIGE(0.96f, 0.87f, 0.70f);
static bool g_showFaces = true;    // F2
static bool g_showEdges = true;    // F3
static bool g_showVertices = true; // F4

// Compile un vertex + fragment shader et renvoie le programme lié
static unsigned int buildProgram(const char* vsSrc, const char* fsSrc)
{
    int success;
    char infoLog[512];

    unsigned int vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vsSrc, nullptr);
    glCompileShader(vs);
    glGetShaderiv(vs, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(vs, 512, nullptr, infoLog);
        std::cerr << "Erreur vertex shader :\n" << infoLog << std::endl;
    }

    unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &fsSrc, nullptr);
    glCompileShader(fs);
    glGetShaderiv(fs, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(fs, 512, nullptr, infoLog);
        std::cerr << "Erreur fragment shader :\n" << infoLog << std::endl;
    }

    unsigned int program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success)
    {
        glGetProgramInfoLog(program, 512, nullptr, infoLog);
        std::cerr << "Erreur linking shader :\n" << infoLog << std::endl;
    }

    glDeleteShader(vs);
    glDeleteShader(fs);
    return program;
}

// Retourne le sommet le plus proche du curseur (en pixels), ou nullptr
static Vertex* pickVertex(GLFWwindow* window, double mouseX, double mouseY, float maxDistPx = 12.0f)
{
    int w, h;
    glfwGetWindowSize(window, &w, &h);   // même repère que glfwGetCursorPos
    if (w <= 0 || h <= 0) return nullptr;

    Vertex* best = nullptr;
    float bestDist = maxDistPx;

    for (Vertex* v : g_vertices)
    {
        Eigen::Vector3d p = v->getPosition();
        glm::vec4 clip = g_mvp * glm::vec4((float)p[0], (float)p[1], (float)p[2], 1.0f);
        if (clip.w <= 0.0f) continue;                       // derrière la caméra

        glm::vec3 ndc = glm::vec3(clip) / clip.w;
        if (ndc.z > 1.0f) continue;                         // au-delà du far plane

        float sx = (ndc.x * 0.5f + 0.5f) * w;
        float sy = (1.0f - (ndc.y * 0.5f + 0.5f)) * h;      // l'axe Y de la souris est inversé

        float dx = sx - (float)mouseX;
        float dy = sy - (float)mouseY;
        float dist = std::sqrt(dx * dx + dy * dy);

        if (dist < bestDist) { bestDist = dist; best = v; }
    }
    return best;
}

static void clearHighlight()
{
    g_hlVertices.clear();
    g_hlEdges.clear();
}

// Sélection (stockée dans la ToolBox)
static void selectOnly(Vertex* v)
{
    std::vector<Vertex*>& sel = g_toolbox->getSelectionV();
    sel.clear();
    sel.push_back(v);
}

static void toggleSelect(Vertex* v)
{
    std::vector<Vertex*>& sel = g_toolbox->getSelectionV();
    auto it = std::find(sel.begin(), sel.end(), v);
    if (it != sel.end()) sel.erase(it);
    else                 sel.push_back(v);
}

static void clearSelection()
{
    g_toolbox->ResetSelection();
    clearHighlight();
    g_status.clear();
}

// Nom lisible d'une touche (pour l'aide affichée dans la console)
static std::string keyName(int key)
{
    if (key >= GLFW_KEY_F1 && key <= GLFW_KEY_F12) return "F" + std::to_string(key - GLFW_KEY_F1 + 1);
    switch (key)
    {
        case GLFW_KEY_SPACE:     return "Espace";
        case GLFW_KEY_ENTER:     return "Entree";
        case GLFW_KEY_BACKSPACE: return "Retour arriere";
        case GLFW_KEY_DELETE:    return "Suppr";
        case GLFW_KEY_TAB:       return "Tab";
        default: break;
    }
    const char* n = glfwGetKeyName(key, 0);
    if (n) { std::string s(n); for (auto& c : s) c = (char)std::toupper((unsigned char)c); return s; }
    return "touche " + std::to_string(key);
}

static void printHelp()
{
    std::cout << "\n===== Commandes =====\n"
              << "Clic gauche + souris : tourner l'objet\n"
              << "Molette              : zoom\n"
              << "Clic droit           : selectionner un sommet\n"
              << "Maj + clic droit     : ajouter / retirer de la selection\n"
              << "Retour arriere       : deselectionner\n"
              << "F1                   : afficher cette aide\n"
              << "F2                   : afficher / cacher les faces\n"
              << "F3                   : afficher / cacher les aretes\n"
              << "F4                   : afficher / cacher les sommets\n"
              << "Echap                : quitter\n";
    for (const KeyBinding& b : g_bindings)
    {
        std::cout << keyName(b.key) << " : " << b.label;
        if (b.requiredSelection >= 0) std::cout << "  (" << b.requiredSelection << " sommet(s) selectionne(s))";
        std::cout << "\n";
    }
    std::cout << "=====================\n" << std::endl;
}

// ---------------------------------------------------------------------------

Scene::Scene()
    : cam(glm::vec3(0.0f, 3.0f, 6.0f), glm::vec3(0.0f, 1.0f, 0.0f), -90.0f, 0.0f) {
    // Constructor implementation
}


void Scene::draw(std::vector<HalfEdge*> halfEdges, GLFWwindow* window) {
    // Programme principal (arêtes) et programme des surcouches (couleur uniforme)
    unsigned int shaderProgram = buildProgram(vertexShaderSource, fragmentShaderSource);
    unsigned int selProgram    = buildProgram(vertexShaderSource, overlayFragmentSource);
    unsigned int faceProgram   = buildProgram(faceVertexSource, faceFragmentSource);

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

        Vertex* origin = he->getOrigin();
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

    // Liste des sommets uniques (pour le picking)
    g_vertices.clear();
    clearSelection();
    {
        std::unordered_set<Vertex*> seen;
        for (HalfEdge* he : halfEdges)
        {
            if (!he) continue;
            Vertex* a = he->getOrigin();
            Vertex* b = he->Target();
            if (a && seen.insert(a).second) g_vertices.push_back(a);
            if (b && seen.insert(b).second) g_vertices.push_back(b);
        }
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

    // VAO / VBO dynamique pour les surcouches (sélection, mise en évidence)
    unsigned int selVAO, selVBO;
    glGenVertexArrays(1, &selVAO);
    glGenBuffers(1, &selVBO);
    glBindVertexArray(selVAO);
    glBindBuffer(GL_ARRAY_BUFFER, selVBO);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);

    // Triangles des faces (position + normale plate) pour l'affichage plein.
    // Les faces à plus de 3 côtés sont découpées en éventail.
    std::vector<float> faceData;
    {
        std::unordered_set<Face*> seenFaces;
        for (HalfEdge* he : halfEdges)
        {
            if (!he) continue;
            Face* f = he->getFace();
            if (!f || !seenFaces.insert(f).second) continue;

            std::vector<glm::vec3> poly;
            HalfEdge* h = he;
            do {
                if (!h || !h->Target()) { poly.clear(); break; }
                Eigen::Vector3d p = h->Target()->getPosition();
                poly.emplace_back((float)p[0], (float)p[1], (float)p[2]);
                h = h->Next();
            } while (h != he && poly.size() < 64);

            if (poly.size() < 3 || h != he) continue;   // face incomplète

            for (size_t i = 1; i + 1 < poly.size(); i++)
            {
                glm::vec3 n = glm::cross(poly[i] - poly[0], poly[i + 1] - poly[0]);
                float len = glm::length(n);
                if (len < 1e-12f) continue;              // triangle dégénéré
                n /= len;
                for (const glm::vec3& v : { poly[0], poly[i], poly[i + 1] })
                    faceData.insert(faceData.end(), { v.x, v.y, v.z, n.x, n.y, n.z });
            }
        }
    }
    const GLsizei faceVertexCount = static_cast<GLsizei>(faceData.size() / 6);


    std::vector<float> bluePoints;
    for (Vertex* v : g_vertices)
    {
    Eigen::Vector3d p = v->getPosition();
    bluePoints.insert(bluePoints.end(), { (float)p[0], (float)p[1], (float)p[2] });
    }
    unsigned int faceVAO, faceVBO;
    glGenVertexArrays(1, &faceVAO);
    glGenBuffers(1, &faceVBO);
    glBindVertexArray(faceVAO);
    glBindBuffer(GL_ARRAY_BUFFER, faceVBO);
    glBufferData(GL_ARRAY_BUFFER, faceData.size() * sizeof(float), faceData.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    float deltaTime = 0.0f;
    float lastFrame = 0.0f;
    std::string lastTitle;

    printHelp();

    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // Entrées clavier pour bouger la caméra principale de la scène
        cam.processKeyboardInput(window, deltaTime);

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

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

        g_mvp = projection * view * model;

        // --- Faces (beige) ---
        if (g_showFaces && faceVertexCount > 0)
        {
            glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(view * model)));

            glUseProgram(faceProgram);
            glUniformMatrix4fv(glGetUniformLocation(faceProgram, "model"),      1, GL_FALSE, glm::value_ptr(model));
            glUniformMatrix4fv(glGetUniformLocation(faceProgram, "view"),       1, GL_FALSE, glm::value_ptr(view));
            glUniformMatrix4fv(glGetUniformLocation(faceProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
            glUniformMatrix3fv(glGetUniformLocation(faceProgram, "normalMatrix"), 1, GL_FALSE, glm::value_ptr(normalMatrix));
            glUniform3f(glGetUniformLocation(faceProgram, "uColor"), BEIGE.r, BEIGE.g, BEIGE.b);

            // léger décalage en profondeur pour que les arêtes ne "clignotent" pas sur les faces
            glEnable(GL_POLYGON_OFFSET_FILL);
            glPolygonOffset(1.0f, 1.0f);
            glBindVertexArray(faceVAO);
            glDrawArrays(GL_TRIANGLES, 0, faceVertexCount);
            glDisable(GL_POLYGON_OFFSET_FILL);
        }

        // --- Arêtes --- (marron foncé par-dessus les faces, shader d'origine sinon)
        if (g_showEdges)
        {
            unsigned int edgeProgram = g_showFaces ? selProgram : shaderProgram;
            glUseProgram(edgeProgram);
            glUniformMatrix4fv(glGetUniformLocation(edgeProgram, "model"),      1, GL_FALSE, glm::value_ptr(model));
            glUniformMatrix4fv(glGetUniformLocation(edgeProgram, "view"),       1, GL_FALSE, glm::value_ptr(view));
            glUniformMatrix4fv(glGetUniformLocation(edgeProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
            if (g_showFaces)
                glUniform3f(glGetUniformLocation(edgeProgram, "uColor"), 0.30f, 0.22f, 0.15f);

            glBindVertexArray(VAO);
            glLineWidth(g_showFaces ? 1.0f : 2.0f);
            glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(vertices.size() / 3));
        }

        // --- Surcouches : mise en évidence puis sélection ---
        glUseProgram(selProgram);
        glUniformMatrix4fv(glGetUniformLocation(selProgram, "model"),      1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix4fv(glGetUniformLocation(selProgram, "view"),       1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(selProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        int colorLoc = glGetUniformLocation(selProgram, "uColor");

        auto drawOverlay = [&](const std::vector<float>& data, GLenum mode,float r, float g, float b, float lineWidth, float pointSize)
        {
            if (data.empty()) return;
            glUniform3f(colorLoc, r, g, b);
            glBindVertexArray(selVAO);
            glBindBuffer(GL_ARRAY_BUFFER, selVBO);
            glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_DYNAMIC_DRAW);
            glLineWidth(lineWidth);
            glPointSize(pointSize);
            glDrawArrays(mode, 0, static_cast<GLsizei>(data.size() / 3));
        };
        if (g_showVertices)
        {
            drawOverlay(bluePoints, GL_POINTS, 0.25f, 0.50f, 1.0f, 1.0f, 5.0f);
        }

        glDisable(GL_DEPTH_TEST);   // toujours visibles par-dessus les arêtes

        // Arêtes mises en évidence (jaune) : liens, plus court chemin
        {
            std::vector<float> data;
            for (HalfEdge* he : g_hlEdges)
            {
                if (!he || !he->getOrigin() || !he->Target()) continue;
                Eigen::Vector3d a = he->getOrigin()->getPosition();
                Eigen::Vector3d b = he->Target()->getPosition();
                data.insert(data.end(), { (float)a[0], (float)a[1], (float)a[2],
                                          (float)b[0], (float)b[1], (float)b[2] });
            }
            drawOverlay(data, GL_LINES, 1.0f, 0.85f, 0.0f, 4.0f, 1.0f);
        }

        // Sommets mis en évidence (vert) : voisins
        {
            std::vector<float> data;
            for (Vertex* v : g_hlVertices)
            {
                if (!v) continue;
                Eigen::Vector3d p = v->getPosition();
                data.insert(data.end(), { (float)p[0], (float)p[1], (float)p[2] });
            }
            drawOverlay(data, GL_POINTS, 0.0f, 1.0f, 0.2f, 1.0f, 10.0f);
        }

        // Sommets sélectionnés (rouge)
        {
            std::vector<float> data;
            for (Vertex* v : g_toolbox->getSelectionV())
            {
                if (!v) continue;
                Eigen::Vector3d p = v->getPosition();
                data.insert(data.end(), { (float)p[0], (float)p[1], (float)p[2] });
            }
            drawOverlay(data, GL_POINTS, 1.0f, 0.0f, 0.0f, 1.0f, 12.0f);
        }

        glEnable(GL_DEPTH_TEST);

        // --- Etat dans le titre de la fenêtre (mis à jour seulement s'il change) ---
        {
            std::string title = "3D Editor | Selection : "
                              + std::to_string(g_toolbox->getSelectionV().size());
            if (!g_status.empty()) title += " | " + g_status;
            if (title != lastTitle)
            {
                glfwSetWindowTitle(window, title.c_str());
                lastTitle = title;
            }
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Libération des ressources
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &selVAO);
    glDeleteBuffers(1, &selVBO);
    glDeleteVertexArrays(1, &faceVAO);
    glDeleteBuffers(1, &faceVBO);
    glDeleteProgram(faceProgram);
    glDeleteProgram(shaderProgram);
    glDeleteProgram(selProgram);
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

// Permet à l'éditeur de partager SA ToolBox avec la scène :
// la sélection faite à la souris est alors visible côté Editor3D.
void Scene::setToolBox(ToolBox* toolbox) {
    g_toolbox = (toolbox != nullptr) ? toolbox : &g_defaultToolbox;
}

// Associe une touche à une action.
// key : GLFW_KEY_xxx. requiredSelection : nombre de sommets sélectionnés requis (-1 = toujours actif).
// Si la touche est déjà utilisée, l'ancienne action est remplacée.
void Scene::addKeyBinding(int key, const std::string& label, std::function<void()> action, int requiredSelection) {
    for (KeyBinding& b : g_bindings)
    {
        if (b.key == key) { b = { key, label, std::move(action), requiredSelection }; return; }
    }
    g_bindings.push_back({ key, label, std::move(action), requiredSelection });
}

// Texte affiché dans le titre de la fenêtre
void Scene::setStatus(const std::string& message) {
    g_status = message;
}

// Sommets (vert) et arêtes (jaune) à mettre en évidence. Listes vides = rien.
void Scene::setHighlight(const std::vector<Vertex*>& points, const std::vector<HalfEdge*>& edges) {
    g_hlVertices = points;
    g_hlEdges    = edges;
}

void Scene::update() {
    // Update logic for the scene
}


GLFWwindow* Scene::getwindow() {
    return windowPtr;
}

void Scene::key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (action != GLFW_PRESS) return;   // pas de répétition automatique

    switch (key)
    {
        case GLFW_KEY_ESCAPE:    glfwSetWindowShouldClose(window, true); return;
        case GLFW_KEY_BACKSPACE: clearSelection(); return;
        case GLFW_KEY_F1:        printHelp();      return;
        case GLFW_KEY_F2:        g_showFaces = !g_showFaces; return;
        case GLFW_KEY_F3:        g_showEdges = !g_showEdges; return;
        case GLFW_KEY_F4:        g_showVertices = !g_showVertices; return;
        default: break;
    }

    for (const KeyBinding& b : g_bindings)
    {
        if (b.key != key) continue;

        const int selCount = (int)g_toolbox->getSelectionV().size();
        if (b.requiredSelection >= 0 && selCount != b.requiredSelection)
        {
            g_status = b.label + " : il faut " + std::to_string(b.requiredSelection)
                     + " sommet(s) selectionne(s)";
            return;
        }
        if (b.action) b.action();
        return;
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

// Clic droit : sélection d'un sommet. Maj + clic droit : ajoute / retire de la sélection.
static void mouse_button_callback(GLFWwindow* win, int button, int action, int mods)
{
    if (button != GLFW_MOUSE_BUTTON_RIGHT || action != GLFW_PRESS) return;
    // Une nouvelle sélection invalide l'ancien résultat affiché
    clearHighlight();
    g_status.clear();

    double mx, my;
    glfwGetCursorPos(win, &mx, &my);
    Vertex* picked = pickVertex(win, mx, my);

    bool shift = (mods & GLFW_MOD_SHIFT) != 0;

    if (!picked)
    {
        if (!shift) g_toolbox->ResetSelection();   // clic dans le vide : on désélectionne
        return;
    }

    if (shift) toggleSelect(picked);   // ajoute ou retire
    else       selectOnly(picked);     // remplace la sélection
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

    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        return;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    windowPtr = glfwCreateWindow(winWidth, winHeight, "3D Editor", nullptr, nullptr);

    if (!windowPtr) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return;
    }

    glfwSetWindowUserPointer(windowPtr, this);
    glfwSetKeyCallback(windowPtr, key_callback);
    glfwSetCursorPosCallback(windowPtr, mouse_callback);
    glfwSetMouseButtonCallback(windowPtr, mouse_button_callback);
    glfwSetScrollCallback(windowPtr, scroll_callback);
    glfwSetFramebufferSizeCallback(windowPtr, framebuffer_size_callback);

    //glfwSetInputMode(windowPtr, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    glfwMakeContextCurrent(windowPtr);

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