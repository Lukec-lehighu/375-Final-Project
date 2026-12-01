#include "galois/Galois.h"
#include "galois/AtomicHelpers.h"
#include "galois/Reduction.h"
#include "galois/Timer.h"
#include "galois/graphs/LCGraph.h"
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

static cll::opt<std::string>
    inputFile(cll::Positional, cll::desc("<input .gr file>"), cll::Required);
static cll::opt<unsigned int>
    startNode("startNode", cll::desc("Source node ID (default 0)"),
              cll::init(0));

// CSR graph with atomic 32-bit node state and no edge weights
using Graph = galois::graphs::LC_CSR_Graph<std::atomic<uint32_t>, void>::
    with_no_lockable<true>::type::with_numa_alloc<true>::type;
using GNode = Graph::GraphNode;

constexpr uint32_t UNVISITED = std::numeric_limits<uint32_t>::max();

void parallelBFS(Graph& graph, GNode source) {
  // Initialize all nodes as unvisited
  galois::do_all(
      galois::iterate(graph),
      [&](GNode n) { graph.getData(n).store(UNVISITED, std::memory_order_relaxed); },
      galois::loopname("InitNodes"));

  graph.getData(source).store(0, std::memory_order_relaxed);

  // Seed initial worklist bag
  galois::InsertBag<GNode> initBag;
  initBag.push(source);

  using Worklist = galois::worklists::PerSocketChunkFIFO<64>;

  galois::for_each(
      galois::iterate(initBag),
      [&](const GNode& src, auto& ctx) {
        // UNPROTECTED skips abstract-lock acquisition since updates are atomic
        constexpr galois::MethodFlag flag = galois::MethodFlag::UNPROTECTED;
        const uint32_t nextDepth =
            graph.getData(src, flag).load(std::memory_order_relaxed) + 1;

        for (auto edge : graph.edges(src, flag)) {
          GNode dst     = graph.getEdgeDst(edge);
          auto& dstData = graph.getData(dst, flag);

          uint32_t expected = UNVISITED;
          if (dstData.compare_exchange_strong(expected, nextDepth,
                                              std::memory_order_relaxed)) {
            ctx.push(dst);
          }
        }
      },
      galois::wl<Worklist>(),
      galois::disable_conflict_detection(),
      galois::loopname("ParallelBFS"));
}

int main(int argc, char** argv) {
  galois::SharedMemSys G;
  LonestarStart(argc, argv, name, desc, url, &inputFile);

  Graph graph;
  galois::graphs::readGraph(graph, inputFile);
  std::cout << "Loaded " << graph.size() << " nodes, "
            << graph.sizeEdges() << " edges\n";

  if (startNode >= graph.size()) {
    GALOIS_DIE("startNode out of range");
  }

  auto it = graph.begin();
  std::advance(it, startNode.getValue());
  GNode source = *it;

  // Pre-allocate huge pages for dynamic worklists
  size_t approxNodeData = graph.size() * 64;
  galois::preAlloc(numThreads +
                   approxNodeData / galois::runtime::pagePoolSize());

  galois::StatTimer execTime("Timer_0");
  execTime.start();
  parallelBFS(graph, source);
  execTime.stop();

  // Count reachable vertices using a Galois reduction
  galois::GAccumulator<size_t> visitedCount;
  galois::do_all(galois::iterate(graph), [&](GNode n) {
    if (graph.getData(n).load(std::memory_order_relaxed) != UNVISITED) {
      visitedCount += 1;
    }
  });

  std::cout << "Visited " << visitedCount.reduce() << " nodes from source "
            << startNode << "\n";
  return 0;
}