// Inspector.hpp



#pragma once

#if __has_include(<eigen3/Eigen/Dense>)
    #include <eigen3/Eigen/Dense>
#else
    #include <Eigen/Eigen/Dense>
#endif

#include <HalfEdge.hpp>
#include <Face.hpp>
#include <Vertex.hpp>



class Inspector{
    public:
        
        bool Testfundamentals(HalfEdge* he);
        bool Testfundamentals(Face* face);
        bool Testfundamentals(Vertex* vertex);

        bool TestIntegrity(Face* face);




};
