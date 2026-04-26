#include "client/DistributedCache.hpp"
#include "core/DefaultHasher.hpp"
#include <iostream>
#include <memory>
#include <thread>
#include <vector>
#include <chrono>
// ==============================================
// Function to run experiment for given vNodes
// ==============================================
void runExperiment(int vNodes, std::shared_ptr<IHasher> hasher) {
    std::cout << "\n" << std::string(60, '=') << "\n";
    std::cout << "   EXPERIMENT WITH " << vNodes << " VIRTUAL NODES\n";
    std::cout << std::string(60, '=') << "\n";

    DistributedCache cache(vNodes, hasher);

    // -------- Phase 1: Add Nodes --------
    cache.addNode("Server_A");
    cache.addNode("Server_B");
    cache.addNode("Server_C");

    // -------- Phase 2: Insert Keys --------
    for (int i = 0; i < 10000; i++) {
        std::string key = "user_" + std::to_string(i);
        std::string value = "profile_data_" + std::to_string(i);
        cache.put(key, value);
    }

    // -------- Phase 3: Distribution --------
    std::cout << "\n[ANALYSIS] Initial Key Distribution\n";
    cache.printDistribution();
}

void runConcurrencyTest(DistributedCache& cache) {
    std::vector<std::thread> workers;
    auto start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < 8; i++) {
        workers.emplace_back([&cache, i]() {
            for (int j = 0; j < 1000; j++) {
                cache.put("key_" + std::to_string(i*1000+j), "val");
                cache.get("key_" + std::to_string(i*1000+j));
            }
        });
    }
    for (auto& t : workers) t.join();

    auto end = std::chrono::high_resolution_clock::now();
    double seconds = std::chrono::duration<double>(end-start).count();
    std::cout << "[CONCURRENCY] Throughput: " 
              << cache.opCount/seconds << " ops/sec\n";
}
void runFailureTest(DistributedCache& cache) {
    std::cout << "\n[FAILURE TEST] Before failure:\n";
    cache.printDistribution();
    
    cache.simulateNodeFailure("Server_B");
    
    std::cout << "\n[FAILURE TEST] After Server_B failure:\n";
    cache.printDistribution();
}
// ==============================================
// MAIN
// ==============================================
int main() {
    std::cout << "\n" << std::string(60, '*') << "\n";
    std::cout << "   CONSISTENT HASHING - VIRTUAL NODE ANALYSIS\n";
    std::cout << std::string(60, '*') << "\n";

    auto hasher = std::make_shared<DefaultHasher>();

    // Existing experiments
    runExperiment(10, hasher);
    runExperiment(100, hasher);
    runExperiment(500, hasher);

    // NEW: Concurrency test on a fresh cache
    std::cout << "\n" << std::string(60, '*') << "\n";
    std::cout << "   CONCURRENCY STRESS TEST\n";
    std::cout << std::string(60, '*') << "\n";

    DistributedCache cache(50, hasher);
    cache.addNode("Server_A");
    cache.addNode("Server_B");
    cache.addNode("Server_C");
    runConcurrencyTest(cache);
    DistributedCache cache2(500, hasher);
cache2.addNode("Server_A");
cache2.addNode("Server_B");
cache2.addNode("Server_C");
for(int i = 0; i < 10000; i++)
    cache2.put("user_" + std::to_string(i), "data");
runFailureTest(cache2);
    std::cout << "\n" << std::string(60, '*') << "\n";
    std::cout << "   ANALYSIS COMPLETE\n";
    std::cout << "   Insight: Increasing virtual nodes improves load balance.\n";
    std::cout << std::string(60, '*') << "\n";

    return 0;
}