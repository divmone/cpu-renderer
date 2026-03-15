add_executable(lab1 WIN32 main.cpp)
add_subdirectory(core)

target_link_libraries(lab1 core)
