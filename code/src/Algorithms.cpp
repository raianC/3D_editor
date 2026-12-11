// ALgorithms.cpp

#include "Algorithms.hpp"
#include <eigen3/Eigen/Dense>
#include <iostream>
#include <unordered_map>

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
        if(!IsIn(result,element){
            result.push_back(element);
        }
    }
}



double Algorithms::distance(Vertex* a, Vertex* b){
    Eigen::Vector3d vector = a->getPosition() - b->getPosition();
    return std::sqrt(std::pow(vector[0],2)+std::pow(vector[1],2)+std::pow(vector[2],2));
}




std::vector<HalfEdge*> Algorithms::getLinks(Vertex* origin){
    bool border = false;
    std::vector<HalfEdge*> result = {};
    if(origin==nullptr||origin->getHalfEdge()==nullptr){
        return result;
    }
    HalfEdge* current_he = origin->getHalfEdge();
    result.push_back(current_he);
    current_he = current_he->Twin()->Next();
    result.push_back(current_he);
    while(current_he!=origin->getHalfEdge()){
        if (current_he->Twin() == nullptr) { 
            border = true; break; 
        }

        if (current_he == nullptr) {
             ALGO_ERR("missing Next() after Twin()");
             return result;
        }

        current_he = current_he->Twin()->Next();
        result.push_back(current_he);
    }

    if (border){
        current_he = origin->getHalfEdge();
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
    for (HalfEdge* he : getLinks(origin))
        result.push_back(he->Target());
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
    std::vector<Vertex*> result = {};
    Vertex* current_vert = origin;
    for(int i = 0; i<n; i++){
        result = getNeighbors(current_vert);
        result = vector_differance(result,visitedVertex);

    }
}






void Algorithms::update(Vertex* vertex, std::vector<Vertex*>& New_Vert_List,std::unordered_map<Vertex*,HalfEdge*>& prevMap,std::unordered_map<Vertex*, double>& distMap){
    std::vector<HalfEdge*> HE_List = getLinks(vertex);
    //removing already visited HE
    for(auto it : HE_List){
        double dist = distance(vertex,it->Target());
        if(distMap[it->Target()]<dist+distMap[it->getOrigin()] && distMap[it->Target()]!=-1){
            //New path isn't shorter
            continue;
        }

        //New path is shorter
        distMap[it->Target()] = dist+distMap[it->getOrigin()];
        prevMap[it->Target()] = it;
        New_Vert_List.push_back(it->Target()); 
    }

}







// Dikjstra algorithm that finds the shortest path based on distance
std::vector<HalfEdge*> Algorithms::Dikjtra(Vertex* origin, Vertex* target){
    
    if(origin==nullptr||target==nullptr){
        ALGO_ERR("no path found between " << origin << " and " << target << " (disconnected mesh?)");
        return {};
    }

    std::vector<Vertex*> Vert_List = getNeighbors(origin);
    std::vector<Vertex*> New_Vert_List = {};

    std::unordered_map<Vertex*, double>    distMap = {};
    std::unordered_map<Vertex*, HalfEdge*> prevMap = {};

    Vertex* current_vert = origin;

    while(current_vert!=target){
        for(auto it : Vert_List){
            update(it,New_Vert_List,prevMap,distMap);
        }

        Vert_List = New_Vert_List;
        New_Vert_List.clear();
        current_vert = Vert_List.back();
        Vert_List.pop_back();
    }

    // finds the path back to origin
    std::vector<HalfEdge*> result;
    for (Vertex* vertex = target; vertex != origin; vertex = prevMap[vertex]->getOrigin())
        result.push_back(prevMap[vertex]);
    std::reverse(result.begin(), result.end());
    return result;


}






bool Algorithms::Is_visible(Vertex* origin, Vertex* target){
    
}