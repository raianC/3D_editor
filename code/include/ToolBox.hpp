// Toolbox.hpp

#pragma once

#include <3D_model/Vertex.hpp>
#include <3D_model/Mesh.hpp>
#include <Algorithms.hpp>



struct ModifiedHE{
    HalfEdge* OldHE;
    HalfEdge* CurrentHE;
};

struct ModifiedV{
    Vertex* OldV;
    Vertex* CurrentV;
    Eigen::Vector3d OldPosition;

};

struct EditResult {
    
    std::vector<Vertex*>   removedV,  addedV;
    std::vector<HalfEdge*> removedHE, addedHE;
    std::vector<Face*>     removedF,  addedF;
    
    std::vector<ModifiedHE> modifiedHE;
    std::vector<ModifiedV> modifiedV;

    
    
    EditResult operator+(const EditResult& other) const;
    void operator+=(const EditResult& other);
};





class ToolBox{
    private:
        Algorithms algo;
        std::vector<Vertex*> currentSelectionV;
        std::vector<HalfEdge*> currentSelectionHE;
        std::vector<Face*> currentSelectionF;
        bool Block = false;

        //sub fonctions to help the Tools
        void AddVertex(Mesh* mesh, Eigen::Vector3d position);
        
        Eigen::Vector3d middle(Vertex* vertex1, Vertex* vertex2);

        HalfEdge* LinkVertexBorder(Vertex* origin, Vertex* target);
        std::vector<HalfEdge*> LinkVertex(Vertex* origin, Vertex* target);

        Face* generateFace(HalfEdge* he0,HalfEdge* he1, HalfEdge* he2);

    public:
        
        bool getStatus();
        
        void Selection(int amount);// tool for selecting vertex
        void ResetSelection();


        std::vector<Vertex*>& getSelectionV();
        std::vector<HalfEdge*>& getSelectionHE();
        std::vector<Face*>& getSelectionF();


        EditResult Move(Eigen::Vector3d distance, Vertex* target);
        EditResult Move(Eigen::Vector3d distance, HalfEdge* target);
        EditResult Move(Eigen::Vector3d distance, Face* target);
        
        //
        EditResult Delete(Mesh* mesh, Face* target);
        EditResult Delete(Mesh* mesh, Vertex* target);
        EditResult Delete(Mesh* mesh, HalfEdge* target);

        EditResult SplitEdge(Mesh* mesh, HalfEdge* target);
        EditResult SplitEdgeBorder(Mesh* mesh, HalfEdge* target);
        

        
        
};

