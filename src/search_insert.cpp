#include "btree.h"
#include "insert_overflow.h"
#include "node_io.h"
#include "search_insert.h"

#include <string>

namespace btree {

int countPairs(const Node& node) {
    int count = 0;
    for (int i = 0; i < ORDER; ++i) {
        if (node.keyAt(i) == EMPTY_VALUE) {
            break;
        }
        ++count;
    }
    return count;
}

int getMaxKey(const Node& node) {
    int n = countPairs(node);
    if (n == 0) {
        return EMPTY_VALUE;
    }
    return node.keyAt(n - 1);
}

bool containsKey(const Node& node, int key) {
    int n = countPairs(node);
    for (int i = 0; i < n; ++i) {
        if (node.keyAt(i) == key) {
            return true;
        }
    }
    return false;
}

int findChildPosition(const Node& parentNode, int childIndex) {
    int n = countPairs(parentNode);
    for (int i = 0; i < n; ++i) {
        if (parentNode.refAt(i) == childIndex) {
            return i;
        }
    }
    return -1;
}

bool insertPairSorted(Node& node, int key, int ref) {
    int n = countPairs(node);
    if (n >= ORDER) {
        return false;
    }

    int pos = 0;
    while (pos < n && node.keyAt(pos) < key) {
        ++pos;
    }

    for (int i = n; i > pos; --i) {
        node.keyAt(i) = node.keyAt(i - 1);
        node.refAt(i) = node.refAt(i - 1);
    }

    node.keyAt(pos) = key;
    node.refAt(pos) = ref;
    return true;
}

bool findLeafPath(const std::string& filename, int key, PathStack& outPath) {
    outPath.clear();
    int currIdx = ROOT_INDEX;

    while (true) {
        Node currNode;
        if (!readNode(filename, currIdx, currNode) ||
            currNode.status() == STATUS_EMPTY) {
            return false;
        }

        if (!outPath.push(currIdx)) {
            return false;
        }

        if (currNode.status() == STATUS_LEAF) {
            return true;
        }

        if (currNode.status() != STATUS_INTERNAL) {
            return false;
        }

        int n = countPairs(currNode);
        if (n == 0) {
            return false;
        }

        // Default to the rightmost child when key is larger than all separators.
        int nextIdx = currNode.refAt(n - 1);
        for (int i = 0; i < n; ++i) {
            if (currNode.keyAt(i) >= key) {
                nextIdx = currNode.refAt(i);
                break;
            }
        }
        currIdx = nextIdx;
    }
}

void propagateMaxKeyUpdate(const std::string& filename,
                           const PathStack& path,
                           int startPos,
                           int oldMax,
                           int newMax) {
    if (oldMax == newMax || startPos < 0 || startPos + 1 >= path.length) {
        return;
    }

    int currNewMax = newMax;
    for (int pos = startPos; pos >= 0; --pos) {
        int parentIdx = path.nodeIndices[pos];
        int childIdx = path.nodeIndices[pos + 1];

        Node parent;
        if (!readNode(filename, parentIdx, parent)) {
            break;
        }

        int slot = findChildPosition(parent, childIdx);
        if (slot == -1) {
            break;
        }

        int parentOldMax = getMaxKey(parent);
        parent.keyAt(slot) = currNewMax;

        if (!writeNode(filename, parentIdx, parent)) {
            break;
        }

        int parentNewMax = getMaxKey(parent);
        if (parentNewMax == parentOldMax) {
            break;
        }
        currNewMax = parentNewMax;
    }
}

}  // namespace btree

int SearchARecord(std::string filename, int RecordID) {
    int currIdx = btree::ROOT_INDEX;
    btree::Node currNode;

    if (!btree::readNode(filename, currIdx, currNode) ||
        currNode.status() == btree::STATUS_EMPTY) {
        return -1;
    }

    int depth = 0;
    while (currNode.status() == btree::STATUS_INTERNAL) {
        if (++depth > btree::MAX_TREE_HEIGHT) {
            return -1;
        }

        int n = btree::countPairs(currNode);
        int nextIdx = -1;
        for (int i = 0; i < n; ++i) {
            if (currNode.keyAt(i) >= RecordID) {
                nextIdx = currNode.refAt(i);
                break;
            }
        }

        if (nextIdx == -1) {
            return -1;
        }

        currIdx = nextIdx;
        if (!btree::readNode(filename, currIdx, currNode)) {
            return -1;
        }
    }

    if (currNode.status() != btree::STATUS_LEAF) {
        return -1;
    }

    int n = btree::countPairs(currNode);
    for (int i = 0; i < n; ++i) {
        if (currNode.keyAt(i) == RecordID) {
            return currNode.refAt(i);
        }
    }

    return -1;
}

int InsertNewRecordAtIndex(std::string filename, int Key, int ByteOffset) {
    // Step 1: Empty tree check (Node 1 is empty).
    btree::Node root;
    if (!btree::readNode(filename, btree::ROOT_INDEX, root)) {
        return -1;
    }

    if (root.status() == btree::STATUS_EMPTY) {
        int idx = btree::allocateFreeNode(filename);
        if (idx == -1) {
            return -1;
        }

        btree::Node leaf;
        leaf.status() = btree::STATUS_LEAF;
        leaf.keyAt(0) = Key;
        leaf.refAt(0) = ByteOffset;
        if (!btree::writeNode(filename, idx, leaf)) {
            return -1;
        }
        return idx;
    }

    // Step 2: Traverse to target leaf and record the path.
    btree::PathStack path;
    if (!btree::findLeafPath(filename, Key, path)) {
        return -1;
    }

    int leafIdx = path.back();
    btree::Node leaf;
    if (!btree::readNode(filename, leafIdx, leaf)) {
        return -1;
    }

    // Step 3: Reject duplicate keys.
    if (btree::containsKey(leaf, Key)) {
        return -1;
    }

    // Step 4: Non-full leaf insert with upward max-key propagation.
    if (btree::countPairs(leaf) < btree::ORDER) {
        int oldMax = btree::getMaxKey(leaf);
        btree::insertPairSorted(leaf, Key, ByteOffset);
        if (!btree::writeNode(filename, leafIdx, leaf)) {
            return -1;
        }

        int newMax = btree::getMaxKey(leaf);
        if (newMax != oldMax && path.length > 1) {
            btree::propagateMaxKeyUpdate(filename, path, path.length - 2, oldMax, newMax);
        }
        return leafIdx;
    }

    // Step 5: Full leaf overflow — delegate to Member 3.
    return btree::handleLeafOverflow(filename, path, Key, ByteOffset);
}
