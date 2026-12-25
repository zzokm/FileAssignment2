#include "btree.h"
#include "delete_record.h"
#include "node_io.h"
#include "search_insert.h"

using namespace std;

namespace btree {

void removePairAt(Node& node, int slot, int count) {
    for (int i = slot; i + 1 < count; ++i) {
        node.keyAt(i) = node.keyAt(i + 1);
        node.refAt(i) = node.refAt(i + 1);
    }
    node.keyAt(count - 1) = EMPTY_VALUE;
    node.refAt(count - 1) = EMPTY_VALUE;
}

bool writeParent(const string& filename, const PathStack& path, int nodePos, const Node& parent, int oldMax) {
    if (!writeNode(filename, path.nodeIndices[nodePos - 1], parent)) {
        return false;
    }

    propagateMaxKeyUpdate(filename, path, nodePos - 2, oldMax, getMaxKey(parent));
    return true;
}

bool removePairByKey(Node& node, int key) {
    const int count = countPairs(node);
    for (int slot = 0; slot < count; ++slot) {
        if (node.keyAt(slot) == key) {
            removePairAt(node, slot, count);
            return true;
        }
    }

    return false;
}

bool tryBorrowFromSibling(const string& filename, const PathStack& path, int nodePos) {
    if (nodePos <= 0 || nodePos >= path.length) {
        return false;
    }

    const int parentIdx = path.nodeIndices[nodePos - 1];
    const int currentIdx = path.nodeIndices[nodePos];
    Node parent;
    Node current;

    if (!readNode(filename, parentIdx, parent) || !readNode(filename, currentIdx, current)) {
        return false;
    }

    const int slot = findChildPosition(parent, currentIdx);
    const int parentCount = countPairs(parent);
    if (slot < 0) {
        return false;
    }

    for (int siblingSlot : {slot - 1, slot + 1}) {
        if (siblingSlot < 0 || siblingSlot >= parentCount) {
            continue;
        }

        const int siblingIdx = parent.refAt(siblingSlot);
        Node sibling;
        if (!readNode(filename, siblingIdx, sibling) || sibling.status() != current.status()) {
            return false;
        }

        const int siblingCount = countPairs(sibling);
        if (siblingCount <= MIN_KEYS) {
            continue;
        }

        const int borrowed = siblingSlot < slot ? siblingCount - 1 : 0;
        if (!insertPairSorted(current, sibling.keyAt(borrowed), sibling.refAt(borrowed))) {
            return false;
        }

        removePairAt(sibling, borrowed, siblingCount);

        const int oldMax = getMaxKey(parent);
        parent.keyAt(siblingSlot) = getMaxKey(sibling);
        parent.keyAt(slot) = getMaxKey(current);
        if (!writeNode(filename, siblingIdx, sibling) || !writeNode(filename, currentIdx, current)) {
            return false;
        }

        return writeParent(filename, path, nodePos, parent, oldMax);
    }

    return false;
}

bool mergeWithSibling(const string& filename, const PathStack& path, int nodePos) {
    if (nodePos <= 0 || nodePos >= path.length) {
        return false;
    }

    Node parent;
    if (!readNode(filename, path.nodeIndices[nodePos - 1], parent)) {
        return false;
    }

    const int slot = findChildPosition(parent, path.nodeIndices[nodePos]);
    const int parentCount = countPairs(parent);
    if (slot < 0 || parentCount < 2) {
        return false;
    }

    const int leftSlot = slot > 0 ? slot - 1 : slot;
    const int rightSlot = leftSlot + 1;
    const int leftIdx = parent.refAt(leftSlot);
    const int rightIdx = parent.refAt(rightSlot);
    Node left;
    Node right;
    if (!readNode(filename, leftIdx, left) || !readNode(filename, rightIdx, right)) {
        return false;
    }

    const int rightCount = countPairs(right);
    if (left.status() != right.status() || countPairs(left) + rightCount > ORDER) {
        return false;
    }

    for (int i = 0; i < rightCount; ++i) {
        insertPairSorted(left, right.keyAt(i), right.refAt(i));
    }

    const int oldMax = getMaxKey(parent);
    removePairAt(parent, rightSlot, parentCount);
    parent.keyAt(leftSlot) = getMaxKey(left);
    if (!writeNode(filename, leftIdx, left) || !writeParent(filename, path, nodePos, parent, oldMax)) {
        return false;
    }

    return releaseNodeToFreeList(filename, rightIdx);
}

bool collapseRootIfNeeded(const string& filename) {
    Node root;
    if (!readNode(filename, ROOT_INDEX, root)) {
        return false;
    }

    if (root.status() != STATUS_INTERNAL || countPairs(root) != 1) {
        return true;
    }

    const int childIdx = root.refAt(0);
    Node child;
    if (childIdx <= ROOT_INDEX || !readNode(filename, childIdx, child)) {
        return false;
    }

    return writeNode(filename, ROOT_INDEX, child) && releaseNodeToFreeList(filename, childIdx);
}

bool handleUnderflow(const string& filename, const PathStack& path, int nodePos) {
    if (nodePos == 0) {
        return collapseRootIfNeeded(filename);
    }

    if (tryBorrowFromSibling(filename, path, nodePos)) {
        return true;
    }

    if (!mergeWithSibling(filename, path, nodePos)) {
        return false;
    }

    Node parent;
    const int parentPos = nodePos - 1;
    if (!readNode(filename, path.nodeIndices[parentPos], parent)) {
        return false;
    }

    if (countPairs(parent) < MIN_KEYS) {
        return handleUnderflow(filename, path, parentPos);
    }

    return true;
}

}

int DeleteRecordFromIndex(string filename, int key) {
    using namespace btree;
    PathStack path;
    Node leaf;
    if (!findLeafPath(filename, key, path)) {
        return -1;
    }

    const int leafIdx = path.back();
    if (!readNode(filename, leafIdx, leaf)) {
        return -1;
    }

    const int oldMax = getMaxKey(leaf);
    if (!removePairByKey(leaf, key)) {
        return -1;
    }

    const int count = countPairs(leaf);
    if (leafIdx == ROOT_INDEX && count == 0) {
        return releaseNodeToFreeList(filename, ROOT_INDEX) ? 0 : -1;
    }

    if (!writeNode(filename, leafIdx, leaf)) {
        return -1;
    }

    if (path.length > 1 && count < MIN_KEYS) {
        return handleUnderflow(filename, path, path.length - 1) ? 0 : -1;
    }

    propagateMaxKeyUpdate(filename, path, path.length - 2, oldMax, getMaxKey(leaf));
    return 0;
}
