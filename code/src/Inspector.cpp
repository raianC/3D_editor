// Inspector.cpp


#include <Inspector.hpp>
#include <iostream>

#define INSP_ERR(msg) \
    std::cerr << "[Inspector::" << __func__ << "] " << msg << std::endl

bool Inspector::Testfundamentals(HalfEdge* he){
    if (he == nullptr){return false;}

    if (he->Next()==nullptr || he->Next()->Next()==nullptr){
        INSP_ERR(" Hole in Halfedge sequence detected");
        return false;
    }
    if (he->getFace()==nullptr || he->Target() == nullptr){
        INSP_ERR(" Dangling HalfEdge found");
        return false;
    }

    if (he->Twin()==nullptr){
        return (he->Next()->Next()->Next()==he);
    }
    return (he->Next()->Next()->Next() == he && he->Twin()->Twin() == he);
}

bool Inspector::Testfundamentals(Face* face){
    HalfEdge* he = face->getHalfEdge();
    if (he == nullptr){
        INSP_ERR("Face not ancored");
        return false;
    }
    if (!Testfundamentals(he)){
        return false;
    }
    if(he->getFace()== face && he->Next()->getFace() == face && he->Next()->Next()->getFace()==face){
        return true;
    }
    return false;
}

bool Inspector::Testfundamentals(Vertex* vertex){
    return !(vertex->getHalfEdge() == nullptr);
}


bool Inspector::TestIntegrity(Face* face){
    if (!Testfundamentals(face)){
        return false;
    }
    HalfEdge* he = face->getHalfEdge();
    if (!Testfundamentals(he->Next()) || !Testfundamentals(he->Next()->Next())){
        return false;
    }
    
    std::vector<Vertex*> points = face->getPoints();
    for ( Vertex* vert : points){
        if (!Testfundamentals(vert)){
            return false;
        }
    }

    return true;
}




