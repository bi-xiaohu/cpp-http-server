# Copilot Instructions for C++ HTTP Server Framework

## Build and Test Commands

### Build
```bash
# Configure and build (C++20 required)
mkdir build && cd build
cmake ..
cmake --build .

# Build specific configurations
cmake -DCMAKE_BUILD_TYPE=Debug ..    # Debug build
cmake -DCMAKE_BUILD_TYPE=Release ..  # Release build
cmake -DBUILD_TESTS=OFF ..           # Skip tests

# Note: Library only builds when .cpp files exist in src/
```

### Test
```bash
# Run all tests (when implemented)
cd build
ctest

# Run specific test
./bin/test_core
./bin/test_network
```

### Platform-Specific
- **Windows**: Automatically links `ws2_32` for Winsock2, requires `init_network()` call
- **Linux/Unix**: Uses POSIX sockets, no special initialization needed

## Project Status

**Current Phase**: Interface design complete, awaiting module implementation

- ✅ Header files (7 modules: Core, Network, HTTP, Router, Middleware, Server, main)
- ✅ Documentation (architecture, modules, background, implementation guide)
- ⏳ **All .cpp implementations to be written by developer**

## Architecture Overview

**Layered design with strict bottom-up dependencies:**

```
Core → Network → HTTP → {Router, Middleware} → Server
```

### Implementation Order (Critical)

**Must follow dependency order:**

1. **Core** (`src/core/`) - Buffer, Result<T>, string utils (no dependencies)
2. **Network** (`src/net/`) - Socket, TcpListener, TcpConnection, ThreadPool (depends: Core)
3. **HTTP** (`src/http/`) - HttpMethod, HttpRequest, HttpResponse, HttpParser (depends: Core, Network)
4. **Router** (`src/router/`) - Route, Router (depends: HTTP)
5. **Middleware** (`src/middleware/`) - MiddlewareChain, built-in middlewares (depends: HTTP, Router)
6. **Server** (`src/server/`) - HttpServer main loop (depends: all above)

See `doc/implementation_guide.md` for detailed per-module implementation instructions.

### Key Architectural Patterns

1. **RAII Resource Management**: All resources owned by objects with automatic cleanup
   - Socket wrapped in `Socket` class, managed by `std::unique_ptr`
   - Connections transfer ownership via `std::move`
   - No manual `close()` calls in typical usage paths

2. **Result-based Error Handling**: Use `core::Result<T>` for expected failures
   - Network operations return `Result<T>` 
   - Check with `.is_ok()` / `.is_err()`
   - Extract value with `.value()` or error with `.error()`
   - Parse errors become 400 responses, exceptions become 500

3. **Request Processing Flow**:
   ```
   TcpListener::accept() 
   → ThreadPool dispatch 
   → HttpParser::parse() 
   → MiddlewareChain::execute() 
   → Router::match() 
   → Handler function 
   → HttpResponse::to_string()
   → TcpConnection::write()
   ```

4. **Middleware Chain**: Responsibility chain pattern with `Next` continuation
   - Each middleware receives `HttpRequest` and `Next` callback
   - Must call `next()` to continue chain or return early to short-circuit
   - Executed in registration order before handler

## Module-Specific Conventions

### Core Module (`httpserver::core`)
- `Buffer`: Move-only, manages internal array with `std::unique_ptr<char[]>`
  - Dynamic growth strategy: 2x expansion when full
  - `consume(n)` moves data to front with `memmove`
- `Result<void>`: Use for operations with no return value but can fail
- String utilities return new strings (no in-place modification)

### Network Module (`httpserver::net`)
- Platform detection via `#ifdef _WIN32` for Windows vs POSIX
- Socket type: `socket_t` (SOCKET on Windows, int on Unix)
- Invalid socket: `INVALID_SOCKET_VALUE` constant
- **Always call `init_network()` before first socket operation** (handles WSAStartup on Windows)
- All network operations return `Result<T>` - never throw on connection errors
- `TcpConnection::read_line()`: Critical method for HTTP parsing, handles \r\n boundaries
- `ThreadPool`: Producer-consumer pattern with `std::condition_variable`

### HTTP Module (`httpserver::http`)
- `HttpMethod`: Use enum class, not strings - convert with `to_string()`/`from_string()`
- `HttpRequest`: Immutable after parsing; setters only for parser/router use
- `HttpResponse`: Fluent API for chaining - `response.status(200).body("text")`
- `HttpParser::parse()`: Most complex function, see implementation guide for structure
- Headers stored lowercase for case-insensitive lookups
- Auto-add Content-Length if missing
- Path params injected by Router via `set_path_params()` after route matching

### Router Module (`httpserver::router`)
- Route patterns use `:name` syntax for parameters (e.g., `/users/:id`)
- Pattern compiled to regex on construction: `:param` → `([^/]+)`
- Matching order: first registered route wins
- `delete_` method name (not `delete`) due to C++ keyword
- Parameter extraction via regex match groups

### Middleware Module (`httpserver::middleware`)
- Signature: `HttpResponse(const HttpRequest&, Next next)`
- **Must capture `next` by value or call immediately** - not safe to store
- Chain execution is recursive: each middleware calls next
- Built-in middleware: `logger_middleware()` (timing), `cors_middleware(origin)`

### Server Module (`httpserver::server`)
- `HttpServer`: Owns all components (router, middleware chain, thread pool, listener)
- `run()`: Main loop - blocks until `stop()` called
- Each connection handled in thread pool worker via `handle_connection()`
- Exception handling: catch all, return 500, log error

## Code Style Conventions

### Naming
- **Namespaces**: `httpserver::<module>` (e.g., `httpserver::http`)
- **Classes**: PascalCase (`HttpRequest`, `TcpListener`)
- **Functions**: snake_case (`read_line()`, `parse_headers()`)
- **Members**: trailing underscore (`fd_`, `socket_`, `routes_`)
- **Constants**: SCREAMING_SNAKE_CASE (`INVALID_SOCKET_VALUE`)

### Move Semantics (Critical)
- All resource-owning types are **move-only** (delete copy constructors)
- Mark move operations `noexcept` for performance
- Use `std::move()` explicitly when transferring ownership
- Example: `processConnection(std::move(conn))`

### Error Handling Strategy
- **Network/system errors**: Return `Result<T>` with error string
- **Parse errors**: Return `Result` with message → 400 response
- **User handler exceptions**: Caught by server → 500 response
- **RAII ensures cleanup** even on error paths

## C++20 Features to Use

### Already in interfaces
- `std::optional<T>` for nullable values
- `std::unique_ptr` for ownership
- `std::function` for callbacks
- Lambda expressions with captures

### Recommended additions during implementation
- **Concepts** - Constrain Handler types
- **Ranges** - Process headers/routes (e.g., `views::transform`)
- **std::format** - Replace `std::ostringstream` for formatting
- **std::span** - Zero-copy buffer views
- **std::jthread** - Auto-joining threads for ThreadPool
- **Coroutines** - Future async IO extension

## Implementation Guide

**Primary resource**: `doc/implementation_guide.md` contains:
- Per-module implementation instructions with code snippets
- Common pitfalls and debugging tips
- Testing strategies
- Performance optimization suggestions

**Key sections**:
- Module 1 (Core): Buffer growth strategy, Result template
- Module 2 (Network): Platform-specific socket code, read_line boundary handling
- Module 3 (HTTP): Parser state machine, header case handling
- Module 4 (Router): Regex compilation from :param patterns
- Module 5 (Middleware): Recursive next() implementation
- Module 6 (Server): Main loop, connection dispatch, error handling

## Testing Approach

### Unit Tests
Create tests as you implement each module:
```
tests/
├── test_core.cpp        # Buffer, Result, string utils
├── test_network.cpp     # Socket operations
├── test_http.cpp        # Parsing, response building
└── test_router.cpp      # Route matching
```

### Integration Tests
Use `curl` to test running server:
```bash
curl http://localhost:8080/
curl http://localhost:8080/users/123
curl -X POST -d "data" http://localhost:8080/echo
```

### Memory Testing
- Linux: `valgrind --leak-check=full ./bin/test_core`
- Windows: Visual Studio memory diagnostics

## Common Pitfalls

1. **Forgetting `init_network()`** on Windows → WSA errors
2. **Byte order**: Use `htons()` for port conversion
3. **Buffer overruns**: Always check `recv()` return value
4. **SIGPIPE on Linux**: Broken pipe when writing to closed socket
5. **Middleware not calling next()**: Request hangs
6. **Regex escaping**: Special chars in route patterns need escaping

## Key Files

- `include/httpserver/*.hpp` - Public API headers (use `httpserver.hpp` to include all)
- `doc/implementation_guide.md` - **Primary implementation resource**
- `doc/architecture.md` - Design principles, component interaction
- `doc/modules.md` - Complete API reference
- `doc/background.md` - C++20 features, socket programming, HTTP protocol basics
- `doc/implementation_plan.md` - Milestone checklist and testing strategy

