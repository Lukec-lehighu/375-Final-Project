#include <chrono>
#include <functional>

#include "common.h"
#include "pathfinding-parallel.h"
#include "pathfinding-serial.h"

#define DEFAULT_END_NODE 12389
#define TRIALS 5

void TimeAlgorithm(string name, function<void(int)> func, int startNodes = 1);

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

  // TimeAlgorithm("Serial", [&](int start){ RunDjikstraSerial(graph, start, endNode); }, 5);
  TimeAlgorithm("Parallel (2 threads)", [&](int start){ RunDjikstraParallel1(graph, 2, start, endNode); }, 5);
  TimeAlgorithm("Parallel (4 threads)", [&](int start){ RunDjikstraParallel1(graph, 4, start, endNode); }, 5);
  TimeAlgorithm("Parallel (6 threads)", [&](int start){ RunDjikstraParallel1(graph, 6, start, endNode); }, 5);
  TimeAlgorithm("Parallel (8 threads)", [&](int start){ RunDjikstraParallel1(graph, 8, start, endNode); }, 5);
  TimeAlgorithm("Parallel (16 threads)", [&](int start){ RunDjikstraParallel1(graph, 16, start, endNode); }, 5);

  return 0;
}

void TimeAlgorithm(string name, function<void(int)> func, int startNodes) {
  int64_t sum = 0;
  for(int trial=0; trial<TRIALS; trial++) {
    std::chrono::steady_clock::time_point begin = std::chrono::steady_clock::now();
    for(int i=0; i<startNodes; i++)
      func(i);
    std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now();

    sum += std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count();
  }

  std::cout << name << " finished in an average of " << (sum/TRIALS) << " [µs] for " << TRIALS << " trials" << std::endl;
}