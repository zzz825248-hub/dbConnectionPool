cmake_minimum_required(VERSION 3.10)

project(CMakeTutrial)

add_executable(main main.cpp MysqlConn.cpp ConnectionPool.cpp)

# === 手动设置 MySQL 路径（适用于 Apple Silicon M1/M2）===
target_include_directories(main PRIVATE /opt/homebrew/include/mysql)

# 链接 libmysqlclient.dylib
target_link_libraries(main /opt/homebrew/lib/libmysqlclient.dylib)

# jsoncpp：包含你本地的头文件路径
target_include_directories(main PRIVATE "/Users/sa/Documents/安装包/jsoncpp-src-0.5.0/include")

# === 编译 jsoncpp 的源文件（关键！）===
file(GLOB JSONCPP_SOURCES 
    "/Users/sa/Documents/安装包/jsoncpp-src-0.5.0/src/lib_json/*.cpp"
)

# 将这些源文件添加到 main 可执行文件中一起编译
target_sources(main PRIVATE ${JSONCPP_SOURCES})

