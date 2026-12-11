//Editor3D.hpp

#pragma once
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

    
    public:
        Editor3D();
        ~Editor3D();

        void Run();
        void Quit();
};