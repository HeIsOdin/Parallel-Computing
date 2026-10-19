#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <omp.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

int Gx[3][3] = {
    {-1, 0, 1},
    {-2, 0, 2},
    {-1, 0, 1}
};

int Gy[3][3] = {
    {-1, -2, -1},
    { 0,  0,  0},
    { 1,  2,  1}
};

void convolve_sobel_color(unsigned char *input, unsigned char *output, int width, int height) {
    int k_offset = 1;
    int channels = 3; // 3 channels - red blue green

    #pragma omp parallel for collapse(2) schedule(static)
    // Loop throughs each image row and skips the border pixels (k offset)
    for (int i = k_offset; i < height - k_offset; i++) {
        // Loop through each image column and skips the border pixels (k offset)
        for (int j = k_offset; j < width - k_offset; j++) {
            
            // looping through each color channel separately
            for (int c = 0; c < channels; c++) {
                // 0: R, 1: G, 2: B
                float sum_x = 0.0f;
                float sum_y = 0.0f;
                
                for (int ki = 0; ki < 3; ki++) {
                    for (int kj = 0; kj < 3; kj++) {
                        int pixel_row = i + (ki - k_offset);
                        int pixel_col = j + (kj - k_offset);
                        
                        // position in flat interleaved array is (Row * Width + Col) * 3 + Channel
                        int pixel_idx = (pixel_row * width + pixel_col) * channels + c;
                        unsigned char pixel_val = input[pixel_idx];
                        
                        sum_x += (float)pixel_val * Gx[ki][kj];
                        sum_y += (float)pixel_val * Gy[ki][kj];
                    }
                }
                
                float magnitude = sqrtf((sum_x * sum_x) + (sum_y * sum_y));
                
                // multiplying edge intensity by 2.0 to make neon bloom stand out :)
                magnitude *= 2.0f; 
                
                if (magnitude > 255.0f) magnitude = 255.0f;
                if (magnitude < 0.0f) magnitude = 0.0f;
                
                // Write directly back to corresponding output color byte
                int out_idx = (i * width + j) * channels + c;
                output[out_idx] = (unsigned char)magnitude;
            }
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <input_image_path> <number_of_threads>\n", argv[0]);
        return EXIT_FAILURE;
    }

    int num_threads = argc >= 3 ? atoi(argv[2]) : 1; // Default to 1 if not provided
    if (num_threads <= 0)  {
        fprintf(stderr, "Invalid number of threads specified. Using default 1 thread.\n");
        num_threads = 1;
    }
    omp_set_num_threads(num_threads);
    printf("Using %d threads for parallel processing.\n", num_threads);

    char *input_path = argv[1];
    int width, height, actual_channels;

    printf("Loading color image: %s...\n", input_path);
    // Request 3 channels (RGB) explicitly
    unsigned char *input_image = stbi_load(input_path, &width, &height, &actual_channels, 3);
    
    if (!input_image) {
        fprintf(stderr, "Error: Could not load image file.\n");
        return EXIT_FAILURE;
    }
 
    // Allocate the output image memory buffer (Width * Height * 3 bytes)
    unsigned char *output_image = (unsigned char*)calloc(width * height * 3, sizeof(unsigned char));

    printf("Running Sobel operator...\n");
    double start_time = omp_get_wtime();
    
    convolve_sobel_color(input_image, output_image, width, height);
    
    double end_time = omp_get_wtime();
    double elapsed_time = end_time - start_time;
    printf("Time taken with OpenMP (%d threads): %.6f seconds\n", num_threads, elapsed_time);

    // Save output 
    char *output_path = "output_sobel_output.bmp";
    stbi_write_bmp(output_path, width, height, 3, output_image);
    printf("Saved edge visual to '%s'\n", output_path);

    stbi_image_free(input_image);
    free(output_image);
    
    return 0;
}