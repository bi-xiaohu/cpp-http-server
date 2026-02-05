# Copilot Instructions for C++ HTTP Server Framework

## Build and Test Commands

### Build (C++20 Modules)
```bash
# Requires CMake 3.28+ and C++20 modules-capable compiler
cmake --version  # Must be >= 3.28

# Configure and build
mkdir build && cd build
cmake ..
cmake --build .

# Build configurations
cmake -DCMAKE_BUILD_TYPE=Debug ..    # Debug build
cmake -DCMAKE_BUILD_TYPE=Release ..  # Release build
cmake -DBUILD_TESTS=OFF ..           # Skip tests
```

### Compiler Requirements
- **GCC**: 11+ (recommend 13+ for full modules support)
- **Clang**: 16+ (recommend 17+)
- **MSVC**: Visual Studio 2022 (17.0+)

### Test
```bash
cd build
ctest                    # Run all tests
./bin/test_core          # Run specific test
```

## Project Status

**Current Phase**: C++20 module interfaces complete, awaiting implementation

- ✅ Module interfaces (6 modules: core, net, http, router, middleware, server)
- ✅ Documentation (architecture, modules guide, implementation guide)
- ⏳ **All .cpp implementations to be written by developer**

## C++20 Modules Architecture

**This project uses C++20 Modules instead of traditional headers.**

### Module Structure

```
modules/                    # Module interface files (.cppm)
├── core/core.cppm         # export module httpserver.core
├── net/net.cppm           # export module httpserver.net
├── http/http.cppm         # export module httpserver.http
├── router/router.cppm
├── middleware/middleware.cppm
└── server/server.cppm

src/                        # Module implementation files (.cpp)
├── core/                  # module httpserver.core; (no export)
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
httpserver.net (import httpserver.core)
    ↓
httpserver.http (import httpserver.core, httpserver.net)
    ↓
httpserver.router (import httpserver.http)
httpserver.middleware (import httpserver.http, httpserver.router)
    ↓
httpserver.server (import all modules)
```

CMakeLists.txt handles this automatically via `FILE_SET CXX_MODULES`.

## Implementation Order

Same bottom-up order as modules:

1. **Core** (`src/core/`) - Buffer, Result<T>, string utils
2. **Network** (`src/net/`) - Socket, TcpListener, TcpConnection, ThreadPool
3. **HTTP** (`src/http/`) - HttpMethod, HttpRequest, HttpResponse, HttpParser
4. **Router** (`src/router/`) - Route, Router
5. **Middleware** (`src/middleware/`) - MiddlewareChain, built-in middlewares
6. **Server** (`src/server/`) - HttpServer main loop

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

### Network Module (`httpserver.net`)
- Platform detection via `#ifdef _WIN32` 
- Exports `socket_t` type and `INVALID_SOCKET_VALUE` constant
- **Call `init_network()` before any socket operations** (WSAStartup on Windows)
- Implementation must handle cross-platform socket APIs

### HTTP Module (`httpserver.http`)
- Imports `httpserver.core` and `httpserver.net`
- Exports `HttpMethod` enum, `HttpRequest`, `HttpResponse`, `HttpParser`
- `HttpParser::parse()` is most complex function

### Router Module (`httpserver.router`)
- Imports `httpserver.http`
- Exports `Handler` type alias and `Router` class
- Route pattern `:param` compiled to regex

### Middleware Module (`httpserver.middleware`)
- Imports `httpserver.http` and `httpserver.router`
- Exports `Middleware` and `Next` type aliases
- Chain execution is recursive

### Server Module (`httpserver.server`)
- Imports ALL modules
- Exports `HttpServer` class
- `run()` method blocks until `stop()` called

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

(Same as before - naming, move semantics, error handling)

## Testing Approach

Unit tests import modules:
```cpp
// tests/test_core.cpp
import httpserver.core;
import <cassert>;

void test_buffer() {
    httpserver::core::Buffer buf(16);
    assert(buf.capacity() == 16);
}
```

## Common Module Pitfalls

1. **Import order matters in interface files** - put `import <standard>` before `import module`
2. **Cannot export from implementation files** - only interface (.cppm) can export
3. **Circular dependencies forbidden** - modules form DAG, not cycles
4. **Platform headers need #include** - `<winsock2.h>` etc.
5. **CMake cache issues** - delete `build/` and reconfigure if modules not found

## Key Files

- `modules/**/*.cppm` - Module interfaces (read these first!)
- `doc/modules_guide.md` - **C++20 Modules usage guide**
- `doc/implementation_guide.md` - Per-module implementation instructions
- `doc/architecture.md` - Design principles
- `doc/modules.md` - API reference (update for modules vs headers)

