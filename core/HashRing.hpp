#pragma once
#include "CacheNode.hpp"
#include "../interfaces/IHasher.hpp"
#include <map>
#include <string>
#include <memory>

class HashRing {
private:
    int virtualNodes; // Number of replicas per physical node
    std::shared_ptr<IHasher> hasher;
    
    // The Ring: Maps Hash Value -> CacheNode pointer
    std::map<size_t, CacheNode*> ring; 

public:
    HashRing(int vNodes, std::shared_ptr<IHasher> h) 
        : virtualNodes(vNodes), hasher(h) {}

    void addNode(CacheNode* node) {
        for (int i = 0; i < virtualNodes; i++) {
            std::string virtualNodeId = node->getId() + "#" + std::to_string(i);
            size_t hashVal = hasher->hash(virtualNodeId);
            ring[hashVal] = node;
        }
    }

    void removeNode(const std::string& nodeId) {
        // Iterate and remove all virtual nodes matching this ID
        for (auto it = ring.begin(); it != ring.end(); ) {
            if (it->second->getId() == nodeId) {
                it = ring.erase(it);
            } else {
                ++it;
            }
        }
    }

    CacheNode* getAssignedNode(const std::string& key) {
        if (ring.empty()) return nullptr;

        size_t hashVal = hasher->hash(key);
        
        // upper_bound finds the first element whose key is > hashVal
        auto it = ring.upper_bound(hashVal);

        // If we went past the end of the ring, wrap around to the first node!
        if (it == ring.end()) {
            return ring.begin()->second;
        }

        return it->second;
    }
};
