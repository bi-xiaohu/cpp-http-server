#pragma once

#include <functional>
#include <vector>
#include <regex>
#include "http.hpp"

namespace httpserver {
namespace router {

using Handler = std::function<http::HttpResponse(const http::HttpRequest&)>;

class Route {
public:
    Route(http::HttpMethod method, std::string pattern, Handler handler);
    
    bool matches(http::HttpMethod method, const std::string& path) const;
    std::optional<std::unordered_map<std::string, std::string>> 
        extract_params(const std::string& path) const;
    
    const Handler& handler() const { return handler_; }
    
private:
    http::HttpMethod method_;
    std::string pattern_;
    std::regex regex_;
    std::vector<std::string> param_names_;
    Handler handler_;
    
    void compile_pattern();
};

class Router {
public:
    void add_route(http::HttpMethod method, const std::string& pattern, Handler handler);
    
    void get(const std::string& pattern, Handler handler);
    void post(const std::string& pattern, Handler handler);
    void put(const std::string& pattern, Handler handler);
    void delete_(const std::string& pattern, Handler handler);
    
    std::optional<std::pair<Handler, std::unordered_map<std::string, std::string>>>
        match(http::HttpRequest& req) const;
    
private:
    std::vector<Route> routes_;
};

} // namespace router
} // namespace httpserver
