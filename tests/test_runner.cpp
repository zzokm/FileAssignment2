#include "btree.h"
#include "node_io.h"

#include <array>
#include <chrono>
#include <filesystem>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

using namespace std;

using NodeValues = array<int32_t, btree::NODE_INTS>;
using Snapshot = array<NodeValues, 10>;

void require(bool condition, const string& message) {
    if (!condition) {
        throw runtime_error(message);
    }
}

void assertNodeEquals(const string& file, int index, const NodeValues& expected, const string& stage) {
    btree::Node node;
    require(btree::readNode(file, index, node), stage + ": cannot read node " + to_string(index));
    if (node.values != expected) {
        cerr << stage << ", node " << index << endl << "Expected:";
        for (int value : expected) {
            cerr << ' ' << value;
        }

        cerr << endl << "Actual:  ";
        for (int value : node.values) {
            cerr << ' ' << value;
        }

        cerr << endl;
        throw runtime_error("Node contents differ");
    }
}

struct PdfStage {
    const char* name;
    initializer_list<btree::Entry> inserts;
    Snapshot expected;
};

// The tables print 196 for key 30, although the insertion specifies 96.
const PdfStage pdfStages[] = {
    {"Page 1 creation", {}, {{
        { -1,   1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   2,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   3,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   4,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   5,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   6,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   7,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   8,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   9,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
    }}},
    {"Page 1 initial inserts", {{3, 12}, {7, 24}, {10, 48}, {24, 60}, {14, 72}}, {{
        { -1,   2,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        {  0,   3,  12,   7,  24,  10,  48,  14,  72,  24,  60},
        { -1,   3,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   4,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   5,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   6,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   7,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   8,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   9,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
    }}},
    {"Page 2 root split", {{19, 84}}, {{
        { -1,   4,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        {  1,  10,   2,  24,   3,  -1,  -1,  -1,  -1,  -1,  -1},
        {  0,   3,  12,   7,  24,  10,  48,  -1,  -1,  -1,  -1},
        {  0,  14,  72,  19,  84,  24,  60,  -1,  -1,  -1,  -1},
        { -1,   5,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   6,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   7,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   8,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   9,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
    }}},
    {"Page 3 initial inserts", {{30, 96}, {15, 108}, {1, 120}, {5, 132}}, {{
        { -1,   4,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        {  1,  10,   2,  30,   3,  -1,  -1,  -1,  -1,  -1,  -1},
        {  0,   1, 120,   3,  12,   5, 132,   7,  24,  10,  48},
        {  0,  14,  72,  15, 108,  19,  84,  24,  60,  30,  96},
        { -1,   5,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   6,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   7,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   8,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   9,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
    }}},
    {"Page 3 leaf split", {{2, 144}}, {{
        { -1,   5,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        {  1,   3,   2,  10,   4,  30,   3,  -1,  -1,  -1,  -1},
        {  0,   1, 120,   2, 144,   3,  12,  -1,  -1,  -1,  -1},
        {  0,  14,  72,  15, 108,  19,  84,  24,  60,  30,  96},
        {  0,   5, 132,   7,  24,  10,  48,  -1,  -1,  -1,  -1},
        { -1,   6,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   7,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   8,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   9,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
    }}},
    {"Page 4 inserts", {{8, 156}, {9, 168}}, {{
        { -1,   5,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        {  1,   3,   2,  10,   4,  30,   3,  -1,  -1,  -1,  -1},
        {  0,   1, 120,   2, 144,   3,  12,  -1,  -1,  -1,  -1},
        {  0,  14,  72,  15, 108,  19,  84,  24,  60,  30,  96},
        {  0,   5, 132,   7,  24,   8, 156,   9, 168,  10,  48},
        { -1,   6,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   7,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   8,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   9,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
    }}},
    {"Page 5 redistribution", {{6, 180}}, {{
        { -1,   5,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        {  1,   5,   2,  10,   4,  30,   3,  -1,  -1,  -1,  -1},
        {  0,   1, 120,   2, 144,   3,  12,   5, 132,  -1,  -1},
        {  0,  14,  72,  15, 108,  19,  84,  24,  60,  30,  96},
        {  0,   6, 180,   7,  24,   8, 156,   9, 168,  10,  48},
        { -1,   6,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   7,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   8,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   9,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
    }}},
    {"Page 5 insert", {{4, 192}}, {{
        { -1,   5,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        {  1,   5,   2,  10,   4,  30,   3,  -1,  -1,  -1,  -1},
        {  0,   1, 120,   2, 144,   3,  12,   4, 192,   5, 132},
        {  0,  14,  72,  15, 108,  19,  84,  24,  60,  30,  96},
        {  0,   6, 180,   7,  24,   8, 156,   9, 168,  10,  48},
        { -1,   6,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   7,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   8,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   9,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
    }}},
    {"Page 6 leaf split", {{11, 204}}, {{
        { -1,   6,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        {  1,   5,   2,  10,   4,  15,   3,  30,   5,  -1,  -1},
        {  0,   1, 120,   2, 144,   3,  12,   4, 192,   5, 132},
        {  0,  11, 204,  14,  72,  15, 108,  -1,  -1,  -1,  -1},
        {  0,   6, 180,   7,  24,   8, 156,   9, 168,  10,  48},
        {  0,  19,  84,  24,  60,  30,  96,  -1,  -1,  -1,  -1},
        { -1,   7,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   8,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   9,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
    }}},
    {"Page 7 inserts", {{12, 216}, {13, 228}, {17, 240}, {18, 252}}, {{
        { -1,   6,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        {  1,   5,   2,  10,   4,  15,   3,  30,   5,  -1,  -1},
        {  0,   1, 120,   2, 144,   3,  12,   4, 192,   5, 132},
        {  0,  11, 204,  12, 216,  13, 228,  14,  72,  15, 108},
        {  0,   6, 180,   7,  24,   8, 156,   9, 168,  10,  48},
        {  0,  17, 240,  18, 252,  19,  84,  24,  60,  30,  96},
        { -1,   7,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   8,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   9,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
    }}},
    {"Page 8 leaf split", {{16, 264}}, {{
        { -1,   7,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        {  1,   5,   2,  10,   4,  15,   3,  18,   5,  30,   6},
        {  0,   1, 120,   2, 144,   3,  12,   4, 192,   5, 132},
        {  0,  11, 204,  12, 216,  13, 228,  14,  72,  15, 108},
        {  0,   6, 180,   7,  24,   8, 156,   9, 168,  10,  48},
        {  0,  16, 264,  17, 240,  18, 252,  -1,  -1,  -1,  -1},
        {  0,  19,  84,  24,  60,  30,  96,  -1,  -1,  -1,  -1},
        { -1,   8,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,   9,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        { -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
    }}},
    {"Page 9 cascading split", {{0, 276}}, {{
        { -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1,  -1},
        {  1,  10,   8,  30,   9,  -1,  -1,  -1,  -1,  -1,  -1},
        {  0,   0, 276,   1, 120,   2, 144,  -1,  -1,  -1,  -1},
        {  0,  11, 204,  12, 216,  13, 228,  14,  72,  15, 108},
        {  0,   6, 180,   7,  24,   8, 156,   9, 168,  10,  48},
        {  0,  16, 264,  17, 240,  18, 252,  -1,  -1,  -1,  -1},
        {  0,  19,  84,  24,  60,  30,  96,  -1,  -1,  -1,  -1},
        {  0,   3,  12,   4, 192,   5, 132,  -1,  -1,  -1,  -1},
        {  1,   2,   2,   5,   7,  10,   4,  -1,  -1,  -1,  -1},
        {  1,  15,   3,  18,   5,  30,   6,  -1,  -1,  -1,  -1},
    }}},
};

void insert(const string& file, int key, int offset) {
    const int index = InsertNewRecordAtIndex(file, key, offset);
    btree::Node node;
    require(index > 0 && btree::readNode(file, index, node) && node.status() == btree::STATUS_LEAF,
            "Insert failed for key " + to_string(key));
    for (int slot = 0; slot < btree::ORDER; ++slot) {
        if (node.keyAt(slot) == key && node.refAt(slot) == offset) {
            return;
        }
    }
    throw runtime_error("Insert returned the wrong node for key " + to_string(key));
}

void erase(const string& file, int key) {
    require(DeleteRecordFromIndex(file, key) == 0, "Delete failed for key " + to_string(key));
    require(SearchARecord(file, key) == -1, "Deleted key remains searchable");
    require(btree::validateFreeList(file), "Invalid free list after deletion");
}

void testPdfSequence(const string& file) {
    CreateIndexFileFile(file, 10);
    require(btree::getTotalNodeCount(file) == 10, "Expected ten nodes");
    for (const PdfStage& stage : pdfStages) {
        for (const auto& entry : stage.inserts) {
            insert(file, entry.key, entry.ref);
        }

        for (int index = 0; index < 10; ++index) {
            assertNodeEquals(file, index, stage.expected[index], stage.name);
        }

        require(btree::validateFreeList(file), stage.name);
    }

    const Snapshot& finalSnapshot = (end(pdfStages) - 1)->expected;
    require(InsertNewRecordAtIndex(file, 3, 999) == -1, "Duplicate insert");
    for (int index = 0; index < 10; ++index) {
        assertNodeEquals(file, index, finalSnapshot[index], "Rejected inserts");
    }

    for (const PdfStage& stage : pdfStages) {
        for (const auto& entry : stage.inserts) {
            require(SearchARecord(file, entry.key) == entry.ref, "Incorrect PDF search result");
        }
    }

    for (int key : {-5, 20, 999}) {
        require(SearchARecord(file, key) == -1, "Missing key was found");
    }

    insert(file, 31, 288);
    erase(file, 31);
    assertNodeEquals(file, 9, finalSnapshot[9], "Update internal maximum");
    assertNodeEquals(file, 1, finalSnapshot[1], "Update root maximum");

    erase(file, 0);
    assertNodeEquals(file, 1, {1, 5, 2, 10, 4, 15, 3, 18, 5, 30, 6}, "Cascading merge");
    require(btree::countFreeNodes(file) == 3, "Cascading merge should free three nodes");
    for (const PdfStage& stage : pdfStages) {
        for (const auto& entry : stage.inserts) {
            if (entry.key != 0) {
                require(SearchARecord(file, entry.key) == entry.ref, "Surviving key after cascade");
                erase(file, entry.key);
            }
        }
    }

    require(btree::countFreeNodes(file) == 9, "Empty tree should recycle every data node");
    require(InsertNewRecordAtIndex(file, 42, 420) == 1, "Empty root should be reused first");
    require(SearchARecord(file, 42) == 420, "Search after refilling empty root");
}

void testFullFile(const string& file) {
    CreateIndexFileFile(file, 2);
    for (int key = 1; key <= 5; ++key) {
        insert(file, key, 10 * key);
    }

    require(InsertNewRecordAtIndex(file, 6, 60) == -1, "Insert requiring a split in a full file");
    assertNodeEquals(file, 0, {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, "Full file head");
    assertNodeEquals(file, 1, {0, 1, 10, 2, 20, 3, 30, 4, 40, 5, 50}, "Full file root");
}

void testRightBorrowAndMerge(const string& file) {
    CreateIndexFileFile(file, 4);
    for (int key = 1; key <= 7; ++key) {
        insert(file, key, 10 * key);
    }

    require(DeleteRecordFromIndex(file, 100) == -1, "Deleting a missing key should fail");
    erase(file, 3);
    assertNodeEquals(file, 1, {1, 4, 2, 7, 3, -1, -1, -1, -1, -1, -1}, "Borrow from right");
    assertNodeEquals(file, 2, {0, 1, 10, 2, 20, 4, 40, -1, -1, -1, -1}, "Right borrow recipient");
    require(btree::countFreeNodes(file) == 0, "Borrow should preserve the number of nodes");

    erase(file, 1);
    assertNodeEquals(file, 1, {0, 2, 20, 4, 40, 5, 50, 6, 60, 7, 70}, "Collapse to leaf");
    require(btree::countFreeNodes(file) == 2, "Merge and collapse should free both child slots");
    insert(file, 8, 80);
    require(btree::countFreeNodes(file) == 0, "Root split should reuse freed nodes");
    for (int key : {2, 4, 5, 6, 7, 8}) {
        require(SearchARecord(file, key) == key * 10, "Search after free node reuse");
    }
}

void testLeftBorrowAndMerge(const string& file) {
    CreateIndexFileFile(file, 4);
    for (int key = 1; key <= 6; ++key) {
        insert(file, key, 10 * key);
    }
    insert(file, 0, 0);
    erase(file, 6);
    assertNodeEquals(file, 1, {1, 2, 2, 5, 3, -1, -1, -1, -1, -1, -1}, "Borrow from left");
    assertNodeEquals(file, 3, {0, 3, 30, 4, 40, 5, 50, -1, -1, -1, -1}, "Left borrow recipient");
    erase(file, 4);
    assertNodeEquals(file, 1, {0, 0, 0, 1, 10, 2, 20, 3, 30, 5, 50}, "Merge into left");
}

int main() {
    try {
        namespace fs = filesystem;
        const auto stamp = chrono::steady_clock::now().time_since_epoch().count();
        const auto dir = fs::temp_directory_path() / ("btree-tests-" + to_string(stamp));
        require(fs::create_directory(dir), "Could not create a temporary test directory");
        try {
            testPdfSequence((dir / "pdf.bin").string());
            testFullFile((dir / "full.bin").string());
            testRightBorrowAndMerge((dir / "right.bin").string());
            testLeftBorrowAndMerge((dir / "left.bin").string());
        } catch (...) {
            error_code ignored;
            fs::remove_all(dir, ignored);
            throw;
        }
        fs::remove_all(dir);
        cout << "All B-tree tests passed." << endl;
        return 0;
    } catch (const exception& error) {
        cerr << "Test failure: " << error.what() << endl;
        return 1;
    }
}
