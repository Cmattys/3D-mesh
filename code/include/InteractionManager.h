#pragma once

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <glm/glm.hpp>
#include "Camera.h"
#include "Mesh.h"
#include "Mesh_Renderer.h"

enum class EditTool {
    NONE,
    FLIP_EDGE,     // F1 : Bascule une arête partagée
    SPLIT_EDGE,    // F2 : Insère un sommet au milieu d'une arête
    DELETE_FACE,   // F3 : Supprime une face
    DELETE_VERTEX, // F4 : Supprime un sommet et ses faces incidentes
    CREATE_FACE    // F5 : Sélectionne 3 sommets pour créer une face
};

class InteractionManager {
public:
    Camera* camera;
    Mesh* mesh;
    Mesh_Renderer* renderer;
    int windowWidth;
    int windowHeight;
    EditTool currentTool;

    InteractionManager(Camera* cam, Mesh* m, Mesh_Renderer* rend, int w = 1280, int h = 720);

    // Attache tous les callbacks GLFW (souris + fenêtre) à cette instance
    void attachToWindow(GLFWwindow* win);

    // Mise à jour dimensions, outil actif et mode d'affichage
    void updateWindowSize(int w, int h);
    void setTool(EditTool tool);
    void setRenderMode(RenderMode mode);

    // Raycasting 2D -> 3D et sélection d'éléments topologiques
    glm::vec3 screenToWorldRay(double mouseX, double mouseY) const;
    Vertex* pickVertex(glm::vec3 rayOrigin, glm::vec3 rayDir) const;
    Face* pickFace(glm::vec3 rayOrigin, glm::vec3 rayDir) const;
    HalfEdge* pickEdge(glm::vec3 rayOrigin, glm::vec3 rayDir) const;

    // Exécute l'édition topologique au clic gauche
    void handleLeftClick(double mouseX, double mouseY);

private:
    GLFWwindow* window;
    RenderMode currentRenderMode;
    std::vector<Vertex*> selectedVertices;

    // État interne de la souris
    float lastX;
    float lastY;
    bool firstMouse;

    // Mise à jour de la barre de titre
    void updateWindowTitle();

    // Helpers géométriques
    float computePickThreshold() const;
    float distanceRayToSegment(glm::vec3 rayOrigin, glm::vec3 rayDir, glm::vec3 a, glm::vec3 b, float& outRayT) const;

    // Callbacks statiques exigés par GLFW
    static void cursorPosCallback(GLFWwindow* window, double xposIn, double yposIn);
    static void scrollCallback(GLFWwindow* window, double xoffset, double yoffset);
    static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    static void framebufferSizeCallback(GLFWwindow* window, int width, int height);
};