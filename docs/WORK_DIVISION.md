# Modified B-Tree Assignment — 4-Member Work Division

**Course:** File Management and Processing – Fall 2026  
**Assignment:** Assignment 2 — Modified B-Tree Index (C++ Binary File)  
**Delivery:** Week starting **27/12** in lab  
**Group Size:** 4 Members (Member 1 – Member 4)  
**Source Spec:** [Assignment 2.pdf](./Assignment%202.pdf)

---

## 1. Quick Summary & Workload Balance

Each member owns an independent module (~25% effort each), with separate `.cpp`/`.h` files to avoid merge conflicts and allow parallel development. All header contracts are already declared in `include/`; all `.cpp` files in `src/` and `tests/` start completely empty for each member to implement.

| Member | Role / Module | Owned Files | Mandatory API Covered | Estimated Effort |
| :--- | :--- | :--- | :--- | :---: |
| **Member 1** | Binary File I/O, Free-List & Lifecycle | `include/btree_types.h`<br>`include/node_io.h`<br>`src/node_io.cpp`<br>`src/index_file.cpp` | `CreateIndexFileFile` (1 grade)<br>`DisplayIndexFileContent` (0.5 grade) | ~25% |
| **Member 2** | Search, Traversal & Base Insertion | `include/search_insert.h`<br>`src/search_insert.cpp` | `SearchARecord` (3 grades)<br>`InsertNewRecordAtIndex` orchestrator (part of 6.5 grades) | ~25% |
| **Member 3** | Overflow Engine (Redistribution & Splits) | `include/insert_overflow.h`<br>`src/insert_overflow.cpp` | Redistribution on insert, leaf/internal/root splits (core of 6.5 grades) | ~25% |
| **Member 4** | Deletion, CLI Driver, Tests & Integration | `include/delete_record.h`<br>`src/delete_record.cpp`<br>`src/main.cpp`<br>`tests/test_runner.cpp`<br>`Makefile` / `CMakeLists.txt` | Deletion cases (p. 1), integration, CLI & PDF test suite | ~25% |

> **Note on grading & Page 10 signatures:**  
> Page 10 specifies **exact** required headers (totalling 11 grades: `1 + 6.5 + 0.5 + 3`):
> - `void CreateIndexFileFile(std::string filename, int numberOfRecords)` *(note exact double `FileFile` spelling from PDF)*
> - `int InsertNewRecordAtIndex(std::string filename, int Key, int ByteOffset)`
> - `void DisplayIndexFileContent(std::string filename)`
> - `int SearchARecord(std::string filename, int RecordID)`
>
> Page 1 also states that the program should handle **deletion** cases, so `DeleteRecordFromIndex` is included in Member 4's module to ensure full compliance.

---

## 2. Shared Data Contract (All Members Must Follow)

Every record (node) in the binary index file has **11 fixed-size `int32_t` integers** (`btree::Node`, 44 bytes):

- `values[0]` (`node.status()`):
  - `-1` (`STATUS_EMPTY`) = Empty / free node
  - `0` (`STATUS_LEAF`) = Leaf node (`(Key, ByteOffset)` pairs pointing to data file records)
  - `1` (`STATUS_INTERNAL`) = Non-leaf / internal node (`(MaxKeyInSubtree, ChildNodeIndex)` pairs pointing to other index nodes)
- `values[1..10]` (`node.keyAt(i)`, `node.refAt(i)` for `i = 0..4`):
  - Up to **5 pairs** of `(key, ref)` stored in **ascending key order**; unused slots are `-1` (`EMPTY_VALUE`).
  - For empty nodes, `values[1]` (`node.nextFree()`) stores the index of the next empty node (`-1` at end of list).
- **Node `0` (`FREE_LIST_HEAD`)**: Always holds the index of the first empty node at `values[1]` (`-1` if full). Never store data in Node `0`.
- **Node `1` (`ROOT_INDEX`)**: Always the **root node** (even after root splits; its two halves move into newly allocated nodes and Node `1` becomes the new internal root).
- **Max-key separator rule**: In every internal node, each pair `(K, childIdx)` stores the **maximum key** inside `childIdx`'s subtree.

---

## 3. Detailed Responsibilities & Implementation Details

### Member 1 — Binary File I/O, Free-List & Lifecycle

**Owned Files:** `include/btree_types.h`, `include/node_io.h`, `src/node_io.cpp`, `src/index_file.cpp`

**High-Level Summary:**
- Implement fixed-length binary record I/O (`readNode`, `writeNode`, `getTotalNodeCount`) using 44-byte `btree::Node` records without truncating existing data.
- Manage the Node `0` free-list linked list (`hasFreeNode`, `countFreeNodes`, `allocateFreeNode`, `releaseNodeToFreeList`) so empty slots are allocated and recycled cleanly.
- Implement the mandatory `CreateIndexFileFile` function to initialize `numberOfRecords` linked empty nodes matching Page 1 of the PDF.
- Implement the mandatory `DisplayIndexFileContent` function to print every node in the binary file, one node (11 integers) per line.
- Provide a `validateFreeList` integrity helper to catch free-list cycles or out-of-range indices during debugging.

<details>
<summary><strong>Implementation Details (Member 1 — Click to Expand)</strong></summary>

#### A. File `src/node_io.cpp` (implements `include/node_io.h`)

Include `"node_io.h"` and `<fstream>`, `<vector>`. Every record occupies exactly `sizeof(btree::Node)` bytes (`11 * sizeof(int32_t) = 44` bytes). Record `i` starts at byte offset:
```cpp
static_cast<std::streamoff>(nodeIndex) * static_cast<std::streamoff>(sizeof(Node))
```

1. **`bool readNode(const std::string& filename, int nodeIndex, Node& outNode)`**
   - Validate `nodeIndex >= 0`.
   - Call `getTotalNodeCount(filename)` (or check file size directly) to ensure `nodeIndex < totalNodes`.
   - Open `std::ifstream file(filename, std::ios::binary)`. If `!file`, return `false`.
   - Seek with `file.seekg(offset, std::ios::beg)`.
   - Read raw bytes with `file.read(reinterpret_cast<char*>(outNode.values.data()), sizeof(Node))`.
   - Return `static_cast<bool>(file)` (ensures all 44 bytes were read).

2. **`bool writeNode(const std::string& filename, int nodeIndex, const Node& node)`**
   - Validate `nodeIndex >= 0`.
   - Open `std::fstream file(filename, std::ios::binary | std::ios::in | std::ios::out)` — **CRITICAL**: do NOT use `std::ofstream` without `std::ios::in`, otherwise it truncates the file!
   - If `!file`, return `false`.
   - Seek with `file.seekp(offset, std::ios::beg)`.
   - Write raw bytes with `file.write(reinterpret_cast<const char*>(node.values.data()), sizeof(Node))`.
   - Flush and return `static_cast<bool>(file)`.

3. **`int getTotalNodeCount(const std::string& filename)`**
   - Open `std::ifstream file(filename, std::ios::binary | std::ios::ate)`.
   - If `!file`, return `-1`.
   - Get size via `std::streamoff size = file.tellg()`. If `size < 0`, return `-1`.
   - Return `static_cast<int>(size / static_cast<std::streamoff>(sizeof(Node)))`.

4. **`bool hasFreeNode(const std::string& filename)`**
   - Read Node `0` (`FREE_LIST_HEAD`) using `readNode`.
   - Return `false` if `readNode` fails; otherwise return `head.nextFree() != EMPTY_VALUE`.

5. **`int countFreeNodes(const std::string& filename)`**
   - Get `total = getTotalNodeCount(filename)`. If `total <= 1`, return `0`.
   - Read Node `0`. Let `curr = head.nextFree()`.
   - Loop while `curr != EMPTY_VALUE`:
     - Guard against corrupted loops: if `curr <= 0 || curr >= total || count > total`, break/return `0`.
     - Increment `count`, read node at `curr`, set `curr = currNode.nextFree()`.
   - Return `count`.

6. **`int allocateFreeNode(const std::string& filename)`**
   - Read Node `0` into `head`. If read fails or `head.nextFree() == EMPTY_VALUE`, return `-1`.
   - `int freeIdx = head.nextFree();`
   - Read `freeIdx` into `allocated`. If read fails, return `-1`.
   - Update `head.nextFree() = allocated.nextFree();`
   - Write `head` back to `FREE_LIST_HEAD` (`0`). If write fails, return `-1`.
   - Return `freeIdx`.
   - *(Note: callers will immediately overwrite the allocated node with leaf/internal contents.)*

7. **`bool releaseNodeToFreeList(const std::string& filename, int nodeIndex)`**
   - Guard: if `nodeIndex <= FREE_LIST_HEAD` or `nodeIndex >= getTotalNodeCount(filename)`, return `false`.
   - Read Node `0` into `head`. If read fails, return `false`.
   - Create a fresh `Node emptyNode;` (all slots `-1`), set `emptyNode.status() = STATUS_EMPTY`, `emptyNode.nextFree() = head.nextFree()`.
   - Set `head.nextFree() = nodeIndex`.
   - Write `emptyNode` to `nodeIndex` and `head` to `FREE_LIST_HEAD`.
   - Return `true` only if both writes succeed.

8. **`bool validateFreeList(const std::string& filename)`**
   - Get `total = getTotalNodeCount(filename)`. If `total <= 0`, return `false`.
   - Track visited indices in `std::vector<bool> visited(total, false)`.
   - Read Node `0`: verify `head.status() == STATUS_EMPTY`.
   - Follow `curr = head.nextFree()`:
     - For each node, verify `1 <= curr < total`, `!visited[curr]`, and `node.status() == STATUS_EMPTY`.
     - Mark `visited[curr] = true` and advance `curr = node.nextFree()`.
   - Return `true` when `EMPTY_VALUE` is reached cleanly.

---

#### B. File `src/index_file.cpp` (implements `CreateIndexFileFile` & `DisplayIndexFileContent` from `include/btree.h`)

Include `"btree.h"`, `"node_io.h"`, `<fstream>`, `<iomanip>`, `<iostream>`.

1. **`void CreateIndexFileFile(std::string filename, int numberOfRecords)`**
   - Guard: if `numberOfRecords <= 0`, return immediately.
   - Open `std::ofstream file(filename, std::ios::binary | std::ios::trunc)`. If `!file`, print an error to `std::cerr` and return.
   - For `int i = 0; i < numberOfRecords; ++i`:
     - Construct `btree::Node node;` (all 11 ints initialized to `-1`).
     - Set `node.status() = btree::STATUS_EMPTY;` (`-1`).
     - Set `node.nextFree() = (i + 1 < numberOfRecords) ? (i + 1) : btree::EMPTY_VALUE;`
     - Write `sizeof(btree::Node)` bytes to `file`.
   - Close/flush file.
   - **Expected output for `numberOfRecords = 10` (PDF Page 1):**
     - Row `0`: `-1 1 -1 -1 -1 -1 -1 -1 -1 -1 -1`
     - Row `1`: `-1 2 -1 -1 -1 -1 -1 -1 -1 -1 -1`
     - ...
     - Row `8`: `-1 9 -1 -1 -1 -1 -1 -1 -1 -1 -1`
     - Row `9`: `-1 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1`

2. **`void DisplayIndexFileContent(std::string filename)`**
   - Get `int total = btree::getTotalNodeCount(filename);`.
   - If `total <= 0`, print an error/empty message and return.
   - For `int i = 0; i < total; ++i`:
     - Read node `i` with `btree::readNode(filename, i, node)`.
     - Print all 11 integers `node.values[0]` through `node.values[10]` separated by spaces (or fixed width e.g. `std::setw(4)`) followed by `'\n'`, so **each node appears on one line**.

</details>

---

### Member 2 — Search, Traversal & Base Insertion

**Owned Files:** `include/search_insert.h`, `src/search_insert.cpp`

**High-Level Summary:**
- Implement shared in-memory `Node` inspection and sorted-insert utilities (`countPairs`, `getMaxKey`, `containsKey`, `findChildPosition`, `insertPairSorted`).
- Implement `findLeafPath` to traverse from root Node `1` to the target leaf while recording the visited ancestor indices in a `PathStack` (per PDF Page 10 hint), descending rightmost when inserting a new global maximum.
- Implement `propagateMaxKeyUpdate` to walk upward along the visited path and update parent max-key separators whenever a child's largest key changes.
- Implement the mandatory `SearchARecord` function to descend internal nodes and return a key's `ByteOffset` (or `-1` if missing / tree is empty).
- Implement the mandatory `InsertNewRecordAtIndex` entry point: handle empty-tree initialization on Node `1`, duplicate-key rejection, sorted non-full leaf insertion with max-key propagation, and delegation to Member 3 when a leaf is full.

<details>
<summary><strong>Implementation Details (Member 2 — Click to Expand)</strong></summary>

#### File `src/search_insert.cpp` (implements `include/search_insert.h` + `SearchARecord` & `InsertNewRecordAtIndex` from `include/btree.h`)

Include `"btree.h"`, `"insert_overflow.h"`, `"node_io.h"`, `"search_insert.h"`.

#### A. Node Helper Functions (`namespace btree`)

1. **`int countPairs(const Node& node)`**
   - Loop `int i = 0; i < ORDER; ++i`:
     - If `node.keyAt(i) == EMPTY_VALUE`, break.
     - Increment `count`.
   - Return `count`.

2. **`int getMaxKey(const Node& node)`**
   - `int n = countPairs(node);`
   - If `n == 0`, return `EMPTY_VALUE`.
   - Since pairs are always sorted ascending, return `node.keyAt(n - 1)`.

3. **`bool containsKey(const Node& node, int key)`**
   - `int n = countPairs(node);`
   - Loop `i = 0..n-1`: if `node.keyAt(i) == key`, return `true`.
   - Return `false`.

4. **`int findChildPosition(const Node& parentNode, int childIndex)`**
   - `int n = countPairs(parentNode);`
   - Loop `i = 0..n-1`: if `parentNode.refAt(i) == childIndex`, return `i`.
   - Return `-1` if not found.

5. **`bool insertPairSorted(Node& node, int key, int ref)`**
   - `int n = countPairs(node);`
   - If `n >= ORDER`, return `false`.
   - Find insertion index `pos` where `pos` is the first slot with `node.keyAt(pos) > key` (or `n` if `key` is largest).
   - Shift pairs right from `i = n` down to `pos + 1`:
     - `node.keyAt(i) = node.keyAt(i - 1);`
     - `node.refAt(i) = node.refAt(i - 1);`
   - Place `node.keyAt(pos) = key;` and `node.refAt(pos) = ref;`.
   - Return `true`.

6. **`bool findLeafPath(const std::string& filename, int key, PathStack& outPath)`**
   - Call `outPath.clear()`.
   - Start at `int currIdx = ROOT_INDEX;` (`1`).
   - Loop:
     - Read `currNode` at `currIdx`. If read fails or `currNode.status() == STATUS_EMPTY`, return `false`.
     - If `!outPath.push(currIdx)`, return `false` (height guard).
     - If `currNode.status() == STATUS_LEAF`, return `true` (leaf reached!).
     - Otherwise `currNode.status() == STATUS_INTERNAL`:
       - Let `n = countPairs(currNode)`. If `n == 0`, return `false`.
       - Scan `i = 0..n-1` for the **first** `currNode.keyAt(i) >= key`.
       - If found, set `currIdx = currNode.refAt(i)`.
       - If **not** found (`key` is greater than all separator keys in `currNode`), descend into the **rightmost child**: `currIdx = currNode.refAt(n - 1)`. (This is essential for inserting new maximum keys such as `Insert: 30, 96` on PDF Page 2–3.)

7. **`void propagateMaxKeyUpdate(const std::string& filename, const PathStack& path, int startPos, int oldMax, int newMax)`**
   - If `oldMax == newMax`, return immediately.
   - Loop `int pos = startPos; pos >= 0; --pos`:
     - Read `parent` at `path.nodeIndices[pos]`. If read fails, break.
     - Find the child index being updated: `int childIdx = path.nodeIndices[pos + 1]`.
     - Locate `int slot = findChildPosition(parent, childIdx)`. If `slot == -1`, break.
     - Record `int parentOldMax = getMaxKey(parent)`.
     - Set `parent.keyAt(slot) = newMax`.
     - Write `parent` back to `path.nodeIndices[pos]`.
     - Compute `int parentNewMax = getMaxKey(parent)`.
     - If `parentNewMax == parentOldMax`, break (no ancestor above needs updating).
     - Otherwise set `oldMax = parentOldMax; newMax = parentNewMax;` and continue upward.

#### B. Mandatory Public Functions (`btree.h`)

8. **`int SearchARecord(std::string filename, int RecordID)`**
   - Start at `int currIdx = btree::ROOT_INDEX;` (`1`).
   - Read `currNode`. If read fails or `currNode.status() == btree::STATUS_EMPTY`, return `-1`.
   - While `currNode.status() == btree::STATUS_INTERNAL`:
     - Let `n = btree::countPairs(currNode)`.
     - Find first `i` in `0..n-1` with `currNode.keyAt(i) >= RecordID`.
     - If **no** such `i` exists (because `RecordID > maxKey` of the entire subtree), return `-1` immediately.
     - Set `currIdx = currNode.refAt(i)` and read `currNode`. If read fails, return `-1`.
   - Now `currNode.status() == btree::STATUS_LEAF`:
     - Scan `i = 0..btree::countPairs(currNode) - 1`:
       - If `currNode.keyAt(i) == RecordID`, return `currNode.refAt(i)` (the `ByteOffset`).
   - Return `-1` if not found.

9. **`int InsertNewRecordAtIndex(std::string filename, int Key, int ByteOffset)`**
   - **Step 1 — Empty Tree Check:**
     - Read `root` at `btree::ROOT_INDEX` (`1`). If read fails, return `-1`.
     - If `root.status() == btree::STATUS_EMPTY`:
       - Allocate Node `1` via `int idx = btree::allocateFreeNode(filename)`. (Should return `1`; if `-1`, file is full.)
       - Create a fresh `btree::Node leaf;`, set `leaf.status() = btree::STATUS_LEAF`, `leaf.keyAt(0) = Key`, `leaf.refAt(0) = ByteOffset`.
       - Write `leaf` to `idx` and return `idx` (`1`).
   - **Step 2 — Traverse to Target Leaf:**
     - Declare `btree::PathStack path;`.
     - If `!btree::findLeafPath(filename, Key, path)`, return `-1`.
     - `int leafIdx = path.back();`
     - Read `leaf` at `leafIdx`.
   - **Step 3 — Duplicate Check:**
     - If `btree::containsKey(leaf, Key)`, return `-1` (prevent duplicate keys).
   - **Step 4 — Non-Full Leaf Insert (`countPairs(leaf) < ORDER`):**
     - Record `int oldMax = btree::getMaxKey(leaf);`.
     - Call `btree::insertPairSorted(leaf, Key, ByteOffset)`.
     - Write `leaf` back to `leafIdx`.
     - Compute `int newMax = btree::getMaxKey(leaf);`.
     - If `newMax != oldMax && path.length > 1`, call `btree::propagateMaxKeyUpdate(filename, path, path.length - 2, oldMax, newMax)`.
     - Return `leafIdx`.
   - **Step 5 — Full Leaf Overflow (`countPairs(leaf) == ORDER`):**
     - Delegate to Member 3: `return btree::handleLeafOverflow(filename, path, Key, ByteOffset);`.

</details>

---

### Member 3 — Overflow Engine (Redistribution & Splits)

**Owned Files:** `include/insert_overflow.h`, `src/insert_overflow.cpp`

**High-Level Summary:**
- Implement **redistribution on insert** (`tryRedistributeOnInsert`) matching PDF Pages 4–5: when a leaf is full, shift a boundary entry into a non-full left or right sibling and update parent separators without allocating a new node.
- Implement **leaf splitting** (`handleLeafOverflow`) to sort 6 entries into two 3-entry leaves, allocate a free node, and return the index of the node where the new key landed.
- Implement the special **Node `1` root split** (`splitRootNode`) matching PDF Pages 2 & 9: keep Node `1` as the internal root while moving its two 3-entry halves into two newly allocated nodes.
- Implement **cascading internal node splits** (`insertIntoParentAndSplitIfNeeded`) walking back up the `PathStack` whenever a parent also overflows.
- Pre-check free-node availability before mutating disk so a full file returns `-1` cleanly without corrupting the index.

<details>
<summary><strong>Implementation Details (Member 3 — Click to Expand)</strong></summary>

#### File `src/insert_overflow.cpp` (implements `include/insert_overflow.h`)

Include `"insert_overflow.h"`, `"node_io.h"`, `"search_insert.h"`, `<algorithm>`, `<array>`.

#### Helper (internal anonymous namespace in `src/insert_overflow.cpp`)
Write a small helper `buildSortedSix(const Node& fullNode, Entry incoming)`:
- Copies the 5 existing `(keyAt(i), refAt(i))` pairs plus `incoming` into `std::array<Entry, ORDER + 1>` (6 items) and sorts ascending by `key` (or inserts in sorted position).
- Also write `fillNodeFromEntries(Node& out, int status, const Entry* entries, int count)`: clears `out`, sets `out.status() = status`, copies `count` entries into `keyAt(i)` / `refAt(i)`.

#### A. `int tryRedistributeOnInsert(const std::string& filename, const PathStack& path, int leafPos, int key, int byteOffset)`
*(Matches PDF Pages 4–5: `Insert: 6, 180` into full Node `4` shifts `5` to left sibling Node `2`.)*
1. If `leafPos == 0` (the leaf IS the root Node `1`, so it has no parent/siblings), return `-1`.
2. Read `parent` at `parentIdx = path.nodeIndices[leafPos - 1]`.
3. Read `leaf` at `leafIdx = path.nodeIndices[leafPos]`.
4. Find `int childPos = findChildPosition(parent, leafIdx)`. If `childPos == -1`, return `-1`.
5. Let `int parentPairs = countPairs(parent)`.
6. **Check Left Sibling first (`childPos > 0`)**:
   - `int leftIdx = parent.refAt(childPos - 1);`
   - Read `leftSib`. If `countPairs(leftSib) < ORDER`:
     - Build the sorted 6 entries of `leaf + (key, byteOffset)` -> `six[0..5]`.
     - Move the smallest entry `six[0]` into `leftSib` using `insertPairSorted(leftSib, six[0].key, six[0].ref)`.
     - Rewrite `leaf` with `six[1..5]` (5 entries, `STATUS_LEAF`).
     - Write `leftSib` and `leaf` to disk.
     - Record `int parentOldMax = getMaxKey(parent);`.
     - Update `parent.keyAt(childPos - 1) = getMaxKey(leftSib);` and `parent.keyAt(childPos) = getMaxKey(leaf);`.
     - Write `parent` to `parentIdx`.
     - If `getMaxKey(parent) != parentOldMax && leafPos - 1 > 0`, call `propagateMaxKeyUpdate(filename, path, leafPos - 2, parentOldMax, getMaxKey(parent))`.
     - Return `containsKey(leftSib, key) ? leftIdx : leafIdx`.
7. **Check Right Sibling (`childPos + 1 < parentPairs`)**:
   - `int rightIdx = parent.refAt(childPos + 1);`
   - Read `rightSib`. If `countPairs(rightSib) < ORDER`:
     - Build the sorted 6 entries of `leaf + (key, byteOffset)` -> `six[0..5]`.
     - Move the largest entry `six[5]` into `rightSib` using `insertPairSorted(rightSib, six[5].key, six[5].ref)`.
     - Rewrite `leaf` with `six[0..4]` (5 entries, `STATUS_LEAF`).
     - Write `leaf` and `rightSib` to disk.
     - Record `int parentOldMax = getMaxKey(parent);`.
     - Update `parent.keyAt(childPos) = getMaxKey(leaf);` and `parent.keyAt(childPos + 1) = getMaxKey(rightSib);`.
     - Write `parent` to `parentIdx`.
     - If `getMaxKey(parent) != parentOldMax && leafPos - 1 > 0`, call `propagateMaxKeyUpdate(filename, path, leafPos - 2, parentOldMax, getMaxKey(parent))`.
     - Return `containsKey(rightSib, key) ? rightIdx : leafIdx`.
8. If neither sibling has room, return `-1`.

#### B. `bool splitRootNode(const std::string& filename, const Node& oldRoot, const Entry& incoming, int newStatus, int& outLeftIdx, int& outRightIdx)`
*(Matches PDF Page 2 `Insert: 19, 84` and Page 9 `Insert: 0, 276`.)*
1. **Pre-check free space**: if `countFreeNodes(filename) < 2`, return `false` (do NOT modify any node!).
2. Build sorted 6 entries `six[0..5]` from `oldRoot` + `incoming`.
3. Allocate two nodes:
   - `outLeftIdx = allocateFreeNode(filename);`
   - `outRightIdx = allocateFreeNode(filename);`
4. Create `leftNode` with `six[0..2]` (`status = newStatus`) and write to `outLeftIdx`.
5. Create `rightNode` with `six[3..5]` (`status = newStatus`) and write to `outRightIdx`.
6. Create `newRoot` (`status = STATUS_INTERNAL`) with 2 pairs:
   - Pair 0: `(six[2].key, outLeftIdx)`
   - Pair 1: `(six[5].key, outRightIdx)`
   - Remaining pairs: `-1`.
7. Write `newRoot` to `ROOT_INDEX` (`1`).
8. Return `true`.

#### C. `bool insertIntoParentAndSplitIfNeeded(const std::string& filename, const PathStack& path, int parentPos, int updatedChildIdx, int updatedChildMax, int newChildIdx, int newChildMax)`
1. Read `parent` at `parentIdx = path.nodeIndices[parentPos]`.
2. Find `int slot = findChildPosition(parent, updatedChildIdx)`. If `slot == -1`, return `false`.
3. Record `int parentOldMax = getMaxKey(parent);`.
4. Update `parent.keyAt(slot) = updatedChildMax;`.
5. **Case 1 — Parent has room (`countPairs(parent) < ORDER`):**
   - Call `insertPairSorted(parent, newChildMax, newChildIdx)`.
   - Write `parent` to `parentIdx`.
   - If `getMaxKey(parent) != parentOldMax && parentPos > 0`:
     - Call `propagateMaxKeyUpdate(filename, path, parentPos - 1, parentOldMax, getMaxKey(parent))`.
   - Return `true`.
6. **Case 2 — Parent is full (`countPairs(parent) == ORDER`):**
   - **Subcase 2a — Parent is Root (`parentIdx == ROOT_INDEX`, i.e., `parentPos == 0`):**
     - Call `splitRootNode(filename, parent, Entry{newChildMax, newChildIdx}, STATUS_INTERNAL, leftIdx, rightIdx)`.
     - Return its boolean result.
   - **Subcase 2b — Parent is Non-Root Internal Node (`parentPos > 0`):**
     - Build sorted `six[0..5]` from `parent` + `Entry{newChildMax, newChildIdx}`.
     - Allocate 1 node: `int newParentIdx = allocateFreeNode(filename);` (if `-1`, return `false`).
     - Rewrite `parent` with `six[0..2]` (`STATUS_INTERNAL`) and write to `parentIdx`.
     - Create `rightParent` with `six[3..5]` (`STATUS_INTERNAL`) and write to `newParentIdx`.
     - Recurse upward: `return insertIntoParentAndSplitIfNeeded(filename, path, parentPos - 1, parentIdx, six[2].key, newParentIdx, six[5].key);`.

#### D. `int handleLeafOverflow(const std::string& filename, const PathStack& path, int key, int byteOffset)`
1. **Try redistribution first**:
   - `int redistIdx = tryRedistributeOnInsert(filename, path, path.length - 1, key, byteOffset);`
   - If `redistIdx != -1`, return `redistIdx`.
2. **Pre-check total free nodes needed BEFORE modifying disk**:
   - Walk upward from `pos = path.length - 1` down to `0` counting how many consecutive nodes along `path` are full (`countPairs(node) == ORDER`):
     - If the root (`pos == 0`) will split, that root split needs **2** free nodes, and each full node below it needs **1** free node (so `needed = fullBelowRoot + 2`).
     - If an ancestor stops the cascade before root, `needed = fullCount` (1 per splitting node).
   - If `countFreeNodes(filename) < needed`, return `-1` immediately so the file stays 100% consistent!
3. **Perform Leaf Split**:
   - `int leafIdx = path.back();`
   - Read `leaf` at `leafIdx`.
   - **If `leafIdx == ROOT_INDEX` (root is a leaf, PDF Page 2):**
     - Call `splitRootNode(filename, leaf, Entry{key, byteOffset}, STATUS_LEAF, leftIdx, rightIdx)`.
     - Read `leftNode` (or compare `key <= leftMax`) and return `leftIdx` if `key` landed in left, else `rightIdx`.
   - **Else (non-root leaf, PDF Pages 3, 6, 8, 9):**
     - Build sorted `six[0..5]` from `leaf` + `Entry{key, byteOffset}`.
     - `int newLeafIdx = allocateFreeNode(filename);`
     - Rewrite `leaf` with `six[0..2]` (`STATUS_LEAF`) and write to `leafIdx`.
     - Create `rightLeaf` with `six[3..5]` (`STATUS_LEAF`) and write to `newLeafIdx`.
     - Call `insertIntoParentAndSplitIfNeeded(filename, path, path.length - 2, leafIdx, six[2].key, newLeafIdx, six[5].key)`.
     - Return `(key <= six[2].key) ? leafIdx : newLeafIdx`.

> **PDF Page 3 Note:** On Page 3, the text says `Insert: 30, 96` while the table shows `(30, 196)`. Always store the `ByteOffset` passed into `InsertNewRecordAtIndex` — do not hardcode `196`.

</details>

---

### Member 4 — Deletion, CLI Driver, Tests & Integration

**Owned Files:** `include/delete_record.h`, `src/delete_record.cpp`, `src/main.cpp`, `tests/test_runner.cpp`, `Makefile`, `CMakeLists.txt`

**High-Level Summary:**
- Implement `DeleteRecordFromIndex` and pair removal (`removePairByKey`), including empty-tree reset on Node `1` and upward max-key separator updates when a leaf's largest key is deleted.
- Implement underflow handling (`tryBorrowFromSibling`, `mergeWithSibling`, `handleUnderflow`) to borrow from a sibling with spare keys or merge siblings and recycle freed nodes back to Node `0`'s free list.
- Implement root collapse (`collapseRootIfNeeded`) when internal root Node `1` drops to a single child, promoting that child into Node `1` and freeing the old child index.
- Build the interactive menu-driven CLI in `src/main.cpp` exposing Create, Insert, Search, Delete, and Display through `include/btree.h`.
- Build the automated verification suite in `tests/test_runner.cpp` checking every node snapshot from PDF Pages 1–9, full-file `-1` handling, search hits/misses, and all deletion cases, and maintain `Makefile` / `CMakeLists.txt`.

<details>
<summary><strong>Implementation Details (Member 4 — Click to Expand)</strong></summary>

#### A. File `src/delete_record.cpp` (implements `include/delete_record.h` + `DeleteRecordFromIndex` from `include/btree.h`)

Include `"btree.h"`, `"delete_record.h"`, `"node_io.h"`, `"search_insert.h"`.
Underflow threshold is `btree::MIN_KEYS = (ORDER + 1) / 2` (`3` for `ORDER = 5`; confirm `2` vs `3` with TA if asked, since changing `MIN_KEYS` in `delete_record.h` adjusts it everywhere).

1. **`bool removePairByKey(Node& node, int key)`**
   - Let `n = countPairs(node)`.
   - Find `pos` where `node.keyAt(pos) == key`. If not found, return `false`.
   - Shift pairs left for `i = pos; i < n - 1; ++i`:
     - `node.keyAt(i) = node.keyAt(i + 1);`
     - `node.refAt(i) = node.refAt(i + 1);`
   - Clear last slot: `node.keyAt(n - 1) = EMPTY_VALUE; node.refAt(n - 1) = EMPTY_VALUE;`.
   - Return `true`.

2. **`bool tryBorrowFromSibling(const std::string& filename, const PathStack& path, int nodePos)`**
   - If `nodePos == 0`, return `false` (root has no siblings).
   - Read `parent` at `parentIdx = path.nodeIndices[nodePos - 1]` and `curr` at `currIdx = path.nodeIndices[nodePos]`.
   - Find `int childPos = findChildPosition(parent, currIdx)`. Let `parentPairs = countPairs(parent)`.
   - **Try Left Sibling (`childPos > 0`)**:
     - Read `leftSib` at `leftIdx = parent.refAt(childPos - 1)`.
     - Let `leftCount = countPairs(leftSib)`.
     - If `leftCount > MIN_KEYS`:
       - Take the largest pair `(leftSib.keyAt(leftCount - 1), leftSib.refAt(leftCount - 1))`.
       - Remove it from `leftSib` (set last slot to `-1`).
       - Insert it into `curr` via `insertPairSorted(curr, borrowedKey, borrowedRef)`.
       - Write `leftSib` and `curr`.
       - Update `parent.keyAt(childPos - 1) = getMaxKey(leftSib)` and `parent.keyAt(childPos) = getMaxKey(curr)`.
       - Write `parent` and propagate upward if `parent`'s max key changed.
       - Return `true`.
   - **Try Right Sibling (`childPos + 1 < parentPairs`)**:
     - Read `rightSib` at `rightIdx = parent.refAt(childPos + 1)`.
     - Let `rightCount = countPairs(rightSib)`.
     - If `rightCount > MIN_KEYS`:
       - Take the smallest pair `(rightSib.keyAt(0), rightSib.refAt(0))`.
       - Remove it from `rightSib` via `removePairByKey(rightSib, borrowedKey)`.
       - Insert it into `curr` via `insertPairSorted(curr, borrowedKey, borrowedRef)`.
       - Write `curr` and `rightSib`.
       - Update `parent.keyAt(childPos) = getMaxKey(curr)` and `parent.keyAt(childPos + 1) = getMaxKey(rightSib)`.
       - Write `parent` and propagate upward if `parent`'s max key changed.
       - Return `true`.
   - Return `false`.

3. **`bool mergeWithSibling(const std::string& filename, const PathStack& path, int nodePos)`**
   - If `nodePos == 0`, return `false`.
   - Read `parent` at `parentIdx = path.nodeIndices[nodePos - 1]` and `curr` at `currIdx = path.nodeIndices[nodePos]`.
   - Find `int childPos = findChildPosition(parent, currIdx)`.
   - Choose merge partner:
     - **If `childPos > 0` (merge `curr` into `leftSib`)**:
       - `leftIdx = parent.refAt(childPos - 1)`, read `leftSib`.
       - Append all active pairs of `curr` into `leftSib` using `insertPairSorted`.
       - Write `leftSib`.
       - Record `parentOldMax = getMaxKey(parent)`.
       - Remove `curr`'s entry from `parent` (by shifting `childPos` left) and update `parent.keyAt(childPos - 1) = getMaxKey(leftSib)`.
       - Write `parent`.
       - Release `currIdx` back to free list: `releaseNodeToFreeList(filename, currIdx)`.
     - **Else (merge `rightSib` into `curr`)**:
       - `rightIdx = parent.refAt(childPos + 1)`, read `rightSib`.
       - Append all active pairs of `rightSib` into `curr` using `insertPairSorted`.
       - Write `curr`.
       - Record `parentOldMax = getMaxKey(parent)`.
       - Remove `rightSib`'s entry from `parent` and update `parent.keyAt(childPos) = getMaxKey(curr)`.
       - Write `parent`.
       - Release `rightIdx` back to free list: `releaseNodeToFreeList(filename, rightIdx)`.
   - If `getMaxKey(parent) != parentOldMax && nodePos - 1 > 0`, call `propagateMaxKeyUpdate(filename, path, nodePos - 2, parentOldMax, getMaxKey(parent))`.
   - Return `true`.

4. **`bool handleUnderflow(const std::string& filename, const PathStack& path, int nodePos)`**
   - If `nodePos == 0`, return `collapseRootIfNeeded(filename)`.
   - If `tryBorrowFromSibling(filename, path, nodePos)`, return `true`.
   - If `!mergeWithSibling(filename, path, nodePos)`, return `false`.
   - Read `parent` at `path.nodeIndices[nodePos - 1]`:
     - If `nodePos - 1 == 0`, call `collapseRootIfNeeded(filename)`.
     - Else if `countPairs(parent) < MIN_KEYS`, recurse: `handleUnderflow(filename, path, nodePos - 1)`.
   - Return `true`.

5. **`bool collapseRootIfNeeded(const std::string& filename)`**
   - Read `root` at `ROOT_INDEX` (`1`).
   - If `root.status() == STATUS_INTERNAL && countPairs(root) == 1`:
     - `int soleChildIdx = root.refAt(0);`
     - Read `soleChild` at `soleChildIdx`.
     - Write `soleChild` directly into `ROOT_INDEX` (`1`).
     - Call `releaseNodeToFreeList(filename, soleChildIdx)`.
     - Return `true`.
   - Return `false`.

6. **`int DeleteRecordFromIndex(std::string filename, int Key)`**
   - Find leaf path via `btree::findLeafPath(filename, Key, path)`. If `false`, return `-1`.
   - `int leafIdx = path.back();` Read `leaf`.
   - Record `int oldMax = btree::getMaxKey(leaf);`.
   - If `!btree::removePairByKey(leaf, Key)`, return `-1`.
   - **Special case — Root leaf became empty (`leafIdx == ROOT_INDEX && countPairs(leaf) == 0`)**:
     - Call `btree::releaseNodeToFreeList(filename, ROOT_INDEX)` so Node `1` is empty again and Node `0` points to `1`.
     - Return `0`.
   - Write `leaf` back to `leafIdx`.
   - Compute `int newMax = btree::getMaxKey(leaf);`.
   - If `newMax != oldMax && path.length > 1`, call `btree::propagateMaxKeyUpdate(filename, path, path.length - 2, oldMax, newMax)`.
   - If `leafIdx != btree::ROOT_INDEX && btree::countPairs(leaf) < btree::MIN_KEYS`:
     - Call `btree::handleUnderflow(filename, path, path.length - 1)`.
   - Return `0`.

---

#### B. File `src/main.cpp`
Build a clean menu-driven CLI calling only the public API in `include/btree.h`:
1. `Create Index File` -> prompts for filename & `numberOfRecords` -> calls `CreateIndexFileFile`.
2. `Insert Record` -> prompts for `Key` & `ByteOffset` -> calls `InsertNewRecordAtIndex` -> prints returned node index or `-1`.
3. `Search Record` -> prompts for `RecordID` -> calls `SearchARecord` -> prints `ByteOffset` or `-1`.
4. `Delete Record` -> prompts for `Key` -> calls `DeleteRecordFromIndex` -> prints success/not-found.
5. `Display Index File Content` -> calls `DisplayIndexFileContent`.
6. `Exit`.

---

#### C. File `tests/test_runner.cpp`
Write an assertion helper `assertNodeEquals(filename, nodeIdx, expected11Ints)` and verify every snapshot from `Assignment 2.pdf`:
1. **Creation (Page 1):** `CreateIndexFileFile("data/test_index.bin", 10)` -> verify Nodes `0..9`.
2. **Initial 5 Inserts (Page 1):** `(3,12), (7,24), (10,48), (24,60), (14,72)` -> Node `0` free head = `2`, Node `1` = `0 3 12 7 24 10 48 14 72 24 60`.
3. **Root Leaf Split (Page 2):** `(19,84)` -> Node `0` = `4`, Node `1` = `1 10 2 24 3 ...`, Node `2` = `0 3 12 7 24 10 48 ...`, Node `3` = `0 14 72 19 84 24 60 ...`.
4. **4 Inserts + Max-Key Propagation (Pages 2–3):** `(30,96), (15,108), (1,120), (5,132)` -> Node `1` updates `24` to `30` *(remember PDF Page 3 table has typo `196`; assert `96`)*.
5. **Leaf Split with Room in Parent (Page 3):** `(2,144)` -> Node `0` = `5`, Node `1` = `1 3 2 10 4 30 3 ...`, Node `4` created with `(5,132), (7,24), (10,48)`.
6. **2 More Inserts (Page 4):** `(8,156), (9,168)` -> Node `4` becomes full.
7. **Redistribution on Insert (Pages 4–5):** `(6,180)` -> Node `0` stays `5` (no split!), Node `2` gains `(5,132)`, Node `4` has `6,7,8,9,10`, Node `1` updates `3` to `5`.
8. **Non-full Insert (Page 5):** `(4,192)` -> Node `2` becomes full.
9. **Leaf Split (Page 6):** `(11,204)` -> Node `5` created, Node `0` = `6`.
10. **4 Non-full Inserts (Page 7):** `(12,216), (13,228), (17,240), (18,252)`.
11. **Leaf Split Filling Root (Page 8):** `(16,264)` -> Node `6` created, Node `1` is now full (5 pairs), Node `0` = `7`.
12. **Cascading Internal + Root Split (Page 9):** `(0,276)` -> Nodes `7, 8, 9` allocated, Node `0` = `-1`, Node `1` = `1 10 8 30 9 ...`.
13. **Full File & Search Tests:** Next insert returns `-1`; `SearchARecord` returns exact byte offsets for all 21 keys and `-1` for missing keys (`-5`, `20`, `999`).
14. **Deletion Tests:** Delete normal key, delete max key of leaf (verify parent update), trigger borrow, trigger merge (verify `validateFreeList` & freed node reuse), trigger root collapse, and empty the tree.

</details>

---

## 4. Git Workflow Tips (4 Members)

- Each member works on their own branch: `member1-io`, `member2-search-insert`, `member3-overflow`, `member4-delete-tests`.
- Only **Member 1** edits `include/btree_types.h` / `include/node_io.h` after initial agreement.
- Run `make test` before opening pull requests into `main`.
