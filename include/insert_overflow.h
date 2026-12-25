#ifndef INSERT_OVERFLOW_H
#define INSERT_OVERFLOW_H

#include "btree_types.h"
#include <string>

namespace btree {

using namespace std;

int tryRedistributeOnInsert(const string& filename, const PathStack& path,
                            int leafPos, int key, int byteOffset);

bool splitRootNode(const string& filename, const Node& oldRoot,
                   const Entry& incoming, int newStatus,
                   int& outLeftIdx, int& outRightIdx);

bool insertIntoParentAndSplitIfNeeded(const string& filename, const PathStack& path, int parentPos,
                                     int updatedChildIdx, int updatedChildMax,
                                     int newChildIdx, int newChildMax);

int handleLeafOverflow(const string& filename, const PathStack& path,
                       int key, int byteOffset);

}

#endif