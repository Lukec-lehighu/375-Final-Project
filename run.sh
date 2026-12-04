export BUILD_DIR=build
export SRC_DIR=`pwd`
mkdir -p $BUILD_DIR
cmake -S $SRC_DIR -B $BUILD_DIR -DCMAKE_BUILD_TYPE=Release
make -C $BUILD_DIR/apps/375FinalProject -j
./$BUILD_DIR/apps/375FinalProject/pathfinding $SRC_DIR/experiment-graphs/GR\ Files/LiveJournal1.gr
./$BUILD_DIR/apps/375FinalProject/pathfinding $SRC_DIR/experiment-graphs/GR\ Files/CARoads.gr
./$BUILD_DIR/apps/375FinalProject/pathfinding $SRC_DIR/experiment-graphs/GR\ Files/Pokec.gr