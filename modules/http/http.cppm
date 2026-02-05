// http.cppm - HTTP协议模块接口
// 提供HTTP请求/响应和解析

export module httpserver.http;

import httpserver.core;
import httpserver.net;
import <string>;
import <unordered_map>;
import <optional>;

export namespace httpserver::http {

// ============================================================================
// HttpMethod - HTTP方法枚举
// ============================================================================

enum class HttpMethod {
    GET, POST, PUT, DELETE,
    PATCH, HEAD, OPTIONS
};

std::string to_string(HttpMethod method);
std::optional<HttpMethod> from_string(const std::string& str);

// ============================================================================
// HttpRequest - HTTP请求
// ============================================================================

class HttpRequest {
public:
    HttpRequest() = default;
    
    // Getters
    HttpMethod method() const { return method_; }
    const std::string& path() const { return path_; }
    const std::string& query() const { return query_; }
    const std::string& version() const { return version_; }
    
    std::optional<std::string> header(const std::string& name) const;
    const std::unordered_map<std::string, std::string>& headers() const { return headers_; }
    
    const std::string& body() const { return body_; }
    
    // 查询参数和路径参数
    std::optional<std::string> query_param(const std::string& key) const;
    std::optional<std::string> path_param(const std::string& key) const;
    
    // Setters（供解析器和路由器使用）
    void set_method(HttpMethod method) { method_ = method; }
    void set_path(const std::string& path) { path_ = path; }
    void set_query(const std::string& query) { query_ = query; }
    void set_version(const std::string& version) { version_ = version; }
    void set_header(const std::string& name, const std::string& value);
    void set_body(const std::string& body) { body_ = body; }
    void set_path_params(const std::unordered_map<std::string, std::string>& params) {
        path_params_ = params;
    }
    
private:
    HttpMethod method_;
    std::string path_;
    std::string query_;
    std::string version_;
    std::unordered_map<std::string, std::string> headers_;
    std::unordered_map<std::string, std::string> path_params_;
    std::string body_;
};

// ============================================================================
// HttpResponse - HTTP响应构建器
// ============================================================================

class HttpResponse {
public:
    HttpResponse() : status_code_(200) {}
    
    // 链式调用API
    HttpResponse& status(int code);
    HttpResponse& header(const std::string& name, const std::string& value);
    HttpResponse& body(std::string content);
    HttpResponse& json(const std::string& json_str);
    HttpResponse& html(const std::string& html);
    
    // Getters
    int status_code() const { return status_code_; }
    const std::string& body_content() const { return body_; }
    
    // 序列化为HTTP响应字符串
    std::string to_string() const;
    
private:
    int status_code_;
    std::unordered_map<std::string, std::string> headers_;
    std::string body_;
    
    static const char* status_message(int code);
};

// ============================================================================
// HttpParser - HTTP请求解析器
// ============================================================================

class HttpParser {
public:
    static core::Result<HttpRequest> parse(net::TcpConnection& conn);
    
private:
    static core::Result<void> parse_request_line(const std::string& line, HttpRequest& req);
    static core::Result<void> parse_headers(net::TcpConnection& conn, HttpRequest& req);
    static core::Result<void> parse_body(net::TcpConnection& conn, HttpRequest& req);
};

} // namespace httpserver::http
