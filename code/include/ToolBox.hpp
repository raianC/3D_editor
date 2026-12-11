// Toolbox.hpp

#include <3D_model/Vertex.hpp>
#include <3D_model/Mesh.hpp>
#include <Algorithms.hpp>

class ToolBox{
    private:
        Algorithms algo;
        std::vector<Vertex*> currentSelection;
        bool Block = false;

    public:
        bool getStatus();
        void Selection(int amount);// tool for selecting vertex
        void ResetSelection();
        void Move(Eigen::Vector3d distance); // tool to move vertexs around
        
        // tools for change in topologie
        void Delete(Mesh* mesh);

        void AddVertex(Mesh* mesh, Eigen::Vector3d position);
        
        void LinkVertex(Mesh mesh);
};