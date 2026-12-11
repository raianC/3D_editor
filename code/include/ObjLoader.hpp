// ObjLoader.hpp

#pragma once

#include "Loader.hpp"
#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <sstream>
#include <Eigen/Eigen/Dense>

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