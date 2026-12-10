// Algorithms.hpp

#pragma once

#include <HalfEdge.hpp>
#include <Vertex.hpp>

class Algorithms{
    public:
        void Neighbors();
        void Path(Vertex* origin, Vertex* goal);
        void Dikjtra(Vertex* start, Vertex* target);
        double distance(Vertex* a,Vertex* b);
        
};