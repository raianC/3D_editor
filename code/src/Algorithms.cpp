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

// ---------------------------------------------------------------------------
// Petits utilitaires géométriques (locaux au fichier)
// ---------------------------------------------------------------------------

static Eigen::Vector3d cross3(const Eigen::Vector3d& a, const Eigen::Vector3d& b){
    return Eigen::Vector3d(a[1]*b[2] - a[2]*b[1],
                           a[2]*b[0] - a[0]*b[2],
                           a[0]*b[1] - a[1]*b[0]);
}

static double clamp01(double x){
    return x < 0.0 ? 0.0 : (x > 1.0 ? 1.0 : x);
}

// Distance minimale entre les segments [p1,q1] et [p2,q2]
static double segSegDist(const Eigen::Vector3d& p1, const Eigen::Vector3d& q1,
                         const Eigen::Vector3d& p2, const Eigen::Vector3d& q2){
    const double EPS = 1e-12;
    Eigen::Vector3d d1 = q1 - p1;
    Eigen::Vector3d d2 = q2 - p2;
    Eigen::Vector3d r  = p1 - p2;
    double a = d1.dot(d1);
    double e = d2.dot(d2);
    double f = d2.dot(r);
    double s = 0.0, t = 0.0;

    if(a <= EPS && e <= EPS){
        return r.norm();
    }
    if(a <= EPS){
        t = clamp01(f / e);
    }
    else{
        double c = d1.dot(r);
        if(e <= EPS){
            s = clamp01(-c / a);
        }
        else{
            double b = d1.dot(d2);
            double denom = a*e - b*b;
            s = (denom > EPS) ? clamp01((b*f - c*e) / denom) : 0.0;
            t = (b*s + f) / e;
            if(t < 0.0){
                t = 0.0;
                s = clamp01(-c / a);
            }
            else if(t > 1.0){
                t = 1.0;
                s = clamp01((b - c) / a);
            }
        }
    }
    return ((p1 + d1*s) - (p2 + d2*t)).norm();
}

// Le segment [p0,p1] traverse-t-il le triangle (a,b,c) ? (Möller–Trumbore)
// Cas coplanaire : on teste le croisement avec les trois arêtes.
static bool segmentHitsTriangle(const Eigen::Vector3d& p0, const Eigen::Vector3d& p1,
                                const Eigen::Vector3d& a,  const Eigen::Vector3d& b,
                                const Eigen::Vector3d& c){
    const double EPS = 1e-9;
    Eigen::Vector3d dir  = p1 - p0;
    Eigen::Vector3d e1   = b - a;
    Eigen::Vector3d e2   = c - a;
    Eigen::Vector3d pvec = cross3(dir, e2);
    double det = e1.dot(pvec);

    if(std::abs(det) < EPS){
        // Segment parallèle au plan du triangle
        Eigen::Vector3d n = cross3(e1, e2);
        double nLen = n.norm();
        if(nLen < EPS) return false;                              // triangle dégénéré
        if(std::abs(n.dot(p0 - a)) / nLen > 1e-6) return false;   // pas dans le même plan

        const double TOL = 1e-6;
        return segSegDist(p0, p1, a, b) < TOL
            || segSegDist(p0, p1, b, c) < TOL
            || segSegDist(p0, p1, c, a) < TOL;
    }

    double inv = 1.0 / det;
    Eigen::Vector3d tvec = p0 - a;
    double u = tvec.dot(pvec) * inv;
    if(u < 0.0 || u > 1.0) return false;

    Eigen::Vector3d qvec = cross3(tvec, e1);
    double v = dir.dot(qvec) * inv;
    if(v < 0.0 || u + v > 1.0) return false;

    double t = e2.dot(qvec) * inv;
    return t > 1e-6 && t < 1.0 - 1e-6;   // strictement entre les deux extrémités
}

// ---------------------------------------------------------------------------
// Utilitaires sur les vecteurs
// ---------------------------------------------------------------------------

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


// Renvoie les half-edges SORTANT de origin (leur Target() est un voisin).
// Cas bord : on tourne d'abord dans un sens jusqu'au bord, puis dans l'autre.
std::vector<HalfEdge*> Algorithms::getLinks(Vertex* origin){
    std::vector<HalfEdge*> result = {};
    bool border = false;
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


// Tous les sommets à au plus n arêtes de origin (origin exclu), anneau par anneau.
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






void Algorithms::update(Vertex* vertex, std::vector<Vertex*>& Vert_List,std::unordered_map<Vertex*,HalfEdge*>& prevMap,std::unordered_map<Vertex*, double>& distMap){
    Vert_List.pop_back();
    for(HalfEdge* he : getLinks(vertex)){
        double newdist = distMap[vertex] + distance(vertex, he->Target());
        
        auto it = distMap.find(he->Target());
        if (it != distMap.end() && it->second <= newdist) {
            continue;   // already reached with a path at least as short
        }

        //New path is shorter
        distMap[he->Target()] = newdist;
        prevMap[he->Target()] = he;

        if (!IsIn(Vert_List, he->Target())){
            Vert_List.push_back(he->Target()); 
        }
    }
}


// Dijkstra algorithm that finds the shortest path based on distance
std::vector<HalfEdge*> Algorithms::Dijkstra(Vertex* origin, Vertex* target){
    
    if(origin==nullptr||target==nullptr){
        ALGO_ERR("null vertex given to Dijkstra");
        return {};
    }

    std::vector<Vertex*> Vert_List = {origin};

    std::unordered_map<Vertex*, double>    distMap = {};
    std::unordered_map<Vertex*, HalfEdge*> prevMap = {};
    distMap[origin] = 0.0;
    
    while(!Vert_List.empty()){

        update(Vert_List.back(),Vert_List,prevMap,distMap);
        
    }
    
    
    if (origin != target && prevMap.find(target) == prevMap.end()) {
        ALGO_ERR("no path found between " << origin << " and " << target << " (disconnected mesh?)");
        return {};
    }

    // finds the path back to origin
    std::vector<HalfEdge*> result;
    for (Vertex* vertex = target; vertex != origin; vertex = prevMap[vertex]->getOrigin())
        result.push_back(prevMap[vertex]);
    std::reverse(result.begin(), result.end());
    return result;


}
