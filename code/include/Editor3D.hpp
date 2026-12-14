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

        std::vector<Vertex*> GetNeighbors(Vertex* v);
        std::vector<HalfEdge*> GetLinks(Vertex* v);
        std::vector<HalfEdge*> ShortestPath(Vertex* from, Vertex* to);

        void SetupKeyBind();
        std::vector<HalfEdge*> ShortestPathBetweenSelection();
        std::vector<HalfEdge*> LinksOfSelection();
        std::vector<Vertex*> NeighborsOfSelection();


        void ClearTrash();
        void Restore();

        bool Run(std::vector<HalfEdge*> halfEdges);

};