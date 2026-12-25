#include "btree.h"
#include "node_io.h"

#include <fstream>
#include <iomanip>
#include <iostream>

using namespace std;

void CreateIndexFileFile(string filename, int numberOfRecords) {
    if (numberOfRecords <= 0) {
        return;
    }

    // trunc: creating an index always starts from an empty file.
    ofstream file(filename, ios::binary | ios::trunc);
    if (!file) {
        cerr << "Error: cannot create file " << filename << '\n';
        return;
    }

    for (int i = 0; i < numberOfRecords; ++i) {
        btree::Node node;  // all 11 integers start as -1
        node.status() = btree::STATUS_EMPTY;
        // Each empty node points to the next one; the last one keeps -1.
        node.nextFree() = (i + 1 < numberOfRecords) ? (i + 1) : btree::EMPTY_VALUE;
        file.write(reinterpret_cast<const char*>(node.values.data()),
                   sizeof(btree::Node));
    }

    file.close();
    if (!file) {
        cerr << "Error: could not write all nodes to " << filename << '\n';
    }
}

void DisplayIndexFileContent(string filename) {
    int total = btree::getTotalNodeCount(filename);
    if (total <= 0) {
        cerr << "Error: index file " << filename << " is missing or empty\n";
        return;
    }

    for (int i = 0; i < total; ++i) {
        btree::Node node;
        if (!btree::readNode(filename, i, node)) {
            cerr << "Error: cannot read node " << i << '\n';
            return;
        }
        for (int value : node.values) {
            cout << setw(5) << value << ' ';
        }
        cout << '\n';
    }
}
