cmake_minimum_required(VERSION 3.16)
project(JarvisAssistant LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(jarvis_assistant
    main.cpp
    gemini_client.cpp
    bluetooth_bridge.cpp
    memory_manager.cpp
)

if(WIN32)
    target_link_libraries(jarvis_assistant ws2_32)
endif()

find_package(Threads REQUIRED)
target_link_libraries(jarvis_assistant Threads::Threads)
