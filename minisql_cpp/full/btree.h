#pragma once
#include "common.h"
#include <vector>
#include <tuple>
#include <algorithm>

// Normalized key: (priority, value) where priority=0 for NULL, 1 for non-NULL
using NormKey = std::pair<int, Value>;

// B-tree node
class BTreeNode {
public:
    bool leaf;
    std::vector<std::pair<NormKey, Rowid>> entries;  // (key, rowid) pairs
    std::vector<BTreeNode*> children;
    
    explicit BTreeNode(bool is_leaf) : leaf(is_leaf) {}
    
    ~BTreeNode() {
        for (auto* child : children) {
            delete child;
        }
    }
};

// B-tree index implementation
class BTree {
private:
    int t;  // minimum degree
    BTreeNode* root;
    size_t size_;
    
    void split_child(BTreeNode* parent, size_t idx);
    void insert_nonfull(BTreeNode* node, const NormKey& key, Rowid rowid);
    void search_node(BTreeNode* node, const NormKey& key, std::vector<Rowid>& out) const;
    void range_scan_node(BTreeNode* node, const NormKey* low, const NormKey* high,
                        bool low_inc, bool high_inc, std::vector<Rowid>& out) const;
    
    static NormKey normalize(const Value& key);
    static bool key_less(const NormKey& a, const NormKey& b);
    static bool below_low(const NormKey& key, const NormKey* low, bool low_inc);
    static bool above_high(const NormKey& key, const NormKey* high, bool high_inc);
    
public:
    explicit BTree(int min_degree = 32);
    ~BTree();
    
    void insert(const Value& key, Rowid rowid);
    std::vector<Rowid> search(const Value& key) const;
    std::vector<Rowid> range_search(const Value* low, const Value* high,
                                    bool low_inclusive = true, bool high_inclusive = true) const;
    
    size_t size() const { return size_; }
};
