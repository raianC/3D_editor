// ToolBox.cpp

#include <ToolBox.hpp>


void ToolBox::Move(Vertex* target, Eigen::Vector3d distance){
    target->setPosition(target->getPosition()+distance);
    return;
}

void ToolBox::AddVertex(Mesh* mesh, Vertex* newVertex){

}

void ToolBox::Delete(Mesh* mesh, Vertex* target){

}

void ToolBox::Delete(Mesh* mesh, std::vector<Vertex*> vertexlist){
    
}

void ToolBox::LinkVertex(Vertex* target, Vertex* newNeignbord){

}