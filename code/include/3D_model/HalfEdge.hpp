// HalfEdge.hpp

#pragma once

class Face;
class Vertex;

class HalfEdge {
    private:
        Vertex* target;
        HalfEdge* next;
        HalfEdge* twin;
        Face* face;
        bool Edge = false;

    public:
        Vertex* Target();
        HalfEdge* Next();
        HalfEdge* Twin();
        
        Face* getFace();
        Vertex* getOrigin();
        bool isEdge();

        void setTarget(Vertex* vtx);
        void setNext(HalfEdge* he);
        void setTwin(HalfEdge* he);
        void setFace(Face* newface);


        void operator=(HalfEdge* other);
};

