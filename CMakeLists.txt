cmake_minimum_required(VERSION 3.16)
project(DistributedCache VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 编译选项
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -O0 -DDEBUG")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -DNDEBUG")

# 包含目录
include_directories(${PROJECT_SOURCE_DIR}/include)

# 源文件
set(SRC_DIR ${PROJECT_SOURCE_DIR}/src)
set(INCLUDE_DIR ${PROJECT_SOURCE_DIR}/include)

# 存储层源文件
set(STORAGE_SRC
    ${SRC_DIR}/storage/hash_table.cpp
    ${SRC_DIR}/storage/skip_list.cpp
    ${SRC_DIR}/storage/min_heap.cpp
    ${SRC_DIR}/storage/lru.cpp
    ${SRC_DIR}/storage/lfu.cpp
    ${SRC_DIR}/storage/memory_pool.cpp
    ${SRC_DIR}/storage/store.cpp
)

# 网络层源文件
set(NETWORK_SRC
    ${SRC_DIR}/network/event_loop.cpp
    ${SRC_DIR}/network/tcp_server.cpp
    ${SRC_DIR}/network/connection.cpp
    ${SRC_DIR}/network/protocol.cpp
)

# 持久化层源文件
set(PERSISTENCE_SRC
    ${SRC_DIR}/persistence/aof.cpp
    ${SRC_DIR}/persistence/rdb.cpp
)

# 集群层源文件
set(CLUSTER_SRC
    ${SRC_DIR}/cluster/consistent_hash.cpp
    ${SRC_DIR}/cluster/replication.cpp
    ${SRC_DIR}/cluster/heartbeat.cpp
)

# 公共模块源文件
set(COMMON_SRC
    ${SRC_DIR}/common/config.cpp
    ${SRC_DIR}/common/logger.cpp
    ${SRC_DIR}/common/utils.cpp
)

# 主程序
set(MAIN_SRC ${SRC_DIR}/main.cpp)

# 所有库源文件（不包括 main.cpp）
set(LIB_SRC
    ${STORAGE_SRC}
    ${NETWORK_SRC}
    ${PERSISTENCE_SRC}
    ${CLUSTER_SRC}
    ${COMMON_SRC}
)

# 静态库
add_library(cache_server_lib STATIC ${LIB_SRC})

# 可执行文件
add_executable(cache_server ${MAIN_SRC})
target_link_libraries(cache_server cache_server_lib pthread)

# 测试
enable_testing()
add_subdirectory(tests)

# 安装
install(TARGETS cache_server DESTINATION bin)
install(FILES config/redis.conf DESTINATION etc)
