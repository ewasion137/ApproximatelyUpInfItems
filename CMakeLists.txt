cmake_minimum_required(VERSION 3.10)
project(UnityGamePatcher)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Убедимся, что мы на Windows
if(NOT WIN32)
    message(FATAL_ERROR "This patcher only works on Windows!")
endif()

add_executable(patcher main.cpp)

# Если будешь использовать дополнительные функции из PSAPI, можно раскомментировать:
# target_link_libraries(patcher psapi)