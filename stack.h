#ifndef STACK_H
#define STACK_H

#include <cstddef>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <stdexcept>
#include <utility>

namespace cxx {
template <typename K, typename V, typename C = std::less<K>>
class stack {
 public:
  class const_iterator {
    // TODO
  };

  // O(1)
  stack() {
    // TODO
  }
  stack(const stack&) {
    // TODO
  }
  stack(stack&&) noexcept {
    // TODO
  }
  ~stack() {
    // TODO
  }

  // O(1) + previous data deletion
  stack& operator=(stack) {
    // TODO
  }

  // O(log n)
  void push(const K&, const V&) {
    // TODO
  }

  // O(log n), throws std::invalid_argument
  void pop() {
    // TODO
  }
  void pop(const K&) {
    // TODO
  }

  // O(1), throws std::invalid_argument
  std::pair<const K&, V&> front() {
    // TODO
  }
  std::pair<const K&, const V&> front() const {
    // TODO
  }

  // O(log n), throws std::invalid_argument
  V& front(const K&) {
    // TODO
  }
  const V& front(const K&) const {
    // TODO
  }

  // O(1)
  std::size_t size() const noexcept {
    // TODO
  }

  // O(log n)
  std::size_t count(const K&) const {
    // TODO
  }

  // O(n)
  void clear() noexcept {
    // TODO
  }

  const_iterator cbegin() const noexcept {
    // TODO
  }

  const_iterator cend() const noexcept {
    // TODO
  }

 private:
  // Stack is implemented as a map (ordered by K, respecting no key duplication
  // requirement). Each entry in map is a list of values associated with the
  // key,
  // + it's iterator to the main list. Main list (of iterators to map) holds
  // order of pushing elements (so all methods can work in said complexity)
  struct entry;
  using key_map = std::map<K, std::list<entry>, C>;
  using order_list = std::list<typename key_map::iterator>;
  struct entry {
    V value;
    typename order_list::iterator iter;
  };
  key_map _data;
  order_list _iterator_list;
};

}  // namespace cxx

#endif  // STACK_H
