// Toolbox.hpp

#include <3D_model/Vertex.hpp>
#include <3D_model/Mesh.hpp>

class ToolBox{
    public:
        void Selection();// tool for selecting vertex
        void Move(Vertex* target, Eigen::Vector3d distance); // tool to move vertexs around
        
        // tools for change in topologie
        void Delete(Mesh* mesh , Vertex* newVertex);
        void Delete(Mesh* mesh, std::vector<Vertex*> vectorlist);    
        void AddVertex(Mesh* mesh, Vertex* target);
        
        void LinkVertex(Vertex* target, Vertex* newNeignbord);
};