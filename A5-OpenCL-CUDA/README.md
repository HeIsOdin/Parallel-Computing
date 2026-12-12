# Assignment 5: OpenCL and CUDA Sobel Edge Detection

## Overview

This assignment implements the Midterm Part 2 Sobel edge detector three ways:

- sequential C;
- OpenCL on a GPU; and
- CUDA on an NVIDIA GPU.

All three programs use the same RGB Sobel operation, input images, output format, and timing boundary. Image loading and output-file writing are excluded from the reported computation time.

## Files

- sobel_seq.c — sequential baseline.
- sobel_opencl.c — OpenCL host program.
- sobel_kernel.cl — OpenCL GPU kernel.
- sobel_cuda.cu — CUDA host program and GPU kernel.
- stb_image.h and stb_image_write.h — image loading and writing.
- images/ — benchmark input images.
- benchmark.ipynb — Colab runtime setup, compilation, and benchmarking.

## Compile

    gcc -O2 -std=gnu11 -Wall -Wextra sobel_seq.c -lm -o sobel_seq
    gcc -O2 -std=gnu11 -Wall -Wextra sobel_opencl.c -lOpenCL -lm -o sobel_opencl
    nvcc -O2 -std=c++14 sobel_cuda.cu -o sobel_cuda

## Run

Run the programs from this directory so the OpenCL program can find sobel_kernel.cl.

    ./sobel_seq images/NGGYU2.jpg
    ./sobel_opencl images/NGGYU2.jpg
    ./sobel_cuda images/NGGYU2.jpg

The output images are:

- output_sobel_sequential.bmp
- output_sobel_opencl.bmp
- output_sobel_cuda.bmp

## Implementation

Each output pixel is independent. The sequential version processes the image with nested loops. The OpenCL and CUDA versions assign one GPU work-item or thread to each pixel and process the three RGB channels inside that work-item.

The one-pixel image border is set to black because the 3x3 Sobel kernel needs neighboring pixels. The gradient magnitude is multiplied by 2.0 and clamped to 0–255 to preserve the visual behavior of the Midterm implementation.

OpenCL execution requires a GPU device. The program does not silently use a CPU OpenCL fallback. The Colab notebook verifies that clinfo identifies the NVIDIA T4 before compiling or benchmarking.

## Timing

- Sequential timing surrounds only the Sobel loops.
- OpenCL timing begins immediately before the kernel launch and stops after clFinish.
- CUDA timing begins immediately before the kernel launch and stops after cudaDeviceSynchronize.

Final benchmark results should be recorded only after all three implementations run on the same Colab T4 runtime with the same input image.
