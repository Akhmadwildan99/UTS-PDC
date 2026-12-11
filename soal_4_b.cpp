// ============================================================
//  SOAL 4b - K-Nearest Neighbours PARALEL (std::thread, T thread)
//
//  Compile & run:
//    clang++ -std=c++17 -pthread soal_4_b.cpp -o soal_4_b && ./soal_4_b
//
//  CARA MEMBAGI PEKERJAAN (work division):
//  * Menghitung jarak adalah "embarrassingly parallel": data latih
//    dibagi jadi T blok berukuran sama (static block partition).
//    Thread t menghitung dist[i] untuk i di [n*t/T, n*(t+1)/T).
//  * Tiap thread hanya MENULIS ke potongan array dist miliknya sendiri
//    (indeks tidak tumpang tindih) -> TIDAK PERLU LOCK, bebas race.
//  * std::sort dan voting tetap berurutan (bagian kecil; alternatif
//    yang lebih cepat: tiap thread simpan top-k sendiri lalu digabung).
// ============================================================

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <vector>


struct Point { float x, y; int label; };    // label: class 0 or 1


// Classify query q by a majority vote of its k nearest training points
int knnClassify(const std::vector<Point>& train, Point q, int k, int T) {
    int n = train.size();
    std::vector<std::pair<float, int>> dist(n);        // (distance, label)

    std::vector<std::thread> threads;
    threads.reserve(T);
    for (int t = 0; t < T; t++) {
        int lo = (int)((long long)n * t / T);
        int hi = (int)((long long)n * (t + 1) / T);
        threads.emplace_back([&, lo, hi] {
            for (int i = lo; i < hi; i++) {            // blok milik thread ini
                float dx = train[i].x - q.x;
                float dy = train[i].y - q.y;
                dist[i] = {dx * dx + dy * dy, train[i].label};
            }
        });
    }
    for (auto& th : threads) th.join();

    std::sort(dist.begin(), dist.end());               // nearest first
    int votes[2] = {0, 0};
    for (int i = 0; i < k; i++)
        votes[dist[i].second]++;
    return votes[1] > votes[0] ? 1 : 0;
}


int main() {
    int n = 1000000;                                    // training points
    int T = (int)std::thread::hardware_concurrency();
    if (T == 0) T = 4;

    std::vector<Point> train(n);
    for (auto& p : train) {
        p.x = rand() / (float)RAND_MAX;
        p.y = rand() / (float)RAND_MAX;
        p.label = (p.x + p.y > 1.0f) ? 1 : 0;
    }
    Point q = {0.8f, 0.7f, -1};
    std::cout << "class = " << knnClassify(train, q, 5, T)
              << "  (T = " << T << " threads)\n";        // expected 1
}
