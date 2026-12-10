//Face.cpp
#include "3D_model/Face.hpp"
#include "3D_model/HalfEdge.hpp"


HalfEdge* Face::getHalfEdge() {
    return halfedge;
}

void Face::setHalfEdge(HalfEdge* he){
    halfedge = he;
}