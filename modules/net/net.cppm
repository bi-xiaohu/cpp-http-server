// net.cppm - Network模块接口
// 提供跨平台Socket封装和TCP连接管理

export module httpserver.net;

import httpserver.core;
import <string>;
import <memory>;

// 平台相关定义
#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    export using socket_t = SOCKET;
    export constexpr socket_t INVALID_SOCKET_VALUE = INVALID_SOCKET;
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    export using socket_t = int;
    export constexpr socket_t INVALID_SOCKET_VALUE = -1;
#endif

export namespace httpserver::net {

// ============================================================================
// 网络初始化/清理（Windows需要）
// ============================================================================

void init_network();
void cleanup_network();

// ============================================================================
// Socket - RAII封装的socket
// ============================================================================

class Socket {
public:
    Socket();
    explicit Socket(socket_t fd);
    ~Socket();
    
    core::Result<void> bind(const std::string& ip, uint16_t port);
    core::Result<void> listen(int backlog = 128);
    core::Result<Socket> accept();
    
    core::Result<size_t> send(const char* data, size_t len);
    core::Result<size_t> recv(char* buffer, size_t len);
    
    void close();
    socket_t fd() const { return fd_; }
    bool is_valid() const { return fd_ != INVALID_SOCKET_VALUE; }
    
    // 不可拷贝，可移动
    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;
    Socket(Socket&& other) noexcept;
    Socket& operator=(Socket&& other) noexcept;
    
private:
    socket_t fd_;
};

// ============================================================================
// TcpConnection - TCP连接管理
// ============================================================================

class TcpConnection {
public:
    explicit TcpConnection(Socket socket);
    
    core::Result<std::string> read_line();
    core::Result<size_t> read(char* buffer, size_t len);
    core::Result<void> write(const std::string& data);
    core::Result<void> write_all(const std::string& data);
    
    void close();
    
private:
    Socket socket_;
    core::Buffer read_buffer_;
};

// ============================================================================
// TcpListener - TCP监听器
// ============================================================================

class TcpListener {
public:
    static core::Result<TcpListener> bind(const std::string& addr, uint16_t port);
    
    core::Result<TcpConnection> accept();
    void close();
    
private:
    TcpListener(Socket socket);
    Socket socket_;
};

// ============================================================================
// ThreadPool - 线程池（用于并发处理请求）
// ============================================================================

// 注意：ThreadPool的完整实现需要<thread>, <queue>, <mutex>等
// 由于模块导入复杂性，建议在实现文件中处理

} // namespace httpserver::net
