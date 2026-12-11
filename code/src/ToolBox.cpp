// ToolBox.cpp

#include <ToolBox.hpp>
#include <iostream>


void ToolBox::Selection(int amount){
    // implement mouse selsection

    if(currentSelection.size()!= amount){

    }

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
}

void ToolBox::Delete(Mesh* mesh){
    for(auto target: currentSelection){
        std::vector<HalfEdge*> HE_List = algo.getLinks(target);
        std::vector<HalfEdge*> HE_twin_List = {};
    
        for(auto it: HE_List){
            if(it->Twin() == nullptr){
                mesh->DeleteHE(it);
                continue;
            }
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
    ////////////////////////////
    //placeholder
    ///////////////////////////
    
    HalfEdge* newHalfEdge = new HalfEdge;
    HalfEdge* newHalfEdgeTwin = new HalfEdge;


    

}