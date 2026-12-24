#ifndef INSERT_OVERFLOW_H
#define INSERT_OVERFLOW_H

#include "btree_types.h"
#include <string>

namespace btree {

int tryRedistributeOnInsert(const std::string& filename,
                            const PathStack& path,
                            int leafPos,
                            int key,
                            int byteOffset);

bool splitRootNode(const std::string& filename,
                   const Node& oldRoot,
                   const Entry& incoming,
                   int newStatus,
                   int& outLeftIdx,
                   int& outRightIdx);

bool insertIntoParentAndSplitIfNeeded(const std::string& filename,
                                      const PathStack& path,
                                      int parentPos,
                                      int updatedChildIdx,
                                      int updatedChildMax,
                                      int newChildIdx,
                                      int newChildMax);

int handleLeafOverflow(const std::string& filename,
                       const PathStack& path,
                       int key,
                       int byteOffset);

}

#endif
