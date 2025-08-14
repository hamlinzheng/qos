cmake_minimum_required(VERSION 3.5)

# 项目名称和版本
project(qos_example VERSION 1.0.0 LANGUAGES CXX)

# 设置C++标准
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找Qt5组件
find_package(Qt5 COMPONENTS Core REQUIRED)

# 启用自动moc处理
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# 源文件列表
set(SOURCES
    main.cpp
    qos_core.cpp
)

# 头文件列表
set(HEADERS
    qos_core.h
)

# 创建主演示程序
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# 链接Qt5库
target_link_libraries(${PROJECT_NAME} Qt5::Core)

# 安装配置（可选）
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
)
