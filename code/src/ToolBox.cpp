// ToolBox.cpp

#include <ToolBox.hpp>
#include <iostream>

bool ToolBox::getStatus(){
    return Block;
}

void ToolBox::Selection(int amount){
    // implement mouse selsection

    if(currentSelection.size()!= amount){

    }

}

void ToolBox::ResetSelection(){
    currentSelection.clear();
}


void ToolBox::Move(Eigen::Vector3d distance){
    for(auto target: currentSelection){
        target->setPosition(target->getPosition()+distance);
        return;
    }
}

void ToolBox::AddVertex(Mesh* mesh,Eigen::Vector3d position){
    Vertex* newVertex = new Vertex;
    newVertex->setPosition(position);
    mesh->addVertex(newVertex);

    std::cout<<"Please link the vertex to 2 other vertex"<<std::endl;
}

void ToolBox::Delete(Mesh* mesh){
    for(auto target: currentSelection){
        std::vector<HalfEdge*> HE_List = algo.getLinks(target);
    
        for(auto it: HE_List){
            mesh->DeleteFace(it->getFace());

            if(it->Twin() == nullptr){ // border case
                mesh->DeleteHE(it->Next());
                mesh->DeleteHE(it);
                continue;
            }

            mesh->DeleteHE(it->Next());
            mesh->DeleteHE(it->Twin());
            mesh->DeleteHE(it);
        }
        mesh->DeleteVertex(target);
    }
}

void ToolBox::LinkVertex(Mesh mesh){
    if(currentSelection.size()!=2){
        std::cout<<"Too many points selected. Try again."<<std::endl;
        return;
    }
    Vertex* origin = currentSelection[0];
    Vertex* target = currentSelection[1];

    std::vector<Vertex*> Neighbors = algo.getNeighbors(origin);
    
    if(std::find(Neighbors.begin(),Neighbors.end(),target)!=Neighbors.end()){
        std::cout<<"Link already exist"<<std::endl;
        return;
    }

    // test if nothing is in the way
    if(!algo.Is_visible(origin,target)){
        std::cout<<"Link can't be made"<<std::endl;
    }
    
    HalfEdge* newHalfEdge = new HalfEdge;
    HalfEdge* newHalfEdgeTwin = new HalfEdge;

    newHalfEdge->setTwin(newHalfEdgeTwin);
    newHalfEdgeTwin->setTwin(newHalfEdge);

    newHalfEdge->setTarget(target);
    newHalfEdgeTwin->setTarget(origin);




    

}