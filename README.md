# Modified B-Tree Index (Assignment 2)

**Course:** File Management and Processing – Fall 2026  
**Language:** C++17  
**Group Size:** 4 Members (see [docs/WORK_DIVISION.md](./docs/WORK_DIVISION.md))

A C++ implementation of a fixed-length **Modified B-Tree** index stored on a binary file (order `m = 5`).

---

## Directory Structure

```text
FileAssignment2/
├── docs/
│   ├── Assignment 2.pdf        # Original assignment specification
│   └── WORK_DIVISION.md        # Fair 4-member division & timeline
├── README.md                   # Project overview & build guide
├── Makefile                    # GNU Make build & test targets
├── CMakeLists.txt              # CMake build configuration
├── include/
│   ├── btree_types.h           # Shared Node struct & constants (Member 1)
│   ├── btree.h                 # Public API headers from PDF p.10 + Delete
│   ├── node_io.h               # Binary I/O & free-list helpers (Member 1)
│   ├── search_insert.h         # Search, path tracking & base insert (Member 2)
│   ├── insert_overflow.h       # Redistribution & splits (Member 3)
│   └── delete_record.h         # Deletion & underflow handling (Member 4)
├── src/
│   ├── node_io.cpp             # Member 1
│   ├── index_file.cpp          # Member 1 (CreateIndexFileFile, DisplayIndexFileContent)
│   ├── search_insert.cpp       # Member 2 (SearchARecord, InsertNewRecordAtIndex)
│   ├── insert_overflow.cpp     # Member 3 (redistribution & leaf/internal/root splits)
│   ├── delete_record.cpp       # Member 4 (DeleteRecordFromIndex)
│   └── main.cpp                # Member 4 (CLI driver)
├── tests/
│   └── test_runner.cpp         # Member 4 (PDF pp. 1-9 snapshot & edge-case tests)
└── data/
    └── .gitkeep                # Runtime binary index files
```

---

## Binary Record Format

Each node in the binary file is an array of **11 integers** (`44` bytes with 32-bit `int`):

| Index | Meaning |
| :---: | :--- |
| `0` | Status: `-1` = empty/free, `0` = leaf, `1` = non-leaf (internal) |
| `1..10` | Up to 5 `(Key, Ref)` pairs in ascending key order (`-1` if unused). For empty nodes, slot `1` holds the next free node index. |

- **Node `0`**: Free-list head only (no data stored).
- **Node `1`**: Always the root node.

---

## Build & Run

### Using `make` (MinGW / Linux / macOS)
```bash
make          # Build CLI executable -> build/btree_app
make run      # Build and run CLI
make test     # Build and run tests -> build/btree_tests
make clean    # Remove build artifacts
```

### Using `cmake`
```bash
cmake -S . -B build
cmake --build build
```

> **Note:** On Page 3 of `Assignment 2.pdf`, `Insert: 30, 96` is printed as `(30, 196)` in the table (typo in the PDF). Code must always store the `ByteOffset` passed into `InsertNewRecordAtIndex`.
