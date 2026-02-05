#pragma once

#include <string>
#include <memory>
#include "core.hpp"

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    using socket_t = SOCKET;
    #define INVALID_SOCKET_VALUE INVALID_SOCKET
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    using socket_t = int;
    #define INVALID_SOCKET_VALUE -1
#endif

namespace httpserver {
namespace net {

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
    
    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;
    Socket(Socket&& other) noexcept;
    Socket& operator=(Socket&& other) noexcept;
    
private:
    socket_t fd_;
};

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

class TcpListener {
public:
    static core::Result<TcpListener> bind(const std::string& addr, uint16_t port);
    
    core::Result<TcpConnection> accept();
    void close();
    
private:
    TcpListener(Socket socket);
    Socket socket_;
};

void init_network();
void cleanup_network();

} // namespace net
} // namespace httpserver
