# IK508 — Parallel & Distributed Computing · Tips UTS & Panduan Jawaban

Repo ini berisi **kode jawaban** + **simulasi** untuk UTS IK508 (Cakrawala University).
README ini merangkum *cara menjawab* setiap tipe soal + kemungkinan pertanyaan susulan.

## Daftar file & cara menjalankan

| File | Untuk soal | Isi | Jalankan |
|---|---|---|---|
| `soal_3.cpp` | Q3 (asli) | Program bug: race + deadlock | `clang++ -std=c++17 -pthread soal_3.cpp -o soal_3 && ./soal_3` *(freeze di Part 2 — tekan Ctrl+C)* |
| `soal_3_answer.cpp` | Q3 (jawaban) | Versi diperbaiki + jawaban i–iv sebagai komentar | `clang++ -std=c++17 -pthread soal_3_answer.cpp -o answer && ./answer` |
| `simulasi.cpp` | Q3 i, ii, iii | Bukti empiris: tanpa lock / lock_guard / atomic saja | `clang++ -std=c++17 -pthread simulasi.cpp -o simulasi && ./simulasi` |
| `soal_4_a.cpp` | Q4a | Odd-even sort paralel (barrier + block partition) | `clang++ -std=c++17 -pthread soal_4_a.cpp -o soal_4_a && ./soal_4_a` |
| `soal_4_b.cpp` | Q4b | KNN paralel (block partition, tanpa lock) | `clang++ -std=c++17 -pthread soal_4_b.cpp -o soal_4_b && ./soal_4_b` |
| `soal_4_c.cu` | Q4c | Gaussian blur **CUDA** + load/save gambar | `nvcc soal_4_c.cu -o soal_4_c && ./soal_4_c soal_4_input.png soal_4_blur.png` |
| `soal_4_c_demo.cpp` | Q4c | Versi CPU algoritma sama (macOS tanpa CUDA) | `clang++ -std=c++17 soal_4_c_demo.cpp -o soal_4_c_demo && ./soal_4_c_demo soal_4_input.png soal_4_blur.png` |
| `soal_4_input.png`, `soal_4_blur.png` | Q4c | Gambar contoh & hasil blur | — |
| `stb_image.h`, `stb_image_write.h` | Q4c | Library muat/simpan PNG | — |

---

## Cara menjawab secara umum (berlaku untuk semua soal)

1. **Sebut nama konsepnya** (race condition, deadlock, block partition, ...).
2. **Tunjukkan di kodenya** — kutip baris/ekspresi yang bermasalah (`if (stock > 0)`, `lock_guard g1(from.m)`, dst.).
3. **Jelaskan kenapa** (mekanisme: interleaving, check-then-act, circular wait, dst.).
4. **Berikan perbaikan** dalam kode singkat + 1 kalimat hasilnya (`stock = 0, sold = 5`).
5. Angka desimal **dibulatkan 2 tempat desimal** (instruksi soal).

---

## Q1 — Flynn's Taxonomy & Memory Organisation

### Konsep kunci
- **Von Neumann**: data dan instruksi disimpan di **memori yang sama**; program bisa diubah tanpa mengubah hardware. Jawab dengan kalimat sendiri + sebut *stored-program*.
- **Flynn's taxonomy**: klasifikasi arsitektur berdasarkan jumlah **stream instruksi** vs **stream data**:
  | | 1 Data | Banyak Data |
  |---|---|---|
  | **1 Instruksi** | SISD | SIMD |
  | **Banyak Instruksi** | MISD | MIMD |

### Tips klasifikasi (trik cepat)
- Tanya dua hal: *(a) berapa aliran instruksi? (b) berapa aliran data?*
- **1 core, 1 program, 1 data** → SISD
- **Satu instruksi dikerjakan banyak unit pada banyak data** (GPU, AVX, NEON) → SIMD
- **Banyak algoritma berbeda pada data yang SAMA, hasil dibandingkan** (redundansi/fault-tolerant) → MISD
- **Banyak core menjalankan program berbeda pada data berbeda** (multicore, SMP, cluster) → MIMD
- GPU modern sering disebut SIMT, tapi untuk ujian jawab **SIMD** + justifikasi "satu instruksi (warp) dijalankan banyak core pada banyak data".

### Memory organisation (UMA vs NUMA vs distributed)
Trik tanya 3 hal:
1. **Satu alamat address space?** Tidak → **distributed memory** (komunikasi via network/message passing).
2. Ya → apakah **semua RAM sama cepat** diakses semua core? Ya → **UMA** (satu socket / shared bus).
3. Ada **bank memori lokal per socket/NUMA node** (akses lokal lebih cepat dari remote)? → **NUMA**.

> Pola kalimat jawab: *"NUMA/Distributed, because ... (alasan) — local memory is faster than remote / there is no shared address space, communication is over the network."*

### Kemungkinan pertanyaan susulan
- *"Cluster of SMP nodes?"* → Tiap node UMA/NUMA, secara keseluruhan **distributed memory** (hybrid).
- *"Why is SIMD good for image processing?"* → operasi yang sama diulang untuk jutaan piksel.

---

## Q2 — Speedup Analysis (Amdahl & Gustafson)

### Rumus wajib hafal
```
Speedup     S(p) = T(1) / T(p)
Efficiency  E(p) = S(p) / p            (× 100% jika diminta persen)
Amdahl      S(p) = 1 / ((1-f) + f/p)        → S_max = 1 / (1-f)   (p → ∞)
Gustafson   S_scaled(p) = p - (p-1)(1-f) = (1-f) + f·p
```
- `f` = fraksi **paralel** (hati-hati: soal kadang memberi fraksi **serial**!).
- **Strong scaling** = workload tetap (Amdahl). **Weak scaling** = workload ikut tumbuh (Gustafson).

### Cara mengerjakan soal angka (alur standar)
1. Hitung `T(1)`, `T(p)` dari tabel → `S(p) = T(1)/T(p)` (2 desimal).
2. `E(p) = S(p)/p`.
3. Cari `f`: fraksi paralel dari waktu 1 core, mis. `f = 170/200 = 0.85`, fraksi serial `= 0.15`.
4. `S_max = 1/0.15 = 6.67`.
5. Gustafson + **check**: hitung ulang secara manual waktu 1 core untuk beban yang tumbuh
   (mis. 1.600 gambar: `T(1) = 20 + 170×4 + 10 = 710 s`, `S = 710/200 = 3.55` ✔).

### Kemungkinan pertanyaan susulan
- *"Kenapa efisiensi turun saat core bertambah?"* → bagian serial (baca/tulis file) tidak ikut mengecil, makin dominan.
- *"Apa batas Amdahl?"* → `S_max = 1/(1-f)`; dengan `f = 0.85` tidak akan pernah > 6.67× walau core tak terbatas.
- *"Kapan Gustafson relevan?"* → masalah besar yang memang diperbesar (simulasi, data science) — waktu per run tetap, hasil lebih banyak.

---

## Q3 — Race Condition, Mutex, Deadlock

Kode: `soal_3.cpp` (bug) → `soal_3_answer.cpp` (perbaikan) → `simulasi.cpp` (bukti).

### i) Race condition — 3 bahan (hafal pola ini!)
1. **Shared mutable state** → `stock`, `sold` global, ditulis 8 thread.
2. **Interleaving / konkurensi** → 8 thread di-launch bersamaan; `sleep 500ms` memperlebar jendela.
3. **Compound operation tanpa sinkronisasi** → `stock = stock - 1` = read-modify-write; `if (stock > 0) ...` = check-then-act.

**Critical section** = seluruh blok check-then-act di `buy` — *check harus ikut di dalam lock*, kalau tidak semua thread tetap lolos check.

### ii) Perbaikan + thread states
```cpp
std::mutex stock_mutex;
void buy(int id) {
    std::lock_guard<std::mutex> g(stock_mutex);   // RAII: selalu ter-unlock
    if (stock > 0) { std::this_thread::sleep_for(500ms); stock--; sold++; }
}
```
Jelaskan state-nya berurutan: **New** (dibuat `emplace_back`) → **Runnable** (siap dijadwalkan) → **Running** (eksekusi, sampai ke `lock()`) → **Blocked** (kunci dipegang thread lain, tidak pakai CPU) → saat unlock: **Runnable** lagi → **Running** → selesai `buy()`: **Finished** (di-`join`).

### iii) Kenapa `std::atomic<int>` saja tidak cukup
Atomic mengamankan **satu operasi**, tapi bug ada di **urutan check-then-act** dengan jeda di tengah. 8 thread tetap bisa sama-sama membaca `5 > 0` lalu semua decrement → `-3`. Solusi: mutex (blok atomik) atau **CAS loop** (`compare_exchange_weak`).

### iv) Deadlock — 4 syarat Coffman (hafal tabel ini!)
| Syarat | Di `transfer` |
|---|---|
| Mutual exclusion | mutex per-akun, dipegang eksklusif oleh `lock_guard` |
| Hold and wait | tahan `from.m` sambil menunggu `to.m` (sleep 1000ms menjamin tumpang tindih) |
| No preemption | mutex hanya dilepas owner, tidak bisa direbut |
| Circular wait | t1: customer→venue, t2: venue→customer |

**Dua pencegahan (sebut minimal 2):**
1. `std::scoped_lock g(from.m, to.m);` — kunci keduanya atomik.
2. **Urutan penguncian konsisten** — semua thread mengunci dengan urutan sama (mis. alamat terkecil dulu).
3. *(alternatif)* `std::lock(g1, g2)` + `std::adopt_lock`, atau `try_lock` dengan back-off.

### Kemungkinan pertanyaan susulan
- *"Apa bedanya data race dan race condition?"* → data race = akses tak sinkron ke memori yang sama (UB); race condition = hasil bergantung timing (bisa terjadi walau tanpa data race, mis. check-then-act).
- *"Kenapa lock_guard bukan lock/unlock manual?"* → RAII, aman terhadap exception dan lupa unlock.
- *"Apa itu deadlock vs livelock vs starvation?"* → deadlock: saling tunggu mati; livelock: sibuk tapi tak maju; starvation: thread tak pernah dapat giliran.
- *"Bisakah deadlock dicegah dengan 1 mutex global?"* → bisa (menghilangkan mutual-exclusion overlap), tapi paralelismas hilang.

---

## Q4 — Memparalelkan Algoritma

### Pola umum menjawab "how did you divide the work"
Selalu jawab 3 hal: **(1) strategi pembagian**, **(2) kenapa aman tanpa lock** (data tidak tumpang tindih / independen), **(3) bagian yang tetap sequential / butuh sinkronisasi**.

### a) Odd-even sort — `soal_4_a.cpp`
- Pasangan compare-and-swap dalam satu fase **tidak bertumpuk → independen**.
- Pembagian: **T blok kontigu** pasangan (thread *t*: `[m·t/T, m·(t+1)/T)`).
- **Barrier antar fase** wajib: fase p+1 baru boleh mulai setelah fase p selesai semua.
- Thread dibuat **sekali** di awal, bukan per fase (100.000 fase!).
- *Catatan diskusi*: pembagian **cyclic** lebih seimbang untuk data tak acak, tapi menyebabkan **false sharing** (banyak thread menulis satu cache line) → di pengujian kami 31,8 dtk vs 16,5 dtk untuk blok kontigu.

### b) KNN — `soal_4_b.cpp`
- Menghitung jarak = **embarrassingly parallel**; pembagian **block partition** `i ∈ [n·t/T, n·(t+1)/T)`.
- Tiap thread menulis potongan `dist` miliknya sendiri → **indeks tak tumpang tindih, tanpa mutex**.
- `std::sort` + voting tetap sequential (kecil) → hasil **identik** dengan versi sequential.

### c) Gaussian blur CUDA — `soal_4_c.cu` (+ `soal_4_c_demo.cpp`)
- **1 GPU thread per piksel**: `x = blockIdx.x*blockDim.x + threadIdx.x` (grid of 16×16 blocks).
- Kernel 3×3 di **constant memory** (`__device__ __constant__` + `cudaMemcpyToSymbol`) — cepat & di-cache.
- Host: `stbi_load` (grayscale 1 byte/px) → `cudaMalloc` + `cudaMemcpy` → launch `<<<grid, block>>>` → salin balik → `stbi_write_png`.
- Piksel tepi disalin dari input supaya seluruh gambar tampil.

### Kemungkinan pertanyaan susulan
- *"Kenapa tidak lock di KNN?"* → penulisan ke `dist[i]` tidak tumpang tindih (disjoint writes).
- *"Apa itu false sharing?"* → thread berbeda menulis variabel berbeda dalam satu cache line → ping-pong cache, lambat. Solusi: block partition / padding.
- *"Apa itu barrier?"* → titik sinkronisasi: semua thread harus sampai sebelum melanjutkan.
- *"Kenapa thread tidak dibuat per fase?"* → overhead create/join jutaan kali mematikan performa (Amdahl: bagian serial/overhead naik).
- *"Kenapa constant memory untuk K?"* → dibaca semua thread, nilainya tetap → cache broadcast.
- *"Optimasi lanjutan blur?"* → shared memory + halo/ghost cells, atau `__restrict__`, atau blur terpisah (horizontal lalu vertikal) → O(n) bukan O(9n).
- *"Optimasi lanjutan KNN?"* → tiap thread simpan **top-k** sendiri lalu merge (menghilangkan sort global), atau KD-tree.

---

## Checklist sebelum mengumpulkan jawaban kode

- [ ] Ada **compile command** yang jelas (`-std=c++17 -pthread` / `nvcc`).
- [ ] Disebutkan **apa yang diubah** dibanding kode soal.
- [ ] Penjelasan memuat **strategi pembagian kerja** + **kenapa bebas race/deadlock**.
- [ ] Output/hasil nyata disebut (`sorted`, `class = 1`, gambar blur tersimpan).
- [ ] Angka desimal 2 tempat desimal, simbol p, f, S(p), E(p) ditulis konsisten.
