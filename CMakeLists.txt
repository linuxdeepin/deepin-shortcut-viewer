cmake_minimum_required(VERSION 3.16)

project(deepin-shortcut-viewer VERSION 5.0.5)

# 提高CMake最低版本要求，因为Qt6需要更高版本的CMake
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# 启用位置无关代码，提高安全性（ASLR）
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# 设置安装路径前缀
if (CMAKE_INSTALL_PREFIX_INITIALIZED_FALSY)
    set(CMAKE_INSTALL_PREFIX /usr)
endif()

# 查找组件
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network)
find_package(Dtk6 COMPONENTS Core Widget  REQUIRED)

# 可选的 Treeland dde-shell 协议：用于把窗口从任务栏（dock）隐藏。
# 非 Treeland 环境找不到该协议时退化为空实现，窗口保持默认任务栏条目。
find_package(Qt6 QUIET COMPONENTS WaylandClient)
find_package(TreelandProtocols QUIET)

# 添加定义
add_definitions(-DQT_MESSAGELOGCONTEXT)

# 源文件
set(SOURCES
    main.cpp
    view/mainwidget.cpp
    view/ddeshellwindow.cpp
    commandlinemanager.cpp
    singleapplication.cpp
    view/shortcutitem.cpp
    view/shortcutview.cpp
)

# 头文件
set(HEADERS
    view/mainwidget.h
    view/ddeshellwindow.h
    commandlinemanager.h
    singleapplication.h
    view/shortcutitem.h
    view/shortcutview.h
)

# 创建可执行文件
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# 链接库
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
    Dtk6::Core
    Dtk6::Widget
)

# 包含目录
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Treeland 任务栏隐藏：treeland-dde-shell-unstable-v2 的 skip_flags。
# 与文管（dde-file-manager）的 ddeshellwindow 实现一致，仅当协议与 Qt 私有
# Wayland 头文件都可用时编入，否则 ddeshellwindow.cpp 编译为空实现。
set(SCV_DDE_SHELL_XML
    ${TREELAND_PROTOCOLS_DATA_DIR}/treeland-dde-shell-unstable-v2.xml)
if(TARGET Qt6::WaylandClientPrivate AND EXISTS "${SCV_DDE_SHELL_XML}")
    qt6_generate_wayland_protocol_client_sources(${PROJECT_NAME}
        FILES ${SCV_DDE_SHELL_XML})
    target_link_libraries(${PROJECT_NAME} PRIVATE
        Qt6::WaylandClient
        Qt6::WaylandClientPrivate)
    target_compile_definitions(${PROJECT_NAME} PRIVATE SCV_WITH_DDE_SHELL)
else()
    message(STATUS "dde-shell protocol unavailable, dock-icon hiding is disabled")
endif()

# 启用位置无关可执行文件，提高安全性
target_link_options(${PROJECT_NAME} PRIVATE -pie)

# 安装目标
install(TARGETS ${PROJECT_NAME} DESTINATION ${CMAKE_INSTALL_PREFIX}/bin) 
