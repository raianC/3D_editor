#include <ToolBox.hpp>
#include <iostream>
#include <algorithm>

#define Tool_ERR(msg) \
    std::cerr << "[ToolBox::" << __func__ << "] " << msg << std::endl

// ---------------------------------------------------------------------------
// Petits utilitaires locaux au fichier
// ---------------------------------------------------------------------------
namespace {

template <typename T>
bool contains(const std::vector<T>& v, const T& x){
    return std::find(v.begin(), v.end(), x) != v.end();
}

template <typename T>
void eraseValue(std::vector<T>& v, const T& x){
    v.erase(std::remove(v.begin(), v.end(), x), v.end());
}

} // namespace

// ---------------------------------------------------------------------------

bool ToolBox::getStatus(){
    return Block;
}

void ToolBox::Selection(int amount){
    // La sélection à la souris est faite par Scene (clic droit).
    if(static_cast<int>(currentSelectionHE.size()) != amount){

    }
}


Eigen::Vector3d ToolBox::middle(Vertex* origin,Vertex* target){
    return (origin->getPosition() + target->getPosition())/2;
}

// Crée une paire de half-edges origin->target / target->origin (jumelles).
// Renvoie {origin->target, target->origin}, ou un vecteur VIDE en cas d'échec.
// (Renvoyé par valeur : l'ancienne version renvoyait une référence vers une variable locale.)
std::vector<HalfEdge*> ToolBox::LinkVertex(Vertex* origin, Vertex* target){
    std::vector<HalfEdge*> result = {};

    if(origin == nullptr || target == nullptr || origin == target){
        Tool_ERR("Error: invalid vertices");
        return result;
    }

    std::vector<Vertex*> Neighbors = algo.getNeighbors(origin);
    if(contains(Neighbors, target)){
        std::cout<<"Link already exist"<<std::endl;
        return result;
    }

    HalfEdge* newHalfEdge = new HalfEdge;
    HalfEdge* newHalfEdgeTwin = new HalfEdge;

    newHalfEdge->setTwin(newHalfEdgeTwin);
    newHalfEdgeTwin->setTwin(newHalfEdge);

    newHalfEdge->setTarget(target);
    newHalfEdgeTwin->setTarget(origin);

    result.push_back(newHalfEdge);
    result.push_back(newHalfEdgeTwin);

    return result;
}

// Crée la face triangulaire (he0 -> he1 -> he2 -> he0).
// Les half-edges doivent être donnés dans l'ordre du cycle.
Face* ToolBox::generateFace(HalfEdge* he0,HalfEdge* he1, HalfEdge* he2){
    if(he0==nullptr||he1==nullptr||he2==nullptr){
        Tool_ERR("Error: null HalfEdge");
        return nullptr;
    }

    Face* newFace = new Face;
    newFace->setHalfEdge(he0);

    he0->setNext(he1);
    he1->setNext(he2);
    he2->setNext(he0);

    he0->setFace(newFace);
    he1->setFace(newFace);
    he2->setFace(newFace);

    return newFace;
}

std::vector<Vertex*>& ToolBox::getSelectionV(){
    return currentSelectionV;
}
std::vector<HalfEdge*>& ToolBox::getSelectionHE(){
    return currentSelectionHE;
}
std::vector<Face*>& ToolBox::getSelectionF(){
    return currentSelectionF;
}

void ToolBox::ResetSelection(){
    currentSelectionV.clear();
    currentSelectionHE.clear();
    currentSelectionF.clear();
}


// Déplace un sommet de 'distance' et mémorise son ancienne position (pour l'annulation).
EditResult ToolBox::Move(Eigen::Vector3d distance, Vertex* target){
    EditResult edit;
    if(target == nullptr){
        Tool_ERR("Error: Missing Vertex");
        return edit;
    }
    Eigen::Vector3d oldPosition = target->getPosition();
    edit.OldPosition.insert({target, oldPosition});
    target->setPosition(oldPosition + distance);
    return edit;
}

EditResult ToolBox::Move(Eigen::Vector3d distance, HalfEdge* target){
    EditResult edit;
    if(target == nullptr){
        Tool_ERR("Error: Missing HalfEdge");
        return edit;
    }

    Vertex* a = target->Target();
    Vertex* b = nullptr;
    if(target->Twin() != nullptr){
        b = target->Twin()->Target();
    }
    else if(target->Next() != nullptr && target->Next()->Next() != nullptr){
        b = target->Next()->Next()->Target();   // cas bord : origine = cible du dernier half-edge du triangle
    }

    if(a == nullptr || b == nullptr){
        Tool_ERR("Error: incomplete HalfEdge");
        return edit;
    }

    EditResult ra = Move(distance, a);
    EditResult rb = Move(distance, b);
    edit.OldPosition.insert(ra.OldPosition.begin(), ra.OldPosition.end());
    edit.OldPosition.insert(rb.OldPosition.begin(), rb.OldPosition.end());
    return edit;
}

EditResult ToolBox::Move(Eigen::Vector3d distance, Face* target){
    EditResult edit;
    if(target == nullptr){
        Tool_ERR("Error: Missing Face");
        return edit;
    }
    std::vector<Vertex*> VertexList = target->getPoints();
    for(Vertex* v : VertexList){
        EditResult sub = Move(distance, v);
        edit.OldPosition.insert(sub.OldPosition.begin(), sub.OldPosition.end());
    }
    return edit;
}


void ToolBox::AddVertex(Mesh* mesh,Eigen::Vector3d position){
    if(mesh == nullptr){
        Tool_ERR("Error: Missing Mesh");
        return;
    }
    Vertex* newVertex = new Vertex;
    newVertex->setPosition(position);
    mesh->addVertex(newVertex);

    std::cout<<"Please link the vertex to 2 other vertex"<<std::endl;
}

// Supprime un sommet (et toutes les faces qui le touchent).
//  - target != nullptr : supprime ce sommet seulement
//  - target == nullptr : supprime tous les sommets de la sélection
// Les éléments supprimés sont retirés de la sélection.
EditResult ToolBox::Delete(Mesh* mesh,Vertex* target){
    EditResult edit;
    if(mesh == nullptr){
        Tool_ERR("Error: Missing Mesh");
        return edit;
    }

    std::vector<Vertex*> toDelete;
    if(target != nullptr) toDelete.push_back(target);
    else                  toDelete = currentSelectionV;   // copie : la sélection est modifiée en route

    for(Vertex* v : toDelete){
        if(v == nullptr) continue;

        // Pour chaque half-edge sortant de v, on récupère sa face (v->X, X->Y, Y->v)
        std::vector<HalfEdge*> outgoing = algo.getLinks(v);
        std::vector<Face*>     faces;
        std::vector<HalfEdge*> hes;        // tous les half-edges des faces supprimées
        std::vector<HalfEdge*> opposites;  // arêtes X->Y en face de v
        std::vector<Vertex*>   rimX, rimY;

        for(HalfEdge* he : outgoing){
            if(he == nullptr) continue;
            HalfEdge* b = he->Next();                    // X -> Y
            HalfEdge* c = (b != nullptr) ? b->Next() : nullptr;   // Y -> v
            if(b == nullptr || c == nullptr){
                Tool_ERR("incomplete face, skipped");
                continue;
            }

            Face* f = he->getFace();
            if(f != nullptr && !contains(faces, f)) faces.push_back(f);

            for(HalfEdge* h : {he, b, c}){
                if(!contains(hes, h)) hes.push_back(h);
            }
            opposites.push_back(b);
            rimX.push_back(he->Target());
            rimY.push_back(b->Target());
        }

        // 1) Les sommets voisins ne doivent plus pointer vers un half-edge supprimé
        for(size_t i = 0; i < opposites.size(); i++){
            for(Vertex* w : {rimX[i], rimY[i]}){
                if(w != nullptr && w != v && w->getHalfEdge() != nullptr && contains(hes, w->getHalfEdge())){
                    w->setHalfEdge(nullptr);
                }
            }
        }

        // 2) Les arêtes opposées deviennent des bords : on coupe le lien avec leur jumelle
        //    et on redonne un half-edge sortant valide aux voisins.
        for(size_t i = 0; i < opposites.size(); i++){
            HalfEdge* t = opposites[i]->Twin();          // Y -> X, dans la face voisine
            if(t == nullptr || contains(hes, t)) continue;

            t->setTwin(nullptr);
            if(rimY[i] != nullptr && rimY[i]->getHalfEdge() == nullptr){
                rimY[i]->setHalfEdge(t);                 // sort de Y
            }
            if(rimX[i] != nullptr && rimX[i]->getHalfEdge() == nullptr && t->Next() != nullptr){
                rimX[i]->setHalfEdge(t->Next());         // sort de X
            }
        }

        // 3) La sélection ne doit plus contenir d'éléments supprimés
        eraseValue(currentSelectionV, v);
        for(HalfEdge* h : hes)   eraseValue(currentSelectionHE, h);
        for(Face* f : faces)     eraseValue(currentSelectionF, f);

        // 4) Suppression dans le mesh (et mémorisation pour l'annulation)
        for(Face* f : faces){
            edit.removedF.push_back(f);
            mesh->DeleteFace(f);
        }
        for(HalfEdge* h : hes){
            edit.removedHE.push_back(h);
            mesh->DeleteHE(h);
        }
        edit.removedV.push_back(v);
        mesh->DeleteVertex(v);
    }
    return edit;
}

// Coupe l'arête 'target' en deux au milieu : un nouveau sommet M est créé et relié
// aux sommets opposés, ce qui donne 4 triangles (2 si l'arête est au bord).
//
//          C                      C
//         / \                    /|\
//        /   \                  / | \
//       A --> B      =>        A--M--B
//        \   /                  \ | /
//         \ /                    \|/
//          D                      D
EditResult ToolBox::SplitEdge(Mesh* mesh, HalfEdge* target){
    EditResult edit;
    if(mesh == nullptr || target == nullptr){
        Tool_ERR("Error: null Mesh or HalfEdge");
        return edit;
    }

    // --- Face 1 : A -> B -> C -> A (target = A -> B) ---
    HalfEdge* he_BC = target->Next();
    HalfEdge* he_CA = (he_BC != nullptr) ? he_BC->Next() : nullptr;
    if(he_BC == nullptr || he_CA == nullptr || he_CA->Next() != target){
        Tool_ERR("Error: the face of this HalfEdge is not a triangle");
        return edit;
    }
    Vertex* A = he_CA->Target();
    Vertex* B = target->Target();
    Vertex* C = he_BC->Target();
    Face*   F1 = target->getFace();

    HalfEdge* twin = target->Twin();

    // ------------------------------------------------------------------
    // Cas bord : une seule face à couper en 2 triangles (A,M,C) et (M,B,C)
    // ------------------------------------------------------------------
    if(twin == nullptr){
        Vertex* M = new Vertex;
        M->setPosition(middle(A, B));

        std::vector<HalfEdge*> lMC = LinkVertex(M, C);
        if(lMC.size() != 2){
            Tool_ERR("Error: cannot link the new vertex");
            delete M;
            return edit;
        }
        HalfEdge* hAM = new HalfEdge;   // A -> M (bord, sans jumelle)
        HalfEdge* hMB = new HalfEdge;   // M -> B (bord, sans jumelle)
        hAM->setTarget(M);
        hMB->setTarget(B);

        mesh->addVertex(M);

        mesh->DeleteFace(F1);
        mesh->DeleteHE(target);
        edit.removedF.push_back(F1);
        edit.removedHE.push_back(target);

        Face* f1 = generateFace(hAM,    lMC[0], he_CA);   // A->M, M->C, C->A
        Face* f2 = generateFace(hMB,    he_BC,  lMC[1]);  // M->B, B->C, C->M

        mesh->addHalfEdge(hAM); mesh->addHalfEdge(hMB);
        mesh->addHalfEdge(lMC[0]); mesh->addHalfEdge(lMC[1]);
        mesh->addFace(f1); mesh->addFace(f2);

        M->setHalfEdge(lMC[0]);
        A->setHalfEdge(hAM);
        return edit;
    }

    // ------------------------------------------------------------------
    // Cas intérieur : 2 faces (A,B,C) et (B,A,D) -> 4 triangles
    // ------------------------------------------------------------------
    HalfEdge* he_AD = twin->Next();
    HalfEdge* he_DB = (he_AD != nullptr) ? he_AD->Next() : nullptr;
    if(he_AD == nullptr || he_DB == nullptr || he_DB->Next() != twin){
        Tool_ERR("Error: the twin face is not a triangle");
        return edit;
    }
    Vertex* D  = he_AD->Target();
    Face*   F2 = twin->getFace();

    Vertex* M = new Vertex;
    M->setPosition(middle(A, B));     // milieu de l'arête A-B

    std::vector<HalfEdge*> lMC = LinkVertex(M, C);   // {M->C, C->M}
    std::vector<HalfEdge*> lMD = LinkVertex(M, D);   // {M->D, D->M}
    std::vector<HalfEdge*> lMA = LinkVertex(M, A);   // {M->A, A->M}
    std::vector<HalfEdge*> lMB = LinkVertex(M, B);   // {M->B, B->M}
    if(lMC.size() != 2 || lMD.size() != 2 || lMA.size() != 2 || lMB.size() != 2){
        Tool_ERR("Error: cannot link the new vertex");
        return edit;
    }

    mesh->addVertex(M);

    // Suppression des 2 anciennes faces et de l'arête coupée
    mesh->DeleteFace(F1);
    mesh->DeleteFace(F2);
    mesh->DeleteHE(target);
    mesh->DeleteHE(twin);
    edit.removedF.push_back(F1);
    edit.removedF.push_back(F2);
    edit.removedHE.push_back(target);
    edit.removedHE.push_back(twin);

    // 4 nouveaux triangles (sens anti-horaire)
    Face* f1 = generateFace(lMA[1], lMC[0], he_CA);   // A->M, M->C, C->A
    Face* f2 = generateFace(lMB[0], he_BC,  lMC[1]);  // M->B, B->C, C->M
    Face* f3 = generateFace(lMB[1], lMD[0], he_DB);   // B->M, M->D, D->B
    Face* f4 = generateFace(lMA[0], he_AD,  lMD[1]);  // M->A, A->D, D->M

    for(auto* pair : {&lMC, &lMD, &lMA, &lMB}){
        mesh->addHalfEdge((*pair)[0]);
        mesh->addHalfEdge((*pair)[1]);
    }
    mesh->addFace(f1); mesh->addFace(f2);
    mesh->addFace(f3); mesh->addFace(f4);

    // Les sommets doivent pointer vers un half-edge sortant encore valide
    M->setHalfEdge(lMC[0]);
    A->setHalfEdge(lMA[1]);   // A -> M
    B->setHalfEdge(lMB[1]);   // B -> M

    return edit;
}
