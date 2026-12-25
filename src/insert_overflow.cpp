#include "insert_overflow.h"
#include "node_io.h"
#include "search_insert.h"

#include <algorithm>
#include <array>

namespace btree {

namespace {

constexpr int SPLIT_LEFT_COUNT = (ORDER + 1) / 2;
constexpr int SPLIT_RIGHT_COUNT = ORDER + 1 - SPLIT_LEFT_COUNT;

// Combine the ORDER entries of a full node with one incoming entry, sorted ascending by key.
std::array<Entry, ORDER + 1> buildSortedSix(const Node& fullNode, const Entry& incoming) {
    std::array<Entry, ORDER + 1> six{};
    for (int i = 0; i < ORDER; ++i) {
        six[i] = Entry{fullNode.keyAt(i), fullNode.refAt(i)};
    }
    six[ORDER] = incoming;
    std::sort(six.begin(), six.end(), [](const Entry& a, const Entry& b) {
        return a.key < b.key;
    });
    return six;
}

void fillNodeFromEntries(Node& out, int status, const Entry* entries, int count) {
    out.clear();
    out.status() = status;
    for (int i = 0; i < count && i < ORDER; ++i) {
        out.keyAt(i) = entries[i].key;
        out.refAt(i) = entries[i].ref;
    }
}

// Re-anchor parent separators after leaf redistribution and propagate if parent's max changed.
bool updateParentAfterRedistribute(const std::string& filename,const PathStack& path, int leafPos,Node& parent,int parentIdx,int leftSlot,const Node& leftNode,int rightSlot,const Node& rightNode) {
    int parentOldMax = getMaxKey(parent);
    parent.keyAt(leftSlot) = getMaxKey(leftNode);
    parent.keyAt(rightSlot) = getMaxKey(rightNode);
    if (!writeNode(filename, parentIdx, parent)) {
        return false;
    }

    int parentNewMax = getMaxKey(parent);
    if (parentNewMax != parentOldMax && leafPos - 1 > 0) {
        propagateMaxKeyUpdate(filename, path, leafPos - 2, parentOldMax, parentNewMax);
    }
    return true;
}

}  // namespace

int tryRedistributeOnInsert(const std::string& filename,const PathStack& path,int leafPos,int key,int byteOffset) {
    if (leafPos <= 0 || leafPos >= path.length) {
        return -1;
    }

    int parentIdx = path.nodeIndices[leafPos - 1];
    int leafIdx = path.nodeIndices[leafPos];

    Node parent;
    Node leaf;
    if (!readNode(filename, parentIdx, parent) || !readNode(filename, leafIdx, leaf)) {
        return -1;
    }

    if (countPairs(leaf) != ORDER) {
        return -1;
    }

    int childPos = findChildPosition(parent, leafIdx);
    if (childPos == -1) {
        return -1;
    }

    int parentPairs = countPairs(parent);

    // Check left sibling first: shift smallest of the 6 entries into leftSib.
    if (childPos > 0) {
        int leftIdx = parent.refAt(childPos - 1);
        Node leftSib;
        if (readNode(filename, leftIdx, leftSib) && countPairs(leftSib) < ORDER) {
            auto six = buildSortedSix(leaf, Entry{key, byteOffset});
            insertPairSorted(leftSib, six[0].key, six[0].ref);
            fillNodeFromEntries(leaf, STATUS_LEAF, six.data() + 1, ORDER);

            if (!writeNode(filename, leftIdx, leftSib) || !writeNode(filename, leafIdx, leaf)) {
                return -1;
            }

            if (!updateParentAfterRedistribute(
                    filename, path, leafPos, parent, parentIdx, childPos - 1, leftSib, childPos, leaf)) {
                return -1;
            }
            return containsKey(leftSib, key) ? leftIdx : leafIdx;
        }
    }

    // Check right sibling next: shift largest of the 6 entries into rightSib.
    if (childPos + 1 < parentPairs) {
        int rightIdx = parent.refAt(childPos + 1);
        Node rightSib;
        if (readNode(filename, rightIdx, rightSib) && countPairs(rightSib) < ORDER) {
            auto six = buildSortedSix(leaf, Entry{key, byteOffset});
            insertPairSorted(rightSib, six[ORDER].key, six[ORDER].ref);
            fillNodeFromEntries(leaf, STATUS_LEAF, six.data(), ORDER);

            if (!writeNode(filename, leafIdx, leaf) || !writeNode(filename, rightIdx, rightSib)) {
                return -1;
            }

            if (!updateParentAfterRedistribute(
                    filename, path, leafPos, parent, parentIdx, childPos, leaf, childPos + 1, rightSib)) {
                return -1;
            }
            return containsKey(rightSib, key) ? rightIdx : leafIdx;
        }
    }

    return -1;
}

bool splitRootNode(const std::string& filename,const Node& oldRoot,const Entry& incoming,int newStatus,int& outLeftIdx,int& outRightIdx) {
    // Pre-check before mutating the free list or any node on disk.
    if (countFreeNodes(filename) < 2) {
        return false;
    }

    auto six = buildSortedSix(oldRoot, incoming);

    outLeftIdx = allocateFreeNode(filename);
    if (outLeftIdx == -1) {
        return false;
    }
    outRightIdx = allocateFreeNode(filename);
    if (outRightIdx == -1) {
        return false;
    }

    Node leftNode;
    fillNodeFromEntries(leftNode, newStatus, six.data(), SPLIT_LEFT_COUNT);
    if (!writeNode(filename, outLeftIdx, leftNode)) {
        return false;
    }

    Node rightNode;
    fillNodeFromEntries(rightNode, newStatus, six.data() + SPLIT_LEFT_COUNT, SPLIT_RIGHT_COUNT);
    if (!writeNode(filename, outRightIdx, rightNode)) {
        return false;
    }

    Node newRoot;
    const Entry rootEntries[2] = {
        Entry{six[SPLIT_LEFT_COUNT - 1].key, outLeftIdx},
        Entry{six[ORDER].key, outRightIdx}
    };
    fillNodeFromEntries(newRoot, STATUS_INTERNAL, rootEntries, 2);
    return writeNode(filename, ROOT_INDEX, newRoot);
}

bool insertIntoParentAndSplitIfNeeded(const std::string& filename,const PathStack& path,int parentPos,int updatedChildIdx,int updatedChildMax,int newChildIdx,int newChildMax) {
    if (parentPos < 0 || parentPos >= path.length) {
        return false;
    }

    int parentIdx = path.nodeIndices[parentPos];
    Node parent;
    if (!readNode(filename, parentIdx, parent)) {
        return false;
    }

    int slot = findChildPosition(parent, updatedChildIdx);
    if (slot == -1) {
        return false;
    }

    int parentOldMax = getMaxKey(parent);
    parent.keyAt(slot) = updatedChildMax;

    // Case 1: Parent has room for the new child separator.
    if (countPairs(parent) < ORDER) {
        insertPairSorted(parent, newChildMax, newChildIdx);
        if (!writeNode(filename, parentIdx, parent)) {
            return false;
        }
        int parentNewMax = getMaxKey(parent);
        if (parentNewMax != parentOldMax && parentPos > 0) {
            propagateMaxKeyUpdate(filename, path, parentPos - 1, parentOldMax, parentNewMax);
        }
        return true;
    }

    // Case 2a: Parent is the root (Node 1) and must split into two new children.
    if (parentIdx == ROOT_INDEX || parentPos == 0) {
        int leftIdx = EMPTY_VALUE;
        int rightIdx = EMPTY_VALUE;
        return splitRootNode(filename,
                             parent,
                             Entry{newChildMax, newChildIdx},
                             STATUS_INTERNAL,
                             leftIdx,
                             rightIdx);
    }

    // Case 2b: Parent is a non-root internal node; split it and cascade upward.
    auto six = buildSortedSix(parent, Entry{newChildMax, newChildIdx});

    int newParentIdx = allocateFreeNode(filename);
    if (newParentIdx == -1) {
        return false;
    }

    fillNodeFromEntries(parent, STATUS_INTERNAL, six.data(), SPLIT_LEFT_COUNT);
    if (!writeNode(filename, parentIdx, parent)) {
        return false;
    }

    Node rightParent;
    fillNodeFromEntries(rightParent, STATUS_INTERNAL, six.data() + SPLIT_LEFT_COUNT, SPLIT_RIGHT_COUNT);
    if (!writeNode(filename, newParentIdx, rightParent)) {
        return false;
    }

    return insertIntoParentAndSplitIfNeeded(filename,path,parentPos - 1,parentIdx,six[SPLIT_LEFT_COUNT - 1].key,newParentIdx,six[ORDER].key);
}

int handleLeafOverflow(const std::string& filename,const PathStack& path,int key,int byteOffset) {
    if (path.empty()) {
        return -1;
    }

    int redistIdx = tryRedistributeOnInsert(filename, path, path.length - 1, key, byteOffset);
    if (redistIdx != -1) {
        return redistIdx;
    }

    // Pre-check total free nodes needed along the full ancestor chain before mutating disk.
    int fullCount = 0;
    bool rootWillSplit = false;
    for (int pos = path.length - 1; pos >= 0; --pos) {
        Node node;
        if (!readNode(filename, path.nodeIndices[pos], node)) {
            return -1;
        }
        if (countPairs(node) < ORDER) {
            break;
        }
        ++fullCount;
        if (pos == 0) {
            rootWillSplit = true;
        }
    }

    if (fullCount == 0) {
        return -1;
    }

    int needed = rootWillSplit ? (fullCount + 1) : fullCount;
    if (countFreeNodes(filename) < needed) {
        return -1;
    }

    int leafIdx = path.back();
    Node leaf;
    if (!readNode(filename, leafIdx, leaf)) {
        return -1;
    }

    if (leafIdx == ROOT_INDEX) {
        int leftIdx = EMPTY_VALUE;
        int rightIdx = EMPTY_VALUE;
        if (!splitRootNode(filename, leaf, Entry{key, byteOffset}, STATUS_LEAF, leftIdx, rightIdx)) {
            return -1;
        }
        Node leftNode;
        if (!readNode(filename, leftIdx, leftNode)) {
            return -1;
        }
        return (key <= getMaxKey(leftNode)) ? leftIdx : rightIdx;
    }

    auto six = buildSortedSix(leaf, Entry{key, byteOffset});

    int newLeafIdx = allocateFreeNode(filename);
    if (newLeafIdx == -1) {
        return -1;
    }

    fillNodeFromEntries(leaf, STATUS_LEAF, six.data(), SPLIT_LEFT_COUNT);
    if (!writeNode(filename, leafIdx, leaf)) {
        return -1;
    }

    Node rightLeaf;
    fillNodeFromEntries(rightLeaf, STATUS_LEAF, six.data() + SPLIT_LEFT_COUNT, SPLIT_RIGHT_COUNT);
    if (!writeNode(filename, newLeafIdx, rightLeaf)) {
        return -1;
    }

    if (!insertIntoParentAndSplitIfNeeded(filename,path,path.length - 2,leafIdx,six[SPLIT_LEFT_COUNT - 1].key,newLeafIdx,six[ORDER].key)) {
        return -1;
    }

    return (key <= six[SPLIT_LEFT_COUNT - 1].key) ? leafIdx : newLeafIdx;
}

} 
