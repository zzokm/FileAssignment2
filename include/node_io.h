#ifndef NODE_IO_H
#define NODE_IO_H

#include "btree_types.h"
#include <string>

namespace btree {

bool readNode(const std::string& filename, int nodeIndex, Node& outNode);
bool writeNode(const std::string& filename, int nodeIndex, const Node& node);
int getTotalNodeCount(const std::string& filename);
bool hasFreeNode(const std::string& filename);
int countFreeNodes(const std::string& filename);
int allocateFreeNode(const std::string& filename);
bool releaseNodeToFreeList(const std::string& filename, int nodeIndex);
bool validateFreeList(const std::string& filename);

}

#endif
