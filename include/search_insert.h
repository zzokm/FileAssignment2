#ifndef SEARCH_INSERT_H
#define SEARCH_INSERT_H

#include "btree_types.h"
#include <string>

namespace btree {

using namespace std;

int countPairs(const Node& node);
int getMaxKey(const Node& node);
bool containsKey(const Node& node, int key);
int findChildPosition(const Node& parentNode, int childIndex);
bool insertPairSorted(Node& node, int key, int ref);
bool findLeafPath(const string& filename, int key, PathStack& outPath);
void propagateMaxKeyUpdate(const string& filename,
                           const PathStack& path,
                           int startPos,
                           int oldMax,
                           int newMax);

}

#endif
