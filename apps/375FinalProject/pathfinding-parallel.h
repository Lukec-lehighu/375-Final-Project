#include "common.h"

void RunDjikstraParallel(Graph &g, uint32_t startNodeID=0, uint32_t endNodeID=2) {
  smq_default queue;
  atomic<int64_t>* prevList = new atomic<int64_t>[g.size()]; //used to trace the fastest calculated route

}