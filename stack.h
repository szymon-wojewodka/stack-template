#ifndef STACK_H
#define STACK_H

#include <cstddef>
#include <functional>
#include <iterator>
#include <list>
#include <map>
#include <memory>
#include <stdexcept>
#include <utility>

namespace cxx {
template <typename K, typename V, typename C = std::less<K>>
class stack {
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

	// All state that copies of a stack share. The two structures point into
	// each other, so the default copy would be wrong: only copy() copies.
	struct data {
		key_map by_key;
		order_list order;
		data() = default;
		data(const data&) = delete;
		data& operator=(const data&) = delete;

		// O(log n). If a step throws, the catch blocks
		// undo the earlier steps, so the structure is unchanged.
		void push(const K& key, const V& val) {
			auto [map_iter, inserted] = by_key.try_emplace(key);
			try {
				order.push_back(map_iter);
				try {
					map_iter->second.emplace_back(val, --order.end());
				} catch (...) {
					order.pop_back();
					throw;
				}
			} catch (...) {
				if (inserted) {
					by_key.erase(map_iter);
				}
				throw;
			}
		}

		// O(1), requires non-empty stack (checked in stack::pop).
		// noexcept: only pop_back and erase, which do not copy elements.
		void pop() noexcept {
			auto iter = order.back();
			iter->second.pop_back();
			if (iter->second.empty()) {
				by_key.erase(iter);
			}
			order.pop_back();
		}

		// O(1), requires a valid iterator into by_key (found in stack::pop).
		// noexcept: no key comparisons happen here.
		void pop(typename key_map::iterator map_iter) noexcept {
			auto iter = map_iter->second.back().iter;
			map_iter->second.pop_back();
			if (map_iter->second.empty()) {
				by_key.erase(map_iter);
			}
			order.erase(iter);
		}

		// O(n log n). Rebuilds the structure by pushing elements from the
		// bottom of the stack to the top, so all iterators point into the
		// new objects. result is local, *this is only read.
		std::shared_ptr<data> copy() const {
			auto result = std::make_shared<data>();
			// For each key: which of its values is the next one to copy.
			std::map<const K*, typename std::list<entry>::const_iterator> cursor;
			for (const auto& map_iter : order) {
				auto [it, inserted] =
					cursor.try_emplace(&map_iter->first, map_iter->second.cbegin());
				result->push(map_iter->first, it->second->value);
				++it->second;
			}
			return result;
		}
	};

public:
	class const_iterator {
	public:
		using value_type = K;
		using difference_type = std::ptrdiff_t;
		using iterator_category = std::forward_iterator_tag;
		using pointer = const K*;
		using reference = const K&;

		const_iterator() = default;

		const K& operator*() const noexcept { return map_iter->first; }

		const K* operator->() const noexcept { return &map_iter->first; }

		const_iterator& operator++() noexcept {
			++map_iter;
			return *this;
		}

		const_iterator operator++(int) noexcept {
			const_iterator result = *this;
			++*this;
			return result;
		}

		bool operator==(const const_iterator& other) const noexcept = default;

		friend class stack;

	private:
		typename key_map::const_iterator map_iter{};
		const_iterator(typename key_map::const_iterator given_map_iter) noexcept
			: map_iter(given_map_iter) {}
	};

	// O(1). Empty stack (ptr == nullptr) gives two default iterators, which
	// are equal, so cbegin() == cend().
	const_iterator cbegin() const noexcept {
		return ptr ? const_iterator(ptr->by_key.cbegin()) : const_iterator();
	}

	const_iterator cend() const noexcept {
		return ptr ? const_iterator(ptr->by_key.cend()) : const_iterator();
	}

	// O(1), does not allocate: nullptr means an empty stack.
	stack() noexcept = default;

	// O(1) normally (shares data), O(n log n) when the source is unshareable.
	// Strong guarantee: if copy() throws, no object is created, and the
	// source is untouched (only read).
	stack(const stack& other) : ptr(other.ptr) {
		if (other.unshareable && other.ptr) {
			ptr = other.ptr->copy();
		}
	}

	// O(1), noexcept: shared_ptr move leaves other.ptr == nullptr (empty,
	// consistent state). The flag travels with the data, because references
	// given out earlier still point into it.
	stack(stack&& other) noexcept
		: ptr(std::move(other.ptr)), unshareable(other.unshareable) {
		other.unshareable = false;
	}

	// O(1) + destruction of the data if this was the last owner.
	// shared_ptr frees memory, so no leaks.
	~stack() noexcept = default;

	// O(1) + destruction of the overwritten data (copy-and-swap).
	// The argument is built by the copy/move constructor before entering,
	// so any exception happens before this object is touched (strong).
	stack& operator=(stack other) noexcept {
		ptr.swap(other.ptr);
		std::swap(unshareable, other.unshareable);
		return *this;
	}

	// O(log n), O(n log n) if the data is shared (copy). Strong guarantee:
	// everything that can throw happens on target, and ptr is replaced
	// only after success (shared_ptr assignment does not throw).
	void push(const K& key, const V& val) {
		auto target = prepare();
		target->push(key, val);
		ptr = target;
		unshareable = false;
	}

	// O(log n), throws std::invalid_argument. Strong guarantee: validation
	// comes first (no needless copying), prepare() may throw but changes
	// nothing, and data::pop is noexcept.
	void pop() {
		if (!ptr || ptr->order.empty()) {
			throw std::invalid_argument("Pusty stos.");
		}
		auto target = prepare();
		target->pop();
		ptr = target;
		unshareable = false;
	}

	// O(log n), throws std::invalid_argument. Same scheme as pop(). The key
	// is searched again in target, because after a copy the iterator found
	// in ptr points into the old structure. find may throw (comparator),
	// but nothing has been modified yet.
	void pop(const K& key) {
		if (!ptr || ptr->by_key.find(key) == ptr->by_key.end()) {
			throw std::invalid_argument("Nie ma takiego klucza na stosie.");
		}
		auto target = prepare();
		target->pop(target->by_key.find(key));
		ptr = target;
		unshareable = false;
	}

	// O(1), O(n log n) if the data is shared. Throws std::invalid_argument.
	// Non-const version gives out a modifiable reference, so the data is
	// detached and the stack becomes unshareable (its copies are deep).
	std::pair<const K&, V&> front() {
		if (!ptr || ptr->order.empty()) {
			throw std::invalid_argument("Nie ma elementu na stosie.");
		}
		auto target = prepare();
		ptr = target;
		unshareable = true;
		auto iter = ptr->order.back();
		return {iter->first, iter->second.back().value};
	}

	// O(1), only reads, so it never copies. Throws std::invalid_argument.
	std::pair<const K&, const V&> front() const {
		if (!ptr || ptr->order.empty()) {
			throw std::invalid_argument("Nie ma elementu na stosie.");
		}
		auto iter = ptr->order.back();
		return {iter->first, iter->second.back().value};
	}

	// O(log n), O(n log n) if the data is shared. Throws
	// std::invalid_argument. find (may throw) is done before the commit.
	V& front(const K& key) {
		if (!ptr || ptr->by_key.find(key) == ptr->by_key.end()) {
			throw std::invalid_argument("Nie ma takiego klucza na stosie.");
		}
		auto target = prepare();
		auto iter = target->by_key.find(key);
		ptr = target;
		unshareable = true;
		return iter->second.back().value;
	}

	// O(log n), only reads. Throws std::invalid_argument.
	const V& front(const K& key) const {
		if (!ptr) {
			throw std::invalid_argument("Nie ma takiego klucza na stosie.");
		}
		auto iter = ptr->by_key.find(key);
		if (iter == ptr->by_key.end()) {
			throw std::invalid_argument("Nie ma takiego klucza na stosie.");
		}
		return iter->second.back().value;
	}

	// O(1)
	std::size_t size() const noexcept { return ptr ? ptr->order.size() : 0; }

	// O(log n)
	std::size_t count(const K& key) const {
		if (!ptr) {
			return 0;
		}
		auto iter = ptr->by_key.find(key);
		if (iter == ptr->by_key.end()) {
			return 0;
		}
		return iter->second.size();
	}

	// O(n) (destruction of the data if this was the last owner), never
	// throws: nothing is copied, we only let go of the data.
	void clear() noexcept {
		ptr.reset();
		unshareable = false;
	}

private:
	// Returns data that can be modified without disturbing other owners:
	// new empty data (empty stack), a deep copy (data is shared) or ptr
	// itself (we are the only owner). Does not change *this: the caller
	// stores the result in ptr only after a successful modification.
	std::shared_ptr<data> prepare() const {
		if (!ptr) {
			return std::make_shared<data>();
		}
		if (ptr.use_count() > 1) {
			return ptr->copy();
		}
		return ptr;
	}

	std::shared_ptr<data> ptr;  // nullptr == empty stack
	bool unshareable = false;   // true after non-const front(): never share
};

} // namespace cxx

#endif // STACK_H