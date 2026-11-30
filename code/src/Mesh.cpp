#include "Mesh.h"
#include <unordered_map>
#include <iostream>
#include <algorithm>

// Foncteur de hachage pour une paire de pointeurs Vertex*
struct PairVertexHash {
    size_t operator()(const std::pair<Vertex*, Vertex*>& p) const {
        // Hachage combiné classique (style boost::hash_combine)
        size_t h1 = std::hash<Vertex*>{}(p.first);
        size_t h2 = std::hash<Vertex*>{}(p.second);
        return h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
    }
};

Mesh::Mesh(const std::vector<std::array<float, 3>>& V, const std::vector<std::array<int, 3>>& F) {
    std::cout << "[DEBUG] Debut creation Mesh." << std::endl;
    std::cout << "[DEBUG] Sommets : " << V.size() << " | Faces : " << F.size() << std::endl;

    tabVertex.resize(V.size());
    for (size_t i = 0; i < V.size(); ++i) {
        Vertex* tmp = new Vertex();
        tmp->x = V[i][0];
        tmp->y = V[i][1];
        tmp->z = V[i][2];
        tmp->he = nullptr;
        tabVertex[i] = tmp;
    }

    tabFace.resize(F.size());
    for (size_t i = 0; i < F.size(); ++i) {
        Face* tmp = new Face();
        tmp->he = nullptr;
        tabFace[i] = tmp;
    }

    tabHE.resize(3 * F.size());
    for (size_t i = 0; i < F.size(); ++i) {
        int v0 = F[i][0] - 1;
        int v1 = F[i][1] - 1;
        int v2 = F[i][2] - 1;

        if (v0 < 0 || v1 < 0 || v2 < 0 || v0 >= (int)V.size() || v1 >= (int)V.size() || v2 >= (int)V.size()) {
            std::cerr << "ERREUR : Indices hors limites pour la face " << i << std::endl;
            continue;
        }

        HalfEdge* pHE0 = new HalfEdge();
        HalfEdge* pHE1 = new HalfEdge();
        HalfEdge* pHE2 = new HalfEdge();

        pHE0->target = tabVertex[v1];
        pHE1->target = tabVertex[v2];
        pHE2->target = tabVertex[v0];

        pHE0->next = pHE1;
        pHE1->next = pHE2;
        pHE2->next = pHE0;

        pHE0->face = tabFace[i];
        pHE1->face = tabFace[i];
        pHE2->face = tabFace[i];

        pHE0->twin = nullptr;
        pHE1->twin = nullptr;
        pHE2->twin = nullptr;

        if (tabVertex[v0]->he == nullptr) tabVertex[v0]->he = pHE0;
        if (tabVertex[v1]->he == nullptr) tabVertex[v1]->he = pHE1;
        if (tabVertex[v2]->he == nullptr) tabVertex[v2]->he = pHE2;

        if (tabFace[i]->he == nullptr) tabFace[i]->he = pHE0;

        tabHE[3 * i + 0] = pHE0;
        tabHE[3 * i + 1] = pHE1;
        tabHE[3 * i + 2] = pHE2;
    }

    std::cout << "[DEBUG] Creation des HalfEdges terminee. Liaison des twins via Hash Map..." << std::endl;

    // Table de hachage : Clé = (depart, arrivee), Valeur = HalfEdge*
    std::unordered_map<std::pair<Vertex*, Vertex*>, HalfEdge*, PairVertexHash> edgeMap;
    edgeMap.reserve(tabHE.size()); // Alloue directement la memoire pour eviter les rehashings

    for (size_t i = 0; i < tabHE.size(); ++i) {
        HalfEdge* he = tabHE[i];
        if (he == nullptr) continue;

        Vertex* depart  = he->next->next->target;
        Vertex* arrivee = he->target;

        // On cherche si la demi-arete opposee (arrivee -> depart) a deja ete vue
        auto it = edgeMap.find({arrivee, depart});

        if (it != edgeMap.end()) {
            // Jumeau trouve en O(1)
            HalfEdge* twin = it->second;
            he->twin = twin;
            twin->twin = he;

            // Optionnel : on retire de la map car l'arete est complete
            edgeMap.erase(it);
        } else {
            // Sinon on enregistre cette demi-arete
            edgeMap[{depart, arrivee}] = he;
        }
    }

    std::cout << "[DEBUG] Liaison des twins terminee. Aretes de bord restantes (sans twin) : " 
            << edgeMap.size() << std::endl;
}

Mesh::~Mesh() {
    for (Vertex* v : tabVertex) delete v;
    for (Face* f : tabFace) delete f;
    for (HalfEdge* he : tabHE) delete he;
}

// ============================================================================
// HELPERS TOPOLOGIQUES PRIVÉS
// ============================================================================

Vertex* Mesh::getOrigin(HalfEdge* he) const {
    if (!he || !he->next || !he->next->next) return nullptr;
    return he->next->next->target;
}

HalfEdge* Mesh::findHalfEdge(Vertex* from, Vertex* to) const {
    for (HalfEdge* he : tabHE) {
        if (he->target == to && getOrigin(he) == from) {
            return he;
        }
    }
    return nullptr;
}

void Mesh::detachVertexHalfEdge(Vertex* v, HalfEdge* deletedHe) {
    if (!v || v->he != deletedHe) return;

    for (HalfEdge* he : tabHE) {
        if (he != deletedHe && getOrigin(he) == v) {
            v->he = he;
            return;
        }
    }
    v->he = nullptr;
}

// ============================================================================
// 1. VERTEX & FACE INSTANTIATION
// ============================================================================

Vertex* Mesh::addVertex(float x, float y, float z) {
    Vertex* v = new Vertex();
    v->x = x;
    v->y = y;
    v->z = z;
    tabVertex.push_back(v);
    return v;
}

Face* Mesh::createFace(Vertex* v0, Vertex* v1, Vertex* v2) {
    if (!v0 || !v1 || !v2 || v0 == v1 || v1 == v2 || v0 == v2) return nullptr;

    if (findHalfEdge(v0, v1) || findHalfEdge(v1, v2) || findHalfEdge(v2, v0)) {
        std::cerr << "[Mesh] Impossible de créer la face : arête orientée déjà existante." << std::endl;
        return nullptr;
    }

    Face* f = new Face();
    HalfEdge* he0 = new HalfEdge(); // v0 -> v1
    HalfEdge* he1 = new HalfEdge(); // v1 -> v2
    HalfEdge* he2 = new HalfEdge(); // v2 -> v0

    he0->target = v1; he0->next = he1; he0->face = f; he0->twin = nullptr;
    he1->target = v2; he1->next = he2; he1->face = f; he1->twin = nullptr;
    he2->target = v0; he2->next = he0; he2->face = f; he2->twin = nullptr;
    f->he = he0;

    if (!v0->he) v0->he = he0;
    if (!v1->he) v1->he = he1;
    if (!v2->he) v2->he = he2;

    HalfEdge* twin0 = findHalfEdge(v1, v0);
    if (twin0) { he0->twin = twin0; twin0->twin = he0; }

    HalfEdge* twin1 = findHalfEdge(v2, v1);
    if (twin1) { he1->twin = twin1; twin1->twin = he1; }

    HalfEdge* twin2 = findHalfEdge(v0, v2);
    if (twin2) { he2->twin = twin2; twin2->twin = he2; }

    tabFace.push_back(f);
    tabHE.push_back(he0);
    tabHE.push_back(he1);
    tabHE.push_back(he2);

    return f;
}

// ============================================================================
// 2. EDGE SPLIT
// ============================================================================

Vertex* Mesh::splitEdge(HalfEdge* he0) {
    if (!he0 || !he0->face) return nullptr;

    HalfEdge* he1 = he0->next; // v1 -> v2
    HalfEdge* he2 = he1->next; // v2 -> v0
    Vertex* v0 = he2->target;
    Vertex* v1 = he0->target;
    Vertex* v2 = he1->target;
    Face* fA = he0->face;

    Vertex* vMid = addVertex(
        0.5f * (v0->x + v1->x),
        0.5f * (v0->y + v1->y),
        0.5f * (v0->z + v1->z)
    );

    Face* fA2 = new Face();
    HalfEdge* he0_b = new HalfEdge(); // vMid -> v1
    HalfEdge* he_up = new HalfEdge(); // vMid -> v2 (dans fA)
    HalfEdge* he_dn = new HalfEdge(); // v2 -> vMid (dans fA2)

    // Cycle fA (v0 -> vMid -> v2 -> v0)
    he0->target   = vMid;
    he0->next     = he_up;
    he_up->target = v2;
    he_up->next   = he2;
    he_up->face   = fA;
    he_up->twin   = he_dn;
    he2->next     = he0;
    fA->he        = he0;

    // Cycle fA2 (vMid -> v1 -> v2 -> vMid)
    he0_b->target = v1;
    he0_b->next   = he1;
    he0_b->face   = fA2;
    he0_b->twin   = nullptr;
    he1->next     = he_dn;
    he1->face     = fA2;
    he_dn->target = vMid;
    he_dn->next   = he0_b;
    he_dn->face   = fA2;
    he_dn->twin   = he_up;
    fA2->he       = he0_b;
    vMid->he      = he0_b;

    tabFace.push_back(fA2);
    tabHE.push_back(he0_b);
    tabHE.push_back(he_up);
    tabHE.push_back(he_dn);

    // Si arête interne, on découpe aussi le triangle opposé fB (v1, v0, v3)
    HalfEdge* t0 = he0->twin;
    if (t0 && t0->face) {
        HalfEdge* t1 = t0->next; // v0 -> v3
        HalfEdge* t2 = t1->next; // v3 -> v1
        Vertex* v3 = t1->target;
        Face* fB = t0->face;

        Face* fB2 = new Face();
        HalfEdge* t0_b   = new HalfEdge(); // vMid -> v0
        HalfEdge* t_down = new HalfEdge(); // vMid -> v3
        HalfEdge* t_up   = new HalfEdge(); // v3 -> vMid

        // Cycle fB (v1 -> vMid -> v3 -> v1)
        t0->target     = vMid;
        t0->next       = t_down;
        t0->twin       = he0_b;
        he0_b->twin    = t0;
        t_down->target = v3;
        t_down->next   = t2;
        t_down->face   = fB;
        t_down->twin   = t_up;
        t2->next       = t0;
        fB->he         = t0;

        // Cycle fB2 (vMid -> v0 -> v3 -> vMid)
        t0_b->target = v0;
        t0_b->next   = t1;
        t0_b->face   = fB2;
        t0_b->twin   = he0;
        he0->twin    = t0_b;
        t1->next     = t_up;
        t1->face     = fB2;
        t_up->target = vMid;
        t_up->next   = t0_b;
        t_up->face   = fB2;
        t_up->twin   = t_down;
        fB2->he      = t0_b;

        tabFace.push_back(fB2);
        tabHE.push_back(t0_b);
        tabHE.push_back(t_down);
        tabHE.push_back(t_up);
    }

    return vMid;
}

// ============================================================================
// 3. EDGE FLIP
// ============================================================================

bool Mesh::flipEdge(HalfEdge* he0) {
    if (!he0 || !he0->twin || !he0->face || !he0->twin->face) {
        return false;
    }

    HalfEdge* he1 = he0->next; // v1 -> v2
    HalfEdge* he2 = he1->next; // v2 -> v0
    HalfEdge* t0  = he0->twin; // v1 -> v0
    HalfEdge* t1  = t0->next;  // v0 -> v3
    HalfEdge* t2  = t1->next;  // v3 -> v1

    Vertex* v0 = he2->target;
    Vertex* v1 = he0->target;
    Vertex* v2 = he1->target;
    Vertex* v3 = t1->target;

    if (v2 == v3 || findHalfEdge(v2, v3) != nullptr) {
        return false;
    }

    Face* fA = he0->face;
    Face* fB = t0->face;

    if (v0->he == he0) v0->he = t1;
    if (v1->he == t0)  v1->he = he1;

    he0->target = v3;
    t0->target  = v2;

    // Cycle fA (v2 -> v3 -> v1)
    he0->next = t2; t2->next = he1; he1->next = he0;
    he0->face = fA; t2->face = fA;  he1->face = fA;
    fA->he    = he0;

    // Cycle fB (v3 -> v2 -> v0)
    t0->next  = he2; he2->next = t1; t1->next = t0;
    t0->face  = fB;  he2->face = fB; t1->face = fB;
    fB->he    = t0;

    return true;
}

// ============================================================================
// 4. ENTITY REMOVAL
// ============================================================================

void Mesh::removeFace(Face* f) {
    if (!f || !f->he) return;

    HalfEdge* he0 = f->he;
    HalfEdge* he1 = he0->next;
    HalfEdge* he2 = he1->next;
    HalfEdge* faceHes[3] = {he0, he1, he2};

    for (HalfEdge* he : faceHes) {
        if (he->twin) {
            he->twin->twin = nullptr;
        }
        detachVertexHalfEdge(getOrigin(he), he);
    }

    for (HalfEdge* he : faceHes) {
        tabHE.erase(std::remove(tabHE.begin(), tabHE.end(), he), tabHE.end());
        delete he;
    }

    tabFace.erase(std::remove(tabFace.begin(), tabFace.end(), f), tabFace.end());
    delete f;
}

void Mesh::removeVertex(Vertex* v) {
    if (!v) return;

    std::vector<Face*> incidentFaces;
    for (Face* f : tabFace) {
        if (!f || !f->he) continue;
        HalfEdge* h0 = f->he;
        HalfEdge* h1 = h0->next;
        HalfEdge* h2 = h1->next;
        if (h0->target == v || h1->target == v || h2->target == v) {
            incidentFaces.push_back(f);
        }
    }

    for (Face* f : incidentFaces) {
        removeFace(f);
    }

    tabVertex.erase(std::remove(tabVertex.begin(), tabVertex.end(), v), tabVertex.end());
    delete v;
}