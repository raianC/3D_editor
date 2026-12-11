//main
#include "3D_model/Mesh.hpp"
#include "Scene.hpp"
#include "camera.hpp"
#include "Loader.hpp"
#include "PLYLoader.hpp"
#include "ObjLoader.hpp"
#include <filesystem>

#include <chrono>

using Clock = std::chrono::steady_clock;

static double elapsedMs(Clock::time_point start, Clock::time_point end) {
    return std::chrono::duration<double, std::milli>(end - start).count();
}

int main() {
    std::filesystem::path doss = std::filesystem::current_path();
    std::filesystem::path doss3D = doss.parent_path().parent_path()/"3DModels";

    auto startTime = Clock::now();
    std::string filePath = doss3D.append("Fantasy Dragon.obj").string(); // Changez le nom du fichier ici pour tester différents fichiers 3D
    Scene scene;


    if (filePath.empty()) {
        std::cerr << "Erreur : Aucun fichier spécifié." << std::endl;
        return -1;
    }
    else if (filePath.substr(filePath.find_last_of(".") + 1) == "PLY" || filePath.substr(filePath.find_last_of(".") + 1) == "ply") {
        std::cout << "Chargement d'un fichier PLY." << std::endl;
        PLYLoader LYloader;
        LYloader.LoadFile(filePath);
        Mesh mesh(LYloader.GetPoints(), LYloader.GetFaces());
        scene.window();
    
        // VÉRIFICATION CRITIQUE : Si la fenêtre n'a pas pu s'ouvrir, on arrête tout pour éviter le crash
        if (scene.getwindow() == nullptr) {
            std::cerr << "Erreur critique : Impossible d'initialiser la fenêtre ou OpenGL." << std::endl;
            return -1;
        }
        
        std::cout << "[Chrono] TEMPS TOTAL avant affichage : " << elapsedMs(startTime, Clock::now()) << " ms" << std::endl;

        scene.draw(mesh.getHalfEdges(), scene.getwindow());
    }
    else if (filePath.substr(filePath.find_last_of(".") + 1) == "obj") {
        std::cout << "Chargement d'un fichier OBJ." << std::endl;
        ObjLoader Objloader;
        Objloader.LoadFile(filePath);
        std::cout << "Finished loading OBJ file." << std::endl;
        Mesh mesh(Objloader.GetPoints(), Objloader.GetFaces());

        scene.window();
    
        // VÉRIFICATION CRITIQUE : Si la fenêtre n'a pas pu s'ouvrir, on arrête tout pour éviter le crash
        if (scene.getwindow() == nullptr) {
            std::cerr << "Erreur critique : Impossible d'initialiser la fenêtre ou OpenGL." << std::endl;
            return -1;
        }
        
        std::cout << "[Chrono] TEMPS TOTAL avant affichage : " << elapsedMs(startTime, Clock::now()) << " ms" << std::endl;

        scene.draw(mesh.getHalfEdges(), scene.getwindow());
    }
    else {
        std::cerr << "Erreur : Format de fichier non supporté. Seuls les fichiers .ply et .obj sont acceptés." << std::endl;
        return -1;
    }
    
    

    return 0;
}