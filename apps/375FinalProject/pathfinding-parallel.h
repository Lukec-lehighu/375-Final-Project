#include <thread>
#include "common.h"

// using normal P-threads
void RunDjikstraParallel1(Graph &g, int numWorkers, uint32_t startNodeID=0, uint32_t endNodeID=2) {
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

    vector<thread> workers;
    for(int i=0; i<numWorkers; i++) {
        workers.push_back(thread(
            [&] {
                // Loop until the queue is empty (search for smallest route possible)
                while(auto src=queue.pop()) {
                    auto &distu = g.getData(src.get().first);
                    std::vector<GPair> toPush;

                    // for each edge from the node, check to see if we found a shorter path
                    for(auto e : g.out_edges(src.get().first)) {
                        auto dst = g.getEdgeDst(e);
                        auto alt = distu + g.getEdgeData(e);
                        auto &distv = g.getData(dst);

                        // CAS values
                        auto currDistv = distv+0;
                        if(alt < currDistv) {
                            bool exchanged = distv.compare_exchange_strong(currDistv, alt);
                            
                            if(exchanged) {
                                // prevList[g.getId(dst)] = g.getId(src.get().first);
                                toPush.push_back({dst, distv});
                            }
                        }

                    }
                    queue.push(toPush.begin(), toPush.end());
                }
            }
        ));
    }
    
    for(auto &t : workers)
        t.join();

    PrintTraversal(g, prevList, startNodeID, endNodeID);
    cout << "Shortest distance path in: " << g.getData(g.getNode(endNodeID)) << endl;

    delete[] prevList;
}