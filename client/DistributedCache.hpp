#pragma once
#include "../core/HashRing.hpp"
#include "../core/CacheNode.hpp"
#include <unordered_map>
#include <vector>
#include <iostream>
#include <iomanip>
#include <cmath>  
#include <shared_mutex>
#include <atomic>
#include <mutex> 

class DistributedCache {
private:
    HashRing hashRing;
    std::unordered_map<std::string, std::shared_ptr<CacheNode>> nodes;
    std::shared_mutex cacheMutex;
    
public:
    std::atomic<int> opCount{0};
    DistributedCache(int vNodes, std::shared_ptr<IHasher> hasher) 
        : hashRing(vNodes, hasher) {}

    void addNode(const std::string& nodeId) {
        auto node = std::make_shared<CacheNode>(nodeId);
        nodes[nodeId] = node;
        hashRing.addNode(node.get());
        std::cout << "[INFO] Added Node: " << nodeId << "\n";
    }
    void simulateNodeFailure(const std::string& nodeId) {
    std::unique_lock<std::shared_mutex> lock(cacheMutex);
    
    auto it = nodes.find(nodeId);
    if (it == nodes.end()) return;
    
    auto deadKeys = it->second->getAllKeys();
    
    hashRing.removeNode(nodeId);
    nodes.erase(it);
    
    std::cout << "[FAILURE] Node " << nodeId << " removed. Redistributing " 
              << deadKeys.size() << " keys...\n";
    
    for (auto& [key, value] : deadKeys) {
        CacheNode* target = hashRing.getAssignedNode(key);
        if (target) target->put(key, value);
    }
}

   void put(const std::string& key, const std::string& value) {
    std::unique_lock<std::shared_mutex> lock(cacheMutex); // lock FIRST
    opCount++;
    CacheNode* targetNode = hashRing.getAssignedNode(key);
    if (targetNode) {
        targetNode->put(key, value);
    }
}

std::string get(const std::string& key) {
    std::shared_lock<std::shared_mutex> lock(cacheMutex); // lock FIRST
    opCount++;
    CacheNode* targetNode = hashRing.getAssignedNode(key);
    if (targetNode) {
        return targetNode->get(key);
    }
    return "";
}

    void deleteKey(const std::string& key) {
        CacheNode* targetNode = hashRing.getAssignedNode(key);
        if (targetNode) {
            targetNode->remove(key);
        }
    }

    // ============================================================
    // THE MAGIC: Live Rehashing when adding a new node
    // ============================================================
    void addNodeWithRehash(const std::string& newNodeId) {
        std::cout << "\n[REHASH] Adding node: " << newNodeId << "\n";
        std::cout << "[REHASH] Analyzing keys for redistribution...\n";

        // Step 1: Create new node but DON'T add to ring yet
        auto newNode = std::make_shared<CacheNode>(newNodeId);
        nodes[newNodeId] = newNode;

        int movedKeys = 0;
        int totalKeys = getTotalKeyCount();

        // Step 2: Check every existing node's keys
        for (auto& pair : nodes) {
            if (pair.first == newNodeId) continue;

            CacheNode* oldNode = pair.second.get();
            auto allData = oldNode->getAllData();

            // FIX: Use .first / .second instead of structured bindings
            for (const auto& kv : allData) {
                const std::string& key   = kv.first;
                const std::string& value = kv.second;

                // Temporarily add to ring to check new ownership
                hashRing.addNode(newNode.get());
                CacheNode* newOwner = hashRing.getAssignedNode(key);
                hashRing.removeNode(newNodeId); // Remove temporarily

                if (newOwner->getId() == newNodeId) {
                    newNode->put(key, value);  // Move to new node
                    oldNode->remove(key);       // Remove from old node
                    movedKeys++;
                }
            }
        }

        // Step 3: Permanently add new node to ring
        hashRing.addNode(newNode.get());

        double percentageMoved = (totalKeys > 0)
            ? (double)movedKeys / totalKeys * 100.0 : 0.0;

        std::cout << "[REHASH] Moved " << movedKeys << " keys ("
                  << std::fixed << std::setprecision(2)
                  << percentageMoved << "% of total)\n";
    }

    // ============================================================
    // Node removal with smart rehashing
    // ============================================================
    void removeNodeWithRehash(const std::string& nodeIdToRemove) {
        if (nodes.find(nodeIdToRemove) == nodes.end()) {
            std::cout << "[ERROR] Node " << nodeIdToRemove << " not found!\n";
            return;
        }

        std::cout << "\n[REHASH] Removing node: " << nodeIdToRemove << "\n";

        CacheNode* nodeToRemove = nodes[nodeIdToRemove].get();
        auto allData = nodeToRemove->getAllData();
        int movedKeys = 0;

        // Remove from ring FIRST so getAssignedNode picks next owner
        hashRing.removeNode(nodeIdToRemove);

        // FIX: Use .first / .second instead of structured bindings
        for (const auto& kv : allData) {
            const std::string& key   = kv.first;
            const std::string& value = kv.second;

            CacheNode* newOwner = hashRing.getAssignedNode(key);
            if (newOwner) {
                newOwner->put(key, value);
                movedKeys++;
            }
        }

        nodes.erase(nodeIdToRemove);

        std::cout << "[REHASH] Redistributed " << movedKeys
                  << " keys from " << nodeIdToRemove << "\n";
    }

    // ============================================================
    // Analytics & Distribution
    // ============================================================
    void printDistribution() {
        std::cout << "\n" << std::string(50, '=') << "\n";
        std::cout << "KEY DISTRIBUTION ACROSS NODES\n";
        std::cout << std::string(50, '=') << "\n";

        int totalKeys = 0;
        for (const auto& pair : nodes) {
            int keyCount = pair.second->getKeyCount();
            totalKeys += keyCount;
            std::cout << "  " << std::left  << std::setw(15) << pair.first
                      << " | " << std::right << std::setw(5)
                      << keyCount << " keys\n";
        }

        std::cout << std::string(50, '=') << "\n";
        std::cout << "  TOTAL: " << totalKeys << " keys across "
                  << nodes.size() << " nodes\n";
        std::cout << "  AVG per node: " << std::fixed << std::setprecision(0)
                  << (nodes.size() > 0
                      ? (double)totalKeys / nodes.size() : 0)
                  << " keys\n";
        std::cout << std::string(50, '=') << "\n\n";
        double avg = (nodes.size() > 0)
    ? (double)totalKeys / nodes.size() : 0;

double maxDeviation = 0;

for (const auto& pair : nodes) {
    int keyCount = pair.second->getKeyCount();
    double deviation = std::fabs(keyCount - avg);

    if (deviation > maxDeviation) {
        maxDeviation = deviation;
    }
}

std::cout << "  MAX DEVIATION: " << maxDeviation << "\n";
std::cout << "  IMBALANCE (%): " 
          << (avg > 0 ? (maxDeviation / avg) * 100 : 0)
          << "%\n";
    }
    void printDistributionToStream(std::ostream& out) {
    std::unique_lock<std::shared_mutex> lock(cacheMutex);
    out << "\n" << std::string(50, '=') << "\n";
    out << "KEY DISTRIBUTION ACROSS NODES\n";
    out << std::string(50, '=') << "\n";

    int totalKeys = 0;
    for (const auto& pair : nodes) {
        int keyCount = pair.second->getKeyCount();
        totalKeys += keyCount;
        out << "  " << std::left << std::setw(15) << pair.first
            << " | " << std::right << std::setw(5)
            << keyCount << " keys\n";
    }

    out << std::string(50, '=') << "\n";
    out << "  TOTAL: " << totalKeys << " keys across "
        << nodes.size() << " nodes\n";
    out << "  AVG per node: " << std::fixed << std::setprecision(0)
        << (nodes.size() > 0 ? (double)totalKeys / nodes.size() : 0)
        << " keys\n";
    out << std::string(50, '=') << "\n\n";

    double avg = (nodes.size() > 0) ? (double)totalKeys / nodes.size() : 0;
    double maxDeviation = 0;
    for (const auto& pair : nodes) {
        double deviation = std::fabs(pair.second->getKeyCount() - avg);
        if (deviation > maxDeviation) maxDeviation = deviation;
    }

    out << "  MAX DEVIATION: " << maxDeviation << "\n";
    out << "  IMBALANCE (%): "
        << (avg > 0 ? (maxDeviation / avg) * 100 : 0) << "%\n";
}

    int getTotalKeyCount() const {
        int total = 0;
        for (const auto& pair : nodes) {
            total += pair.second->getKeyCount();
        }
        return total;
    }

    void printAllNodes() const {
        std::cout << "\nActive Nodes: ";
        for (const auto& pair : nodes) {
            std::cout << pair.first << " ";
        }
        std::cout << "\n\n";
    }
};
