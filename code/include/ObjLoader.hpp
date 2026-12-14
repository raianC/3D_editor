// ObjLoader.hpp

#pragma once

#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <sstream>

#if __has_include(<eigen3/Eigen/Dense>)
    #include <eigen3/Eigen/Dense>
#else
    #include <Eigen/Eigen/Dense>
#endif

class ObjLoader {
    private:
        bool Error = false;
        std::vector<Eigen::Vector3d> tabPoint;
        std::vector<std::vector<int>> tabFace;
    public:
        ObjLoader();
        void LoadFile(std::string filePath);
        const std::vector<Eigen::Vector3d>& GetPoints() const;
        const std::vector<std::vector<int>>& GetFaces() const;
};

