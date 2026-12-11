// ============================================================
//  SIMULASI soal 3 — pertanyaan i, ii, dan iii
//  i   : race condition  -> tiket terjual lebih dari stok
//  ii  : perbaikan dgn std::mutex + std::lock_guard -> aman
//  iii : std::atomic<int> saja -> TETAP salah (check-then-act)
//
//  Cara compile & jalankan:
//    clang++ -std=c++17 -pthread simulasi.cpp -o simulasi && ./simulasi
// ============================================================

#include <atomic>
#include <chrono>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>
using namespace std::chrono;

const auto PAYMENT = 100ms;   // "pembayaran", memperlebar jendela race
const int BUYERS   = 8;       // jumlah pelanggan
const int ROUNDS   = 3;       // simulasi diulang agar terlihat hasilnya nondeterministik

// ============ Simulasi i: TANPA sinkronisasi (buggy) ============
int stock_i = 5;
int sold_i  = 0;

void buy_buggy(int id) {
    //  CHECK ─┐
    //  ACT    ├── critical section tanpa perlindungan!
    //  sold++ ─┘
    if (stock_i > 0) {                        // CHECK
        std::this_thread::sleep_for(PAYMENT); // (jendela race terbuka lebar)
        stock_i = stock_i - 1;                // ACT
        sold_i++;
    }
}

// ============ Simulasi ii: mutex + lock_guard (benar) ============
int stock_ii = 5;
int sold_ii  = 0;
std::mutex stock_mutex;                       // melindungi stock_ii & sold_ii

void buy_fixed(int id) {
    std::lock_guard<std::mutex> g(stock_mutex);   // kunci diambil (RAII)
    if (stock_ii > 0) {                           // CHECK ─┐
        std::this_thread::sleep_for(PAYMENT);     //         ├── satu blok atomik
        stock_ii = stock_ii - 1;                  // ACT    │
        sold_ii++;                                //        ─┘
    }
}   // destructor g melepas kunci, di semua jalur keluar

// ============ Simulasi iii: std::atomic<int> SAJA (tetap salah) ============
std::atomic<int> stock_iii{5};                // atomic, tapi...
int sold_iii = 0;                             // (sold_iii juga masih plain int)

void buy_atomic_only(int id) {
    if (stock_iii > 0) {                      // CHECK  = operasi atomik ke-1
        std::this_thread::sleep_for(PAYMENT); // (jeda 100 ms!)
        stock_iii = stock_iii - 1;            // ACT    = operasi atomik ke-2
        sold_iii++;
    }
    // CHECK dan ACT tetap DUA operasi terpisah -> tetap bisa diselipkan thread lain
}

// Menjalankan 8 thread "pembeli" untuk sebuah fungsi pembelian
template <typename F>
void run_buyers(F buy_fn) {
    std::vector<std::thread> buyers;
    for (int i = 0; i < BUYERS; i++)
        buyers.emplace_back(buy_fn, i);
    for (auto& t : buyers) t.join();
}

int main() {
    std::cout << "Stok awal = 5, pembeli = " << BUYERS << "\n\n";

    // ---------------- i) race condition ----------------
    std::cout << "[i]   TANPA lock (race condition):\n";
    for (int r = 0; r < ROUNDS; r++) {
        stock_i = 5; sold_i = 0;
        run_buyers(buy_buggy);
        std::cout << "      run " << r + 1 << ": stock = " << stock_i
                  << ", sold = " << sold_i
                  << (sold_i > 5 ? "   <-- OVERSELL!" : "") << "\n";
    }

    // ---------------- ii) mutex + lock_guard ----------------
    std::cout << "\n[ii]  DENGAN std::mutex + std::lock_guard:\n";
    for (int r = 0; r < ROUNDS; r++) {
        stock_ii = 5; sold_ii = 0;   // reset (belum ada thread yang jalan)
        run_buyers(buy_fixed);
        std::cout << "      run " << r + 1 << ": stock = " << stock_ii
                  << ", sold = " << sold_ii << "   <-- selalu benar\n";
    }

    // ---------------- iii) atomic saja ----------------
    std::cout << "\n[iii] std::atomic<int> saja (TANPA lock):\n";
    for (int r = 0; r < ROUNDS; r++) {
        stock_iii = 5; sold_iii = 0;
        run_buyers(buy_atomic_only);
        std::cout << "      run " << r + 1 << ": stock = " << stock_iii
                  << ", sold = " << sold_iii
                  << (stock_iii < 0 ? "   <-- tetap OVERSELL!" : "") << "\n";
    }

    std::cout <<
        "\nKesimpulan:\n"
        "  i   : check-then-act tanpa lock -> 8 thread lolos check, stok jadi negatif.\n"
        "  ii  : lock_guard membuat check+act jadi satu blok atomik -> tepat 5 terjual.\n"
        "  iii : atomic hanya mengamankan SATU operasi; check lalu act tetap terpisah,\n"
        "        jadi semua thread tetap lolos check -> stok tetap -3.\n";
}
