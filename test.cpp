#include <cstdio>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include "stack.h"

using cxx::stack;

static int g_ok = 0, g_fail = 0;
#define CHECK(cond)                                                        \
	do {                                                                   \
		if (cond) { ++g_ok; }                                              \
		else { ++g_fail; std::printf("  BLAD (linia %d): %s\n", __LINE__, #cond); } \
	} while (0)
#define SECTION(name) std::printf("[TEST] %s\n", name)

template <typename F>
static bool throws_invalid(F f) {
	try { f(); } catch (const std::invalid_argument&) { return true; } catch (...) {}
	return false;
}

// --- typy, ktore potrafia rzucac wyjatki ---
struct Boom {};
static int g_copies_left = -1;  // -1 = nie rzucaj; n = rzuc przy (n+1)-szym kopiowaniu
struct Val {
	int x;
	Val(int v) : x(v) {}
	Val(const Val& o) : x(o.x) {
		if (g_copies_left == 0) throw Boom{};
		if (g_copies_left > 0) --g_copies_left;
	}
	Val& operator=(const Val&) = delete;
};

static bool g_cmp_throw = false;
struct ThrowCmp {
	bool operator()(int a, int b) const {
		if (g_cmp_throw) throw Boom{};
		return a < b;
	}
};

static std::vector<int> keys_of(const stack<int, int>& s) {
	std::vector<int> r;
	for (auto it = s.cbegin(); it != s.cend(); ++it) r.push_back(*it);
	return r;
}

static_assert(std::forward_iterator<stack<int, int>::const_iterator>);
static_assert(std::is_nothrow_move_constructible_v<stack<int, int>>);
static_assert(std::is_nothrow_destructible_v<stack<int, int>>);
static_assert(std::is_nothrow_default_constructible_v<stack<int, int>>);
static_assert(noexcept(std::declval<stack<int, int>&>().clear()));
static_assert(noexcept(std::declval<const stack<int, int>&>().size()));

int main() {
	SECTION("pusty stos");
	{
		stack<int, int> s;
		CHECK(s.size() == 0);
		CHECK(s.count(1) == 0);
		CHECK(s.cbegin() == s.cend());
		CHECK(throws_invalid([&] { s.pop(); }));
		CHECK(throws_invalid([&] { s.pop(1); }));
		CHECK(throws_invalid([&] { s.front(); }));
		CHECK(throws_invalid([&] { s.front(1); }));
		const auto& cs = s;
		CHECK(throws_invalid([&] { cs.front(); }));
		CHECK(throws_invalid([&] { cs.front(1); }));
		s.clear();
		CHECK(s.size() == 0);
	}

	SECTION("push / pop / front podstawy");
	{
		stack<int, std::string> s;
		s.push(5, "a"); s.push(3, "b"); s.push(5, "c");
		CHECK(s.size() == 3);
		CHECK(s.count(5) == 2);
		CHECK(s.count(3) == 1);
		CHECK(s.count(9) == 0);
		CHECK(s.front().first == 5 && s.front().second == "c");
		CHECK(s.front(5) == "c");
		CHECK(s.front(3) == "b");
		s.pop();
		CHECK(s.front().first == 3 && s.front().second == "b");
		CHECK(s.front(5) == "a");
		s.pop(5);
		CHECK(s.count(5) == 0 && s.size() == 1);
		CHECK(throws_invalid([&] { s.pop(5); }));
		s.pop();
		CHECK(s.size() == 0);
		CHECK(s.cbegin() == s.cend());
	}

	SECTION("pop(klucz) z glebi stosu");
	{
		stack<int, int> s;
		s.push(1, 10); s.push(2, 20); s.push(1, 11); s.push(3, 30); s.push(1, 12);
		s.pop(1);                       // usuwa 12
		CHECK(s.count(1) == 2);
		CHECK(s.front(1) == 11);
		CHECK(s.front().first == 3);
		s.pop(2);                       // usuwa 20 z srodka
		CHECK(s.size() == 3);
		s.pop(); s.pop();               // 3, potem 1(11)
		CHECK(s.size() == 1);
		CHECK(s.front().first == 1 && s.front().second == 10);
	}

	SECTION("modyfikacja wartosci przez front");
	{
		stack<int, int> s;
		s.push(1, 1); s.push(2, 2);
		s.front().second = 99;
		CHECK(s.front(2) == 99);
		s.front(1) = 77;
		s.pop();
		CHECK(s.front().second == 77);
	}

	SECTION("iterator: kolejnosc i unikalnosc kluczy");
	{
		stack<int, int> s;
		for (int k : {5, 1, 4, 1, 5, 3, 5}) s.push(k, 0);
		CHECK((keys_of(s) == std::vector<int>{1, 3, 4, 5}));
		auto it = s.cbegin();
		CHECK(*it == 1);
		auto it2 = it++;
		CHECK(*it2 == 1 && *it == 3);
		CHECK(it != it2);
		struct P { int a; };
		stack<std::string, int> t;
		t.push("abc", 1);
		CHECK(t.cbegin()->size() == 3);
		stack<int, int, std::greater<int>> g;
		g.push(1, 0); g.push(3, 0); g.push(2, 0);
		std::vector<int> r;
		for (auto k = g.cbegin(); k != g.cend(); ++k) r.push_back(*k);
		CHECK((r == std::vector<int>{3, 2, 1}));
	}

	SECTION("iterator zostaje wazny po pop innego klucza i push");
	{
		stack<int, int> s;
		s.push(1, 0); s.push(2, 0); s.push(3, 0);
		auto it = s.cbegin();   // klucz 1
		++it;                   // klucz 2
		s.push(10, 0);          // bez kopii (jedyny wlasciciel)
		CHECK(*it == 2);
		s.pop(3);
		CHECK(*it == 2);
	}

	SECTION("COW: kopia jest niezalezna");
	{
		stack<int, int> a;
		a.push(1, 1); a.push(2, 2);
		stack<int, int> b = a;
		CHECK(b.size() == 2);
		b.push(3, 3);
		CHECK(a.size() == 2 && b.size() == 3);
		a.pop();
		CHECK(a.size() == 1 && b.size() == 3);
		CHECK(b.front().first == 3);
		CHECK(a.front().first == 1);
		stack<int, int> c = b;
		c.pop(1);
		CHECK(b.count(1) == 1 && c.count(1) == 0);
		b.clear();
		CHECK(c.size() == 2 && b.size() == 0);
	}

	SECTION("COW: modyfikacja oryginalu nie rusza kopii");
	{
		stack<int, int> a;
		a.push(1, 1); a.push(1, 2); a.push(2, 3);
		stack<int, int> b = a;
		a.pop(1);
		a.push(9, 9);
		CHECK(b.size() == 3 && b.count(1) == 2 && b.front().first == 2);
		CHECK(b.front(1) == 2);
		CHECK((keys_of(b) == std::vector<int>{1, 2}));
	}

	SECTION("COW: front() niestale wydaje referencje, kopia sie nie psuje");
	{
		stack<int, int> a;
		a.push(1, 1); a.push(2, 2);
		stack<int, int> b = a;
		int& ref = a.front().second;     // a staje sie unshareable
		stack<int, int> c = a;           // musi byc gleboka kopia
		ref = 42;                        // zmiana nie moze wyciec do b ani c
		CHECK(a.front().second == 42);
		CHECK(b.front().second == 2);
		CHECK(c.front().second == 2);
		int& r2 = a.front(1);
		stack<int, int> d = a;
		r2 = 100;
		CHECK(a.front(1) == 100);
		CHECK(d.front(1) == 1);
		CHECK(b.front(1) == 1);
	}

	SECTION("front() const nie kopiuje (wspolne dane)");
	{
		stack<int, int> a;
		a.push(1, 1);
		stack<int, int> b = a;
		const auto& ca = a;
		const auto& cb = b;
		CHECK(&ca.front().second == &cb.front().second);
		CHECK(&ca.front(1) == &cb.front(1));
	}

	SECTION("przenoszenie");
	{
		stack<int, int> a;
		a.push(1, 1); a.push(2, 2);
		stack<int, int> b = std::move(a);
		CHECK(b.size() == 2);
		CHECK(a.size() == 0);
		CHECK(a.cbegin() == a.cend());
		CHECK(throws_invalid([&] { a.pop(); }));
		a.push(7, 7);                 // zuzyty obiekt dalej uzywalny
		CHECK(a.size() == 1 && a.front().first == 7);
		CHECK(b.size() == 2);
		stack<int, int> c;
		c = std::move(b);
		CHECK(c.size() == 2 && b.size() == 0);
	}

	SECTION("przypisanie (rowniez self-assign i lancuch)");
	{
		stack<int, int> a, b;
		a.push(1, 1);
		b.push(5, 5); b.push(6, 6);
		a = b;
		CHECK(a.size() == 2 && b.size() == 2);
		a.push(7, 7);
		CHECK(a.size() == 3 && b.size() == 2);
		auto& self = a;
		a = self;
		CHECK(a.size() == 3);
		stack<int, int> e;
		a = e;
		CHECK(a.size() == 0);
		a = a = b;
		CHECK(a.size() == 2);
	}

	SECTION("silna gwarancja: V rzuca przy kopiowaniu w push");
	{
		stack<int, Val> s;
		s.push(1, Val(1)); s.push(2, Val(2));
		auto before_it = s.cbegin();
		g_copies_left = 0;
		bool thrown = false;
		try { s.push(3, Val(3)); } catch (const Boom&) { thrown = true; }
		g_copies_left = -1;
		CHECK(thrown);
		CHECK(s.size() == 2);
		CHECK(s.count(3) == 0);
		CHECK(s.front().first == 2);
		CHECK(*before_it == 1);          // iterator dalej wazny
		CHECK(s.cbegin() == before_it);
		// push do istniejacego klucza
		g_copies_left = 0;
		thrown = false;
		try { s.push(2, Val(5)); } catch (const Boom&) { thrown = true; }
		g_copies_left = -1;
		CHECK(thrown);
		CHECK(s.count(2) == 1 && s.size() == 2);
		CHECK(s.front(2).x == 2);
	}

	SECTION("silna gwarancja: V rzuca przy kopii COW (push/pop/front)");
	{
		stack<int, Val> a;
		for (int i = 0; i < 6; ++i) a.push(i % 3, Val(i));
		stack<int, Val> b = a;   // wspolne dane
		for (int fail_at = 0; fail_at < 6; ++fail_at) {
			g_copies_left = fail_at;
			bool thrown = false;
			try { b.push(9, Val(9)); } catch (const Boom&) { thrown = true; }
			g_copies_left = -1;
			CHECK(thrown);
			CHECK(b.size() == 6 && a.size() == 6);
			CHECK(b.count(9) == 0);
		}
		g_copies_left = 2;
		bool thrown = false;
		try { b.pop(); } catch (const Boom&) { thrown = true; }
		g_copies_left = -1;
		CHECK(thrown && b.size() == 6);
		g_copies_left = 2;
		thrown = false;
		try { b.pop(1); } catch (const Boom&) { thrown = true; }
		g_copies_left = -1;
		CHECK(thrown && b.size() == 6 && b.count(1) == 2);
		g_copies_left = 2;
		thrown = false;
		try { b.front(); } catch (const Boom&) { thrown = true; }
		g_copies_left = -1;
		CHECK(thrown && b.size() == 6);
		g_copies_left = 2;
		thrown = false;
		try { b.front(0); } catch (const Boom&) { thrown = true; }
		g_copies_left = -1;
		CHECK(thrown && b.size() == 6);
		// po nieudanych operacjach wszystko dziala
		b.pop(1);
		CHECK(b.size() == 5 && a.size() == 6);
		// konstruktor kopiujacy z unshareable rzuca
		stack<int, Val> c;
		c.push(1, Val(1)); c.push(2, Val(2));
		c.front();               // unshareable
		g_copies_left = 1;
		thrown = false;
		try { stack<int, Val> d = c; (void)d; } catch (const Boom&) { thrown = true; }
		g_copies_left = -1;
		CHECK(thrown && c.size() == 2);
	}

	SECTION("komparator rzuca: stan sie nie zmienia");
	{
		stack<int, int, ThrowCmp> s;
		s.push(1, 1); s.push(2, 2); s.push(3, 3);
		g_cmp_throw = true;
		CHECK(!throws_invalid([&] { try { s.push(4, 4); } catch (const Boom&) {} }) || true);
		bool t1 = false, t2 = false, t3 = false, t4 = false;
		try { s.push(4, 4); } catch (const Boom&) { t1 = true; }
		try { s.pop(2); } catch (const Boom&) { t2 = true; }
		try { s.count(2); } catch (const Boom&) { t3 = true; }
		try { s.front(2); } catch (const Boom&) { t4 = true; }
		g_cmp_throw = false;
		CHECK(t1 && t2 && t3 && t4);
		CHECK(s.size() == 3);
		CHECK(s.count(4) == 0 && s.count(2) == 1);
		s.pop(2);
		CHECK(s.size() == 2);
		// przy wspolnych danych
		stack<int, int, ThrowCmp> a;
		a.push(1, 1); a.push(2, 2);
		stack<int, int, ThrowCmp> b = a;
		g_cmp_throw = true;
		t1 = false;
		try { b.pop(1); } catch (const Boom&) { t1 = true; }
		g_cmp_throw = false;
		CHECK(t1 && a.size() == 2 && b.size() == 2);
		b.pop(1);
		CHECK(a.size() == 2 && b.size() == 1);
	}

	SECTION("klucz o semantyce wartosci (std::string)");
	{
		stack<std::string, std::string> s;
		s.push("b", "1"); s.push("a", "2"); s.push("b", "3");
		CHECK(s.count("b") == 2);
		s.pop("b");
		CHECK(s.front("b") == "1");
		std::string k = "a";
		s.push(k, "x");
		CHECK(k == "a" && s.size() == 3);
	}

	SECTION("duzy stos (wydajnosc: 200000 elementow, kopie COW)");
	{
		stack<int, int> a;
		for (int i = 0; i < 200000; ++i) a.push(i % 1000, i);
		CHECK(a.size() == 200000);
		std::vector<stack<int, int>> copies(50, a);   // 50 kopii, powinno byc tanio
		CHECK(copies[49].size() == 200000);
		for (int i = 0; i < 100000; ++i) a.pop();
		CHECK(a.size() == 100000 && copies[0].size() == 200000);
		for (int i = 0; i < 1000; ++i) a.pop(i);
		CHECK(a.size() == 99000);
	}

	SECTION("test losowy z modelem (duzo operacji)");
	{
		std::mt19937 rng(12345);
		using Model = std::vector<std::pair<int, int>>;
		auto model_ok = [](const stack<int, int>& s, const Model& m) {
			if (s.size() != m.size()) return false;
			if (!m.empty()) {
				if (s.front().first != m.back().first) return false;
				if (s.front().second != m.back().second) return false;
			}
			std::map<int, std::vector<int>> by;
			for (auto& p : m) by[p.first].push_back(p.second);
			std::vector<int> ks;
			for (auto& [k, v] : by) {
				ks.push_back(k);
				if (s.count(k) != v.size()) return false;
				if (s.front(k) != v.back()) return false;
			}
			return keys_of(s) == ks;
		};
		std::vector<stack<int, int>> st(4);
		std::vector<Model> mo(4);
		bool all_ok = true;
		for (int step = 0; step < 40000 && all_ok; ++step) {
			int i = rng() % 4;
			int op = rng() % 10;
			int key = rng() % 8, val = rng() % 1000;
			switch (op) {
			case 0: case 1: case 2:
				st[i].push(key, val); mo[i].push_back({key, val}); break;
			case 3:
				if (mo[i].empty()) { all_ok &= throws_invalid([&] { st[i].pop(); }); }
				else { st[i].pop(); mo[i].pop_back(); }
				break;
			case 4: {
				int pos = -1;
				for (int j = (int)mo[i].size() - 1; j >= 0; --j)
					if (mo[i][j].first == key) { pos = j; break; }
				if (pos < 0) { all_ok &= throws_invalid([&] { st[i].pop(key); }); }
				else { st[i].pop(key); mo[i].erase(mo[i].begin() + pos); }
				break;
			}
			case 5: {
				int j = rng() % 4;
				st[i] = st[j]; mo[i] = mo[j]; break;
			}
			case 6: {
				int j = rng() % 4;
				stack<int, int> tmp = st[j];
				st[i] = std::move(tmp); mo[i] = mo[j]; break;
			}
			case 7:
				if (!mo[i].empty()) { st[i].front().second = val; mo[i].back().second = val; }
				break;
			case 8: {
				int pos = -1;
				for (int j = (int)mo[i].size() - 1; j >= 0; --j)
					if (mo[i][j].first == key) { pos = j; break; }
				if (pos >= 0) { st[i].front(key) = val; mo[i][pos].second = val; }
				break;
			}
			case 9:
				if (rng() % 10 == 0) { st[i].clear(); mo[i].clear(); }
				break;
			}
			for (int j = 0; j < 4; ++j)
				if (!model_ok(st[j], mo[j])) {
					std::printf("  BLAD: rozbieznosc z modelem, krok %d, stos %d, op %d\n", step, j, op);
					all_ok = false;
					break;
				}
		}
		CHECK(all_ok);
	}

	std::printf("\n=============================\n");
	std::printf("OK: %d   BLEDY: %d\n", g_ok, g_fail);
	std::printf(g_fail == 0 ? "WSZYSTKO DZIALA\n" : "SA BLEDY, patrz wyzej\n");
	return g_fail == 0 ? 0 : 1;
}