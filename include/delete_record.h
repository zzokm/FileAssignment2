#ifndef DELETE_RECORD_H
#define DELETE_RECORD_H

#include "btree_types.h"
#include <string>

namespace btree {

using namespace std;

constexpr int MIN_KEYS = (ORDER + 1) / 2;

bool removePairByKey(Node& node, int key);

bool tryBorrowFromSibling(const string& filename, const PathStack& path, int nodePos);

bool mergeWithSibling(const string& filename, const PathStack& path, int nodePos);

bool handleUnderflow(const string& filename, const PathStack& path, int nodePos);

bool collapseRootIfNeeded(const string& filename);

}

#endif
