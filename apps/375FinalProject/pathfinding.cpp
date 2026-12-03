#include <chrono>

#include "common.h"
#include "pathfinding-parallel.h"
#include "pathfinding-serial.h"

#define DEFAULT_END_NODE 12389

int main(int argc, char** argv) {
  if(argc < 2) {
    std::cout << "Expected .gr filename. Exiting." << std::endl;
    return 0;
  }

  // default end node
  uint32_t endNode = DEFAULT_END_NODE;
  if(argc > 2) 
    endNode = (uint32_t)std::stoi(argv[2]);

  Graph graph;
  Galois::Graph::readGraph(graph, argv[1]);

  if(graph.size() <= endNode) {
    std::cout << "End node is not in graph, exiting..." << std::endl;
    return 0;
  }

  std::chrono::steady_clock::time_point begin = std::chrono::steady_clock::now();
  RunDjikstraSerial(graph, 0, endNode);
  std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now();

  std::cout << "Execution finished in " << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << " [µs]" << std::endl;

  return 0;
}