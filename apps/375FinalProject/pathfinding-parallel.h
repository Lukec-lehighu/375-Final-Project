#include <thread>
#include "common.h"

void RunDjikstraParallel1(Graph &g, int numWorkers, uint32_t startNodeID=0, uint32_t endNodeID=2) {
    Galois::setActiveThreads(numWorkers);
    smq_default queue;

    // Reset graph
    for(auto n : g) {
        g.getData(n) = UNVISITED;
    }

    // Get the start node from the graph using the given ID
    auto srcNode = g.getNode(startNodeID);
    g.getData(srcNode) = 0;

    // Get the outgoing edges from the start node
    std::vector<GPair> outEdges;
    for(auto e : g.out_edges(srcNode)) {
        auto dst = g.getEdgeDst(e);
        auto &dstData = g.getData(dst);

        dstData = g.getEdgeData(e);
        outEdges.push_back({dst, dstData});
    }

    // Push the edges to the queue
    queue.push(outEdges.begin(), outEdges.end());

    // spin up N workers and have an atomic counter initialized to 0. Each worker pulls from the queue.
    // If a worker fails to pull from the queue, decrease the counter and try again.
    // If the worker succeeds in pulling from the queue, increase the counter by one. 
    // When the counter reaches 0, all threads have exhausted the queue, exit all workers
    atomic<int> workingCount = numWorkers;
    Galois::on_each(
        [&](const unsigned tid, const unsigned numT){
            bool working = true;
            while(true) {
                auto next = queue.pop();
                if(next) {
                    if(!working) {
                        working = true;
                        workingCount += 1;
                    }

                    // process as normal
                    auto distu = g.getData(next.get().first, Galois::MethodFlag::NONE).load();
                    vector<GPair> toPush;

                    // for each edge from the node, check to see if we found a shorter path
                    for(auto e : g.out_edges(next.get().first, Galois::MethodFlag::NONE)) {
                        auto dst = g.getEdgeDst(e);
                        auto alt = distu + g.getEdgeData(e, Galois::MethodFlag::NONE);
                        auto &distv = g.getData(dst, Galois::MethodFlag::NONE);

                        auto currDistv = distv.load();
                        if(alt < currDistv) {
                            bool changed = distv.compare_exchange_weak(currDistv, alt);
                            if(changed)
                                toPush.push_back({dst, distv});
                        }
                    }

                    queue.push(toPush.begin(), toPush.end());
                } else if(working) {
                    working = false;
                    workingCount -= 1;
                }

                if(workingCount == 0)
                    break;
            }
        }
    );
}