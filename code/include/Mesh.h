#pragma once

#include <iostream>
#include <array>
#include <vector>
#include "HalfEdge.h"

class Mesh {
private:
    std::vector<Vertex*> tabVertex;
    std::vector<Face*> tabFace;
    std::vector<HalfEdge*> tabHE;

    // Helpers topologiques internes
    Vertex* getOrigin(HalfEdge* he) const;
    HalfEdge* findHalfEdge(Vertex* from, Vertex* to) const;
    void detachVertexHalfEdge(Vertex* v, HalfEdge* deletedHe);

public:
    Mesh(const std::vector<std::array<float, 3>>& V, const std::vector<std::array<int, 3>>& F);
    ~Mesh();

    // Getters en lecture seule
    const std::vector<Vertex*>& getVertices() const { return tabVertex; }
    const std::vector<Face*>& getFaces() const { return tabFace; }
    const std::vector<HalfEdge*>& getHalfEdges() const { return tabHE; }

    // --- Opérations d'édition topologique (Milestone 3) ---
    Vertex* addVertex(float x, float y, float z);
    Face* createFace(Vertex* v0, Vertex* v1, Vertex* v2);
    Vertex* splitEdge(HalfEdge* he);
    bool flipEdge(HalfEdge* he);
    void removeFace(Face* f);
    void removeVertex(Vertex* v);
};


