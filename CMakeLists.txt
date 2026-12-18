# 1. 指定 CMake 的最低版本要求
cmake_minimum_required(VERSION 3.16)

# 2. 声明项目名称和使用的语言
project(LinuxMotorProject LANGUAGES CXX)

# 3. 要求使用 C++17 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 4. 告诉 CMake 去哪里找头文件（相当于 -Iinclude）
include_directories(${PROJECT_SOURCE_DIR}/include)

# 5. 通用的源文件
set(MOTOR_SOURCES
    src/motor.cpp
    src/motor_simulator.cpp
    src/pid_controller.cpp
    src/logger.cpp
    src/storage.cpp
    src/sim_motor_io.cpp)


# 6. 定义最终生成的可执行程序
add_executable(motor_app
    apps/motor_sim_main.cpp 
    ${MOTOR_SOURCES}
)
# 生成服务端
add_executable(motor_server 
    apps/motor_server.cpp 
    src/tcp_server.cpp 
    ${MOTOR_SOURCES}
)

# 生成客户端
add_executable(motor_client 
    apps/motor_client.cpp 
    src/tcp_client.cpp 
    ${MOTOR_SOURCES}
)
find_package(SQLite3 REQUIRED)
target_link_libraries(motor_client PRIVATE SQLite::SQLite3)

# 7. 开启编译警告（相当于 -Wall -Wextra -Wpedantic）
target_compile_options(motor_app PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)
target_link_libraries(motor_server PRIVATE sqlite3)
target_link_libraries(motor_app PRIVATE sqlite3) 


add_executable(storage_test_app
    apps/storage_test.cpp
    src/storage.cpp
    src/logger.cpp # 如果用了 Logger 的话
)
target_link_libraries(storage_test_app PRIVATE sqlite3)