# MINISQL PROJECT

## TO IMPLEMENT (~3,000 lines more):

Complete parser.cpp:

- Add all parse_X() method implementations (~220 lines)

Create new files:

- btree.cpp (~400 lines) - B-tree index
- heap.cpp (~500 lines) - Page-based storage
- journal.cpp (~200 lines) - Transaction log
- catalog.cpp (~150 lines) - Schema management
- planner.cpp (~400 lines) - Query planner
- executor.cpp (~400 lines) - Query executor
- engine.cpp (~600 lines) - Main coordinator

## BUILD:

When complete: make
Or: g++ -std=c++17 -O2 -o minisql *.cpp

## CURRENT BUILD:

g++ -std=c++17 -o minisql common.cpp lexer.cpp parser.cpp repl.cpp
./minisql

## REFERENCE:

Python implementation: ../minisql/minisql/*.py
Translate Python to C++:

- list → std::vector
- dict → std::unordered_map
- Optional → std::optional
- Union → std::variant

## NEXT STEPS:

1. Complete parser.cpp parse methods
2. Implement btree.cpp (B-tree logic)
3. Implement heap.cpp (storage)
4. Implement remaining files
5. Integrate in engine.cpp
6. Update repl.cpp with actual engine

ESTIMATED TIME: 30-40 hours of focused coding
