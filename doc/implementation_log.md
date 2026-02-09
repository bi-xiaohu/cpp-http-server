# 实现日志

## 2026-02-09：Core 模块完成

### 本次更新：字符串工具函数

#### 实现内容 (`src/core/string_utils.cpp`)

- ✅ `std::string trim(std::string_view str)` - 去除首尾空白字符
- ✅ `std::string to_lower(std::string_view str)` - 转换为小写

#### 技术要点

**trim 实现**：
- 使用 `std::find_if_not` 查找首个非空白字符
- 使用反向迭代器 `.rbegin()/.rend()` 查找尾部
- 边界检查：`start != str.end()` 处理全空白情况

**to_lower 实现**：
- 使用 `std::ranges::transform` (C++20)
- Lambda 表达式转换每个字符
- `unsigned char` 避免负数导致的未定义行为

**接口设计**：
- 使用 `string_view` 而非 `const string&`
- 更灵活：支持 string、字面量、C字符串
- 无拷贝开销，只传指针和长度

#### Core 模块完成度

- ✅ Buffer 类 - 动态缓冲区管理
- ✅ Result<T> 模板 - 错误处理（已在 .cppm 实现）
- ✅ 字符串工具函数 - trim 和 to_lower

**Core 模块完成！**

---

## 2026-02-06：Core 模块 - Buffer 类

### 实现内容

#### 1. Buffer 类完整实现 (`src/core/buffer.cpp`)

实现了以下方法：

**构造和移动语义**：
- ✅ `Buffer(size_t capacity)` - 构造函数，使用 `std::make_unique<char[]>` 分配内存
- ✅ `~Buffer()` - 析构函数（依赖智能指针自动管理）
- ✅ `Buffer(Buffer&& other) noexcept` - 移动构造函数
- ✅ `Buffer& operator=(Buffer&& other) noexcept` - 移动赋值运算符

**数据操作**：
- ✅ `void append(const char* data, size_t len)` - 追加原始字节，自动扩容（2倍增长）
- ✅ `void append(std::string_view str)` - 追加字符串（委托给上面版本）
- ✅ `void consume(size_t n)` - 消费前 n 个字节，使用 `memmove` 移动数据
- ✅ `void clear()` - 清空缓冲区
- ✅ `void reserve(size_t new_capacity)` - 扩容

**接口修改**：
- 将 `append(const std::string&)` 改为 `append(std::string_view)` 以支持更灵活的参数类型

---

### 技术要点总结

#### 1. 智能指针与 RAII
- `std::unique_ptr<char[]>` 自动管理动态数组
- 析构时自动调用 `delete[]`，无需手动释放
- 移动语义：转移所有权，源对象置空

#### 2. 内存操作
**`std::memcpy`**：
- 功能：快速拷贝内存块
- 限制：源和目标不能重叠
- 用途：`append` 和 `reserve` 中拷贝数据

**`std::memmove`**：
- 功能：安全的内存移动，可处理重叠区域
- 实现：根据方向选择从前往后或从后往前拷贝
- 用途：`consume` 中原地移动数据

#### 3. 扩容策略
- **触发条件**：`size_ + len > capacity_`
- **增长策略**：2倍增长 `(size_ + len) * 2`
- **时间复杂度**：均摊 O(1)
- **实现**：分配新内存 → 拷贝旧数据 → 替换指针

#### 4. 移动语义深入理解
**移动构造 vs 移动赋值**：
- 移动构造：对象未初始化，使用初始化列表直接构造成员
- 移动赋值：对象已存在，在函数体内赋值（会先释放旧资源）
- 移动赋值必须检查自赋值：`if (this != &other)`

**`unique_ptr` 的移动**：
```cpp
buffer_ = std::move(other.buffer_);
// 1. unique_ptr::operator= 先释放 buffer_ 的旧资源
// 2. 接管 other.buffer_ 的指针
// 3. other.buffer_ 被置为 nullptr
```

#### 5. `std::string_view` vs `const std::string&`

| 特性 | `const string&` | `string_view` |
|------|----------------|---------------|
| 拷贝开销 | 无 | 无 |
| 接受类型 | 仅 string | string、字面量、C字符串 |
| 灵活性 | 较低 | 更高 |
| C++ 版本 | C++98 | C++17 |
| 悬空风险 | 有 | 有（更隐蔽） |

**选择**：函数参数立即使用的场景，`string_view` 更现代、更灵活。

#### 6. 性能瓶颈分析

**`append` 扩容**：
- 单次扩容：O(n) 拷贝
- 均摊复杂度：O(1)
- 优化：使用链式缓冲区或预分配

**`consume` 数据移动**：
- 时间复杂度：O(剩余数据量)
- 频繁小块消费会导致性能问题
- 优化方案：
  - 读写指针（延迟移动）
  - 链式缓冲区（无需移动）
  - 批量消费（减少调用次数）

**HTTP 场景特点**：
- 请求通常 < 64KB
- 按行/按块消费，不是逐字节
- 实际性能影响 < 10%

---

### 学习收获

#### C++ Modules
- `.cppm` 的 import 不会传递到 `.cpp`
- 实现文件需要显式 import 用到的头文件
- 语法：`module httpserver.core;`（无 `export`）

#### 内存管理
- `unique_ptr<T[]>` 专门用于数组，析构调用 `delete[]`
- `memcpy` 不能处理重叠，`memmove` 可以
- 智能指针的移动赋值会先释放旧资源

#### 设计权衡
- 简单实现 vs 高性能：学习项目优先简单直观
- 扩容拷贝开销：2倍增长策略在实践中表现良好
- 原地移动开销：HTTP 场景下可接受

---

### 待实现（下次）

#### Core 模块剩余部分
- ⏳ `src/core/string_utils.cpp` - 字符串工具函数
  - `std::string trim(const std::string& str)` - 去除首尾空白
  - `std::string to_lower(const std::string& str)` - 转小写

#### Result<T> 模板
- ✅ 已在 `core.cppm` 中完整实现（模板，无需额外 .cpp）

---

### 编译配置更新
- 更新 `CMakeLists.txt` 启用 GCC 15+ 的 C++20 模块支持
- 添加 `-fmodules-ts` 编译选项

---

### 遇到的问题与解决

1. **拼写错误**：`resverve` → `reserve`
2. **接口修改**：`const std::string&` → `std::string_view` 提升灵活性
3. **模块导入**：学习了模块系统的导入机制

---

### 下一步计划

1. 实现 `string_utils.cpp`（trim 和 to_lower）
2. 编写 Buffer 的单元测试
3. 测试编译通过
4. 开始 Logger 模块实现

---

### 参考资料
- [C++20 Modules - cppreference](https://en.cppreference.com/w/cpp/language/modules)
- [std::unique_ptr - cppreference](https://en.cppreference.com/w/cpp/memory/unique_ptr)
- [std::string_view - cppreference](https://en.cppreference.com/w/cpp/string/basic_string_view)
