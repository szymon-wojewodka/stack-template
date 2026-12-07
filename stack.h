#ifndef STACK_H
#define STACK_H

#include <cstddef>
#include <functional>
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
  // TODO
};

}  // namespace cxx

#endif  // STACK_H
