// router.cppm - 路由模块接口
// 提供路由匹配和参数提取

export module httpserver.router;

import httpserver.http;
import <string>;
import <vector>;
import <optional>;
import <unordered_map>;
import <functional>;
import <regex>;

export namespace httpserver::router {

// ============================================================================
// Handler - 请求处理函数类型
// ============================================================================

using Handler = std::function<http::HttpResponse(const http::HttpRequest&)>;

// ============================================================================
// Route - 单个路由规则
// ============================================================================

class Route {
public:
    Route(http::HttpMethod method, std::string pattern, Handler handler);
    
    // 检查是否匹配
    bool matches(http::HttpMethod method, const std::string& path) const;
    
    // 提取路径参数（如 /users/:id 中的 id）
    std::optional<std::unordered_map<std::string, std::string>> 
        extract_params(const std::string& path) const;
    
    const Handler& handler() const { return handler_; }
    
private:
    http::HttpMethod method_;
    std::string pattern_;        // 原始模式，如 "/users/:id"
    std::regex regex_;           // 编译后的正则表达式
    std::vector<std::string> param_names_;  // 参数名列表
    Handler handler_;
    
    // 将 :param 模式编译为正则表达式
    void compile_pattern();
};

// ============================================================================
// Router - 路由表
// ============================================================================

class Router {
public:
    void add_route(http::HttpMethod method, const std::string& pattern, Handler handler);
    
    // 便捷方法
    void get(const std::string& pattern, Handler handler);
    void post(const std::string& pattern, Handler handler);
    void put(const std::string& pattern, Handler handler);
    void delete_(const std::string& pattern, Handler handler);
    
    // 匹配请求，返回handler和路径参数
    std::optional<std::pair<Handler, std::unordered_map<std::string, std::string>>>
        match(http::HttpRequest& req) const;
    
private:
    std::vector<Route> routes_;
};

} // namespace httpserver::router
