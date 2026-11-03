// B-tree index implementation - optimized for fast lookups
#include "btree.h"

NormKey BTree::normalize(const Value& key) {
    if (is_null(key)) {
        return {0, Value(std::monostate())};
    }
    return {1, key};
}

bool BTree::key_less(const NormKey& a, const NormKey& b) {
    if (a.first != b.first) return a.first < b.first;
    
    if (a.second.index() != b.second.index()) {
        return a.second.index() < b.second.index();
    }
    
    if (std::holds_alternative<int64_t>(a.second)) {
        return std::get<int64_t>(a.second) < std::get<int64_t>(b.second);
    }
    if (std::holds_alternative<double>(a.second)) {
        return std::get<double>(a.second) < std::get<double>(b.second);
    }
    if (std::holds_alternative<std::string>(a.second)) {
        return std::get<std::string>(a.second) < std::get<std::string>(b.second);
    }
    
    return false;
}

bool BTree::below_low(const NormKey& key, const NormKey* low, bool low_inc) {
    if (!low) return false;
    return low_inc ? key_less(key, *low) : !key_less(*low, key);
}

bool BTree::above_high(const NormKey& key, const NormKey* high, bool high_inc) {
    if (!high) return false;
    return high_inc ? key_less(*high, key) : !key_less(key, *high);
}

BTree::BTree(int min_degree) : t(min_degree), size_(0) {
    if (t < 2) throw SQLException("min_degree must be >= 2");
    root = new BTreeNode(true);
}

BTree::~BTree() {
    delete root;
}

void BTree::split_child(BTreeNode* parent, size_t idx) {
    BTreeNode* child = parent->children[idx];
    auto mid_entry = child->entries[t - 1];
    
    BTreeNode* right = new BTreeNode(child->leaf);
    right->entries.assign(child->entries.begin() + t, child->entries.end());
    child->entries.resize(t - 1);
    
    if (!child->leaf) {
        right->children.assign(child->children.begin() + t, child->children.end());
        child->children.resize(t);
    }
    
    parent->entries.insert(parent->entries.begin() + idx, mid_entry);
    parent->children.insert(parent->children.begin() + idx + 1, right);
}

void BTree::insert_nonfull(BTreeNode* node, const NormKey& key, Rowid rowid) {
    if (node->leaf) {
        auto entry = std::make_pair(key, rowid);
        auto it = std::lower_bound(node->entries.begin(), node->entries.end(), entry,
            [](const auto& a, const auto& b) {
                return key_less(a.first, b.first) || 
                      (!key_less(b.first, a.first) && a.second < b.second);
            });
        node->entries.insert(it, entry);
        return;
    }
    
    size_t i = 0;
    for (; i < node->entries.size(); i++) {
        if (key_less(key, node->entries[i].first)) break;
    }
    
    if (node->children[i]->entries.size() == 2 * t - 1) {
        split_child(node, i);
        if (!key_less(key, node->entries[i].first)) {
            i++;
        }
    }
    
    insert_nonfull(node->children[i], key, rowid);
}

void BTree::insert(const Value& key, Rowid rowid) {
    NormKey nkey = normalize(key);
    
    if (root->entries.size() == 2 * t - 1) {
        BTreeNode* new_root = new BTreeNode(false);
        new_root->children.push_back(root);
        split_child(new_root, 0);
        root = new_root;
    }
    
    insert_nonfull(root, nkey, rowid);
    size_++;
}

void BTree::search_node(BTreeNode* node, const NormKey& key, std::vector<Rowid>& out) const {
    size_t lo = 0, hi = 0;
    
    for (size_t i = 0; i < node->entries.size(); i++) {
        if (key_less(node->entries[i].first, key)) {
            lo = i + 1;
        }
        if (!key_less(key, node->entries[i].first)) {
            hi = i + 1;
        }
    }
    
    for (size_t i = lo; i < hi && i < node->entries.size(); i++) {
        if (!key_less(node->entries[i].first, key) && !key_less(key, node->entries[i].first)) {
            out.push_back(node->entries[i].second);
        }
    }
    
    if (!node->leaf) {
        for (size_t i = lo; i <= hi && i < node->children.size(); i++) {
            search_node(node->children[i], key, out);
        }
    }
}

std::vector<Rowid> BTree::search(const Value& key) const {
    std::vector<Rowid> result;
    search_node(root, normalize(key), result);
    return result;
}

void BTree::range_scan_node(BTreeNode* node, const NormKey* low, const NormKey* high,
                            bool low_inc, bool high_inc, std::vector<Rowid>& out) const {
    for (size_t i = 0; i <= node->entries.size(); i++) {
        if (!node->leaf && i < node->children.size()) {
            bool skip = false;
            if (i < node->entries.size()) {
                skip = below_low(node->entries[i].first, low, low_inc);
            }
            if (i > 0) {
                skip = skip || above_high(node->entries[i-1].first, high, high_inc);
            }
            if (!skip) {
                range_scan_node(node->children[i], low, high, low_inc, high_inc, out);
            }
        }
        
        if (i < node->entries.size()) {
            const auto& entry = node->entries[i];
            if (entry.first.first == 0) continue;  // Skip NULLs
            
            if (!below_low(entry.first, low, low_inc) && !above_high(entry.first, high, high_inc)) {
                out.push_back(entry.second);
            } else if (above_high(entry.first, high, high_inc)) {
                return;
            }
        }
    }
}

std::vector<Rowid> BTree::range_search(const Value* low, const Value* high,
                                       bool low_inclusive, bool high_inclusive) const {
    std::vector<Rowid> result;
    
    NormKey nlow, nhigh;
    const NormKey* plow = nullptr;
    const NormKey* phigh = nullptr;
    
    if (low) {
        nlow = normalize(*low);
        plow = &nlow;
    }
    if (high) {
        nhigh = normalize(*high);
        phigh = &nhigh;
    }
    
    range_scan_node(root, plow, phigh, low_inclusive, high_inclusive, result);
    return result;
}
