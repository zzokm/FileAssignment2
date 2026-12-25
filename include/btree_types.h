#ifndef BTREE_TYPES_H
#define BTREE_TYPES_H

#include <array>
#include <cstdint>

namespace btree {

using namespace std;

constexpr int ORDER = 5;
constexpr int NODE_INTS = 1 + 2 * ORDER;
constexpr int FREE_LIST_HEAD = 0;
constexpr int ROOT_INDEX = 1;

constexpr int STATUS_EMPTY = -1;
constexpr int STATUS_LEAF = 0;
constexpr int STATUS_INTERNAL = 1;
constexpr int EMPTY_VALUE = -1;

constexpr int MAX_TREE_HEIGHT = 32;

struct Node {
    array<int32_t, NODE_INTS> values;

    Node() {
        values.fill(EMPTY_VALUE);
    }

    void clear() {
        values.fill(EMPTY_VALUE);
    }

    int32_t& status() { return values[0]; }
    int32_t status() const { return values[0]; }

    int32_t& nextFree() { return values[1]; }
    int32_t nextFree() const { return values[1]; }

    int32_t& keyAt(int pairIdx) { return values[1 + 2 * pairIdx]; }
    int32_t keyAt(int pairIdx) const { return values[1 + 2 * pairIdx]; }

    int32_t& refAt(int pairIdx) { return values[2 + 2 * pairIdx]; }
    int32_t refAt(int pairIdx) const { return values[2 + 2 * pairIdx]; }
};

struct Entry {
    int32_t key = EMPTY_VALUE;
    int32_t ref = EMPTY_VALUE;
};

struct PathStack {
    array<int, MAX_TREE_HEIGHT> nodeIndices{};
    int length = 0;

    void clear() { length = 0; }
    bool empty() const { return length == 0; }
    int back() const { return length > 0 ? nodeIndices[length - 1] : EMPTY_VALUE; }
    bool push(int nodeIdx) {
        if (length >= MAX_TREE_HEIGHT) {
            return false;
        }
        nodeIndices[length++] = nodeIdx;
        return true;
    }
};

}

#endif
