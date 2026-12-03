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

  Galois::StatTimer T("sum_serial");
  
  T.start();
  RunDjikstraSerial(graph, 0, endNode);
  T.stop();

  std::cout << "Execution finished in " << T.get() << std::endl;

  return 0;
}