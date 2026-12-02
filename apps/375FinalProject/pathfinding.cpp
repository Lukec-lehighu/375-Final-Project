#include "Galois/Galois.h"
#include "Galois/Timer.h"
#include "Galois/Graph/LCGraph.h"
#include "Galois/Graph/LC_CSR_Graph.h"
#include "Lonestar/BoilerPlate.h"

#include "llvm/Support/CommandLine.h"
#include <atomic>
#include <cstdint>
#include <iostream>
#include <limits>
#include <vector>

#define DEFAULT_END_NODE 197024

namespace cll = llvm::cl;

struct IntComparer {
  bool operator()(const int& a, const int& b) const {
    return a > b;
  }
};

typedef Galois::WorkList::StealingMultiQueue<int, IntComparer, 8, 8, true> smq_default; 

// CSR graph with atomic 32-bit node state and no edge weights
using Graph = Galois::Graph::LC_CSR_Graph<std::atomic<uint32_t>, uint32_t>::with_no_lockable<true>::type::with_numa_alloc<true>::type;
using GNode = Graph::GraphNode;

constexpr uint32_t UNVISITED = std::numeric_limits<uint32_t>::max();

void RunDjikstra(Graph &g, uint32_t startNodeID=0, uint32_t endNodeID=2) {
  smq_default queue;
  
  // Add edges from start node
  auto startNode = g.getNode(startNodeID);

  std::vector<uint32_t> edges;
  for(auto e : g.out_edges(startNode))
    edges.push_back(g.getEdgeDst(e));

  queue.push(edges.begin(), edges.end());

  while(auto i=queue.pop()) {
    std::cout << i.get() << std::endl;
  }
}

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
  RunDjikstra(graph, 0, endNode);
  T.stop();

  return 0;
}