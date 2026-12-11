//Mesh.cpp

#include "3D_model/Mesh.hpp"
#include <iostream>
#include <algorithm>


Mesh::Mesh(std::vector<Eigen::Vector3d> V,std::vector<std::vector<int>> F){
    tabVertex.resize(V.size());
    tabFace.resize(F.size());
    tabHE.resize(3*F.size());

    // Initialisation du tableau de Vertex
    for (int i=0; i<V.size(); ++i){
        Vertex* temp = new Vertex;
        temp->setPosition(V[i]);
        temp->setHalfEdge(nullptr);
        tabVertex[i]=temp;
    }
    std::cout << "Vertices initialized: " << std::endl;

    // Initialisation du tableau de Face
    for (int i=0; i<F.size(); ++i){
        Face* temp = new Face;
        temp->setHalfEdge(nullptr);
        tabFace[i]=temp;
    }
    std::cout << "Faces initialized: " << std::endl;

    struct SortedEdge{
        int v1,v2;
        int maxv,minv;
        HalfEdge* he;

        int operator<(const SortedEdge& other) const {
            if (maxv == other.maxv){
                return minv < other.minv;
            }
            return maxv < other.maxv;
        }
    };

    std::vector<SortedEdge> edgeList;
    edgeList.reserve(3*F.size());

    // Initialisation du tableau de HalfEdge
    for (int i=0; i<F.size(); ++i){
        
        HalfEdge* pHE0,*pHE1,*pHE2;
        pHE0 = new HalfEdge; pHE1 = new HalfEdge; pHE2 = new HalfEdge;
        SortedEdge e0,e1,e2;

        e0.v1 = F[i][0]; e0.v2 = F[i][1]; e0.maxv = std::max(e0.v1,e0.v2); e0.minv = std::min(e0.v1,e0.v2); e0.he = pHE0;
        e1.v1 = F[i][1]; e1.v2 = F[i][2]; e1.maxv = std::max(e1.v1,e1.v2); e1.minv = std::min(e1.v1,e1.v2); e1.he = pHE1;
        e2.v1 = F[i][2]; e2.v2 = F[i][0]; e2.maxv = std::max(e2.v1,e2.v2); e2.minv = std::min(e2.v1,e2.v2); e2.he = pHE2;
        edgeList.push_back(e0); edgeList.push_back(e1); edgeList.push_back(e2);

        pHE0->setTarget(tabVertex[F[i][1]]);
        pHE1->setTarget(tabVertex[F[i][2]]);
        pHE2->setTarget(tabVertex[F[i][0]]);

        if (tabVertex[F[i][0]]->getHalfEdge()==nullptr){
            tabVertex[F[i][0]]->setHalfEdge(pHE0);
        }
         if (tabVertex[F[i][1]]->getHalfEdge()==nullptr){
            tabVertex[F[i][1]]->setHalfEdge(pHE1);
        }
         if (tabVertex[F[i][2]]->getHalfEdge()==nullptr){
            tabVertex[F[i][2]]->setHalfEdge(pHE2);
        }
        
        pHE0->setNext(pHE1); pHE1->setNext(pHE2); pHE2->setNext(pHE0);

        pHE0->setFace(tabFace[i]); pHE1->setFace(tabFace[i]); pHE2->setFace(tabFace[i]);

        if (tabFace[i]->getHalfEdge() == nullptr){
            tabFace[i]->setHalfEdge(pHE0);
        }

        tabHE[3*i] = pHE0; tabHE[3*i+1] = pHE1; tabHE[3*i+2] = pHE2;
    }
    std::cout << "HalfEdges initialized, twins left to determine " << std::endl;

    // Determination des twins
    std::sort(edgeList.begin(), edgeList.end());
    for (int i=0; i<edgeList.size(); ++i){
        if (edgeList[i].he->Twin() != nullptr) continue; // Si le twin est déjà trouvé, on peut sortir de la boucle interne
        for (int j=i+1; j<edgeList.size(); ++j){
            // Si les arêtes ne sont pas identiques, on peut sortir de la boucle interne
            if (edgeList[j].maxv != edgeList[i].maxv || edgeList[j].minv != edgeList[i].minv) break;

            if (edgeList[j].he->Twin() != nullptr) continue;   // Si le twin est déjà trouvé, on peut sortir de la boucle interne

            if (edgeList[i].v1 == edgeList[j].v2 && edgeList[i].v2 == edgeList[j].v1){
                edgeList[i].he->setTwin(edgeList[j].he);
                edgeList[j].he->setTwin(edgeList[i].he);
                break; // On peut sortir de la boucle interne une fois le twin trouvé
            }
        }
    }

    std::cout << "Twins determined" << std::endl;
    //Determination du barycentre
    gravcenter = Eigen::Vector3d(0,0,0);
    for (int i=0; i<V.size(); ++i){
        gravcenter += V[i];
    }
    gravcenter /= V.size();
    std::cout << "Gravity center determined: " << gravcenter.transpose() << std::endl;
}

Mesh::~Mesh(){
    for (int i = 0; i<tabVertex.size(); ++i){
        delete tabFace[i];
    }
    
    for (int i = 0; i<tabFace.size(); ++i){
        delete tabFace[i];
    }
    
    for (int i = 0; i<tabHE.size(); ++i){
        delete tabHE[i];
    }

    tabVertex.clear();
    tabFace.clear();
    tabHE.clear();
}

void Mesh::addVertex(Vertex* newvertex){
    tabVertex.push_back(newvertex);
}

void Mesh::addFace(Face* newface){
    tabFace.push_back(newface);
}

void Mesh::addHalfEdge(HalfEdge* new_he){
    tabHE.push_back(new_he);
}

void Mesh::DeleteVertex(Vertex* target) {
    auto it = std::find(tabVertex.begin(), tabVertex.end(), target);

    if (it != tabVertex.end()) {
        std::swap(*it, tabVertex.back());
        tabVertex.pop_back();
        delete target;        // free the object
    }
}

void Mesh::DeleteHE(HalfEdge* target) {
    auto it = std::find(tabHE.begin(), tabHE.end(), target);

    if (it != tabHE.end()) {
        std::swap(*it, tabHE.back());
        tabHE.pop_back();
        delete target;
    }
}

void Mesh::DeleteFace(Face* target) {
    auto it = std::find(tabFace.begin(), tabFace.end(), target);

    if (it != tabFace.end()) {
        std::swap(*it, tabFace.back());
        tabFace.pop_back();
        delete target;
    }
}

const std::vector<Vertex*>& Mesh::getVertices() const {
    return tabVertex;
}

const std::vector<Face*>& Mesh::getFaces() const {
    return tabFace;
}

const std::vector<HalfEdge*>& Mesh::getHalfEdges() const {
    return tabHE;
}
