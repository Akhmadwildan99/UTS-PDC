// ============================================================
//  SOAL 4a - Odd-even transposition sort PARALEL (std::thread, T thread)
//
//  Compile & run:
//    clang++ -std=c++17 -pthread soal_4_a.cpp -o soal_4_a && ./soal_4_a
//
//  CARA MEMBAGI PEKERJAAN (work division):
//  * Di setiap fase, pasangan yang dibandingkan TIDAK BERTUMPUK
//    (fase genap: (0,1),(2,3),... ; fase ganjil: (1,2),(3,4),...),
//    jadi semua compare-and-swap dalam satu fase INDEPENDEN.
//  * Pasangan ke-j (berada di i = start + 2*j) dibagi menjadi T blok
//    KONTIGU (static block partition): thread t mengerjakan pasangan
//    [m*t/T, m*(t+1)/T) di mana m = jumlah pasangan pada fase itu.
//    -> beban seimbang, akses memori lokal, minim false sharing.
//  * BARRIER di akhir setiap fase: semua thread harus menyelesaikan
//    fase dulu sebelum fase berikutnya dimulai (sinkronisasi antar fase).
//  * Thread dibuat SEKALI di awal, bukan per fase (ada 100.000 fase!).
// ============================================================

#include <algorithm>
#include <atomic>
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

// Barrier sederhana berbasis atomic (padanan std::barrier di C++20)
class Barrier {
    std::atomic<int> count{0};
    std::atomic<int> generation{0};
    int total;
public:
    explicit Barrier(int t) : total(t) {}
    void wait() {
        int gen = generation.load(std::memory_order_acquire);
        if (count.fetch_add(1, std::memory_order_acq_rel) + 1 == total) {
            count.store(0, std::memory_order_relaxed);
            generation.fetch_add(1, std::memory_order_release); // buka semua
        } else {
            while (generation.load(std::memory_order_acquire) == gen)
                std::this_thread::yield();
        }
    }
};

// Odd-even transposition sort: n phases. In each phase, compare-and-swap
// neighbour pairs: even phase (0,1), (2,3), ...   odd phase (1,2), (3,4), ...
void oddEvenSort(int* a, int n, int T) {
    Barrier barrier(T);
    std::vector<std::thread> threads;
    threads.reserve(T);

    for (int t = 0; t < T; t++) {
        threads.emplace_back([&, t] {
            for (int phase = 0; phase < n; phase++) {
                int start = phase % 2;          // 0 = fase genap, 1 = ganjil
                int m = (n - start) / 2;        // jumlah pasangan pada fase ini
                // pasangan ke-j berada pada i = start + 2*j
                int lo = (int)((long long)m * t / T);        // blok kontigu
                int hi = (int)((long long)m * (t + 1) / T);
                for (int j = lo; j < hi; j++) {
                    int i = start + 2 * j;
                    if (a[i] > a[i + 1])
                        std::swap(a[i], a[i + 1]);
                }
                barrier.wait();                 // akhir fase -> semua sinkron
            }
        });
    }
    for (auto& th : threads) th.join();
}


int main() {
    int n = 100000;
    int T = (int)std::thread::hardware_concurrency();
    if (T == 0) T = 4;

    std::vector<int> a(n);
    for (int i = 0; i < n; i++) a[i] = n - i;   // worst case: reverse order

    auto t0 = std::chrono::steady_clock::now();
    oddEvenSort(a.data(), n, T);
    auto t1 = std::chrono::steady_clock::now();

    std::cout << (std::is_sorted(a.begin(), a.end()) ? "sorted" : "NOT sorted")
              << "  (T = " << T << " threads, "
              << std::chrono::duration<double>(t1 - t0).count() << " s)\n";
}
