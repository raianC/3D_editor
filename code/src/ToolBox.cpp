#include <ToolBox.hpp>
#include <iostream>
#include <algorithm>

#define Tool_ERR(msg) \
    std::cerr << "[ToolBox::" << __func__ << "] " << msg << std::endl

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
    edit.modifiedV.push_back({old, v});
}


// Returns why a half-edge is broken, or nullptr if it looks fine
static const char* halfEdgeProblem(HalfEdge* he){
    if(he == nullptr)                   return "half-edge is null";
    if(he->Target() == nullptr)         return "no target vertex";
    if(he->getFace() == nullptr)        return "no face";
    if(he->Next() == nullptr)           return "next is null";
    if(he->Next()->Next() == nullptr)   return "next->next is null";
    if(he->Next()->Next()->Next() != he) return "next loop doesn't close after 3 half-edges";
    if(he->Twin() != nullptr && he->Twin()->Twin() != he) return "twin doesn't point back";
    return nullptr;
}

static bool checkEdit(Inspector& inspector, const EditResult& edit, const char* where){
    bool ok = true;
    auto report = [&](const char* list, size_t i, const char* why){
        std::cerr << "[ToolBox::" << where << "] " << list << "[" << i << "]: " << why << std::endl;
        ok = false;
    };

    for(size_t i = 0; i < edit.addedV.size(); i++){
        Vertex* v = edit.addedV[i];
        if(v == nullptr) report("addedV", i, "vertex is null");
        else if(!inspector.Testfundamentals(v)) report("addedV", i, "vertex has no half-edge");
    }
    for(size_t i = 0; i < edit.addedHE.size(); i++){
        if(const char* why = halfEdgeProblem(edit.addedHE[i])) report("addedHE", i, why);
    }
    for(size_t i = 0; i < edit.modifiedHE.size(); i++){
        if(const char* why = halfEdgeProblem(edit.modifiedHE[i].CurrentHE)) report("modifiedHE", i, why);
    }
    for(size_t i = 0; i < edit.addedF.size(); i++){
        Face* f = edit.addedF[i];
        if(f == nullptr) report("addedF", i, "face is null");
        else if(!inspector.TestIntegrity(f)) report("addedF", i, "face failed integrity test");
    }
    return ok;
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



HalfEdge* ToolBox::LinkVertexBorder(Vertex* origin, Vertex* target){
    std::vector<Vertex*> Neighbors = algo.getNeighbors(origin);

    if(std::find(Neighbors.begin(),Neighbors.end(),target)!=Neighbors.end()){
        std::cout<<"Link already exist"<<std::endl;
        return nullptr;
    }

    HalfEdge* newHalfEdge = new HalfEdge;
    newHalfEdge->setTarget(target);
    newHalfEdge->setTwin(nullptr);
    newHalfEdge->setNext(nullptr);
    newHalfEdge->setFace(nullptr);
    return newHalfEdge;
}

std::vector<HalfEdge*> ToolBox::LinkVertex(Vertex* origin, Vertex* target){

    std::vector<Vertex*> Neighbors = algo.getNeighbors(origin);
    std::vector<HalfEdge*> result = {};
    if(algo.IsIn(Neighbors, target)){
        std::cout<<"Link already exist"<<std::endl;
        return result;
    }

    HalfEdge* newHalfEdge = new HalfEdge;
    HalfEdge* newHalfEdgeTwin = new HalfEdge;

    newHalfEdge->setNext(nullptr);
    newHalfEdge->setFace(nullptr);
    newHalfEdgeTwin->setNext(nullptr);
    newHalfEdgeTwin->setFace(nullptr);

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
        Tool_ERR("Cannot create face, null half-edge (he0=" << he0 << ", he1=" << he1 << ", he2=" << he2 << ")");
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
    edit += Move(distance,target->Next()->Next()->Target());   // origine, même sur un bord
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









// Delete functions


EditResult ToolBox::Delete(Mesh* mesh,Face* face){
    EditResult edit;
    if(face == nullptr){
        Tool_ERR("Cannot delete: face is null");
        return edit;
    }

    HalfEdge* he0 = face->getHalfEdge();
    HalfEdge* he1 = he0->Next();
    HalfEdge* he2 = he1->Next();
    

    // Les sommets ne doivent plus pointer vers un half-edge supprimé
    HalfEdge* hes[3] = {he0, he1, he2};
    for(int i = 0; i < 3; i++){
        Vertex* v = hes[i]->Target();
        HalfEdge* out = hes[(i+1)%3];            // half-edge de cette face qui part de v
        if(v->getHalfEdge() != out) continue;

        HalfEdge* other = hes[i]->Twin();
        if(other == nullptr && out->Twin() != nullptr) other = out->Twin()->Next();
        recordV(edit, v);
        v->setHalfEdge(other);                   // nullptr si le sommet devient isolé
    }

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
        Tool_ERR("Cannot delete: vertex is null");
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
        Tool_ERR("Cannot delete: half-edge is null");
        return edit;
    }

    Face* face = target->getFace();
    Face* twinFace = target->Twin() != nullptr ? target->Twin()->getFace() : nullptr;

    edit += Delete(mesh,face);
    if(twinFace != nullptr){
        edit += Delete(mesh,twinFace);
    }
    return edit;
}












//Edge splitting

EditResult ToolBox::SplitEdge(Mesh* mesh, HalfEdge* he){
    
    EditResult edit;
    
    if(he == nullptr || mesh == nullptr){
        Tool_ERR("Cannot split: " << (mesh == nullptr ? "mesh is null" : "half-edge is null"));
        return edit;
    }
    
    if(he->Twin()==nullptr){
        edit = SplitEdgeBorder(mesh,he);
        checkEdit(inspector, edit, __func__);
        return edit;
    }


    //Split for non border HalfEdges
    //vertex affected by the change {origin,R,opposite,L}
    std::vector<Vertex*> Points = {he->Twin()->Target(),he->Twin()->Next()->Target(),he->Target(),he->Next()->Target()};

    std::vector<HalfEdge*> Link = {he->Twin()->Next(),he->Twin()->Next()->Next(),he->Next()->Next(), he->Next()};

    
    Vertex* newVertex = new Vertex;
    newVertex->setHalfEdge(nullptr);
    newVertex->setPosition(algo.middle(Points[0],Points[2]));

    recordHE(edit, Link[1]);
    recordHE(edit, Link[0]);
    recordHE(edit, Link[2]);
    recordHE(edit, Link[3]);

    // mémorisés maintenant, supprimés seulement à la fin
    HalfEdge* twin = he->Twin();
    Face* oldF1 = he->getFace();
    Face* oldF2 = twin->getFace();

    edit.removedF.push_back(oldF1);
    edit.removedF.push_back(oldF2);
    edit.removedHE.push_back(he);
    edit.removedHE.push_back(twin);

    // A et B ne doivent plus pointer vers l'arête supprimée
    if(Points[0]->getHalfEdge() == he){ recordV(edit, Points[0]); Points[0]->setHalfEdge(Link[0]); }
    if(Points[2]->getHalfEdge() == twin){ recordV(edit, Points[2]); Points[2]->setHalfEdge(Link[3]); }

    std::vector<HalfEdge*> newHE = LinkVertex(newVertex,Points[0]);

    for(int i=1; i<4;i++){
        std::vector<HalfEdge*> temp = LinkVertex(newVertex,Points[i]);
        newHE = algo.vector_union(newHE,temp); // add the other HalfEdges to the back
    }    

    Face* f1 = generateFace(newHE[0],Link[0],newHE[3]);
    Face* f2 = generateFace(newHE[2],Link[1],newHE[5]);
    Face* f3 = generateFace(newHE[4],Link[3],newHE[7]);
    Face* f4 = generateFace(newHE[6],Link[2],newHE[1]);

    mesh->addFace(f1);
    mesh->addFace(f2);
    mesh->addFace(f3);
    mesh->addFace(f4);

    // seulement maintenant : getNeighbors a besoin des Next() (sinon plantage)
    newVertex->setHalfEdge(newHE[0]);

    edit.addedF.push_back(f1);
    edit.addedF.push_back(f2);
    edit.addedF.push_back(f3);
    edit.addedF.push_back(f4);


    for (HalfEdge* element: newHE){
        mesh->addHalfEdge(element);
        edit.addedHE.push_back(element);
    }
    

    mesh->addVertex(newVertex);
    edit.addedV.push_back(newVertex);

    // en dernier : plus rien ne lit les anciens éléments
    mesh->DeleteFace(oldF1);
    mesh->DeleteFace(oldF2);
    mesh->DeleteHE(he);
    mesh->DeleteHE(twin);

    
    checkEdit(inspector, edit, __func__);
    return edit;
}       




EditResult ToolBox::SplitEdgeBorder(Mesh* mesh, HalfEdge* he){
    EditResult edit;

    if(he == nullptr || mesh == nullptr){
        Tool_ERR("Cannot split: " << (mesh == nullptr ? "mesh is null" : "half-edge is null"));
        return edit;
    }
    //vertex affected by the change {origin,opposite,third vertex}
    std::vector<Vertex*> Points = {he->Next()->Next()->Target(),he->Target(),he->Next()->Target()};

    std::vector<HalfEdge*> Link = {he->Next(),he->Next()->Next()};
    
    Vertex* newVertex = new Vertex;
    newVertex->setHalfEdge(nullptr);
    newVertex->setPosition(algo.middle(Points[0],Points[1]));

    recordHE(edit, Link[1]);
    recordHE(edit, Link[0]); 

    Face* oldFace = he->getFace();
    edit.removedHE.push_back(he);
    edit.removedF.push_back(oldFace);
    

    HalfEdge* he0 = LinkVertexBorder(Points[0],newVertex);
    HalfEdge* he4 = LinkVertexBorder(newVertex, Points[1]);
    std::vector<HalfEdge*> HE_list = LinkVertex(newVertex,Points[2]);
    newVertex->setHalfEdge(HE_list[0]);
    if(Points[0]->getHalfEdge() == he){ recordV(edit, Points[0]); Points[0]->setHalfEdge(he0); }
    
    Face* f1 = generateFace(he0,HE_list[0],Link[1]);
    Face* f2 = generateFace(he4,Link[0],HE_list[1]);

    edit.addedF.push_back(f1);
    edit.addedF.push_back(f2);
    mesh->addFace(f1);
    mesh->addFace(f2);

    edit.addedHE.push_back(he0);
    edit.addedHE.push_back(HE_list[0]);
    edit.addedHE.push_back(HE_list[1]);
    edit.addedHE.push_back(he4);

    mesh->addHalfEdge(he0);
    mesh->addHalfEdge(he4);
    mesh->addHalfEdge(HE_list[0]);
    mesh->addHalfEdge(HE_list[1]);
    
    mesh->addVertex(newVertex);
    edit.addedV.push_back(newVertex);

    // en dernier : LinkVertexBorder parcourt encore l'ancienne face
    mesh->DeleteFace(oldFace);
    mesh->DeleteHE(he);

    return edit;
}





EditResult ToolBox::FillGap(Mesh* mesh, std::vector<Vertex*> borderPointList){
    EditResult edit;
    int n = borderPointList.size();
    int i = 0;

    while (borderPointList.size()>=3){
        if (i>n){ // Security to prevent infinit loops
            Tool_ERR("Gap not filled after " << i << " iterations, " << borderPointList.size() << " border vertices left");
            break;
        }
        
        edit += FillTriGap(mesh, borderPointList);
        i++;
    }

    checkEdit(inspector, edit, __func__);
    return edit;
}


EditResult ToolBox::FillTriGap(Mesh* mesh, std::vector<Vertex*>& borderPointList){
    //fills simple triangular holes
    EditResult edit;

    //logic to put in a loop
    Vertex* Point1 = borderPointList[0];
    std::pair<Vertex*,HalfEdge*>  Point2 = algo.NextBorderVertex(Point1);
    std::pair<Vertex*,HalfEdge*>  Point3 = algo.NextBorderVertex(Point2.first);
    
    recordHE(edit,Point2.second);
    recordHE(edit,Point3.second);
    


    /*
    Creation of the new face and halfedges
    */

    HalfEdge* he0 = new HalfEdge;
    HalfEdge* he1 = new HalfEdge;
    HalfEdge* he2 = new HalfEdge;
    
    he0->setTarget(Point3.first);
    he1->setTarget(Point2.first);
    he2->setTarget(Point1);
    
    // modification des twins
    he0->setTwin(nullptr);
    he1->setTwin(Point3.second);
    Point3.second->setTwin(he1);
    he2->setTwin(Point2.second);
    Point2.second->setTwin(he2);


    Face* face = generateFace(he0,he1,he2);

    //Updating mesh
    mesh->addFace(face);
    mesh->addHalfEdge(he0);
    mesh->addHalfEdge(he1);
    mesh->addHalfEdge(he2);
    
    //saving changes
    edit.addedHE.push_back(he0);
    edit.addedHE.push_back(he1);
    edit.addedHE.push_back(he2);
    edit.addedF.push_back(face);

    //We remove the vertex that isn't bordering the hole anymore

    auto vert2 = std::find(borderPointList.begin(),borderPointList.end(),Point2.first);

    borderPointList.erase(vert2);

    
    return edit;
}



