#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define CL_TARGET_OPENCL_VERSION 120
#include <CL/cl.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

char *read_text_file(const char *path, size_t *length) {
    FILE *file = fopen(path, "rb");
    if (!file) {
        fprintf(stderr, "Error: Could not open %s.\n", path);
        return NULL;
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return NULL;
    }

    long file_size = ftell(file);
    if (file_size < 0) {
        fclose(file);
        return NULL;
    }
    rewind(file);

    char *text = (char*)malloc((size_t)file_size + 1);
    if (!text) {
        fprintf(stderr, "Error: Could not allocate kernel source.\n");
        fclose(file);
        return NULL;
    }

    size_t bytes_read = fread(text, 1, (size_t)file_size, file);
    fclose(file);
    if (bytes_read != (size_t)file_size) {
        fprintf(stderr, "Error: Could not read the complete kernel source.\n");
        free(text);
        return NULL;
    }

    text[bytes_read] = '\0';
    *length = bytes_read;
    return text;
}

int find_gpu_device(cl_platform_id *selected_platform, cl_device_id *selected_device) {
    cl_uint platform_count = 0;
    cl_int result = clGetPlatformIDs(0, NULL, &platform_count);
    if (result != CL_SUCCESS || platform_count == 0) {
        fprintf(stderr, "Error: No OpenCL platforms were found.\n");
        return -1;
    }

    cl_platform_id *platforms =
        (cl_platform_id*)malloc(platform_count * sizeof(cl_platform_id));
    if (!platforms) {
        fprintf(stderr, "Error: Could not allocate the platform list.\n");
        return -1;
    }

    result = clGetPlatformIDs(platform_count, platforms, NULL);
    if (result != CL_SUCCESS) {
        fprintf(stderr, "Error: clGetPlatformIDs failed (%d).\n", result);
        free(platforms);
        return -1;
    }

    int found = 0;
    for (cl_uint i = 0; i < platform_count; i++) {
        cl_device_id device;
        result = clGetDeviceIDs(platforms[i], CL_DEVICE_TYPE_GPU, 1, &device, NULL);
        if (result == CL_SUCCESS) {
            *selected_platform = platforms[i];
            *selected_device = device;
            found = 1;
            break;
        }
    }

    free(platforms);
    if (!found) {
        fprintf(stderr, "Error: No OpenCL GPU device was found. CPU fallback is not used.\n");
        return -1;
    }

    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <input_image_path>\n", argv[0]);
        return EXIT_FAILURE;
    }

    int exit_status = EXIT_FAILURE;
    int width, height, actual_channels;
    unsigned char *input_image = NULL;
    unsigned char *output_image = NULL;
    char *kernel_source = NULL;
    cl_context context = NULL;
    cl_command_queue queue = NULL;
    cl_program program = NULL;
    cl_kernel kernel = NULL;
    cl_mem input_buffer = NULL;
    cl_mem output_buffer = NULL;

    printf("Loading color image: %s...\n", argv[1]);
    input_image = stbi_load(argv[1], &width, &height, &actual_channels, 3);
    if (!input_image) {
        fprintf(stderr, "Error: Could not load image file.\n");
        goto cleanup;
    }

    size_t image_size = (size_t)width * (size_t)height * 3;
    output_image = (unsigned char*)calloc(image_size, sizeof(unsigned char));
    if (!output_image) {
        fprintf(stderr, "Error: Could not allocate output image.\n");
        goto cleanup;
    }

    cl_platform_id platform;
    cl_device_id device;
    if (find_gpu_device(&platform, &device) != 0) {
        goto cleanup;
    }

    char platform_name[256] = {0};
    char device_name[256] = {0};
    clGetPlatformInfo(platform, CL_PLATFORM_NAME, sizeof(platform_name), platform_name, NULL);
    clGetDeviceInfo(device, CL_DEVICE_NAME, sizeof(device_name), device_name, NULL);
    printf("OpenCL platform: %s\n", platform_name);
    printf("OpenCL GPU: %s\n", device_name);

    cl_int result;
    context = clCreateContext(NULL, 1, &device, NULL, NULL, &result);
    if (result != CL_SUCCESS) {
        fprintf(stderr, "Error: clCreateContext failed (%d).\n", result);
        goto cleanup;
    }

    queue = clCreateCommandQueue(context, device, 0, &result);
    if (result != CL_SUCCESS) {
        fprintf(stderr, "Error: clCreateCommandQueue failed (%d).\n", result);
        goto cleanup;
    }

    size_t kernel_length = 0;
    kernel_source = read_text_file("sobel_kernel.cl", &kernel_length);
    if (!kernel_source) {
        goto cleanup;
    }

    const char *source_pointer = kernel_source;
    program = clCreateProgramWithSource(
        context, 1, &source_pointer, &kernel_length, &result
    );
    if (result != CL_SUCCESS) {
        fprintf(stderr, "Error: clCreateProgramWithSource failed (%d).\n", result);
        goto cleanup;
    }

    result = clBuildProgram(program, 1, &device, "-cl-std=CL1.2", NULL, NULL);
    if (result != CL_SUCCESS) {
        size_t log_size = 0;
        clGetProgramBuildInfo(program, device, CL_PROGRAM_BUILD_LOG, 0, NULL, &log_size);
        char *build_log = (char*)malloc(log_size + 1);
        if (build_log) {
            clGetProgramBuildInfo(
                program, device, CL_PROGRAM_BUILD_LOG, log_size, build_log, NULL
            );
            build_log[log_size] = '\0';
            fprintf(stderr, "OpenCL build log:\n%s\n", build_log);
            free(build_log);
        }
        fprintf(stderr, "Error: clBuildProgram failed (%d).\n", result);
        goto cleanup;
    }

    kernel = clCreateKernel(program, "convolve_sobel_color", &result);
    if (result != CL_SUCCESS) {
        fprintf(stderr, "Error: clCreateKernel failed (%d).\n", result);
        goto cleanup;
    }

    input_buffer = clCreateBuffer(
        context, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR,
        image_size, input_image, &result
    );
    if (result != CL_SUCCESS) {
        fprintf(stderr, "Error: Could not create the OpenCL input buffer (%d).\n", result);
        goto cleanup;
    }

    output_buffer = clCreateBuffer(
        context, CL_MEM_WRITE_ONLY, image_size, NULL, &result
    );
    if (result != CL_SUCCESS) {
        fprintf(stderr, "Error: Could not create the OpenCL output buffer (%d).\n", result);
        goto cleanup;
    }

    int channels = 3;
    result  = clSetKernelArg(kernel, 0, sizeof(cl_mem), &input_buffer);
    result |= clSetKernelArg(kernel, 1, sizeof(cl_mem), &output_buffer);
    result |= clSetKernelArg(kernel, 2, sizeof(int), &width);
    result |= clSetKernelArg(kernel, 3, sizeof(int), &height);
    result |= clSetKernelArg(kernel, 4, sizeof(int), &channels);
    if (result != CL_SUCCESS) {
        fprintf(stderr, "Error: clSetKernelArg failed (%d).\n", result);
        goto cleanup;
    }

    size_t global_size[2] = {(size_t)width, (size_t)height};
    if (clFinish(queue) != CL_SUCCESS) {
        fprintf(stderr, "Error: Could not synchronize the OpenCL queue.\n");
        goto cleanup;
    }

    printf("Running Sobel operator...\n");
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    result = clEnqueueNDRangeKernel(
        queue, kernel, 2, NULL, global_size, NULL, 0, NULL, NULL
    );
    if (result != CL_SUCCESS) {
        fprintf(stderr, "Error: Could not enqueue the OpenCL kernel (%d).\n", result);
        goto cleanup;
    }

    result = clFinish(queue);
    clock_gettime(CLOCK_MONOTONIC, &end);
    if (result != CL_SUCCESS) {
        fprintf(stderr, "Error: OpenCL kernel execution failed (%d).\n", result);
        goto cleanup;
    }

    double elapsed_time = (end.tv_sec - start.tv_sec) +
                          (end.tv_nsec - start.tv_nsec) / 1e9;
    printf("Time taken with OpenCL: %.6f seconds\n", elapsed_time);

    result = clEnqueueReadBuffer(
        queue, output_buffer, CL_TRUE, 0, image_size,
        output_image, 0, NULL, NULL
    );
    if (result != CL_SUCCESS) {
        fprintf(stderr, "Error: Could not read the OpenCL output buffer (%d).\n", result);
        goto cleanup;
    }

    char *output_path = "output_sobel_opencl.bmp";
    if (!stbi_write_bmp(output_path, width, height, 3, output_image)) {
        fprintf(stderr, "Error: Could not save output image.\n");
        goto cleanup;
    }
    printf("Saved edge visual to '%s'\n", output_path);

    exit_status = EXIT_SUCCESS;

cleanup:
    if (output_buffer) clReleaseMemObject(output_buffer);
    if (input_buffer) clReleaseMemObject(input_buffer);
    if (kernel) clReleaseKernel(kernel);
    if (program) clReleaseProgram(program);
    if (queue) clReleaseCommandQueue(queue);
    if (context) clReleaseContext(context);
    free(kernel_source);
    free(output_image);
    if (input_image) stbi_image_free(input_image);

    return exit_status;
}
