//HalfEdge.cpp

#include "3D_model/HalfEdge.hpp"
#include "3D_model/Vertex.hpp"
#include "3D_model/Face.hpp"

Vertex* HalfEdge::Target(){
    return target;
}

HalfEdge* HalfEdge::Next(){
    return next;
}

HalfEdge* HalfEdge::Twin(){
    return twin;
}

Face* HalfEdge::getFace(){
    return face;
}

Vertex* HalfEdge::getOrigin(){
    return this->next->next->Target();
}

bool HalfEdge::isEdge(){
    return Edge;
}

void HalfEdge::setTarget(Vertex* vtx){
    target = vtx;
}

void HalfEdge::setNext(HalfEdge* he){
    next = he;
}

void HalfEdge::setTwin(HalfEdge* he){
    twin = he;
}

void HalfEdge::setFace(Face* newface){
    face = newface;
}

void HalfEdge::operator=(HalfEdge* other){
    this->face = other->getFace();
    this->target = other->Target();
    this->next = other->Next();
    this->twin = other->Twin();
    this->Edge = other->isEdge();
}