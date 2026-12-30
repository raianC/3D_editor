// Algorithms.cpp

#include "Algorithms.hpp"
#include <iostream>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>
#include <cmath>
#include <vector>

#define ALGO_ERR(msg) \
    std::cerr << "[Algorithms::" << __func__ << "] " << msg << std::endl

template <typename T> bool Algorithms::IsIn(std::vector<T>& vec,T value){
    if(std::find(vec.begin(),vec.end(),value)==vec.end()){
        return false;
    }    
    return true;
}


template<typename T> std::vector<T> Algorithms::vector_differance(std::vector<T>& vec1, std::vector<T>& vec2){
    std::vector<T> result = {};
    for (auto element:vec1){
        if(!IsIn(vec2,element)){
            result.push_back(element);
        }
    }
    return result;
}

template <typename T> std::vector<T> Algorithms::vector_union(std::vector<T>& vec1,std::vector<T>& vec2){
    std::vector<T> result = vec1;
    for (auto element:vec2){
        if(!IsIn(result,element)){
            result.push_back(element);
        }
    }
    return result;
}

// Instanciations explicites : les templates sont définis dans ce .cpp,
// sans elles les autres fichiers auraient des "undefined reference".
template bool Algorithms::IsIn<Vertex*>(std::vector<Vertex*>&, Vertex*);
template bool Algorithms::IsIn<Face*>(std::vector<Face*>&, Face*);
template bool Algorithms::IsIn<HalfEdge*>(std::vector<HalfEdge*>&, HalfEdge*);

template std::vector<Vertex*>   Algorithms::vector_differance<Vertex*>(std::vector<Vertex*>&, std::vector<Vertex*>&);
template std::vector<Face*>     Algorithms::vector_differance<Face*>(std::vector<Face*>&, std::vector<Face*>&);
template std::vector<HalfEdge*> Algorithms::vector_differance<HalfEdge*>(std::vector<HalfEdge*>&, std::vector<HalfEdge*>&);

template std::vector<Vertex*>   Algorithms::vector_union<Vertex*>(std::vector<Vertex*>&, std::vector<Vertex*>&);
template std::vector<Face*>     Algorithms::vector_union<Face*>(std::vector<Face*>&, std::vector<Face*>&);
template std::vector<HalfEdge*> Algorithms::vector_union<HalfEdge*>(std::vector<HalfEdge*>&, std::vector<HalfEdge*>&);

// ---------------------------------------------------------------------------

double Algorithms::distance(Vertex* a, Vertex* b){
    Eigen::Vector3d vector = a->getPosition() - b->getPosition();
    return std::sqrt(std::pow(vector[0],2)+std::pow(vector[1],2)+std::pow(vector[2],2));
}

Eigen::Vector3d Algorithms::middle(Vertex* origin,Vertex* target){
    return (origin->getPosition() + target->getPosition())/2;
}



std::pair<Vertex*,HalfEdge*> Algorithms::NextBorderVertex(Vertex* vertex){
    std::pair<Vertex*,HalfEdge*> result = {nullptr,nullptr};
    if (vertex == nullptr){
        ALGO_ERR("");
        return result;
    }

    HalfEdge* he = vertex->getHalfEdge();
    if (he==nullptr){return result;}
    if (he->Twin()==nullptr){
        result = {he->Target(),he};
        return result;
    }

    do {
        he = he->Twin()->Next();
        if(he==vertex->getHalfEdge()){
            ALGO_ERR("");
            break;
        }


    } while (he->Twin()!=nullptr);
    result = {he->Target(),he};
    return result;
}


std::vector<HalfEdge*> Algorithms::getLinks(Vertex* origin){
    bool border = false;
    std::vector<HalfEdge*> result = {};
    if(origin==nullptr||origin->getHalfEdge()==nullptr){
        return result;
    }

    HalfEdge* starting_he = origin->getHalfEdge();
    HalfEdge* current_he = starting_he;
    result.push_back(current_he);

    if (current_he == nullptr) {
        ALGO_ERR("missing Next() after Twin()");
        return result;
    }

    if (current_he->Twin() == nullptr) { 
        border = true; 
    }else {
        current_he = current_he->Twin()->Next();
    }

    while(current_he!=starting_he){
        result.push_back(current_he);
        if (current_he == nullptr) {
             ALGO_ERR("missing Next() after Twin()");
             return result;
        }

        if (current_he->Twin() == nullptr) { 
            border = true; break; 
        }

        current_he = current_he->Twin()->Next();
    }

    if (border){
        current_he = starting_he;
        while(current_he!=nullptr){

            if(current_he->Next()==nullptr||current_he->Next()->Next()==nullptr){
                ALGO_ERR("incomplete face at " << current_he);
                break;
            }

            current_he = current_he->Next()->Next()->Twin();
            if(current_he!=nullptr){
                result.push_back(current_he);
            }
        }
    }

    return result;
}


std::vector<Vertex*> Algorithms::getNeighbors(Vertex* origin){
    std::vector<Vertex*> result;
    for (HalfEdge* he : getLinks(origin)){
        result.push_back(he->Target());
        
        HalfEdge* n = he->Next();

        if (n != nullptr && n->Next() != nullptr && n->Next()->Twin() == nullptr){
            result.push_back(n->Target());
        }
    }
    return result;
}

std::vector<Face*> Algorithms::getLinkedFaces(Vertex* origin){
    std::vector<Face*> result = {};
    std::vector<HalfEdge*> HE_list = getLinks(origin);
    for(auto he:HE_list){
        Face* face = he->getFace();
        if(IsIn(result,face)){
            continue;
        }
        result.push_back(face);
    }

    return result;
}


std::vector<Vertex*> Algorithms::getnNeighbors(Vertex* origin, int n){
    std::vector<Vertex*> visitedVertex = {};
    std::vector<Vertex*> VertexList = {origin};
    std::vector<Vertex*> NewVertexList = {};
    
    for(int i =0;i<n;i++){
        for(Vertex* current_vert: VertexList){
            if(!IsIn(visitedVertex,current_vert)){
                std::vector<Vertex*> temp = getNeighbors(current_vert);
                NewVertexList = vector_union(NewVertexList,temp);
                visitedVertex.push_back(current_vert);
            }
        }
        VertexList = NewVertexList;
        NewVertexList.clear();
    }
    std::vector<Vertex*> result = {};
    result = vector_differance(VertexList,visitedVertex);
    
    return result;
}

std::vector<HalfEdge*> Algorithms::getnLinks(Vertex* origin,int n){
    std::vector<HalfEdge*> visitedHalfEdge = {};
    std::vector<HalfEdge*> HalfEdgeList = getLinks(origin);
    std::vector<HalfEdge*> NewHalfEdgeList = {};
    
    for(int i =0;i<n;i++){
        for(HalfEdge* current_he: HalfEdgeList){
            if(!IsIn(visitedHalfEdge,current_he)){
                std::vector<HalfEdge*> temp = getLinks(current_he->Target());
                NewHalfEdgeList = vector_union(NewHalfEdgeList,temp);
                visitedHalfEdge.push_back(current_he);
            }
        }
        HalfEdgeList = NewHalfEdgeList;
        NewHalfEdgeList.clear();
    }
    std::vector<HalfEdge*> result = {};
    result = vector_differance(HalfEdgeList,visitedHalfEdge);
    
    return result;
}




void Algorithms::update(Point& current,std::set<Point>& vertexSet,std::unordered_map<Vertex*,Point>& bestKnownPoint){
    for(HalfEdge* he : getLinks(current.vertex)){
            Vertex* next = he->Target();
            double newdist = current.dist + distance(current.vertex, next);

            auto it = bestKnownPoint.find(next);
            if(it != bestKnownPoint.end() && it->second.dist <= newdist){
                continue;   // already reached with a path at least as short
            }

            // New path is shorter: replace the old entry in the set
            if(it != bestKnownPoint.end()){
                vertexSet.erase(it->second);
            }
            Point newPoint = {next, he, newdist};
            bestKnownPoint[next] = newPoint;
            vertexSet.insert(newPoint);
        }

}







// Dijkstra algorithm that finds the shortest path based on distance
std::vector<HalfEdge*> Algorithms::Dijkstra(Vertex* origin, Vertex* target){

    if(origin==nullptr||target==nullptr){
        ALGO_ERR("null vertex given to Dijkstra");
        return {};
    }

    std::set<Point> vertexSet;                // vertices still to visit
    std::unordered_map<Vertex*, Point> bestKnownPoint;
    Point start = {origin, nullptr, 0.0};
    vertexSet.insert(start);
    bestKnownPoint[origin] = start;
    
    while(!vertexSet.empty()){
        // the first element of a set is the smallest one
        Point current = *vertexSet.begin();
        vertexSet.erase(vertexSet.begin());   // visited, so it leaves the set

        if(current.vertex == target){
            break;
        }
        update(current,vertexSet,bestKnownPoint);
    }
    
    
    if(bestKnownPoint.find(target) == bestKnownPoint.end()){
        ALGO_ERR("no path found between " << origin << " and " << target << " (disconnected mesh?)");
        return {};
    }

    // finds the path back to origin
    std::vector<HalfEdge*> result;
    for(Vertex* vertex = target; vertex != origin; vertex = bestKnownPoint[vertex].prev->getOrigin()){
        result.push_back(bestKnownPoint[vertex].prev);
    }
    std::reverse(result.begin(), result.end());
    return result;


}



