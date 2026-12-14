//Face.cpp

#include "3D_model/Face.hpp"
#include "3D_model/HalfEdge.hpp"
#include <iostream>

#define Face_ERR(msg) \
    std::cerr << "[ToolBox::" << __func__ << "] " << msg << std::endl


HalfEdge* Face::getHalfEdge() {
    return halfedge;
}

void Face::setHalfEdge(HalfEdge* he){
    halfedge = he;
}

std::vector<Vertex*> Face::getPoints(){
    if(halfedge==nullptr||halfedge->Next()==nullptr||halfedge->Next()->Next()==nullptr){
        Face_ERR("Error : face is missing HalfEdges");
        return {};
    }
    std::vector<Vertex*> result = {halfedge->Target(),halfedge->Next()->Target(),halfedge->Next()->Next()->Target()};
    return result;
}

Eigen::Vector3d Face::getNormal(){
    std::vector<Vertex*> Points = this->getPoints();
    Vertex* v0 = Points[0];
    Vertex* v1 = Points[1];
    Vertex* v2 = Points[2];
    Eigen::Vector3d normal = (v1->getPosition()-v0->getPosition()).cross(v2->getPosition()-v0->getPosition());
    return normal;
}

void Face::operator=(Face* other){
    this->halfedge = other->getHalfEdge();
}