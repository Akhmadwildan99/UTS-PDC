// ============================================================
//  SOAL 3 - JAWABAN (program sudah diperbaiki)
//  Jalankan: clang++ -std=c++17 -pthread soal_3_answer.cpp -o answer && ./answer
//  Hasil:    stock = 0, sold = 5
//            customer = 950, venue = 50
// ============================================================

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


int stock = 5;                 // tickets left
int sold  = 0;                 // tickets sold
Account customer{1000};
Account venue{0};

std::mutex stock_mutex;        // (ii) melindungi stock dan sold


// ------------------------------------------------------------
// (i)  Race condition di program asli:
//      1. Shared mutable state  : stock & sold dipakai 8 thread
//      2. Interleaving          : 8 thread dijalankan bersamaan,
//                                 sleep 500ms memperlebar jendela
//      3. Compound op tanpa lock: "if (stock > 0) ... stock = stock - 1"
//                                 adalah check-then-act (read-modify-write)
//      Critical section: seluruh blok check-then-act di bawah ini.
//      Akibat: semua thread lolos check -> stock = -3, sold = 8.
//
// (ii) Perbaikan: std::mutex + std::lock_guard membungkus SELURUH
//      check-then-act, sehingga check + act jadi satu blok atomik
//      terhadap thread lain. Tepat 5 tiket terjual.
//      Thread yang menemukan kunci sedang dipegang: Running -> Blocked
//      (tidak pakai CPU), lalu Runnable saat dilepas, Running saat
//      dijadwalkan, Finished setelah buy() selesai.
//
// (iii) std::atomic<int> SAJA tidak cukup: atomic hanya mengamankan
//      SATU operasi (load/store/--). Check-then-act tetap DUA operasi
//      terpisah dengan jeda 500ms, jadi semua thread tetap bisa lolos
//      check sebelum ada yang decrement -> stock tetap -3.
// ------------------------------------------------------------
void buy(int id) {
    std::lock_guard<std::mutex> g(stock_mutex);   // (ii) kunci diambil (RAII)
    if (stock > 0) {                              // check  ─┐
        std::this_thread::sleep_for(500ms);       // payment ├── satu blok atomik
        stock = stock - 1;                        // act    │
        sold++;                                   //        ─┘
    }
}   // (ii) destructor g melepas kunci di semua jalur keluar (bahkan saat exception)


// ------------------------------------------------------------
// (iv) Masalah di program asli: DEADLOCK (circular wait).
//      Empat syarat Coffman di transfer yang asli:
//      1. Mutual exclusion : mutex per-akun dipegang eksklusif (lock_guard)
//      2. Hold and wait    : tahan from.m sambil menunggu to.m
//                            (sleep 1000ms menjamin tumpang tindih)
//      3. No preemption    : mutex tidak bisa direbut, hanya dilepas owner
//      4. Circular wait    : t1 pegang customer.m tunggu venue.m,
//                            t2 pegang venue.m tunggu customer.m
//
//      Pencegahan (pilihan 1 - std::scoped_lock):
//      std::scoped_lock mengunci KEDUA mutex secara atomik
//      (dapat keduanya atau tidak sama sekali) -> tidak ada thread
//      yang menunggu mutex ke-2 sambil memegang mutex ke-1.
//
//      Pencegahan (pilihan 2 - urutan penguncian konsisten):
//      kunci selalu dengan urutan yang sama (mis. alamat lebih kecil
//      dulu), sehingga lingkaran tunggu tak mungkin terbentuk.
// ------------------------------------------------------------
void transfer(Account& from, Account& to, int amount) {
    std::scoped_lock g(from.m, to.m);   // (iv) kedua kunci sekaligus, bebas deadlock
    std::this_thread::sleep_for(1000ms);
    from.balance -= amount;
    to.balance   += amount;
}


int main() {
    // Part 1: eight customers buy at the same time
    std::vector<std::thread> buyers;
    for (int i = 0; i < 8; i++)
        buyers.emplace_back(buy, i);
    for (auto& t : buyers) t.join();
    std::cout << "stock = " << stock << ", sold = " << sold << "\n";


    // Part 2: a payment and a refund at the same time
    std::thread t1(transfer, std::ref(customer), std::ref(venue), 100);
    std::thread t2(transfer, std::ref(venue), std::ref(customer), 50);
    t1.join();
    t2.join();
    std::cout << "customer = " << customer.balance
              << ", venue = " << venue.balance << "\n";
}
