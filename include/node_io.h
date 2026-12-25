#ifndef NODE_IO_H
#define NODE_IO_H

#include "btree_types.h"
#include <string>

namespace btree {

using namespace std;

bool readNode(const string& filename, int nodeIndex, Node& outNode);
bool writeNode(const string& filename, int nodeIndex, const Node& node);
int getTotalNodeCount(const string& filename);
bool hasFreeNode(const string& filename);
int countFreeNodes(const string& filename);
int allocateFreeNode(const string& filename);
bool releaseNodeToFreeList(const string& filename, int nodeIndex);
bool validateFreeList(const string& filename);

}

#endif
