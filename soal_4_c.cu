// ============================================================
//  SOAL 4c - Gaussian blur di GPU (CUDA, 1 thread GPU per piksel)
//
//  Compile & run (di mesin yang punya CUDA / nvcc):
//    nvcc soal_4_c.cu -o soal_4_c
//    ./soal_4_c soal_4_input.png soal_4_blur.png
//
//  CARA MEMBAGI PEKERJAAN (work division):
//  * Setiap piksel output dihitung oleh TEPAT SATU GPU thread.
//    Grid dibagi jadi block 16x16 thread; thread (x,y) menghitung
//    piksel (x,y) -- data parallel, tanpa sinkronisasi antar thread.
//  * Kernel 3x3 disimpan di constant memory (cepat & di-cache semua thread).
//  * Piksel tepi (x=0, W-1 / y=0, H-1) tidak dihitung kernel, sehingga
//    disalin apa adanya dari gambar input (supaya seluruh gambar tampil,
//    berbeda dari kode soal yang meninggalkan tepi = 0).
//  * Gambar dimuat dengan stb_image (grayscale, 1 byte per piksel) dan
//    hasil blur disimpan sebagai PNG dengan stb_image_write.
// ============================================================

#include <cstdint>
#include <iostream>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"


// 3 x 3 Gaussian kernel; the weights add up to 16
const int Kh[3][3] = {{1, 2, 1},
                      {2, 4, 2},
                      {1, 2, 1}};

// salinan kernel di constant memory GPU
__device__ __constant__ int K[3][3];


// ---- KERNEL: satu GPU thread per piksel ----
__global__ void gaussianBlurKernel(const uint8_t* in, uint8_t* out, int W, int H) {
    int x = blockIdx.x * blockDim.x + threadIdx.x;
    int y = blockIdx.y * blockDim.y + threadIdx.y;

    if (x < 1 || x >= W - 1 || y < 1 || y >= H - 1)   // piksel tepi: salin saja
        return;

    int sum = 0;
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++)
            sum += K[dy + 1][dx + 1] * in[(y + dy) * W + (x + dx)];

    out[y * W + x] = sum / 16;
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
    size_t bytes = (size_t)W * H;
    std::vector<uint8_t> out(bytes);

    // ---- salin data ke GPU ----
    uint8_t *d_in, *d_out;
    cudaMalloc(&d_in, bytes);
    cudaMalloc(&d_out, bytes);
    cudaMemcpy(d_in, img, bytes, cudaMemcpyHostToDevice);
    cudaMemcpy(d_out, img, bytes, cudaMemcpyHostToDevice);  // tepi = piksel asli
    cudaMemcpyToSymbol(K, Kh, sizeof(Kh));                  // kernel -> constant mem

    // ---- launch: grid of 16x16 blocks, 1 thread per pixel ----
    dim3 block(16, 16);
    dim3 grid((W + block.x - 1) / block.x, (H + block.y - 1) / block.y);
    gaussianBlurKernel<<<grid, block>>>(d_in, d_out, W, H);
    cudaDeviceSynchronize();

    // ---- hasil kembali ke CPU, simpan sebagai PNG ----
    cudaMemcpy(out.data(), d_out, bytes, cudaMemcpyDeviceToHost);
    stbi_write_png(outPath, W, H, 1, out.data(), W);

    std::cout << "W = " << W << ", H = " << H
              << ", centre = " << (int)out[(H / 2) * W + W / 2] << "\n"
              << "saved: " << outPath << "\n";

    cudaFree(d_in);
    cudaFree(d_out);
    stbi_image_free(img);
    return 0;
}
