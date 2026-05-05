#include <iostream>
#include <vector>
#include <random>
#include <algorithm>
#include <cassert>
#include "include/CS426HW1.h"

std::vector<long long> nosp_serial(const std::vector<std::vector<int>>& adj);
std::vector<long long> nosp_parallel2(const std::vector<std::vector<int>>& adj);

std::vector<std::vector<int>> generate_random_graph(int num_vertices, int seed) {
    std::vector<std::vector<int>> adj(num_vertices);
    std::mt19937 gen(seed);
    
    std::uniform_int_distribution<> degree_dist(5, 60); 
    std::uniform_int_distribution<> edge_dist(0, num_vertices - 1);

    for (int i = 0; i < num_vertices; ++i) {
        int degree = degree_dist(gen);
        for (int j = 0; j < degree; ++j) {
            int neighbor = edge_dist(gen);
            // Kendine dongu (self-loop) olmasin
            if (neighbor != i) { 
                adj[i].push_back(neighbor);
            }
        }
    }

    // Vektorlerdeki kopya (duplicate) komsulari temizle ve sirala
    for (int i = 0; i < num_vertices; ++i) {
        std::sort(adj[i].begin(), adj[i].end());
        auto last = std::unique(adj[i].begin(), adj[i].end());
        adj[i].erase(last, adj[i].end());
    }

    return adj;
}

// Iki fonksiyonun sonuclarini kiyaslayan ana test fonksiyonu
bool run_test(int num_vertices, int seed) {
    std::cout << "Test Ediliyor... Dugum Sayisi: " << num_vertices 
              << ", Seed: " << seed << " -> ";
    
    auto adj = generate_random_graph(num_vertices, seed);

    std::vector<long long> expected = nosp_serial(adj);
    std::vector<long long> actual = nosp_parallel(adj);

    if (expected.size() != actual.size()) {
        std::cout << "[HATA] Vektor boyutlari farkli!\n";
        return false;
    }

    if (expected == actual) {
        std::cout << "[BASARILI]\n";
        return true;
    } else {
        std::cout << "[HATA] Sonuclar uyusmuyor!\n";
        
        // Hatali olan ilk indexi bul ve ekrana bas (Debugging icin)
        for (size_t i = 0; i < expected.size(); ++i) {
            if (expected[i] != actual[i]) {
                std::cout << "   -> Ilk uyuşmazlik Dugum " << i << " uzerinde:\n";
                std::cout << "      Beklenen (Serial) : " << expected[i] << "\n";
                std::cout << "      Gelen (Parallel)  : " << actual[i] << "\n";
                break; // Sadece ilk hatayi gosterip cikalim
            }
        }
        return false;
    }
}

int main() {
    std::cout << "--- NOSP Serial vs Parallel Dogruluk Testi ---\n\n";

    bool all_passed = true;

    all_passed &= run_test(10, 42);      
    all_passed &= run_test(50, 123);    
    
    // Orta boy graflar
    all_passed &= run_test(1000, 987);   
    all_passed &= run_test(5000, 555);  
    
    // Buyuk graflar (TRUBA'daki gercek yuklere yakin)
    all_passed &= run_test(20000, 1024); 

    std::cout << "\n----------------------------------------------\n";
    if (all_passed) {
        std::cout << "SAHANE! Tum testler basariyla gecti. Paralel kodun dogru calisiyor.\n";
    } else {
        std::cout << "DIKKAT: Bazi testler basarisiz oldu. Paralel kodunda data race veya senkronizasyon hatasi var.\n";
    }

    return 0;
}