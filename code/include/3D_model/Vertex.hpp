//vertex.hpp

#pragma once

#if __has_include(<eigen3/Eigen/Dense>)
    #include <eigen3/Eigen/Dense>
#else
    #include <Eigen/Eigen/Dense>
#endif

class HalfEdge;

class Vertex {
    private:
        Eigen::Vector3d position;
        HalfEdge* halfedge;
    public:
    
        Eigen::Vector3d getPosition();
        HalfEdge* getHalfEdge();
        void setPosition(Eigen::Vector3d newPosition);
        void setHalfEdge(HalfEdge* he);

        bool operator==(Vertex* other);
        void operator=(Vertex* other);
};
