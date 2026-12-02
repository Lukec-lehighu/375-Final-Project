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

namespace cll = llvm::cl;

static const char* name = "Custom Graph Traversal";
static const char* desc = "Parallel breadth-first graph traversal using Galois";
static const char* url  = "custom_graph_traversal";

struct IntComparer {
  bool operator()(const int& a, const int& b) const {
    return a > b;
  }
};

typedef Galois::WorkList::StealingMultiQueue<int, IntComparer, 8, 8, true> smq_default; 

// CSR graph with atomic 32-bit node state and no edge weights
using Graph = Galois::Graph::LC_CSR_Graph<uint32_t, uint32_t>::with_no_lockable<true>::type::with_numa_alloc<true>::type;
using GNode = Graph::GraphNode;

constexpr uint32_t UNVISITED = std::numeric_limits<uint32_t>::max();

void RunDjikstra() {

}

int main(int argc, char** argv) {
  if(argc < 2) {
    std::cout << "Expected .gr filename. Exiting." << std::endl;
    return 0;
  }

  Graph graph;
  std::cout << "Reading file..." << std::endl;
  Galois::Graph::readGraph(graph, argv[1]);
  std::cout << "Done" << std::endl;

  return 0;
}