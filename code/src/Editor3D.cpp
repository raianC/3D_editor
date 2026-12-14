// Editor3D_toolbar.cpp
// Fonctions de Editor3D liées aux algorithmes et à la barre d'outils.

#include "Editor3D.hpp"
#include <sstream>
#include <string>
#include <iostream>

Editor3D::Editor3D() : Tool(), algo(), scene(), plyLoader(), objLoader() {
    
    SetupKeyBind();
}

Editor3D::~Editor3D(){
    ClearTrash();
}

void Editor3D::SetupKeyBind(){
    // La sélection faite à la souris dans la scène alimente Tool
    scene.setToolBox(&Tool);

    // J : plus court chemin (Dijkstra) entre 2 sommets sélectionnés
    scene.addKeyBinding(GLFW_KEY_J, "Dijkstra", [this]() {
        std::vector<Vertex*>& sel = Tool.getSelectionV();
        std::vector<HalfEdge*> path = algo.Dijkstra(sel[0], sel[1]);

        if (path.empty()) {
            scene.setHighlight({}, {});
            scene.setStatus("Dijkstra : aucun chemin");
            return;
        }
        scene.setHighlight({}, path);   // arêtes du chemin en jaune
        scene.setStatus("Dijkstra : " + std::to_string(path.size()) + " arete(s)");
    }, 2);

    // K : voisins du sommet sélectionné
    scene.addKeyBinding(GLFW_KEY_K, "Voisins", [this]() {
        std::vector<Vertex*> neighbors = algo.getNeighbors(Tool.getSelectionV()[0]);

        scene.setHighlight(neighbors, {});   // sommets voisins en vert
        scene.setStatus("Voisins : " + std::to_string(neighbors.size()));
    }, 1);

    // L : liens (half-edges sortants) du sommet sélectionné
    scene.addKeyBinding(GLFW_KEY_L, "Liens", [this]() {
        std::vector<HalfEdge*> links = algo.getLinks(Tool.getSelectionV()[0]);

        scene.setHighlight({}, links);       // arêtes en jaune
        scene.setStatus("Liens : " + std::to_string(links.size()));
    }, 1);
}

// --- Accès direct aux algorithmes -----------------------------------------

std::vector<Vertex*> Editor3D::GetNeighbors(Vertex* v){
    return algo.getNeighbors(v);
}

std::vector<HalfEdge*> Editor3D::GetLinks(Vertex* v){
    return algo.getLinks(v);
}

std::vector<HalfEdge*> Editor3D::ShortestPath(Vertex* from, Vertex* to){
    return algo.Dijkstra(from, to);
}

// --- Versions utilisant la sélection à la souris ---------------------------

std::vector<Vertex*> Editor3D::NeighborsOfSelection(){
    const std::vector<Vertex*>& sel = Tool.getSelectionV();
    if(sel.size() != 1){
        scene.setStatus("Selectionnez 1 sommet (clic droit)");
        return {};
    }

    std::vector<Vertex*> neighbors = algo.getNeighbors(sel[0]);

    scene.setHighlight(neighbors, {});
    scene.setStatus(std::to_string(neighbors.size()) + " voisin(s)");
    return neighbors;
}

std::vector<HalfEdge*> Editor3D::LinksOfSelection(){
    const std::vector<Vertex*>& sel = Tool.getSelectionV();
    if(sel.size() != 1){
        scene.setStatus("Selectionnez 1 sommet (clic droit)");
        return {};
    }

    std::vector<HalfEdge*> links = algo.getLinks(sel[0]);

    scene.setHighlight({}, links);
    scene.setStatus(std::to_string(links.size()) + " lien(s)");
    return links;
}

std::vector<HalfEdge*> Editor3D::ShortestPathBetweenSelection(){
    const std::vector<Vertex*>& sel = Tool.getSelectionV();
    if(sel.size() != 2){
        scene.setStatus("Selectionnez 2 sommets (Maj + clic droit)");
        return {};
    }

    std::vector<HalfEdge*> path = algo.Dijkstra(sel[0], sel[1]);
    if(path.empty()){
        scene.setHighlight({}, {});
        scene.setStatus("Aucun chemin trouve");
        return path;
    }

    double length = 0.0;
    for(HalfEdge* he : path){
        length += (he->getOrigin()->getPosition() - he->Target()->getPosition()).norm();
    }

    std::ostringstream msg;
    msg << "Chemin : " << path.size() << " arete(s), longueur " << length;

    scene.setHighlight({}, path);
    scene.setStatus(msg.str());
    return path;
}

// --- Lancement ---------------------------------------------------------------
// Ouvre la fenêtre, enregistre les raccourcis (J / K / L) puis lance la boucle de rendu.
// Bloque jusqu'à la fermeture de la fenêtre. Renvoie false si la fenêtre n'a pas pu s'ouvrir.
bool Editor3D::Run(std::vector<HalfEdge*> halfEdges){
    scene.window();   // crée la fenêtre GLFW + le contexte OpenGL

    if(scene.getwindow() == nullptr){
        std::cerr << "Erreur critique : Impossible d'initialiser la fenetre ou OpenGL." << std::endl;
        return false;
    }

    SetupKeyBind();   // (re)déclarer les raccourcis est sans danger : une touche déjà utilisée est remplacée
    scene.draw(halfEdges, scene.getwindow());
    return true;
}
void Editor3D::ClearTrash(){
    for(std::vector<Face*> list : TrashcanF){
        for(Face* face: list){
            delete face;
        }
    }
    for(std::vector<HalfEdge*> list : TrashcanHE){
        for(HalfEdge* he: list){
            delete he;
        }
    }
    for(std::vector<Vertex*> list : TrashcanV){
        for(Vertex* vertex: list){
            delete vertex;
        }
    }
    TrashcanF.clear();
    TrashcanHE.clear();
    TrashcanV.clear();
}

void Editor3D::Run(){

}

void Editor3D::Quit(){

}


