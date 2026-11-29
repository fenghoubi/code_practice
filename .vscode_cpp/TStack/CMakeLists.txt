# ============================================================
# TStack —— 类模板 Stack 的练习工程
# 生成器：MinGW Makefiles（MSYS2 UCRT64）
#   cmake -S . -B build -G "MinGW Makefiles"
#   cmake --build build
# ============================================================

cmake_minimum_required(VERSION 3.20)

project(TStack LANGUAGES CXX)

# ------------------------------------------------------------
# 构建类型
# MinGW Makefiles / Ninja 是"单配置"生成器：不指定 CMAKE_BUILD_TYPE 时
# 编译选项为空（既没有 -g 也没有 -O2），断点信息和性能都不理想。
# 这里给个默认值；命令行 -DCMAKE_BUILD_TYPE=Release 可覆盖。
# ------------------------------------------------------------
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type (Debug/Release)" FORCE)
endif()

# ------------------------------------------------------------
# C++ 标准
# CMAKE_CXX_EXTENSIONS=OFF 表示用 -std=c++17 而不是 -std=gnu++17，
# 避免无意中依赖 GCC 扩展。
# ------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ------------------------------------------------------------
# 生成 compile_commands.json
# 供 clangd / VS Code C++ 插件读取真实的编译参数
# （c_cpp_properties.json 里的 compileCommands 就指向它）
# ------------------------------------------------------------
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ------------------------------------------------------------
# 可执行文件
# 头文件也列进来：不参与编译，但 IDE 会把它当作工程文件索引。
# 模板类的成员函数都定义在头文件里，这一点对模板很重要。
# ------------------------------------------------------------
add_executable(tstack
    src/main.cpp
    include/stack.h
)

target_include_directories(tstack PRIVATE include)

# ------------------------------------------------------------
# 警告选项：只作用于 tstack 这个目标，不污染全局
# -Wall -Wextra     常用警告（-Wextra 里包含 -Wdeprecated-copy）
# -Wpedantic        严格 ISO C++ 检查
# -Wshadow          形参/局部变量遮蔽成员时报警（比如 Stack(int stacksize)）
# ------------------------------------------------------------
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(tstack PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wshadow
    )
elseif(MSVC)
    target_compile_options(tstack PRIVATE /W4 /permissive- /utf-8)
endif()

# ------------------------------------------------------------
# 以后要加测试时，取消下面注释即可（需要 tests/stack_test.cpp）：
# enable_testing()
# add_executable(stack_test tests/stack_test.cpp)
# target_include_directories(stack_test PRIVATE include)
# add_test(NAME stack_test COMMAND stack_test)
# ------------------------------------------------------------
