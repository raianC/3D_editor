//Editor3D.cpp

#include "Editor3D.hpp"


Editor3D::Editor3D(){

}
Editor3D::~Editor3D(){
    ClearTrash();
}

void Editor3D::ClearTrash(){
    for(std::vector<Face*> list : TrashcanF){
        for(Face* face: list){
            delete face;
        }
    }
    for(std::vector<HalfEdge*> list : TrashcanHE){
        for(HalfEdge* he: list){
            delete he;
        }
    }
    for(std::vector<Vertex*> list : TrashcanV){
        for(Vertex* vertex: list){
            delete vertex;
        }
    }
    TrashcanF.clear();
    TrashcanHE.clear();
    TrashcanV.clear();
}

void Editor3D::Run(){

}

void Editor3D::Quit(){

}


