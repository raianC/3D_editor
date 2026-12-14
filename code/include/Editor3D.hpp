//Editor3D.hpp

#pragma once
#include <vector>
#include <Face.hpp>
#include <Vertex.hpp>
#include <HalfEdge.hpp>
#include <Mesh.hpp>
#include <Scene.hpp>
#include <Algorithms.hpp>
#include <ToolBox.hpp>
#include <PLYLoader.hpp>
#include <ObjLoader.hpp>


class Editor3D {
    private:
        ToolBox Tool;
        Algorithms algo;
        Scene scene;
        PLYLoader plyLoader;
        ObjLoader objLoader;

        std::vector<std::vector<Vertex*>> TrashcanV;
        std::vector<std::vector<HalfEdge*>> TrashcanHE;
        std::vector<std::vector<Face*>> TrashcanF;

    
    public:
        Editor3D();
        ~Editor3D();

        void ClearTrash();
        void Restore();

        void Run();
        void Quit();
};