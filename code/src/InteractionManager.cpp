#include "InteractionManager.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cfloat>
#include <cmath>
#include <iostream>
#include <string>

InteractionManager::InteractionManager(Camera* cam, Mesh* m, Mesh_Renderer* rend, int w, int h)
    : camera(cam),
      mesh(m),
      renderer(rend),
      windowWidth(w),
      windowHeight(h),
      currentTool(EditTool::FLIP_EDGE),
      window(nullptr),
      currentRenderMode(RenderMode::WIREFRAME),
      lastX(w * 0.5f),
      lastY(h * 0.5f),
      firstMouse(true) {}

void InteractionManager::attachToWindow(GLFWwindow* win) {
    window = win;
    glfwSetWindowUserPointer(window, this);

    glfwSetCursorPosCallback(window, InteractionManager::cursorPosCallback);
    glfwSetScrollCallback(window, InteractionManager::scrollCallback);
    glfwSetMouseButtonCallback(window, InteractionManager::mouseButtonCallback);
    glfwSetFramebufferSizeCallback(window, InteractionManager::framebufferSizeCallback);

    updateWindowTitle();
}

void InteractionManager::updateWindowSize(int w, int h) {
    if (w > 0 && h > 0) {
        windowWidth = w;
        windowHeight = h;
    }
}

void InteractionManager::setTool(EditTool tool) {
    if (currentTool != tool) {
        currentTool = tool;
        selectedVertices.clear();
        updateWindowTitle();
    }
}

void InteractionManager::setRenderMode(RenderMode mode) {
    if (currentRenderMode != mode) {
        currentRenderMode = mode;
        if (renderer) {
            renderer->setRenderMode(mode);
        }
        updateWindowTitle();
    }
}

void InteractionManager::updateWindowTitle() {
    if (!window) return;

    std::string modeStr;
    switch (currentRenderMode) {
        case RenderMode::FILL:      modeStr = "Plein"; break;
        case RenderMode::WIREFRAME: modeStr = "Fil de fer"; break;
        case RenderMode::POINTS:    modeStr = "Points"; break;
    }

    std::string toolStr;
    switch (currentTool) {
        case EditTool::FLIP_EDGE:     toolStr = "Flip Edge"; break;
        case EditTool::SPLIT_EDGE:    toolStr = "Split Edge"; break;
        case EditTool::DELETE_FACE:   toolStr = "Suppr Face"; break;
        case EditTool::DELETE_VERTEX: toolStr = "Suppr Sommet"; break;
        case EditTool::CREATE_FACE:   toolStr = "Creer Face"; break;
        case EditTool::NONE:          toolStr = "Aucun"; break;
    }

    std::string title = "Viewer 3D Mesh | Affichage : " + modeStr + " | Edition : " + toolStr;
    glfwSetWindowTitle(window, title.c_str());
}

float InteractionManager::computePickThreshold() const {
    if (!mesh || mesh->getVertices().empty()) return 0.05f;

    glm::vec3 minPt(FLT_MAX), maxPt(-FLT_MAX);
    for (Vertex* v : mesh->getVertices()) {
        glm::vec3 p(v->x, v->y, v->z);
        minPt = glm::min(minPt, p);
        maxPt = glm::max(maxPt, p);
    }
    float diag = glm::length(maxPt - minPt);
    return (diag > 0.0f) ? diag * 0.015f : 0.05f;
}

// ============================================================================
// CONVERSION ÉCRAN (2D) -> RAYON MONDE (3D)
// ============================================================================

glm::vec3 InteractionManager::screenToWorldRay(double mouseX, double mouseY) const {
    float aspect = static_cast<float>(windowWidth) / static_cast<float>(windowHeight);

    float x = (2.0f * static_cast<float>(mouseX)) / static_cast<float>(windowWidth) - 1.0f;
    float y = 1.0f - (2.0f * static_cast<float>(mouseY)) / static_cast<float>(windowHeight);

    glm::vec4 rayClip(x, y, -1.0f, 1.0f);
    glm::mat4 invProj = glm::inverse(camera->getProjectionMatrix(aspect, camera->nearPlane, camera->farPlane));
    glm::vec4 rayEye = invProj * rayClip;
    rayEye = glm::vec4(rayEye.x, rayEye.y, -1.0f, 0.0f);

    glm::mat4 invView = glm::inverse(camera->getViewMatrix());
    glm::vec3 rayWorld = glm::vec3(invView * rayEye);

    return glm::normalize(rayWorld);
}

// ============================================================================
// RAYCASTING : SOMMETS, ARÊTES, FACES
// ============================================================================

Vertex* InteractionManager::pickVertex(glm::vec3 rayOrigin, glm::vec3 rayDir) const {
    if (!mesh) return nullptr;

    float threshold = computePickThreshold();
    Vertex* bestVertex = nullptr;
    float bestDepth = FLT_MAX;

    for (Vertex* v : mesh->getVertices()) {
        glm::vec3 p(v->x, v->y, v->z);
        glm::vec3 op = p - rayOrigin;

        float t = glm::dot(op, rayDir);
        if (t < 0.0f) continue;

        float perpDist = glm::length(glm::cross(op, rayDir));
        if (perpDist < threshold && t < bestDepth) {
            bestDepth = t;
            bestVertex = v;
        }
    }
    return bestVertex;
}

float InteractionManager::distanceRayToSegment(glm::vec3 rayOrigin, glm::vec3 rayDir, glm::vec3 a, glm::vec3 b, float& outRayT) const {
    glm::vec3 u = rayDir;
    glm::vec3 v = b - a;
    glm::vec3 w = rayOrigin - a;

    float aDot = glm::dot(u, u);
    float bDot = glm::dot(u, v);
    float cDot = glm::dot(v, v);
    float dDot = glm::dot(u, w);
    float eDot = glm::dot(v, w);

    float denom = aDot * cDot - bDot * bDot;
    float sN, tN, tD = denom;

    if (denom < 1e-6f) {
        sN = 0.0f;
        tN = eDot;
        tD = cDot;
    } else {
        sN = (bDot * eDot - cDot * dDot);
        tN = (aDot * eDot - bDot * dDot);
        if (sN < 0.0f) {
            sN = 0.0f;
            tN = eDot;
            tD = cDot;
        }
    }

    if (tN < 0.0f) {
        tN = 0.0f;
        sN = glm::max(0.0f, -dDot / aDot);
    } else if (tN > tD) {
        tN = tD;
        sN = glm::max(0.0f, (-dDot + bDot) / aDot);
    } else {
        sN = (denom < 1e-6f) ? 0.0f : (sN / denom);
    }

    float sc = sN;
    float tc = (std::abs(tD) < 1e-6f) ? 0.0f : (tN / tD);

    outRayT = sc;
    glm::vec3 dP = w + (sc * u) - (tc * v);
    return glm::length(dP);
}

HalfEdge* InteractionManager::pickEdge(glm::vec3 rayOrigin, glm::vec3 rayDir) const {
    if (!mesh) return nullptr;

    float threshold = computePickThreshold();
    HalfEdge* bestHE = nullptr;
    float bestDepth = FLT_MAX;

    for (HalfEdge* he : mesh->getHalfEdges()) {
        if (!he || !he->next || !he->next->next) continue;

        Vertex* vStart = he->next->next->target;
        Vertex* vEnd   = he->target;
        glm::vec3 a(vStart->x, vStart->y, vStart->z);
        glm::vec3 b(vEnd->x, vEnd->y, vEnd->z);

        float rayT = 0.0f;
        float dist = distanceRayToSegment(rayOrigin, rayDir, a, b, rayT);

        if (dist < threshold && rayT > 0.0f && rayT < bestDepth) {
            bestDepth = rayT;
            bestHE = he;
        }
    }
    return bestHE;
}

Face* InteractionManager::pickFace(glm::vec3 rayOrigin, glm::vec3 rayDir) const {
    if (!mesh) return nullptr;

    Face* bestFace = nullptr;
    float bestT = FLT_MAX;
    const float EPSILON = 1e-6f;

    for (Face* f : mesh->getFaces()) {
        if (!f || !f->he) continue;

        Vertex* v0 = f->he->next->next->target;
        Vertex* v1 = f->he->target;
        Vertex* v2 = f->he->next->target;

        glm::vec3 p0(v0->x, v0->y, v0->z);
        glm::vec3 p1(v1->x, v1->y, v1->z);
        glm::vec3 p2(v2->x, v2->y, v2->z);

        glm::vec3 edge1 = p1 - p0;
        glm::vec3 edge2 = p2 - p0;
        glm::vec3 h = glm::cross(rayDir, edge2);
        float a = glm::dot(edge1, h);

        if (a > -EPSILON && a < EPSILON) continue;

        float invA = 1.0f / a;
        glm::vec3 s = rayOrigin - p0;
        float u = invA * glm::dot(s, h);
        if (u < 0.0f || u > 1.0f) continue;

        glm::vec3 q = glm::cross(s, edge1);
        float v = invA * glm::dot(rayDir, q);
        if (v < 0.0f || u + v > 1.0f) continue;

        float t = invA * glm::dot(edge2, q);
        if (t > EPSILON && t < bestT) {
            bestT = t;
            bestFace = f;
        }
    }
    return bestFace;
}

// ============================================================================
// EXÉCUTION DES OPÉRATIONS TOPOLOGIQUES AU CLIC GAUCHE
// ============================================================================

void InteractionManager::handleLeftClick(double mouseX, double mouseY) {
    if (!camera || !mesh || !renderer || currentTool == EditTool::NONE) return;

    glm::vec3 rayOrigin = camera->getPositionVec3();
    glm::vec3 rayDir    = screenToWorldRay(mouseX, mouseY);
    bool meshModified   = false;

    switch (currentTool) {
        case EditTool::FLIP_EDGE: {
            HalfEdge* he = pickEdge(rayOrigin, rayDir);
            if (he && mesh->flipEdge(he)) {
                std::cout << "[Interaction] Edge Flip effectué." << std::endl;
                meshModified = true;
            }
            break;
        }
        case EditTool::SPLIT_EDGE: {
            HalfEdge* he = pickEdge(rayOrigin, rayDir);
            if (he && mesh->splitEdge(he)) {
                std::cout << "[Interaction] Edge Split effectué." << std::endl;
                meshModified = true;
            }
            break;
        }
        case EditTool::DELETE_FACE: {
            Face* f = pickFace(rayOrigin, rayDir);
            if (f) {
                mesh->removeFace(f);
                std::cout << "[Interaction] Face supprimée." << std::endl;
                meshModified = true;
            }
            break;
        }
        case EditTool::DELETE_VERTEX: {
            Vertex* v = pickVertex(rayOrigin, rayDir);
            if (v) {
                mesh->removeVertex(v);
                std::cout << "[Interaction] Sommet supprimé." << std::endl;
                meshModified = true;
            }
            break;
        }
        case EditTool::CREATE_FACE: {
            Vertex* v = pickVertex(rayOrigin, rayDir);
            if (v) {
                selectedVertices.push_back(v);
                std::cout << "[Interaction] Sommet sélectionné (" << selectedVertices.size() << "/3)" << std::endl;
                if (selectedVertices.size() == 3) {
                    if (mesh->createFace(selectedVertices[0], selectedVertices[1], selectedVertices[2])) {
                        std::cout << "[Interaction] Nouvelle face créée." << std::endl;
                        meshModified = true;
                    }
                    selectedVertices.clear();
                }
            }
            break;
        }
        default:
            break;
    }

    if (meshModified) {
        renderer->updateFromMesh(mesh);
    }
}

// ============================================================================
// CALLBACKS GLFW (SOURIS & FENÊTRE)
// ============================================================================

void InteractionManager::cursorPosCallback(GLFWwindow* window, double xposIn, double yposIn) {
    InteractionManager* im = static_cast<InteractionManager*>(glfwGetWindowUserPointer(window));
    if (!im || !im->camera) return;

    bool isMiddlePressed = (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS);
    bool isRightPressed  = (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT)  == GLFW_PRESS);

    if (!isMiddlePressed && !isRightPressed) {
        im->firstMouse = true;
        return;
    }

    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (im->firstMouse) {
        im->lastX = xpos;
        im->lastY = ypos;
        im->firstMouse = false;
    }

    float xoffset = xpos - im->lastX;
    float yoffset = im->lastY - ypos;

    im->lastX = xpos;
    im->lastY = ypos;

    if (isMiddlePressed) {
        im->camera->processMouseMovement(xoffset, yoffset); // Molette = Rotation
    } else if (isRightPressed) {
        im->camera->processMousePan(xoffset, yoffset);      // Clic droit = Déplacement
    }
}

void InteractionManager::scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    InteractionManager* im = static_cast<InteractionManager*>(glfwGetWindowUserPointer(window));
    if (im && im->camera) {
        im->camera->processMouseScroll(static_cast<float>(yoffset));
    }
}

void InteractionManager::mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    InteractionManager* im = static_cast<InteractionManager*>(glfwGetWindowUserPointer(window));
    if (!im) return;

    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);
        im->handleLeftClick(xpos, ypos);
    }
}

void InteractionManager::framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
    InteractionManager* im = static_cast<InteractionManager*>(glfwGetWindowUserPointer(window));
    if (im) {
        im->updateWindowSize(width, height);
    }
}