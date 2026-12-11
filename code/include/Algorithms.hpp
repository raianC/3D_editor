// Algorithms.hpp

#pragma once

#include <HalfEdge.hpp>
#include <Vertex.hpp>
#include <set>

class Algorithms{
    public:
        template <typename T> std::vector<T> vector_differance(std::vector<T>& vec1,std::vector<T>& vec2);
        template <typename T> std::vector<T> vector_union(std::vector<T>& vec1,std::vector<T>& vec2);

        template <typename T> bool IsIn(std::vector<T>& vec,T value);


        std::vector<HalfEdge*> getLinks(Vertex* origin); // return the outgoing halfedges linked to the origin Vertex
        std::vector<Vertex*> getNeighbors(Vertex* origin);
        std::vector<Face*> getLinkedFaces(Vertex* origin);
        std::vector<Vertex*> getnNeighbors(Vertex* origin,int n);
        
        void update(Vertex* vertex, std::vector<Vertex*>& New_HE_list,std::unordered_map<Vertex*,HalfEdge*>& prevMap,std::unordered_map<Vertex*, double>& distMap);
        std::vector<HalfEdge*> Dikjtra(Vertex* origin, Vertex* target);
        double distance(Vertex* a,Vertex* b);

        bool Is_visible(Vertex* origin, Vertex* target); // test if there are any obstacles between the two points (HalfEdge,Face or Vertex)
        std::unordered_map<HalfEdge*,Face*> FillGap(std::vector<HalfEdge*> borderList);
        
};