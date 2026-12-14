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





// EditResult operators    


void EditResult::operator+=(const EditResult& other){
    for(Vertex* vertex: other.removedV){
        removedV.push_back(vertex);
    }
    for(Vertex* vertex: other.addedV){
        addedV.push_back(vertex);
    }

    for(Face* face: other.removedF){
        removedF.push_back(face);
    }
    for(Face* face: other.addedF){
        addedF.push_back(face);
    }

    for(HalfEdge* he: other.removedHE){
        removedHE.push_back(he);
    }
    for(HalfEdge* he: other.addedHE){
        addedHE.push_back(he);
    }
    for(auto& p: other.modifiedHE) {
        modifiedHE.push_back(p);
    }
    for(auto& p: other.modifiedV)  {
        modifiedV.push_back(p);
    }
}

EditResult EditResult::operator+(const EditResult& other) const {
    EditResult result = *this;
    result += other;
    return result;
}




static void recordHE(EditResult& edit, HalfEdge* he){
    HalfEdge* old = new HalfEdge;
    *old = *he;                              // snapshot of the current state
    edit.modifiedHE.push_back({old, he});    // {OldHE, CurrentHE}
}

static void recordV(EditResult& edit, Vertex* v){
    Vertex* old = new Vertex;
    *old = *v;
    edit.modifiedV.push_back({old, v, v->getPosition()});
}












// Getters
bool ToolBox::getStatus(){
    return Block;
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





void ToolBox::Selection(int amount){
    // La sélection à la souris est faite par Scene (clic droit).
    if(static_cast<int>(currentSelectionHE.size()) != amount){

    }
}


Eigen::Vector3d ToolBox::middle(Vertex* origin,Vertex* target){
    return (origin->getPosition() + target->getPosition())/2;
}


HalfEdge* ToolBox::LinkVertexBorder(Vertex* origin, Vertex* target){
    std::vector<Vertex*> Neighbors = algo.getNeighbors(origin);

    if(std::find(Neighbors.begin(),Neighbors.end(),target)!=Neighbors.end()){
        std::cout<<"Link already exist"<<std::endl;
        return nullptr;
    }

    HalfEdge* newHalfEdge = new HalfEdge;
    newHalfEdge->setTarget(target);
    return newHalfEdge;
}

std::vector<HalfEdge*> ToolBox::LinkVertex(Vertex* origin, Vertex* target){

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






void ToolBox::ResetSelection(){
    currentSelectionV.clear();
    currentSelectionHE.clear();
    currentSelectionF.clear();
}













//Move Functions


// Déplace un sommet de 'distance' et mémorise son ancienne position (pour l'annulation).
EditResult ToolBox::Move(Eigen::Vector3d distance, Vertex* target){
    EditResult edit;
    if(target == nullptr){
        Tool_ERR("Error: Missing Vertex");
        return edit;
    }

    recordV(edit, target);
    target->setPosition(target->getPosition()+distance);
    return edit;
}

EditResult ToolBox::Move(Eigen::Vector3d distance, HalfEdge* target){
    EditResult edit;
    if(target == nullptr){
        Tool_ERR("Error: Missing HalfEdge");
        return edit;
    }
    edit += Move(distance,target->Target());
    edit += Move(distance,target->Twin()->Target());
    return edit;
}

EditResult ToolBox::Move(Eigen::Vector3d distance, Face* target){
    EditResult edit;
    if(target == nullptr){
        Tool_ERR("Error: Missing Face");
        return edit;
    }
    std::vector<Vertex*> VertexList = target->getPoints();
    for(int i =0; i<VertexList.size(); i++){
        edit += Move(distance,VertexList[i]);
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











// Delete functions


EditResult ToolBox::Delete(Mesh* mesh,Face* face){
    EditResult edit;
    if(face == nullptr){
        Tool_ERR("Error");
        return edit;
    }

    HalfEdge* he0 = face->getHalfEdge();
    HalfEdge* he1 = he0->Next();
    HalfEdge* he2 = he1->Next();
    

    // Modifying the Twins if there are any
    if(he0->Twin()!=nullptr){
        recordHE(edit, he0->Twin());
        he0->Twin()->setTwin(nullptr);
    }
    if(he1->Twin()!=nullptr){
        recordHE(edit, he1->Twin());
        he1->Twin()->setTwin(nullptr);
    }
    if(he2->Twin()!=nullptr){
        recordHE(edit, he2->Twin());
        he2->Twin()->setTwin(nullptr);
    }
    
    // Removing the Face and its HalfEdges
    edit.removedHE.push_back(he0);
    edit.removedHE.push_back(he1);
    edit.removedHE.push_back(he2);
    edit.removedF.push_back(face);

    mesh->DeleteFace(face);
    mesh->DeleteHE(he0);
    mesh->DeleteHE(he1);
    mesh->DeleteHE(he2);

    return edit;
}

// Supprime un sommet (et toutes les faces qui le touchent).
//  - target != nullptr : supprime ce sommet seulement
//  - target == nullptr : supprime tous les sommets de la sélection
// Les éléments supprimés sont retirés de la sélection.
EditResult ToolBox::Delete(Mesh* mesh,Vertex* target){
    EditResult edit;
    if(target == nullptr){
        Tool_ERR("Error");
        return edit;
    }
    std::vector<Face*> face_List = algo.getLinkedFaces(target);
    
    for(auto it: face_List){
        edit += Delete(mesh,it);
    }
    edit.removedV.push_back(target);
    mesh->DeleteVertex(target);
    
    return edit;
}

EditResult ToolBox::Delete(Mesh* mesh,HalfEdge* target){ 
    EditResult edit;

    if(target == nullptr){
        Tool_ERR("Error");
        return edit;
    }

    edit += Delete(mesh,target->getFace());
    if(target->Twin()!=nullptr){
        edit += Delete(mesh,target->Twin()->getFace());
    }
    return edit;
}












//Edge splitting

EditResult ToolBox::SplitEdge(Mesh* mesh, HalfEdge* he){
    
    EditResult edit;
    
    if(he == nullptr || mesh == nullptr){
        Tool_ERR("Error");
        return edit;
    }
    
    if(he->Twin()==nullptr){
        edit = SplitEdgeBorder(mesh,he);
        return edit;
    }


    //Split for non border HalfEdges
    //vertex affected by the change {origin,R,opposite,L}
    std::vector<Vertex*> Points = {he->Twin()->Target(),he->Twin()->Next()->Target(),he->Target(),he->Next()->Target()};

    
    Vertex* newVertex = new Vertex;
    newVertex->setPosition(middle(Points[0],Points[2]));

    recordHE(edit, he->Twin()->Next()->Next());
    recordHE(edit, he->Twin()->Next());
    recordHE(edit, he->Next()->Next());
    recordHE(edit, he->Next());

    mesh->DeleteFace(he->getFace());
    mesh->DeleteFace(he->Twin()->getFace());
    mesh->DeleteHE(he);
    mesh->DeleteHE(he->Twin());

    edit.removedF.push_back(he->getFace());
    edit.removedF.push_back(he->Twin()->getFace());
    edit.removedHE.push_back(he);
    edit.removedHE.push_back(he->Twin());

    std::vector<HalfEdge*> newHE = LinkVertex(newVertex,Points[0]);

    for(int i=1; i<4;i++){
        newHE = algo.vector_union(newHE,LinkVertex(newVertex,Points[i])); // add the other HalfEdges to the back
    }
    newHE[0]->setNext(he->Twin()->Next());
    newHE[4]->setNext(newHE[0]);
    newHE[3]->setNext(he->Twin()->Next()->Next());
    newHE[6]->setNext(newHE[3]);
    newHE[5]->setNext(he->Next());
    newHE[8]->setNext(newHE[5]);
    newHE[2]->setNext(he->Next()->Next());
    newHE[7]->setNext(newHE[2]);
    

    Face* f1 = generateFace(newHE[0],he->Twin()->Next(),newHE[4]);
    Face* f2 = generateFace(newHE[3],he->Twin()->Next()->Next(),newHE[6]);
    Face* f3 = generateFace(newHE[5],he->Next(),newHE[8]);
    Face* f4 = generateFace(newHE[2],he->Next()->Next(),newHE[7]);

    mesh->addFace(f1);
    mesh->addFace(f2);
    mesh->addFace(f3);
    mesh->addFace(f4);

    edit.addedF.push_back(f1);
    edit.addedF.push_back(f2);
    edit.addedF.push_back(f3);
    edit.addedF.push_back(f4);

    edit.removedHE.push_back(he);
    edit.removedHE.push_back(he->Twin());


    for (HalfEdge* element: newHE){
        mesh->addHalfEdge(element);
        edit.addedHE.push_back(element);
    }
    

    mesh->addVertex(newVertex);
    edit.addedV.push_back(newVertex);
    he->Twin()->Next()->Next()->setNext(newHE[6]);
    he->Twin()->Next()->setNext(newHE[4]);
    he->Next()->Next()->setNext(newHE[7]);
    he->Next()->setNext(newHE[8]);
    

    return edit;
}       




EditResult ToolBox::SplitEdgeBorder(Mesh* mesh, HalfEdge* he){
    EditResult edit;

    if(he == nullptr || mesh == nullptr){
        Tool_ERR("Error");
        return edit;
    }
    //vertex affected by the change {origin,opposite,third vertex}
    std::vector<Vertex*> Points = {he->getOrigin(),he->Target(),he->Next()->Target()};
    
    Vertex* newVertex = new Vertex;
    newVertex->setPosition(middle(Points[0],Points[1]));

    recordHE(edit, he->Next()->Next());
    recordHE(edit, he->Next()); 

    edit.removedHE.push_back(he);
    edit.removedF.push_back(he->getFace());
    
    mesh->DeleteHE(he);
    mesh->DeleteFace(he->getFace());
    

    HalfEdge* he0 = LinkVertexBorder(Points[0],newVertex);
    HalfEdge* he4 = LinkVertexBorder(newVertex, Points[1]);
    std::vector<HalfEdge*> HE_list = LinkVertex(newVertex,Points[2]);
    
    Face* f1 = generateFace(he0,HE_list[0],he->Next()->Next());
    Face* f2 = generateFace(he4,he->Next(),HE_list[1]);

    edit.addedF.push_back(f1);
    edit.addedF.push_back(f2);
    mesh->addFace(f1);
    mesh->addFace(f2);
    
    he0->setNext(HE_list[0]);
    HE_list[0]->setNext(he->Next()->Next());
    HE_list[1]->setNext(he4);
    he4->setNext(he->Next());

    


    edit.addedHE.push_back(he0);
    edit.addedHE.push_back(HE_list[0]);
    edit.addedHE.push_back(HE_list[1]);
    edit.addedHE.push_back(he4);

    mesh->addVertex(newVertex);
    edit.addedV.push_back(newVertex);

    he->Next()->Next()->setNext(he0);
    he->Next()->setNext(HE_list[1]);

    return edit;
}



