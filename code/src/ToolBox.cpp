// ToolBox.cpp

#include <ToolBox.hpp>
#include <iostream>

#define Tool_ERR(msg) \
    std::cerr << "[ToolBox::" << __func__ << "] " << msg << std::endl

bool ToolBox::getStatus(){
    return Block;
}

void ToolBox::Selection(int amount){
    // implement mouse selsection

    if(currentSelectionHE.size()!= amount){

    }

}

Eigen::Vector3d ToolBox::middle(Vertex* origin,Vertex* target){
    return (origin->getPosition() + target->getPosition())/2;
}

std::vector<HalfEdge*>& ToolBox::LinkVertex(Vertex* origin, Vertex* target){

    std::vector<Vertex*> Neighbors = algo.getNeighbors(origin);
    std::vector<HalfEdge*> result = {};

    if(std::find(Neighbors.begin(),Neighbors.end(),target)!=Neighbors.end()){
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

Face* ToolBox::generateFace(HalfEdge* he0,HalfEdge* he1, HalfEdge* he2){
    if(he0==nullptr||he1==nullptr||he2==nullptr){
        Tool_ERR("Error");
        return nullptr;
    }

    Face* newFace = new Face;
    newFace->setHalfEdge(he0);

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


EditResult ToolBox::Move(Eigen::Vector3d distance, Vertex* target){
    EditResult edit;
    if(target==nullptr){
        Tool_ERR("Error: Missing Vertex");
        return edit;
    }

    edit.OldPosition.try_emplace(target, target->getPosition());
    target->setPosition(target->getPosition()+distance);
    return edit;
}

EditResult ToolBox::Move(Eigen::Vector3d distance, HalfEdge* target){
    EditResult edit;
    std::vector<Vertex*> VertexList = {};
    if(target==nullptr||target->Twin()==nullptr){
        Tool_ERR("Error: Missing HalfEdge");
        return edit;
    }
    EditResult a = Move(distance,target->Target());
    EditResult b = Move(distance,target->Twin()->Target());
    edit.OldPosition.insert(a.OldPosition.begin(), a.OldPosition.end());
    edit.OldPosition.insert(b.OldPosition.begin(), b.OldPosition.end());
    return edit;
}

EditResult ToolBox::Move(Eigen::Vector3d distance, Face* target){
    EditResult edit;
    std::vector<Vertex*> VertexList = target->getPoints();
    for(int i =0; i<VertexList.size(); i++){
        EditResult sub = Move(distance,VertexList[i]);
        edit.OldPosition.insert(sub.OldPosition.begin(), sub.OldPosition.end());
    }
    return edit;
}


void ToolBox::AddVertex(Mesh* mesh,Eigen::Vector3d position){
    Vertex* newVertex = new Vertex;
    newVertex->setPosition(position);
    mesh->addVertex(newVertex);

    std::cout<<"Please link the vertex to 2 other vertex"<<std::endl;
}

EditResult ToolBox::Delete(Mesh* mesh,Vertex* target){
    EditResult edit;
    for(auto target: currentSelectionV){
        std::vector<HalfEdge*> HE_List = algo.getLinks(target);
    
        for(auto it: HE_List){
            edit.removedF.push_back(it->getFace());
            mesh->DeleteFace(it->getFace());

            if(it->Twin() == nullptr){ // border case
                edit.removedHE.push_back(it->Next());
                edit.removedHE.push_back(it);
                mesh->DeleteHE(it->Next());
                mesh->DeleteHE(it);
                continue;
            }

            edit.removedHE.push_back(it->Next());
            edit.removedHE.push_back(it->Twin());
            edit.removedHE.push_back(it);
            mesh->DeleteHE(it->Next());
            mesh->DeleteHE(it->Twin());
            mesh->DeleteHE(it);
        }
        edit.removedV.push_back(target);
        mesh->DeleteVertex(target);
    }
    return edit;
}

EditResult ToolBox::SplitEdge(Mesh* mesh, HalfEdge* target){
    EditResult edit;
    if(target == nullptr){Tool_ERR("Error"); return;}
    if(target->Twin()==nullptr){
        //border case to implement
        return; //Placeholder
    }


    //Split for non border HalfEdges
    //vertex affected by the change {origin,L,opposite,R}
    std::vector<Vertex*> Points = {target->Twin()->Next()->Target(),target->Target(),target->Next()->Target(),target->Twin()->Target()};

    
    Vertex* newVertex = new Vertex;
    newVertex->setPosition(middle(Points[0],Points[1]));

    mesh->DeleteFace(target->getFace());
    mesh->DeleteFace(target->Twin()->getFace());
    mesh->DeleteHE(target);
    mesh->DeleteHE(target->Twin());

    std::vector<HalfEdge*> newHE = LinkVertex(newVertex,Points[0]);

    for(int i=1; i<4;i++){
        newHE = algo.vector_union(newHE,LinkVertex(newVertex,Points[i])); // add the other HalfEdges to the back
    }




    Face* f1 = generateFace(newHE[0],target->Next(),newHE[3]);
    Face* f2 = generateFace(newHE[2],,newHE[5]);
    Face* f3 = generateFace(newHE[4],,newHE[7]);
    Face* f4 = generateFace(newHE[6],,newHE[1]);

}       






