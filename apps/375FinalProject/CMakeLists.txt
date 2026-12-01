set(CMAKE_CXX_STANDARD 17)
app(pathfinding pathfinding.cpp)
target_link_libraries(pathfinding libatomic.so)