//Editor3D.hpp

#pragma once
#include <vector>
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

        // Branche la ToolBox sur la scène et crée les boutons de la barre d'outils.
        // À appeler une fois, dans le constructeur.
        void SetupKeyBind();

        // --- Accès direct aux algorithmes ---------------------------------
        // Voisins directs d'un sommet
        std::vector<Vertex*>   GetNeighbors(Vertex* v);
        // Half-edges sortant d'un sommet (leur Target() est un voisin)
        std::vector<HalfEdge*> GetLinks(Vertex* v);
        // Plus court chemin (Dijkstra) entre deux sommets, vide si aucun chemin
        std::vector<HalfEdge*> ShortestPath(Vertex* from, Vertex* to);

        // --- Versions utilisant la sélection faite à la souris ------------
        // (affichent leur résultat dans la barre d'outils et dans la scène)
        std::vector<Vertex*>   NeighborsOfSelection();
        std::vector<HalfEdge*> LinksOfSelection();
        std::vector<HalfEdge*> ShortestPathBetweenSelection();

        bool Run(std::vector<HalfEdge*> halfEdges);
};
