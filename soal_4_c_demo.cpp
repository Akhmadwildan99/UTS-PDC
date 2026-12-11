// ============================================================
//  SOAL 4c - DEMO DI CPU (macOS tidak punya CUDA)
//
//  File ini menjalankan algoritma Gaussian blur yang SAMA dengan
//  kernel di soal_4_c.cu, untuk menunjukkan hasil blur pada gambar
//  contoh. Untuk versi GPU-nya, lihat soal_4_c.cu.
//
//  Compile & run:
//    clang++ -std=c++17 soal_4_c_demo.cpp -o soal_4_c_demo
//    ./soal_4_c_demo soal_4_input.png soal_4_blur.png
// ============================================================

#include <cstdint>
#include <iostream>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"


// 3 x 3 Gaussian kernel; the weights add up to 16
const int K[3][3] = {{1, 2, 1},
                     {2, 4, 2},
                     {1, 2, 1}};


void gaussianBlur(const uint8_t* in, uint8_t* out, int W, int H) {
    for (int y = 1; y < H - 1; y++) {
        for (int x = 1; x < W - 1; x++) {
            int sum = 0;
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++)
                    sum += K[dy + 1][dx + 1] * in[(y + dy) * W + (x + dx)];
            out[y * W + x] = sum / 16;
        }
    }
}


int main(int argc, char** argv) {
    const char* inPath  = (argc > 1) ? argv[1] : "soal_4_input.png";
    const char* outPath = (argc > 2) ? argv[2] : "soal_4_blur.png";

    // ---- muat gambar (grayscale, 1 byte per piksel) ----
    int W, H, comp;
    uint8_t* img = stbi_load(inPath, &W, &H, &comp, 1);
    if (!img) {
        std::cerr << "cannot load " << inPath << "\n";
        return 1;
    }

    std::vector<uint8_t> in(img, img + (size_t)W * H);
    std::vector<uint8_t> out(in);              // tepi = piksel asli (bukan 0)
    stbi_image_free(img);

    gaussianBlur(in.data(), out.data(), W, H);

    stbi_write_png(outPath, W, H, 1, out.data(), W);
    std::cout << "W = " << W << ", H = " << H
              << ", centre = " << (int)out[(H / 2) * W + W / 2] << "\n"
              << "saved: " << outPath << "\n";
    return 0;
}
