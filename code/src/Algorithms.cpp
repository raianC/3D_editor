// ALgorithms.cpp

#include "Algorithms.hpp"
#include <eigen3/Eigen/Dense>

double Algorithms::distance(Vertex* a, Vertex* b){
    Eigen::Vector3d vector = a->getPosition() - b->getPosition();
    return std::sqrt(std::pow(vector[0],2)+std::pow(vector[1],2)+std::pow(vector[2],2));
}

