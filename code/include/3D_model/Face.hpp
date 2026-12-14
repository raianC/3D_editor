//Face.hpp

#pragma once

class HalfEdge;
#include <Vertex.hpp>

#include <vector>
#if __has_include(<eigen3/Eigen/Dense>)
    #include <eigen3/Eigen/Dense>
#else
    #include <Eigen/Eigen/Dense>
#endif

class Face {
    private:
        HalfEdge* halfedge;
    public:
        HalfEdge* getHalfEdge();
        void setHalfEdge(HalfEdge* he);

        std::vector<Vertex*> getPoints();
        Eigen::Vector3d getNormal();

        void operator=(Face* other);
};