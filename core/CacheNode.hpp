#pragma once
#include <string>
#include <unordered_map>
#include <list>
#include <vector>
#include <iostream>

class CacheNode {
private:
    std::string nodeId;
    int capacity;
    std::list<std::pair<std::string,std::string>> lruList;
    std::unordered_map<std::string,
        std::list<std::pair<std::string,std::string>>::iterator> storage;

public:
    CacheNode(const std::string& id, int cap = 1000)
        : nodeId(id), capacity(cap) {}

    std::string getId() const { return nodeId; }

    void put(const std::string& key, const std::string& value) {
        auto it = storage.find(key);
        if (it != storage.end()) {
            lruList.erase(it->second);
            storage.erase(it);
        }
        if ((int)lruList.size() >= capacity) {
            auto last = lruList.back();
            std::cout << "[LRU EVICT] Node " << nodeId
                      << " evicting: " << last.first << "\n";
            storage.erase(last.first);
            lruList.pop_back();
        }
        lruList.push_front({key, value});
        storage[key] = lruList.begin();
    }

    std::string get(const std::string& key) {
        auto it = storage.find(key);
        if (it == storage.end()) return "";
        lruList.splice(lruList.begin(), lruList, it->second);
        return it->second->second;
    }

    void remove(const std::string& key) {
        auto it = storage.find(key);
        if (it != storage.end()) {
            lruList.erase(it->second);
            storage.erase(it);
        }
    }

    size_t getKeyCount() const { return lruList.size(); }

    std::vector<std::pair<std::string,std::string>> getAllKeys() {
        std::vector<std::pair<std::string,std::string>> result;
        for (auto& [k, v] : lruList)
            result.push_back({k, v});
        return result;
    }

    std::unordered_map<std::string,std::string> getAllData() const {
        std::unordered_map<std::string,std::string> result;
        for (auto& [k, v] : lruList)
            result[k] = v;
        return result;
    }

    void clear() {
        lruList.clear();
        storage.clear();
    }
};