#ifndef DELETE_RECORD_H
#define DELETE_RECORD_H

#include "btree_types.h"
#include <string>

namespace btree {

constexpr int MIN_KEYS = (ORDER + 1) / 2;

bool removePairByKey(Node& node, int key);
bool tryBorrowFromSibling(const std::string& filename,
                          const PathStack& path,
                          int nodePos);
bool mergeWithSibling(const std::string& filename,
                      const PathStack& path,
                      int nodePos);
bool handleUnderflow(const std::string& filename,
                     const PathStack& path,
                     int nodePos);
bool collapseRootIfNeeded(const std::string& filename);

}

#endif
