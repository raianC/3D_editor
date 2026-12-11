//Vertex.cpp

#include "3D_model/Vertex.hpp"
#include "3D_model/HalfEdge.hpp"


Eigen::Vector3d Vertex::getPosition(){
    return position;
}

HalfEdge* Vertex::getHalfEdge(){
    return halfedge;
}

void Vertex::setPosition(Eigen::Vector3d newPosition){
    position = newPosition;
}

void Vertex::setHalfEdge(HalfEdge* he){
    halfedge = he;
}

bool Vertex::operator==(Vertex* other){
    if(this->getPosition()==other->getPosition()){
        return true;
    }
    return false;
}