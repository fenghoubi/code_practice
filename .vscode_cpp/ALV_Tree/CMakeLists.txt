# ============================================================
# 通用 C++ 工程 CMakeLists（include/ + src/ 自动检索版）
#
# 适用目录结构（普通工程：声明放 include/，实现放 src/）：
#
#   project/
#   ├── CMakeLists.txt        ← 本文件（放在工程根目录）
#   ├── include/              ← 公共头文件（递归，任意层子目录）
#   │   └── greeter.h
#   ├── src/                  ← 实现文件（递归，任意层子目录）
#   │   ├── main.cpp          ← 可选入口；文件名 main.* 会被自动识别
#   │   └── greeter.cpp
#   └── tests/                ← 可选；每个源文件一个独立测试程序
#       └── greeter_test.cpp
#
# 自动生成的目标：
#   <项目名>_core   —— 静态/共享库：src/ 下除入口文件外的全部实现
#   <项目名>        —— 可执行文件：src/ 的入口文件 + 链接 <项目名>_core
#   （没有找到入口文件时只生成 <项目名>_core，适合纯库工程）
#
# 以后往 include/、src/、tests/ 里新增、删除、移动文件，都不需要再改
# 本文件：file(GLOB_RECURSE ... CONFIGURE_DEPENDS) 会让下一次
# cmake --build 自动重新扫描目录并在需要时重新 configure（CMake 3.12+）。
# 官方文档提示该机制并非所有生成器都完全可靠；若换生成器后发现新文件
# 没被编进去，删掉 build/ 重新 configure 即可。
#
# 用法：
#   cmake -S . -B build
#   cmake --build build
#   ctest --test-dir build --output-on-failure      # tests/ 存在时
# ============================================================

cmake_minimum_required(VERSION 3.20)

# ------------------------------------------------------------
# 项目名：默认取工程目录名（非法字符替换为 _），
# 也可用 -DAPP_NAME=xxx 显式指定。
# ------------------------------------------------------------
get_filename_component(_default_app_name "${CMAKE_CURRENT_SOURCE_DIR}" NAME)
string(REGEX REPLACE "[^A-Za-z0-9_]" "_" _default_app_name "${_default_app_name}")
if(NOT _default_app_name MATCHES "^[A-Za-z_]")
    set(_default_app_name "project_${_default_app_name}")
endif()
set(APP_NAME "${_default_app_name}" CACHE STRING "项目名（默认取工程目录名）")

project(${APP_NAME} LANGUAGES CXX)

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
# C++ 标准：默认 17，可用 -DCMAKE_CXX_STANDARD=20 覆盖。
# CMAKE_CXX_EXTENSIONS=OFF 表示用 -std=c++17 而不是 -std=gnu++17，
# 避免无意中依赖 GCC 扩展。
# ------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17 CACHE STRING "C++ 标准（默认 17）")
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ------------------------------------------------------------
# 生成 compile_commands.json，供 clangd / VS Code C++ 插件读取真实编译参数
# ------------------------------------------------------------
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ============================================================
# 一、自动检索配置
# ============================================================

# 参与自动检索的三个目录（相对本文件所在目录）
set(AUTODISCOVER_SRC_DIR     "${CMAKE_CURRENT_SOURCE_DIR}/src")
set(AUTODISCOVER_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")
set(AUTODISCOVER_TESTS_DIR   "${CMAKE_CURRENT_SOURCE_DIR}/tests")

# 扩展名白名单：只有列在这里的文件才会被识别。
# 点号不能省——get_filename_component(... LAST_EXT) 返回的就是带点后缀。
# 要支持别的扩展名（例如 .cu、.mm），往对应列表里加一项即可。
set(AUTODISCOVER_SOURCE_EXTENSIONS ".cpp" ".cc" ".cxx")
set(AUTODISCOVER_HEADER_EXTENSIONS ".h" ".hh" ".hpp" ".hxx" ".inl" ".ipp" ".tpp")

# 可选：用正则排除不想参与构建的文件（默认空 = 不排除），
# 适合把草稿、旧版本实现放在 src/ 里的场景，例如：
#   cmake -S . -B build -DAUTODISCOVER_EXCLUDE_REGEX=".*_old\\.cpp"
set(AUTODISCOVER_EXCLUDE_REGEX "" CACHE STRING "自动检索时要跳过的文件正则（留空表示不跳过）")

# 可选：显式指定入口文件（留空 = 自动探测 src/ 下文件名为 main 的源文件）。
# 例如入口不叫 main 时：-DAUTODISCOVER_ENTRY=src/hello.cpp
set(AUTODISCOVER_ENTRY "" CACHE STRING "入口文件（相对工程根目录）；留空=自动探测 main.*")

# src/ 是必需的；include/ 缺失只警告，便于纯源码 + 相对路径包含的小工程
if(NOT IS_DIRECTORY "${AUTODISCOVER_SRC_DIR}")
    message(FATAL_ERROR
        "自动检索失败：找不到源目录 ${AUTODISCOVER_SRC_DIR}\n"
        "本配置要求工程根目录下存在 src/ 目录（本文件就放在工程根目录）。")
endif()
if(NOT IS_DIRECTORY "${AUTODISCOVER_INCLUDE_DIR}")
    message(WARNING
        "找不到头文件目录 ${AUTODISCOVER_INCLUDE_DIR}，include/ 不会加入头文件搜索路径。")
endif()

# ------------------------------------------------------------
# 检索函数：递归收集 dir 下所有普通文件（结果相对工程根目录）
#   autodiscover_glob(<dir> <out_var>)
# ------------------------------------------------------------
function(autodiscover_glob dir out_var)
    # CONFIGURE_DEPENDS：把"重新扫描目录"挂到构建系统的检查目标上，
    # 目录内容一变，下一次 cmake --build 就会自动重新 configure。
    # 即使 dir 现在还不存在也照样登记（结果为空）：这样以后新建 include/
    # 或 tests/ 目录时，下一次构建也能被检测到、自动重新 configure。
    # RELATIVE：返回相对工程根目录的路径，读日志、看 IDE 更直观。
    # LIST_DIRECTORIES false：只要文件，不要目录名。
    # 另外，CMake 3.6+ 保证 GLOB 结果按字典序排列，构建顺序可复现。
    file(GLOB_RECURSE files
        CONFIGURE_DEPENDS
        LIST_DIRECTORIES false
        RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
        "${dir}/*")
    set(${out_var} "${files}" PARENT_SCOPE)
endfunction()

# 分别扫描 src/ 与 include/ 两个目录（含任意层子目录）
autodiscover_glob("${AUTODISCOVER_SRC_DIR}"     AUTODISCOVER_SRC_CANDIDATES)
autodiscover_glob("${AUTODISCOVER_INCLUDE_DIR}" AUTODISCOVER_INCLUDE_CANDIDATES)

# 按扩展名分流：
#   src/ 下的源文件 → 参与编译；src/ 下的头文件 → 只给 IDE 索引
#   include/ 下的头文件 → 只给 IDE 索引（include/ 里即使有 .cpp 也不编）
set(AUTODISCOVER_SOURCES "")
set(AUTODISCOVER_HEADERS "")

foreach(file IN LISTS AUTODISCOVER_SRC_CANDIDATES)
    get_filename_component(ext "${file}" LAST_EXT)
    string(TOLOWER "${ext}" ext)   # Windows 上文件系统大小写不敏感，统一转小写再比较
    if(ext IN_LIST AUTODISCOVER_SOURCE_EXTENSIONS)
        list(APPEND AUTODISCOVER_SOURCES "${file}")
    elseif(ext IN_LIST AUTODISCOVER_HEADER_EXTENSIONS)
        list(APPEND AUTODISCOVER_HEADERS "${file}")
    endif()
endforeach()

foreach(file IN LISTS AUTODISCOVER_INCLUDE_CANDIDATES)
    get_filename_component(ext "${file}" LAST_EXT)
    string(TOLOWER "${ext}" ext)
    if(ext IN_LIST AUTODISCOVER_HEADER_EXTENSIONS)
        list(APPEND AUTODISCOVER_HEADERS "${file}")
    endif()
endforeach()

# 可选的排除规则（对两份清单同时生效，路径形如 src/legacy_old.cpp）
if(AUTODISCOVER_EXCLUDE_REGEX)
    list(FILTER AUTODISCOVER_SOURCES EXCLUDE REGEX "${AUTODISCOVER_EXCLUDE_REGEX}")
    list(FILTER AUTODISCOVER_HEADERS EXCLUDE REGEX "${AUTODISCOVER_EXCLUDE_REGEX}")
endif()

# 一个源文件都没检索到就直接报错，并说清楚支持哪些后缀，
# 免得 configure 通过、build 时才报链接错误（no main）让人一头雾水。
if(NOT AUTODISCOVER_SOURCES)
    message(FATAL_ERROR
        "自动检索失败：${AUTODISCOVER_SRC_DIR} 下没有找到源文件。\n"
        "支持的后缀：${AUTODISCOVER_SOURCE_EXTENSIONS}\n"
        "请确认实现文件在 src/ 下（可以放在任意层子目录），"
        "或检查 -DAUTODISCOVER_EXCLUDE_REGEX=... 是否把它们排除了。")
endif()

# ------------------------------------------------------------
# 入口文件（可执行文件的 main）
# 默认规则：src/ 下文件主名恰好为 main 的源文件（main.cpp/main.cc/...）。
# ------------------------------------------------------------
set(_main_candidates "")
foreach(src IN LISTS AUTODISCOVER_SOURCES)
    get_filename_component(_stem "${src}" NAME_WE)
    if(_stem STREQUAL "main")
        list(APPEND _main_candidates "${src}")
    endif()
endforeach()

if(AUTODISCOVER_ENTRY)
    if(IS_ABSOLUTE "${AUTODISCOVER_ENTRY}")
        set(_entry_abs "${AUTODISCOVER_ENTRY}")
    else()
        get_filename_component(_entry_abs "${AUTODISCOVER_ENTRY}" ABSOLUTE
                               BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    endif()
    if(NOT EXISTS "${_entry_abs}")
        message(FATAL_ERROR "AUTODISCOVER_ENTRY 指定的入口文件不存在：${_entry_abs}")
    endif()
    # 若入口在工程目录内，统一成相对路径，方便与检索结果比较、去重
    file(RELATIVE_PATH _entry_rel "${CMAKE_CURRENT_SOURCE_DIR}" "${_entry_abs}")
    if(_entry_rel MATCHES "^\\.\\.")
        set(_entry "${_entry_abs}")   # 工程目录之外：直接用绝对路径
    else()
        set(_entry "${_entry_rel}")
    endif()
elseif(_main_candidates)
    list(LENGTH _main_candidates _n_main)
    if(_n_main GREATER 1)
        message(FATAL_ERROR
            "在 src/ 下找到多个 main 文件：\n"
            "  ${_main_candidates}\n"
            "请删掉多余入口，或用 -DAUTODISCOVER_ENTRY=src/xxx.cpp 指定其中一个。")
    endif()
    list(GET _main_candidates 0 _entry)
endif()

# 所有 main 候选都不进库（入口文件单独编进可执行文件），
# 否则库里也带着 main 符号，链接时会重复定义。
foreach(_m IN LISTS _main_candidates)
    list(REMOVE_ITEM AUTODISCOVER_SOURCES "${_m}")
    if(NOT _m STREQUAL _entry)
        message(STATUS "跳过其它 main 文件：${_m}（未参与构建）")
    endif()
endforeach()
if(_entry)
    list(REMOVE_ITEM AUTODISCOVER_SOURCES "${_entry}")
endif()

# 头文件搜索路径：include/ 存在时加入
set(AUTODISCOVER_INCLUDE_DIRS "")
if(IS_DIRECTORY "${AUTODISCOVER_INCLUDE_DIR}")
    list(APPEND AUTODISCOVER_INCLUDE_DIRS "${AUTODISCOVER_INCLUDE_DIR}")
endif()

# 把检索结果打印出来：configure 时就能看到"这次到底编了哪些文件"
list(LENGTH AUTODISCOVER_SOURCES n_lib_sources)
list(LENGTH AUTODISCOVER_HEADERS n_headers)
message(STATUS "自动检索：src/ 下共 ${n_lib_sources} 个实现文件留在库里，"
               "include/（含 src/ 内头文件）共 ${n_headers} 个头文件")
foreach(file IN LISTS AUTODISCOVER_SOURCES)
    message(STATUS "    [库实现] ${file}")
endforeach()
foreach(file IN LISTS AUTODISCOVER_HEADERS)
    message(STATUS "    [头文件] ${file}")
endforeach()
if(_entry)
    message(STATUS "自动识别入口文件：${_entry}")
else()
    message(STATUS "未发现 main 入口文件，只构建库；如需可执行文件请设置 -DAUTODISCOVER_ENTRY=...")
endif()

# ------------------------------------------------------------
# 公共小工具：给目标挂头文件搜索路径 / 警告选项
# 可执行文件、库、测试都复用，避免重复。
# ------------------------------------------------------------
option(AUTODISCOVER_WARNINGS_AS_ERRORS "把警告当作错误（-Werror / /WX）" OFF)

function(autodiscover_apply_includes target scope)
    if(AUTODISCOVER_INCLUDE_DIRS)
        target_include_directories(${target} ${scope} ${AUTODISCOVER_INCLUDE_DIRS})
    endif()
endfunction()

function(autodiscover_apply_warnings target)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wshadow
        )
        if(AUTODISCOVER_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    elseif(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
        if(AUTODISCOVER_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    endif()
endfunction()

# ============================================================
# 二、库：src/ 下除入口文件外的实现
# 声明在 include/，实现在 src/，所以把实现编成库：
#   * 可执行文件链接它
#   * 测试程序也链接它（不用重复编译实现）
# include/ 走 PUBLIC，链接者自动获得头文件搜索路径。
# ============================================================
if(AUTODISCOVER_SOURCES)
    add_library(${PROJECT_NAME}_core
        ${AUTODISCOVER_SOURCES}
        ${AUTODISCOVER_HEADERS}
    )
    autodiscover_apply_includes(${PROJECT_NAME}_core PUBLIC)

    # src/ 也作为私有头文件搜索路径：src 内部的私有头文件可以互相以
    # "internal/xxx.h" 形式包含；PUBLIC 的 include/ 不会暴露给外部使用者。
    target_include_directories(${PROJECT_NAME}_core PRIVATE "${AUTODISCOVER_SRC_DIR}")

    autodiscover_apply_warnings(${PROJECT_NAME}_core)
endif()

# ============================================================
# 三、可执行文件：入口文件 + 链接库（头文件也必须列入目标供 IDE 索引）
# ============================================================
if(_entry)
    add_executable(${PROJECT_NAME} "${_entry}" ${AUTODISCOVER_HEADERS})
    autodiscover_apply_warnings(${PROJECT_NAME})

    if(TARGET ${PROJECT_NAME}_core)
        target_link_libraries(${PROJECT_NAME} PRIVATE ${PROJECT_NAME}_core)
    else()
        # 只有 main.cpp、没有其它实现文件时没有库可链接，直接挂头文件路径
        autodiscover_apply_includes(${PROJECT_NAME} PRIVATE)
    endif()
endif()

# ============================================================
# 四、测试：自动检索 tests/
# tests/ 下每个源文件 = 一个独立测试程序（自带 main，或由测试框架库提供），
# 并自动链接上面的库；文件名就是 CTest 里的测试名。
# ============================================================
option(AUTODISCOVER_BUILD_TESTS "自动检索 tests/ 并把每个程序注册为 CTest 测试" ON)

# 可选：测试程序额外链接的库（如 gtest_main、Catch2::Catch2WithMain），
# 多个库用分号分隔，例如 -DAUTODISCOVER_TEST_LIBS="gtest_main;gtest"
set(AUTODISCOVER_TEST_LIBS "" CACHE STRING "测试程序额外链接的库（分号分隔）")

# 先无条件检索一次 tests/（哪怕目录还不存在）：这样以后新建 tests/
# 时，下一次 cmake --build 就会自动重新 configure 并把测试挂进来。
autodiscover_glob("${AUTODISCOVER_TESTS_DIR}" AUTODISCOVER_TEST_CANDIDATES)

if(AUTODISCOVER_BUILD_TESTS AND IS_DIRECTORY "${AUTODISCOVER_TESTS_DIR}")
    enable_testing()

    set(n_tests 0)
    foreach(test_file IN LISTS AUTODISCOVER_TEST_CANDIDATES)
        get_filename_component(test_ext "${test_file}" LAST_EXT)
        string(TOLOWER "${test_ext}" test_ext)
        if(NOT test_ext IN_LIST AUTODISCOVER_SOURCE_EXTENSIONS)
            continue()
        endif()

        # 用"相对 tests/ 的路径"生成唯一目标名，避免不同子目录同名文件撞名：
        #   tests/greeter_test.cpp        → greeter_test
        #   tests/unit/greeter_test.cpp   → unit_greeter_test
        # （file(RELATIVE_PATH) 要求两个参数都是完整路径，先补成绝对路径）
        get_filename_component(test_abs "${test_file}" ABSOLUTE
                               BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
        file(RELATIVE_PATH test_rel "${AUTODISCOVER_TESTS_DIR}" "${test_abs}")
        string(REGEX REPLACE "[/\\\\]" "_" test_target "${test_rel}")
        string(REGEX REPLACE "\\.[^.]*$" "" test_target "${test_target}")
        # 目标名只保留 CMake 允许的字符（文件名里带空格等字符时也能用）
        string(REGEX REPLACE "[^A-Za-z0-9_.+-]" "_" test_target "${test_target}")

        if(TARGET ${test_target})
            message(FATAL_ERROR
                "测试目标重名：${test_target}（来自 ${test_file}）。\n"
                "请给 tests/ 下同名的测试文件改名，或调整目录结构。")
        endif()

        add_executable(${test_target} "${test_file}")
        autodiscover_apply_warnings(${test_target})

        # 测试链接库：测试实现代码（包括框架库）
        set(_test_link_libs "")
        if(TARGET ${PROJECT_NAME}_core)
            list(APPEND _test_link_libs ${PROJECT_NAME}_core)
        else()
            autodiscover_apply_includes(${test_target} PRIVATE)
        endif()
        if(AUTODISCOVER_TEST_LIBS)
            list(APPEND _test_link_libs ${AUTODISCOVER_TEST_LIBS})
        endif()
        if(_test_link_libs)
            target_link_libraries(${test_target} PRIVATE ${_test_link_libs})
        endif()

        add_test(NAME ${test_target} COMMAND ${test_target})
        math(EXPR n_tests "${n_tests} + 1")
    endforeach()

    if(n_tests GREATER 0)
        message(STATUS "自动检索：tests/ 下 ${n_tests} 个测试程序已注册到 CTest"
                       "（运行：ctest --test-dir build --output-on-failure）")
    endif()
endif()
