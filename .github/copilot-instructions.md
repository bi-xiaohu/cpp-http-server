# Copilot Instructions for C++ HTTP Server Framework

## Build and Test Commands

### Environment Setup
```bash
# 1. Install vcpkg (if not already installed)
# Windows
git clone https://github.com/microsoft/vcpkg.git C:\vcpkg
C:\vcpkg\bootstrap-vcpkg.bat
set VCPKG_ROOT=C:\vcpkg

# Linux/macOS
git clone https://github.com/microsoft/vcpkg.git ~/vcpkg
~/vcpkg/bootstrap-vcpkg.sh
export VCPKG_ROOT=~/vcpkg

# 2. Verify CMake version
cmake --version  # Must be >= 3.28
```

### Build (C++20 Modules + vcpkg)
```bash
# First build (vcpkg auto-installs dependencies: spdlog, Catch2)
mkdir build && cd build
cmake ..
cmake --build .

# MinGW64 users specify triplet
cmake .. -DVCPKG_TARGET_TRIPLET=x64-mingw-static

# Build configurations
cmake -DCMAKE_BUILD_TYPE=Debug ..    # Debug build
cmake -DCMAKE_BUILD_TYPE=Release ..  # Release build
cmake -DBUILD_TESTS=OFF ..           # Skip tests
```

### Test
```bash
cd build
ctest                        # Run all tests
ctest --verbose              # Verbose output
ctest -R buffer              # Run specific tests
./httpserver_tests           # Direct test execution
```

## Project Status

**Current Phase**: C++20 modules + dependency management configured, awaiting implementation

- ✅ Module interfaces (7 modules: core, logger, net, http, router, middleware, server)
- ✅ Dependency management (vcpkg + MSYS2 support for spdlog, Catch2)
- ✅ Documentation (architecture, modules guide, implementation guide, setup guides)
- ✅ Test framework setup (Catch2)
- ⏳ **All .cpp implementations to be written by developer**

## C++20 Modules Architecture

**This project uses C++20 Modules instead of traditional headers.**

### Module Structure

```
modules/                        # Module interface files (.cppm)
├── core/core.cppm             # export module httpserver.core
├── logger/logger.cppm         # export module httpserver.logger (spdlog wrapper)
├── net/net.cppm               # export module httpserver.net
├── http/http.cppm             # export module httpserver.http
├── router/router.cppm
├── middleware/middleware.cppm
└── server/server.cppm

src/                            # Module implementation files (.cpp)
├── core/                      # module httpserver.core; (no export)
├── logger/                    # module httpserver.logger;
├── net/
└── ...
```

### Module Syntax

**Interface file (.cppm)**:
```cpp
export module httpserver.core;  // Declare module

import <memory>;  // Import standard library
import <string>;

export namespace httpserver::core {  // Export namespace
    class Buffer { ... };            // All contents exported
}
```

**Implementation file (.cpp)**:
```cpp
module httpserver.core;  // Implement this module (no export)

namespace httpserver::core {
    Buffer::Buffer(size_t capacity) { ... }
}
```

**Usage**:
```cpp
import httpserver.server;  // Import module

int main() {
    httpserver::server::HttpServer server(8080);
}
```

### Module Dependencies (Critical)

**Must follow dependency order:**

```
httpserver.core (no dependencies)
    ↓
httpserver.logger (imports spdlog headers, no module deps)
    ↓
httpserver.net (import httpserver.core, httpserver.logger)
    ↓
httpserver.http (import httpserver.core, httpserver.net, httpserver.logger)
    ↓
httpserver.router (import httpserver.http, httpserver.logger)
httpserver.middleware (import httpserver.http, httpserver.router, httpserver.logger)
    ↓
httpserver.server (import all modules)
```

CMakeLists.txt handles this automatically via `FILE_SET CXX_MODULES`.

## Implementation Order

Same bottom-up order as modules:

1. **Core** (`src/core/`) - Buffer, Result<T>, string utils
2. **Logger** (`src/logger/`) - Logger wrapper around spdlog
3. **Network** (`src/net/`) - Socket, TcpListener, TcpConnection, ThreadPool
4. **HTTP** (`src/http/`) - HttpMethod, HttpRequest, HttpResponse, HttpParser
5. **Router** (`src/router/`) - Route, Router
6. **Middleware** (`src/middleware/`) - MiddlewareChain, built-in middlewares
7. **Server** (`src/server/`) - HttpServer main loop

See `doc/implementation_guide.md` for detailed per-module instructions.

## Key Differences from Header-Based Design

### Standard Library Imports
Use angle bracket imports for standard headers:
```cpp
import <memory>;
import <string>;
import <vector>;
```

Note: `import std;` is not yet widely supported (2026), stick to individual headers.

### Platform-Specific Headers
C headers still need `#include`:
```cpp
export module httpserver.net;

#ifdef _WIN32
    #include <winsock2.h>  // Cannot use import
#endif
```

### Module Partitions (Not Used)
We use simple single-file modules, not partitions:
```cpp
// NOT using: export module httpserver.core:buffer;
// Using: export module httpserver.core; (entire module in one file)
```

## Module-Specific Conventions

### Core Module (`httpserver.core`)
- Exports `Buffer`, `Result<T>`, string utilities
- No dependencies, foundation for all other modules
- Implementation in `src/core/*.cpp` uses `module httpserver.core;`

### Logger Module (`httpserver.logger`)
- Wraps spdlog for structured logging
- Exports `Logger` singleton and `LogLevel` enum
- Usage: `LOG_INFO("Server started on port {}", port);`
- Provides convenience macros: `LOG_TRACE`, `LOG_DEBUG`, `LOG_INFO`, etc.
- Implementation in `src/logger/logger.cpp`

### Network Module (`httpserver.net`)
- Platform detection via `#ifdef _WIN32` 
- Exports `socket_t` type and `INVALID_SOCKET_VALUE` constant
- **Call `init_network()` before any socket operations** (WSAStartup on Windows)
- Implementation must handle cross-platform socket APIs
- Should use logger for connection events

### HTTP Module (`httpserver.http`)
- Imports `httpserver.core`, `httpserver.net`, `httpserver.logger`
- Exports `HttpMethod` enum, `HttpRequest`, `HttpResponse`, `HttpParser`
- `HttpParser::parse()` is most complex function
- Log parsing errors and malformed requests

### Router Module (`httpserver.router`)
- Imports `httpserver.http`, `httpserver.logger`
- Exports `Handler` type alias and `Router` class
- Route pattern `:param` compiled to regex
- Log route registration and matching

### Middleware Module (`httpserver.middleware`)
- Imports `httpserver.http`, `httpserver.router`, `httpserver.logger`
- Exports `Middleware` and `Next` type aliases
- Chain execution is recursive
- Log middleware execution timing

### Server Module (`httpserver.server`)
- Imports ALL modules
- Exports `HttpServer` class
- `run()` method blocks until `stop()` called
- Log server lifecycle events (start, stop, errors)

## Architecture & Patterns

(Same as before - RAII, Result<T>, request flow, middleware chain)

See original instructions for details on:
- RAII resource management
- Result-based error handling
- Request processing flow
- Middleware responsibility chain
- Move semantics
- Error handling strategy

## Code Style

### Naming Conventions
- Module names: `httpserver.<name>` (lowercase, dot-separated)
- Namespaces: `httpserver::<module>` (snake_case after colon)
- Classes: `PascalCase`
- Functions/variables: `snake_case`
- Member variables: trailing underscore `variable_name_`
- Constants: `UPPER_CASE` or `kPascalCase`

### Logging Guidelines
- Initialize logger at application start: `Logger::instance().init("appname", LogLevel::Info);`
- Use appropriate levels:
  - `trace`: Detailed debugging (function entry/exit)
  - `debug`: Development debugging info
  - `info`: Normal operational messages
  - `warn`: Unexpected but recoverable situations
  - `error`: Errors that can be handled
  - `critical`: Fatal errors requiring shutdown
- Format with spdlog syntax: `LOG_INFO("Port: {}, Workers: {}", port, n);`
- Flush logs on shutdown: `Logger::instance().flush();`

## Testing Approach

### Test Framework: Catch2 v3

Tests use Catch2 macros and import modules:

```cpp
// tests/test_buffer.cpp
#include <catch2/catch_test_macros.hpp>
import httpserver.core;

TEST_CASE("Buffer operations", "[buffer]") {
    Buffer buf(10);
    REQUIRE(buf.readable_bytes() == 0);
    
    SECTION("Append data") {
        buf.append("test", 4);
        REQUIRE(buf.readable_bytes() == 4);
    }
}
```

### Test Organization
- File naming: `test_<module>.cpp` (e.g., `test_buffer.cpp`, `test_logger.cpp`)
- Use `TEST_CASE` for test groups
- Use `SECTION` for sub-tests
- Assertions: `REQUIRE` (fatal), `CHECK` (non-fatal)
- Test both success paths and error conditions

### Running Tests
```bash
cd build
ctest                  # All tests
ctest -R buffer        # Specific test
ctest --verbose        # Detailed output
./httpserver_tests     # Direct execution
```

## Common Module Pitfalls

1. **Import order matters in interface files** - put `import <standard>` before `import module`
2. **Cannot export from implementation files** - only interface (.cppm) can export
3. **Circular dependencies forbidden** - modules form DAG, not cycles
4. **Platform headers need #include** - `<winsock2.h>` etc.
5. **CMake cache issues** - delete `build/` and reconfigure if modules not found
6. **vcpkg not found** - ensure `VCPKG_ROOT` environment variable is set
7. **spdlog headers in modules** - use `#include <spdlog/spdlog.h>`, not `import`

## Key Files

- `vcpkg.json` - Dependency manifest (spdlog, Catch2)
- `modules/**/*.cppm` - Module interfaces (read these first!)
- `doc/vcpkg_setup.md` - **vcpkg installation and usage guide**
- `doc/modules_guide.md` - **C++20 Modules usage guide**
- `doc/implementation_guide.md` - Per-module implementation instructions
- `doc/architecture.md` - Design principles
- `doc/modules.md` - API reference
- `tests/test_*.cpp` - Test examples (test_buffer.cpp, test_logger.cpp)

