#include "node_io.h"

#include <fstream>
#include <vector>

using namespace std;

namespace btree {

// Every node has the same size (44 bytes), so node i starts at byte i * 44.
static streamoff nodeOffset(int nodeIndex) {
    return static_cast<streamoff>(nodeIndex) *
           static_cast<streamoff>(sizeof(Node));
}

bool readNode(const string& filename, int nodeIndex, Node& outNode) {
    if (nodeIndex < 0 || nodeIndex >= getTotalNodeCount(filename)) {
        return false;
    }

    ifstream file(filename, ios::binary);
    if (!file) {
        return false;
    }

    file.seekg(nodeOffset(nodeIndex), ios::beg);
    file.read(reinterpret_cast<char*>(outNode.values.data()), sizeof(Node));
    return static_cast<bool>(file);
}

bool writeNode(const string& filename, int nodeIndex, const Node& node) {
    if (nodeIndex < 0) {
        return false;
    }

    // in | out opens the existing file without erasing the other nodes.
    fstream file(filename, ios::binary | ios::in | ios::out);
    if (!file) {
        return false;
    }

    file.seekp(nodeOffset(nodeIndex), ios::beg);
    file.write(reinterpret_cast<const char*>(node.values.data()), sizeof(Node));
    file.flush();
    return static_cast<bool>(file);
}

int getTotalNodeCount(const string& filename) {
    // ios::ate opens the file at its end, so tellg() gives the file size.
    ifstream file(filename, ios::binary | ios::ate);
    if (!file) {
        return -1;
    }

    streamoff size = file.tellg();
    if (size < 0) {
        return -1;
    }
    return static_cast<int>(size / static_cast<streamoff>(sizeof(Node)));
}

bool hasFreeNode(const string& filename) {
    Node head;
    if (!readNode(filename, FREE_LIST_HEAD, head)) {
        return false;
    }
    return head.nextFree() != EMPTY_VALUE;
}

int countFreeNodes(const string& filename) {
    int total = getTotalNodeCount(filename);
    if (total <= 1) {
        return 0;
    }

    Node node;
    if (!readNode(filename, FREE_LIST_HEAD, node)) {
        return 0;
    }

    int count = 0;
    int curr = node.nextFree();
    while (curr != EMPTY_VALUE) {
        // A bad index, or more steps than nodes (a loop), means a broken list.
        if (curr <= 0 || curr >= total || count > total) {
            return 0;
        }
        if (!readNode(filename, curr, node)) {
            return 0;
        }
        ++count;
        curr = node.nextFree();
    }
    return count;
}

int allocateFreeNode(const string& filename) {
    Node head;
    if (!readNode(filename, FREE_LIST_HEAD, head) ||
        head.nextFree() == EMPTY_VALUE) {
        return -1;
    }

    int freeIdx = head.nextFree();
    Node allocated;
    if (!readNode(filename, freeIdx, allocated)) {
        return -1;
    }

    // Remove the first free node: the head now points to the one after it.
    head.nextFree() = allocated.nextFree();
    if (!writeNode(filename, FREE_LIST_HEAD, head)) {
        return -1;
    }
    return freeIdx;
}

bool releaseNodeToFreeList(const string& filename, int nodeIndex) {
    if (nodeIndex <= FREE_LIST_HEAD || nodeIndex >= getTotalNodeCount(filename)) {
        return false;
    }

    Node head;
    if (!readNode(filename, FREE_LIST_HEAD, head)) {
        return false;
    }

    // Put the node at the front: node -> old first free node, head -> node.
    Node emptyNode;
    emptyNode.status() = STATUS_EMPTY;
    emptyNode.nextFree() = head.nextFree();
    head.nextFree() = nodeIndex;

    return writeNode(filename, nodeIndex, emptyNode) &&
           writeNode(filename, FREE_LIST_HEAD, head);
}

bool validateFreeList(const string& filename) {
    int total = getTotalNodeCount(filename);
    if (total <= 0) {
        return false;
    }

    Node node;
    if (!readNode(filename, FREE_LIST_HEAD, node) ||
        node.status() != STATUS_EMPTY) {
        return false;
    }

    vector<bool> visited(total, false);
    int curr = node.nextFree();
    while (curr != EMPTY_VALUE) {
        if (curr < 1 || curr >= total || visited[curr]) {
            return false;
        }
        visited[curr] = true;

        if (!readNode(filename, curr, node) || node.status() != STATUS_EMPTY) {
            return false;
        }
        curr = node.nextFree();
    }
    return true;
}

}
