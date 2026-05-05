#include "../include/CS426HW1.h"
#include <queue>
#include <atomic>
#include <memory>

std::vector<long long> nosp_serial(const std::vector<std::vector<int>>& adj) {
    std::vector<long long> nosp(adj.size(), 0);
    std::vector<long long> pathLens(adj.size(), -1);
    std::queue<long long> q;
    q.push(0);
    nosp[0] = 1;
    pathLens[0] = 0;
    while(!q.empty()){
        int index = q.front();
        q.pop();
        for(int i : adj[index]){
            if(pathLens[i] == -1){ // if not assigned, it is so far + 1
                pathLens[i] = pathLens[index] + 1;
                q.push(i);
                nosp[i] = nosp[index];
            }
            else if(pathLens[i] == pathLens[index] + 1){
                nosp[i] += nosp[index];
            }
        }
    }
    return nosp;
}

std::vector<long long> nosp_parallel(const std::vector<std::vector<int>>& adj)  {
    
    std::vector<long long> nosp(adj.size()); 
    std::vector<long long> pathLens(adj.size());

    #pragma omp parallel for
    for (int i = 0; i < adj.size(); ++i) {
        nosp[i] = 0;
        pathLens[i] = -1;
    }
    std::vector<long long> currentLevelVertices;                        

    nosp[0] = 1;
    pathLens[0] = 0;
    currentLevelVertices.push_back(0);
    while(!currentLevelVertices.empty()){
        std::vector<long long> nextLevelVertices;
        #pragma omp parallel
        {
            std::vector<long long> thread_buffer;
            #pragma omp for schedule(guided, 64)
            for(int i = 0; i < currentLevelVertices.size(); i++){ // Referenced: https://stackoverflow.com/questions/18669296/c-openmp-parallel-for-loop-alternatives-to-stdvector/18671256#18671256
                long long node = currentLevelVertices.at(i);
                for(int k : adj[node]){                                   
                    if(pathLens[k] == -1){
                        long long discoveredCount;
                        #pragma omp atomic capture
                        {
                            discoveredCount = pathLens[k];
                            pathLens[k] = pathLens[node] + 1;
                        }
                        if(discoveredCount == -1) thread_buffer.push_back(k);
                    }
                    if(pathLens[k] == pathLens[node] + 1){
                        #pragma omp atomic
                        nosp[k] += nosp[node];
                    }
                }
            }
            #pragma omp critical // There will be no duplication, because 1 thread enters the critical section(95-100), changes its value and pushes to thread buffer once. 
            {
                nextLevelVertices.insert(nextLevelVertices.end(), thread_buffer.begin(), thread_buffer.end());
            }
        }
        currentLevelVertices.swap(nextLevelVertices);
        nextLevelVertices.clear();
    }
    return nosp;
}

std::vector<long long> nosp_parallel2Opsiyonel(const std::vector<std::vector<int>>& adj)  {
    
    std::vector<long long> nosp(adj.size(), 0);
    std::unique_ptr<std::atomic<long long>[]> pathLens(new std::atomic<long long>[adj.size()]); //https://stackoverflow.com/questions/54537594/update-integer-array-elements-atomically-c
    std::vector<int> currentLevelVertices;                        
    
    #pragma omp parallel for
    for (int i = 0; i < adj.size(); ++i) {
        pathLens[i].store(-1, std::memory_order_relaxed); 
    }
    
    nosp[0] = 1;
    pathLens[0] = 0;
    currentLevelVertices.push_back(0);
    while(!currentLevelVertices.empty()){
        std::vector<int> nextLevelVertices;
        #pragma omp parallel
        {
            std::vector<long long> thread_buffer;
            #pragma omp for
            for(int i = 0; i < currentLevelVertices.size(); i++){
                int node = currentLevelVertices.at(i);

                for(int k : adj[node]){
                    long long curVal = -1;
                    if(pathLens[k].compare_exchange_strong(curVal, pathLens[node] + 1)){ // Compare-and-swap provides concurrency with lock-free approach.
                        thread_buffer.push_back(k);                                      // Multiple threads goes into this block and one thread achieves if pathLens[k] = curVal, updating to pathLens[node] + 1 and returns true.                                
                                                                                         // Once a thread achieved new value, other threads return false since it is pathLens[k] != curVal.
                    }
                    if(pathLens[k] == pathLens[node] + 1){
                        #pragma omp atomic
                        nosp[k] += nosp[node];
                    }
                }
            }
            #pragma omp critical // There will be no duplication, because once a neighbour vertice is found, no other thread's buffer store that vertice index. 
            {
                nextLevelVertices.insert(nextLevelVertices.end(), thread_buffer.begin(), thread_buffer.end());
            }
        }
        currentLevelVertices = nextLevelVertices;
    }
    return nosp;
}

