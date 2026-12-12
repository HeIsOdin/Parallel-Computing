#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <cuda_runtime.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

__constant__ int Gx[3][3] = {
    {-1, 0, 1},
    {-2, 0, 2},
    {-1, 0, 1}
};

__constant__ int Gy[3][3] = {
    {-1, -2, -1},
    { 0,  0,  0},
    { 1,  2,  1}
};

__global__ void convolve_sobel_color(
    const unsigned char *input,
    unsigned char *output,
    int width,
    int height,
    int channels)
{
    int j = blockIdx.x * blockDim.x + threadIdx.x;
    int i = blockIdx.y * blockDim.y + threadIdx.y;

    if (i >= height || j >= width) {
        return;
    }

    // Border pixels stay black because a 3x3 kernel needs neighboring pixels
    if (i == 0 || i == height - 1 || j == 0 || j == width - 1) {
        for (int c = 0; c < channels; c++) {
            int out_idx = (i * width + j) * channels + c;
            output[out_idx] = 0;
        }
        return;
    }

    for (int c = 0; c < channels; c++) {
        float sum_x = 0.0f;
        float sum_y = 0.0f;

        for (int ki = 0; ki < 3; ki++) {
            for (int kj = 0; kj < 3; kj++) {
                int pixel_row = i + (ki - 1);
                int pixel_col = j + (kj - 1);
                int pixel_idx = (pixel_row * width + pixel_col) * channels + c;
                unsigned char pixel_val = input[pixel_idx];

                sum_x += (float)pixel_val * Gx[ki][kj];
                sum_y += (float)pixel_val * Gy[ki][kj];
            }
        }

        float magnitude = sqrtf((sum_x * sum_x) + (sum_y * sum_y));
        magnitude *= 2.0f;

        if (magnitude > 255.0f) magnitude = 255.0f;
        if (magnitude < 0.0f) magnitude = 0.0f;

        int out_idx = (i * width + j) * channels + c;
        output[out_idx] = (unsigned char)magnitude;
    }
}

int check_cuda(cudaError_t result, const char *operation) {
    if (result == cudaSuccess) {
        return 0;
    }

    fprintf(stderr, "Error: %s failed: %s\n", operation, cudaGetErrorString(result));
    return -1;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <input_image_path>\n", argv[0]);
        return EXIT_FAILURE;
    }

    int exit_status = EXIT_FAILURE;
    int width, height, actual_channels;
    int device_count = 0;
    size_t image_size = 0;
    unsigned char *input_image = NULL;
    unsigned char *output_image = NULL;
    unsigned char *device_input = NULL;
    unsigned char *device_output = NULL;
    cudaDeviceProp device_properties;
    dim3 block_size(16, 16);
    dim3 grid_size(1, 1);
    struct timespec start, end;
    double elapsed_time = 0.0;
    const char *output_path = "output_sobel_cuda.bmp";

    if (check_cuda(cudaGetDeviceCount(&device_count), "cudaGetDeviceCount") != 0 ||
        device_count == 0) {
        fprintf(stderr, "Error: No CUDA GPU device was found.\n");
        goto cleanup;
    }

    if (check_cuda(cudaGetDeviceProperties(&device_properties, 0),
                   "cudaGetDeviceProperties") != 0) {
        goto cleanup;
    }
    printf("CUDA GPU: %s\n", device_properties.name);

    printf("Loading color image: %s...\n", argv[1]);
    input_image = stbi_load(argv[1], &width, &height, &actual_channels, 3);
    if (!input_image) {
        fprintf(stderr, "Error: Could not load image file.\n");
        goto cleanup;
    }

    image_size = (size_t)width * (size_t)height * 3;
    output_image = (unsigned char*)calloc(image_size, sizeof(unsigned char));
    if (!output_image) {
        fprintf(stderr, "Error: Could not allocate output image.\n");
        goto cleanup;
    }

    if (check_cuda(cudaMalloc((void**)&device_input, image_size),
                   "cudaMalloc input") != 0 ||
        check_cuda(cudaMalloc((void**)&device_output, image_size),
                   "cudaMalloc output") != 0) {
        goto cleanup;
    }

    if (check_cuda(cudaMemcpy(
            device_input, input_image, image_size, cudaMemcpyHostToDevice
        ), "cudaMemcpy input") != 0) {
        goto cleanup;
    }

    grid_size = dim3(
        (unsigned int)(width + block_size.x - 1) / block_size.x,
        (unsigned int)(height + block_size.y - 1) / block_size.y
    );

    if (check_cuda(cudaDeviceSynchronize(), "cudaDeviceSynchronize before timing") != 0) {
        goto cleanup;
    }

    printf("Running Sobel operator...\n");
    clock_gettime(CLOCK_MONOTONIC, &start);

    convolve_sobel_color<<<grid_size, block_size>>>(
        device_input, device_output, width, height, 3
    );

    if (check_cuda(cudaGetLastError(), "CUDA kernel launch") != 0 ||
        check_cuda(cudaDeviceSynchronize(), "CUDA kernel execution") != 0) {
        goto cleanup;
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
    elapsed_time = (end.tv_sec - start.tv_sec) +
                   (end.tv_nsec - start.tv_nsec) / 1e9;
    printf("Time taken with CUDA: %.6f seconds\n", elapsed_time);

    if (check_cuda(cudaMemcpy(
            output_image, device_output, image_size, cudaMemcpyDeviceToHost
        ), "cudaMemcpy output") != 0) {
        goto cleanup;
    }

    if (!stbi_write_bmp(output_path, width, height, 3, output_image)) {
        fprintf(stderr, "Error: Could not save output image.\n");
        goto cleanup;
    }
    printf("Saved edge visual to '%s'\n", output_path);

    exit_status = EXIT_SUCCESS;

cleanup:
    if (device_output) cudaFree(device_output);
    if (device_input) cudaFree(device_input);
    free(output_image);
    if (input_image) stbi_image_free(input_image);

    return exit_status;
}
