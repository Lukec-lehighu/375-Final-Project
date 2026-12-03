#ifndef PATHFIND_COMMON_INCLUDES
#define PATHFIND_COMMON_INCLUDES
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
#include <string>

using namespace std;

// CSR graph with atomic 32-bit node state and float weights
using Graph = Galois::Graph::LC_CSR_Graph<std::atomic<uint32_t>, float>::with_no_lockable<true>::type::with_numa_alloc<true>::type;
using GNode = Graph::GraphNode;
using GPair = std::pair<GNode, uint32_t>; // Pair of GNode and the value it represents (useful for storing both the next node to traverse and what it's current value is for the priority queue)

// Custom comparer for the SMQ object to be able to comopare GPairs
struct NodeComparer {
  bool operator()(const GPair& a, const GPair& b) const {
    return a.second > b.second;
  }
};

// From the Stealing Multi Queue Paper (Multi-Queues Can Be State-of-the-Art Priority Schedulers)
typedef Galois::WorkList::StealingMultiQueue<GPair, NodeComparer, 8, 8, true> smq_default; 
constexpr uint32_t UNVISITED = std::numeric_limits<uint32_t>::max();

// Helper function for testing that the pathfinding is in fact finding a path
void PrintTraversal(Graph &g, atomic<int64_t>* prevList, uint32_t startNodeID, uint32_t endNodeID) {
  string traversalStr = "end!";
  auto currNode = g.getNode(endNodeID);

  if(prevList[g.getId(currNode)] == -1) {
    cout << "No path!" << endl;
    return;
  }

  while(g.getId(currNode) != startNodeID) {
    traversalStr = to_string(g.getId(currNode)) + " --> " + traversalStr;

    if(prevList[g.getId(currNode)] == -1) 
      break;

    currNode = g.getNode(prevList[g.getId(currNode)]);
  }

  traversalStr = to_string(startNodeID) + " --> " + traversalStr;
  cout << traversalStr << endl;
}
#endif