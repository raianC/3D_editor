// Algorithms.hpp

#pragma once

#include <HalfEdge.hpp>
#include <Vertex.hpp>
#include <set>
#if __has_include(<eigen3/Eigen/Dense>)
    #include <eigen3/Eigen/Dense>
#else
    #include <Eigen/Eigen/Dense>
#endif

class Algorithms{
    private:
        struct Point{ // struct for disjkstra
            Vertex* vertex;
            HalfEdge* prev;   // the HalfEdge used to arrive at this vertex
            double dist;

        
            bool operator<(const Point& other) const{
                if(dist != other.dist){
                    return dist < other.dist;
                }
                return vertex < other.vertex;
            }
        };

    public:
        template <typename T> std::vector<T> vector_differance(std::vector<T>& vec1,std::vector<T>& vec2);
        template <typename T> std::vector<T> vector_union(std::vector<T>& vec1,std::vector<T>& vec2);

        template <typename T> bool IsIn(std::vector<T>& vec,T value);


        std::vector<HalfEdge*> getLinks(Vertex* origin); // return the outgoing halfedges linked to the origin Vertex
        std::vector<Vertex*> getNeighbors(Vertex* origin);
        std::vector<Face*> getLinkedFaces(Vertex* origin);
        std::vector<Vertex*> getnNeighbors(Vertex* origin,int n);
        std::vector<HalfEdge*> getnLinks(Vertex* origin,int n);

        void update(Point& current,std::set<Point>& vertexSet,std::unordered_map<Vertex*,Point>& bestKnownPoint);
        std::vector<HalfEdge*> Dijkstra(Vertex* origin, Vertex* target);
        double distance(Vertex* a,Vertex* b);


        std::unordered_map<HalfEdge*,Face*> FillGap(std::vector<HalfEdge*> borderHEList);
        std::unordered_map<HalfEdge*,Face*> FillGap(std::vector<Vertex*> borderPointList);
        
};
