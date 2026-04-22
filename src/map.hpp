/**
* implement a container like std::map
*/
#ifndef SJTU_MAP_HPP
#define SJTU_MAP_HPP

#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {

template<class Key, class T, class Compare = std::less<Key>>
class map {
  public:
   typedef pair<const Key, T> value_type;

  private:
   struct Node {
       value_type kv;
       Node *left, *right, *parent;
       unsigned pri;
       Node(const value_type &v, unsigned p, Node *par) : kv(v), left(nullptr), right(nullptr), parent(par), pri(p) {}
   };

   Node *root = nullptr;
   size_t sz = 0;
   Compare comp;

   static unsigned rng() {
       static unsigned s = 2463534242u;
       s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s;
   }

   static Node *min_node(Node *x) { while (x && x->left) x = x->left; return x; }
   static Node *max_node(Node *x) { while (x && x->right) x = x->right; return x; }

   void rotate_left(Node *x) {
       Node *y = x->right;
       x->right = y->left; if (y->left) y->left->parent = x;
       y->parent = x->parent;
       if (!x->parent) root = y; else if (x->parent->left == x) x->parent->left = y; else x->parent->right = y;
       y->left = x; x->parent = y;
   }
   void rotate_right(Node *x) {
       Node *y = x->left;
       x->left = y->right; if (y->right) y->right->parent = x;
       y->parent = x->parent;
       if (!x->parent) root = y; else if (x->parent->left == x) x->parent->left = y; else x->parent->right = y;
       y->right = x; x->parent = y;
   }

   void rebalance_up(Node *x) {
       while (x->parent && x->parent->pri < x->pri) {
           if (x->parent->right == x) rotate_left(x->parent);
           else rotate_right(x->parent);
       }
   }

   void insert_node(const value_type &v, Node *&res) {
       if (!root) { root = new Node(v, rng(), nullptr); sz++; res = root; return; }
       Node *cur = root, *par = nullptr;
       while (cur) {
           if (comp(v.first, cur->kv.first)) par = cur, cur = cur->left;
           else if (comp(cur->kv.first, v.first)) par = cur, cur = cur->right;
           else { res = cur; return; }
       }
       Node *n = new Node(v, rng(), par);
       if (comp(v.first, par->kv.first)) par->left = n; else par->right = n;
       res = n; sz++;
       rebalance_up(n);
   }

   void erase_node(Node *z) {
       while (z->left && z->right) {
           if (z->left->pri > z->right->pri) rotate_right(z);
           else rotate_left(z);
       }
       Node *child = z->left ? z->left : z->right;
       if (child) child->parent = z->parent;
       if (!z->parent) root = child;
       else if (z->parent->left == z) z->parent->left = child;
       else z->parent->right = child;
       delete z; sz--;
   }

   static void destroy(Node *x) { if (!x) return; destroy(x->left); destroy(x->right); delete x; }

   static Node *clone(Node *x, Node *par) {
       if (!x) return nullptr;
       Node *n = new Node(x->kv, x->pri, par);
       n->left = clone(x->left, n);
       n->right = clone(x->right, n);
       return n;
   }

   Node *find_node(const Key &key) const {
       Node *cur = root;
       while (cur) {
           if (comp(key, cur->kv.first)) cur = cur->left;
           else if (comp(cur->kv.first, key)) cur = cur->right;
           else return cur;
       }
       return nullptr;
   }

   void increment(Node *&n) const {
       if (n == nullptr) throw invalid_iterator();
       if (n->right) { n = min_node(n->right); return; }
       const Node *cur = n;
       const Node *par = cur->parent;
       while (par && par->right == cur) { cur = par; par = par->parent; }
       n = const_cast<Node*>(par);
   }
   void decrement(Node *&n) const {
       if (n == nullptr) { if (sz == 0) throw invalid_iterator(); n = max_node(root); return; }
       if (n->left) { n = max_node(n->left); return; }
       const Node *cur = n;
       const Node *par = cur->parent;
       while (par && par->left == cur) { cur = par; par = par->parent; }
       if (!par) throw invalid_iterator();
       n = const_cast<Node*>(par);
   }

  public:
   class const_iterator;
   class iterator {
      friend class map;
      private:
       const map *owner;
       Node *node;
      public:
       iterator() : owner(nullptr), node(nullptr) {}
       iterator(const iterator &other) : owner(other.owner), node(other.node) {}

       iterator operator++(int) { if (!owner || !node) throw invalid_iterator(); iterator tmp(*this); owner->increment(node); return tmp; }
       iterator &operator++() { if (!owner || !node) throw invalid_iterator(); owner->increment(node); return *this; }
       iterator operator--(int) { if (!owner) throw invalid_iterator(); iterator tmp(*this); owner->decrement(node); return tmp; }
       iterator &operator--() { if (!owner) throw invalid_iterator(); owner->decrement(node); return *this; }

       value_type &operator*() const { if (!node) throw invalid_iterator(); return node->kv; }
       value_type *operator->() const noexcept { return &node->kv; }

       bool operator==(const iterator &rhs) const { return owner == rhs.owner && node == rhs.node; }
       bool operator!=(const iterator &rhs) const { return !(*this == rhs); }
       bool operator==(const const_iterator &rhs) const;
       bool operator!=(const const_iterator &rhs) const;
   };

   class const_iterator {
      friend class map;
      private:
       const map *owner;
       const Node *node;
      public:
       const_iterator() : owner(nullptr), node(nullptr) {}
       const_iterator(const const_iterator &other) : owner(other.owner), node(other.node) {}
       const_iterator(const iterator &other) : owner(other.owner), node(other.node) {}

       const_iterator operator++(int) { if (!owner || !node) throw invalid_iterator(); const_iterator tmp(*this); Node *t = const_cast<Node*>(node); owner->increment(t); node = t; return tmp; }
       const_iterator &operator++() { if (!owner || !node) throw invalid_iterator(); Node *t = const_cast<Node*>(node); owner->increment(t); node = t; return *this; }
       const_iterator operator--(int) { if (!owner) throw invalid_iterator(); const_iterator tmp(*this); Node *t = const_cast<Node*>(node); owner->decrement(t); node = t; return tmp; }
       const_iterator &operator--() { if (!owner) throw invalid_iterator(); Node *t = const_cast<Node*>(node); owner->decrement(t); node = t; return *this; }

       const value_type &operator*() const { if (!node) throw invalid_iterator(); return node->kv; }
       const value_type *operator->() const noexcept { return &node->kv; }

       bool operator==(const const_iterator &rhs) const { return owner == rhs.owner && node == rhs.node; }
       bool operator!=(const const_iterator &rhs) const { return !(*this == rhs); }
       bool operator==(const iterator &rhs) const { return owner == rhs.owner && node == rhs.node; }
       bool operator!=(const iterator &rhs) const { return !(*this == rhs); }
   };

   iterator begin() { iterator it; it.owner = this; it.node = min_node(root); return it; }
   const_iterator cbegin() const { const_iterator it; it.owner = this; it.node = min_node(root); return it; }
   iterator end() { iterator it; it.owner = this; it.node = nullptr; return it; }
   const_iterator cend() const { const_iterator it; it.owner = this; it.node = nullptr; return it; }

   map() : root(nullptr), sz(0), comp(Compare()) {}
   map(const map &other) : root(clone(other.root, nullptr)), sz(other.sz), comp(other.comp) {}
   map &operator=(const map &other) { if (this == &other) return *this; clear(); comp = other.comp; root = clone(other.root, nullptr); sz = other.sz; return *this; }
   ~map() { clear(); }

   bool empty() const { return sz == 0; }
   size_t size() const { return sz; }
   void clear() { destroy(root); root = nullptr; sz = 0; }

   T &at(const Key &key) { Node *n = find_node(key); if (!n) throw index_out_of_bound(); return n->kv.second; }
   const T &at(const Key &key) const { Node *n = const_cast<map*>(this)->find_node(key); if (!n) throw index_out_of_bound(); return n->kv.second; }

   T &operator[](const Key &key) { Node *n = find_node(key); if (!n) { Node *res = nullptr; insert_node(value_type(key, T()), res); n = res; } return n->kv.second; }
   const T &operator[](const Key &key) const { Node *n = const_cast<map*>(this)->find_node(key); if (!n) throw index_out_of_bound(); return n->kv.second; }

   pair<iterator, bool> insert(const value_type &value) { Node *exist = find_node(value.first); if (exist) { iterator it; it.owner = this; it.node = exist; return pair<iterator, bool>(it, false); } Node *res = nullptr; insert_node(value, res); iterator it; it.owner = this; it.node = res; return pair<iterator, bool>(it, true); }

   void erase(iterator pos) { if (pos.owner != this || pos.node == nullptr) throw invalid_iterator(); erase_node(pos.node); }

   size_t count(const Key &key) const { return find_node(key) ? 1 : 0; }

   iterator find(const Key &key) { iterator it; it.owner = this; it.node = find_node(key); if (!it.node) it = end(); return it; }
   const_iterator find(const Key &key) const { const_iterator it; it.owner = this; it.node = const_cast<map*>(this)->find_node(key); if (!it.node) it = cend(); return it; }
};

template<class Key, class T, class Compare>
bool map<Key, T, Compare>::iterator::operator==(const const_iterator &rhs) const { return owner == rhs.owner && node == rhs.node; }

template<class Key, class T, class Compare>
bool map<Key, T, Compare>::iterator::operator!=(const const_iterator &rhs) const { return !(*this == rhs); }

}

#endif
