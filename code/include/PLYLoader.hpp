// PlyLoader.hpp

#pragma once


#include <vector>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdint>
#include <algorithm>

#if __has_include(<eigen3/Eigen/Dense>)
    #include <eigen3/Eigen/Dense>
#else
    #include <Eigen/Eigen/Dense>
#endif

class PLYLoader {
    private:
        bool Error;
        std::vector<Eigen::Vector3d> tabPoint;
        std::vector<std::vector<int>> tabFace;
        
        struct Property {
            std::string name;
            std::string type;        // scalar type, or the INDEX type for a list
            int size;
            bool isList = false;
            std::string countType;   // only used when isList
        };

        std::string format;
        
        std::vector<Property> vertexProps;
        std::vector<Property> faceProps;
        
        int vertexPropertyCount = 0;
        int facePropertyCount = 0;
        int nbVertices = 0;
        int nbFaces = 0;

    public:
        PLYLoader();
        void LoadFile(std::string filePath);

        const std::vector<Eigen::Vector3d>& GetPoints() const;
        const std::vector<std::vector<int>>& GetFaces() const;

        int TypeSize(const std::string& type);

        void HeaderReader(std::ifstream& File3D);
        
        void AsciiLoader(std::ifstream& File3D);
        
        void BinaryLoader(std::ifstream& File3D);
        double ReadScalar(std::ifstream& f, const std::string& type);

};
