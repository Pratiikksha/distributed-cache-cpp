#include "httplib.h"
#include "client/DistributedCache.hpp"
#include "core/DefaultHasher.hpp"
#include <memory>
#include <sstream>

int main() {
    auto hasher = std::make_shared<DefaultHasher>();
    DistributedCache cache(50, hasher);
    cache.addNode("Server_A");
    cache.addNode("Server_B");
    cache.addNode("Server_C");
    cache.addNode("Server_D");
    httplib::Server svr;

    // GET /get/<key>
    svr.Get("/get/(.*)", [&](const httplib::Request& req, httplib::Response& res) {
        std::string key = req.matches[1];
        std::string value = cache.get(key);
        if (value.empty())
            res.set_content("Key not found", "text/plain");
        else
            res.set_content(value, "text/plain");
    });

    // POST /put/<key>/<value>
    svr.Get("/put/(.*)/(.*)", [&](const httplib::Request& req, httplib::Response& res) {
        std::string key = req.matches[1];
        std::string value = req.matches[2];
        cache.put(key, value);
        res.set_content("Stored: " + key + " = " + value, "text/plain");
    });

    // GET /fail/<node>
    svr.Get("/fail/(.*)", [&](const httplib::Request& req, httplib::Response& res) {
        std::string node = req.matches[1];
        cache.simulateNodeFailure(node);
        res.set_content("Node " + node + " failed. Keys redistributed.", "text/plain");
    });

    // GET /report
    svr.Get("/report", [&](const httplib::Request& req, httplib::Response& res) {
        std::ostringstream oss;
        cache.printDistributionToStream(oss);
        res.set_content(oss.str(), "text/plain");
    });
    // GET /bulk_insert/<count>
svr.Get("/bulk_insert/(\\d+)", [&](const httplib::Request& req, httplib::Response& res) {
    int count = std::stoi(req.matches[1]);
    for (int i = 0; i < count; i++) {
        cache.put("user_" + std::to_string(i), "data_" + std::to_string(i));
    }
    res.set_content("Inserted " + std::to_string(count) + " keys.", "text/plain");
});

    std::cout << "Cache server running on http://localhost:8080\n";
    svr.listen("0.0.0.0", 8080);
}