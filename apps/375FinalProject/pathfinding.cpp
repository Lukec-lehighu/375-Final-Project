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

#define DEFAULT_END_NODE 12389

namespace cll = llvm::cl;
using namespace std;

// CSR graph with atomic 32-bit node state and no edge weights
using Graph = Galois::Graph::LC_CSR_Graph<std::atomic<uint32_t>, float>::with_no_lockable<true>::type::with_numa_alloc<true>::type;
using GNode = Graph::GraphNode;
using GPair = std::pair<GNode, uint32_t>; // Pair of GNode and the value it represents

struct NodeComparer {
  bool operator()(const GPair& a, const GPair& b) const {
    return a.second > b.second;
  }
};

typedef Galois::WorkList::StealingMultiQueue<GPair, NodeComparer, 8, 8, true> smq_default; 

constexpr uint32_t UNVISITED = std::numeric_limits<uint32_t>::max();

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

void RunDjikstra(Graph &g, uint32_t startNodeID=0, uint32_t endNodeID=2) {
  smq_default queue;
  atomic<int64_t>* prevList = new atomic<int64_t>[g.size()]; //used to trace the fastest calculated route

  // Reset graph
  for(auto n : g) {
    g.getData(n) = UNVISITED;
    prevList[n] = -1;
  }
  
  // Get the start node from the graph using the given ID
  auto srcNode = g.getNode(startNodeID);
  g.getData(srcNode) = 0;

  // Get the outgoing edges from the start node
  std::vector<GPair> outEdges;
  for(auto e : g.out_edges(srcNode)) {
    auto dst = g.getEdgeDst(e);
    auto dstId = g.getId(dst);
    auto &dstData = g.getData(dst);

    dstData = g.getEdgeData(e);
    outEdges.push_back({dst, dstData});
    prevList[dstId] = startNodeID;
  }

  // Push the edges to the queue
  queue.push(outEdges.begin(), outEdges.end());

  // Loop until the queue is empty (search for smallest route possible)
  while(auto src=queue.pop()) {
    auto &distu = g.getData(src.get().first);
    std::vector<GPair> toPush;

    // for each edge from the node, check to see if we found a shorter path
    for(auto e : g.out_edges(src.get().first)) {
      auto dst = g.getEdgeDst(e);
      auto alt = distu + g.getEdgeData(e);
      auto &distv = g.getData(dst);

      if(alt < distv) {
        distv = alt;
      
        prevList[g.getId(dst)] = g.getId(src.get().first);
        toPush.push_back({dst, distv});
      }
    }

    queue.push(toPush.begin(), toPush.end());
  }

  PrintTraversal(g, prevList, startNodeID, endNodeID);
  cout << "Shortest distance path in: " << g.getData(g.getNode(endNodeID)) << endl;

  delete[] prevList;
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

  std::cout << "Execution finished in " << T.get() << std::endl;

  return 0;
}