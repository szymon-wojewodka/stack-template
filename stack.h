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

		// O(log n), requires non-empty stack (checked in stack::pop).
		// noexcept: only pop_back and erase, which do not copy elements.
		void pop() noexcept {
			auto iter = order.back();
			iter->second.pop_back();
			if (iter->second.empty()) {
				by_key.erase(iter);
			}
			order.pop_back();
		}

		// O(log n) for find, the rest is O(1). Requires the key to exist
		// (checked in stack::pop). noexcept for the same reason as above,
		// and find only compares keys (C is assumed not to throw here).
		void pop(const K& key) noexcept {
			auto map_iter = by_key.find(key);
			auto iter = map_iter->second.back().iter;
			map_iter->second.pop_back();
			if (map_iter->second.empty()) {
				by_key.erase(map_iter);
			}
			order.erase(iter);
		}
	};

public:
	class const_iterator {
	public:
		using value_type = K;
		using difference_type = std::ptrdiff_t;
		using iterator_category = std::forward_iterator_tag;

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
		typename key_map::const_iterator map_iter;
		const_iterator(typename key_map::const_iterator given_map_iter) noexcept
			: map_iter(given_map_iter) {}
	};

	const_iterator cbegin() const noexcept {
		return const_iterator(_data.cbegin());
	}

	const_iterator cend() const noexcept { return const_iterator(_data.cend()); }

	// O(1)
	stack() noexcept = default;

	stack(const stack& other) : ptr(other.ptr) {
		if (other.unshareable && other.ptr) {
			ptr = other.ptr->copy();
		}
	}

	stack(stack&& other) noexcept
		: ptr(std::move(other.ptr)), unshareable(other.unshareable) {
		other.unshareable = false;
	}

	~stack() noexcept = default;

	// O(1) + previous data deletion
	stack& operator=(stack other) noexcept {
		ptr.swap(other.ptr);
		std::swap(unshareable, other.unshareable);
		return *this;
	}

	// O(log n)
	void push(const K& key, const V& val) {
		auto [map_iter, inserted] = _data.try_emplace(key);
		try {
			_iterator_list.push_back(map_iter);
			try {
				map_iter->second.emplace_back(val, --_iterator_list.end());
			} catch (...) {
				_iterator_list.pop_back();
				throw;
			}
		} catch (...) {
			if (inserted) {
				_data.erase(map_iter);
			}
			throw;
		}
	}

	// O(log n), throws std::invalid_argument
	void pop() {
		if (_iterator_list.empty()) {
			throw std::invalid_argument("Pusty stos.");
		}
		auto iter = _iterator_list.back();
		iter->second.pop_back();
		if (iter->second.empty()) {
			_data.erase(iter);
		}
		_iterator_list.pop_back();
	}

	void pop(const K& key) {
		auto map_iter = _data.find(key);
		if (map_iter == _data.end()) {
			throw std::invalid_argument("Nie ma takiego klucza na stosie.");
		}
		auto iter = map_iter->second.back().iter;
		map_iter->second.pop_back();
		if (map_iter->second.empty()) {
			_data.erase(map_iter);
		}
		_iterator_list.erase(iter);
	}

	// O(1), throws std::invalid_argument
	std::pair<const K&, V&> front() {
		if (_iterator_list.empty()) {
			throw std::invalid_argument("Nie ma elementu na stosie.");
		}
		auto iter = _iterator_list.back();
		return {iter->first, iter->second.back().value};
	}

	std::pair<const K&, const V&> front() const {
		if (_iterator_list.empty()) {
			throw std::invalid_argument("Nie ma elementu na stosie.");
		}
		auto iter = _iterator_list.back();
		return {iter->first, iter->second.back().value};
	}

	// O(log n), throws std::invalid_argument
	V& front(const K& key) {
		auto iter = _data.find(key);
		if (iter == _data.end()) {
			throw std::invalid_argument("Nie ma takiego klucza na stosie.");
		}
		return iter->second.back().value;
	}

	const V& front(const K& key) const {
		auto iter = _data.find(key);
		if (iter == _data.end()) {
			throw std::invalid_argument("Nie ma takiego klucza na stosie.");
		}
		return iter->second.back().value;
	}

	// O(1)
	std::size_t size() const noexcept { return _iterator_list.size(); }

	// O(log n)
	std::size_t count(const K& key) const {
		auto iter = _data.find(key);
		if (iter == _data.end()) {
			return 0;
		}
		return iter->second.size();
	}

	// O(n)
	void clear() noexcept {
		_data.clear();
		_iterator_list.clear();
	}
};

} // namespace cxx

#endif // STACK_H