# Concurrency Exam — Answers

Reference program: `soal_3.cpp`

---

## i) Why the program oversells tickets (5 pts)

### What happens

All 8 buyer threads execute `if (stock > 0)` **before any thread has decremented** `stock`,
because the 500 ms "payment" sleep sits between the check and the decrement. Every thread
therefore passes the check (stock is still 5), and afterwards every thread performs
`stock = stock - 1`. The final value is `5 - 8 = -3` and `sold = 8` — 8 tickets sold from
an inventory of 5.

### Three ingredients of a race condition

A race condition occurs when a program's correctness depends on the relative timing
(interleaving) of threads. It needs three ingredients:

1. **Shared mutable state** — data accessed by more than one thread, where at least one
   access is a write.
   *In the code:* the global variables `stock` and `sold` (file scope) are read and written
   by all 8 threads created in `main`.

2. **Concurrent access / interleaving** — two or more threads can be inside the relevant
   code at the same time, and the scheduler may interleave their operations arbitrarily.
   *In the code:* `main` launches 8 threads at once
   (`buyers.emplace_back(buy, i)` in a loop); each runs `buy` simultaneously. The
   `sleep_for(500ms)` deliberately widens the window so that the interleaving is almost
   guaranteed.

3. **At least one compound, non-atomic operation without synchronization** — a
   read-modify-write (or check-then-act) sequence performed with no mutex/atomic
   protection, so it can be split apart by a context switch.
   *In the code:* `stock = stock - 1` is really **read `stock`, subtract 1, write `stock`**
   (three steps), and `if (stock > 0) ... stock = stock - 1` is a **check-then-act**
   sequence. Neither is protected by any lock, and the operations on `sold` are equally
   unprotected.

### The critical section

The **critical section** is the code region that accesses the shared variables and must be
executed by at most one thread at a time. Here it is the whole check-then-act block inside
`buy`:

```cpp
if (stock > 0) {          // READ of shared state  ─┐
    std::this_thread::sleep_for(500ms);             ├── critical section
    stock = stock - 1;    // READ-MODIFY-WRITE       │   (needs mutual exclusion)
    sold++;               // READ-MODIFY-WRITE      ─┘
}
```

The check `stock > 0` **must be inside** the critical section too — locking only the
decrement would still let all 8 threads pass the check first.

---

## ii) Fixed `buy` with `std::mutex` and `std::lock_guard` (6 pts)

```cpp
std::mutex stock_mutex;          // protects stock and sold

void buy(int id) {
    std::lock_guard<std::mutex> g(stock_mutex);   // acquire lock (RAII)
    if (stock > 0) {                              // check  ─┐
        std::this_thread::sleep_for(500ms);       // payment ├── all inside the lock
        stock = stock - 1;                        // act     │
        sold++;                                   //         ─┘
    }
}   // g's destructor releases the lock here, on every exit path
```

Now the check and the act form one atomic sequence with respect to other buyers: a second
thread cannot observe "stock > 0" between a thread's check and its decrement. Result:
exactly 5 tickets are sold and `stock = 0, sold = 5`.

`std::lock_guard` is RAII: the mutex is locked in the constructor and unlocked in the
destructor when `g` goes out of scope — even if an exception is thrown — so no code path
can forget to unlock.

### What happens to a thread that reaches the lock while it is held

Using the thread states **New, Runnable, Running, Blocked, Finished**:

1. **New** — `main` creates the thread (`buyers.emplace_back`); the thread exists but has
   not started.
2. **Runnable** — the thread is ready to run and waits for the OS scheduler to give it a
   CPU core.
3. **Running** — the scheduler dispatches it; it executes `buy` and reaches
   `lock_guard`'s constructor.
4. **Blocked** — if another thread currently holds `stock_mutex`, `lock()` cannot succeed,
   so the thread **blocks**: it leaves the Running state and is removed from the runnable
   queue. It consumes no CPU while waiting (unlike spin-waiting).
5. When the holding thread's `lock_guard` is destroyed and the mutex is released, the
   waiting thread becomes **Runnable** again. When the scheduler next dispatches it, it is
   **Running**, atomically acquires the mutex, and only then performs the check-then-act.
6. **Finished** — after `buy` returns (and `g` has released the lock), the thread
   terminates; `join()` in `main` reaps it.

So at most one thread is *Running inside the critical section* at any instant; the others
are **Blocked** on the mutex.

---

## iii) Why `std::atomic<int> stock` alone does not fix `buy` (3 pts)

`std::atomic<int>` makes each **individual** operation on `stock` (load, store, `--`)
atomic and free of data races: `stock = stock - 1` will no longer lose updates or read
garbage.

But the bug is not inside `stock--` — it is in the **check-then-act sequence**:

```cpp
if (stock > 0) {              // atomic load  ──┐
    sleep_for(500ms);         // 500 ms gap!    ├── still two (three) separate operations
    stock = stock - 1;        // atomic RMW    ──┘
}
```

These are still **two separate atomic operations** with a 500 ms gap between them. All 8
threads can atomically read `5 > 0`, and then all 8 can atomically decrement — ending at
`-3` exactly as before. Atomics guarantee *atomicity of single operations*, not *mutual
exclusion over a compound operation*.

To fix it you must either protect the whole check-then-act with a mutex (solution ii), or
replace it with a single atomic compare-and-swap loop, e.g.
`stock.compare_exchange_weak(...)` — an atomic *compound* operation.

---

## iv) Why Part 2 freezes: deadlock (6 pts)

### The problem

**Deadlock** (specifically a *circular-wait* deadlock between the two account mutexes).

`main` starts a payment `transfer(customer → venue, 100)` and a refund
`transfer(venue → customer, 50)` at the same time. Each `transfer` locks `from.m`, sleeps
1 s (guaranteeing the overlap), then locks `to.m`. Thread t1 ends up holding
`customer.m` and waiting for `venue.m`, while t2 holds `venue.m` and waits for
`customer.m`. Neither can proceed, neither releases its lock, and `join()` never returns —
the second line is never printed.

### The four Coffman conditions, all present in `transfer`

| # | Condition | Where it appears in `transfer` |
|---|-----------|--------------------------------|
| 1 | **Mutual exclusion** | Each `Account` has its own `std::mutex m`, and `lock_guard` holds it *exclusively* — only one thread may own `from.m` / `to.m` at a time. |
| 2 | **Hold and wait** | `std::lock_guard<std::mutex> g1(from.m);` acquires the first mutex and *keeps holding it* while the thread then waits for `to.m` (the `sleep_for(1000ms)` between the two locks makes the overlap certain). |
| 3 | **No preemption** | A `std::mutex` cannot be forcibly taken from its owner; it is released only by its owner (here: when `g1`/`g2` go out of scope). So t2 cannot grab `venue.m` back from t1. |
| 4 | **Circular wait** | With the two calls in `main`: t1 holds `customer.m` → waits for `venue.m`; t2 holds `venue.m` → waits for `customer.m`. The waits form a cycle. |

All four must hold simultaneously for the deadlock — and with the 1 s sleep they do.

### Two ways to prevent it

**1. Lock both mutexes at once with `std::scoped_lock` (breaks "circular wait"):**

```cpp
void transfer(Account& from, Account& to, int amount) {
    std::scoped_lock g(from.m, to.m);   // acquires BOTH mutexes atomically (deadlock-free)
    from.balance -= amount;
    to.balance   += amount;
}
```

`std::scoped_lock` with two mutexes uses a deadlock-avoidance algorithm internally
(equivalent to `std::lock`): it either acquires both locks or holds none, so no thread ever
waits for a second lock while holding the first. Result (order doesn't matter):
`customer = 950, venue = 50`.

**2. Impose one global lock ordering (breaks "circular wait"):** always lock the accounts
in the same order, e.g. by address:

```cpp
void transfer(Account& from, Account& to, int amount) {
    if (&from < &to) {
        std::lock_guard<std::mutex> g1(from.m);
        std::lock_guard<std::mutex> g2(to.m);
        from.balance -= amount;
        to.balance   += amount;
    } else {
        std::lock_guard<std::mutex> g1(to.m);
        std::lock_guard<std::mutex> g2(from.m);
        from.balance -= amount;
        to.balance   += amount;
    }
}
```

Since every thread acquires the lower-addressed mutex first, two threads can never hold
each other's first lock while waiting for the other's — the cycle cannot form.
(Equivalent alternative: `std::lock(g1, g2)` followed by `lock_guard(..., std::adopt_lock)`.)

*(Any single one of the four conditions can be attacked — e.g. "hold and wait" by grabbing
both locks before touching either account — but the two solutions above are the standard
ones.)*

---

## Complete corrected program

```cpp
#include <chrono>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>
using namespace std::chrono;

struct Account {
    int balance;
    std::mutex m;
};

int stock = 5;
int sold  = 0;
Account customer{1000};
Account venue{0};

std::mutex stock_mutex;                       // NEW: protects stock and sold

void buy(int id) {
    std::lock_guard<std::mutex> g(stock_mutex);   // NEW: whole check-then-act is atomic
    if (stock > 0) {
        std::this_thread::sleep_for(500ms);
        stock = stock - 1;
        sold++;
    }
}

void transfer(Account& from, Account& to, int amount) {
    std::scoped_lock g(from.m, to.m);             // NEW: both locks atomically, no deadlock
    std::this_thread::sleep_for(1000ms);
    from.balance -= amount;
    to.balance   += amount;
}

int main() {
    std::vector<std::thread> buyers;
    for (int i = 0; i < 8; i++)
        buyers.emplace_back(buy, i);
    for (auto& t : buyers) t.join();
    std::cout << "stock = " << stock << ", sold = " << sold << "\n";   // stock = 0, sold = 5

    std::thread t1(transfer, std::ref(customer), std::ref(venue), 100);
    std::thread t2(transfer, std::ref(venue), std::ref(customer), 50);
    t1.join();
    t2.join();
    std::cout << "customer = " << customer.balance
              << ", venue = " << venue.balance << "\n";                // customer = 950, venue = 50
}
```

Expected output:

```
stock = 0, sold = 5
customer = 950, venue = 50
```
