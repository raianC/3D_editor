//main.cpp

#include "3D_model/Mesh.hpp"
#include "camera.hpp"
#include "PLYLoader.hpp"
#include "ObjLoader.hpp"
#include "Editor3D.hpp"
#include <filesystem>
#include <algorithm>
#include <iostream>
#include <chrono>

using Clock = std::chrono::steady_clock;

static double elapsedMs(Clock::time_point start, Clock::time_point end) {
    return std::chrono::duration<double, std::milli>(end - start).count();
}

// Affiche le mesh dans l'éditeur (une seule Scene, possédée par Editor3D)
static int showMesh(Mesh& mesh, Clock::time_point startTime) {
    std::cout << "[Chrono] TEMPS TOTAL avant affichage : " << elapsedMs(startTime, Clock::now()) << " ms" << std::endl;

    Editor3D editor;
    if (!editor.Run(mesh.getHalfEdges())) {
        return -1;
    }
    return 0;
}

int main() {
    std::filesystem::path doss = std::filesystem::current_path();
    std::filesystem::path doss3D = doss.parent_path().parent_path() / "3DModels";

    auto startTime = Clock::now();
    std::string filePath = (doss3D / "Fantasy Dragon.ply").string(); // Changez le nom du fichier ici pour tester différents fichiers 3D

    if (filePath.empty()) {
        std::cerr << "Erreur : Aucun fichier spécifié." << std::endl;
        return -1;
    }

    std::string ext = std::filesystem::path(filePath).extension().string();   // ".obj", ".PLY", ...
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return std::tolower(c); });

    if (ext == ".ply") {
        std::cout << "Chargement d'un fichier PLY." << std::endl;
        PLYLoader LYloader;
        LYloader.LoadFile(filePath);
        std::cout << "[Chrono] TEMPS  chargement : " << elapsedMs(startTime, Clock::now()) << " ms" << std::endl;
        Mesh mesh(LYloader.GetPoints(), LYloader.GetFaces());
        return showMesh(mesh, startTime);
    }
    else if (ext == ".obj") {
        std::cout << "Chargement d'un fichier OBJ." << std::endl;
        ObjLoader Objloader;
        Objloader.LoadFile(filePath);
        std::cout << "[Chrono] TEMPS  chargement : " << elapsedMs(startTime, Clock::now()) << " ms" << std::endl;
        std::cout << "Finished loading OBJ file." << std::endl;
        Mesh mesh(Objloader.GetPoints(), Objloader.GetFaces());
        return showMesh(mesh, startTime);
    }

    std::cerr << "Erreur : Format de fichier non supporté. Seuls les fichiers .ply et .obj sont acceptés." << std::endl;
    return -1;
}