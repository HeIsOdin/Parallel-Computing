#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <pthread.h>
#include <string.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"


/*
 * Information given to each worker thread.
 * Each thread owns the rows in:
 *
 *     [start_row, end_row)
 *
 * end_row is exclusive.
 */
typedef struct {
    int start_row;
    int end_row;

    int width;
    int channels;
    int k_offset;

    unsigned char *input;
    unsigned char *output;
} thread_data_t;


/* Sobel horizontal kernel */
int Gx[3][3] = {
    {-1, 0, 1},
    {-2, 0, 2},
    {-1, 0, 1}
};


/* Sobel vertical kernel */
int Gy[3][3] = {
    {-1, -2, -1},
    { 0,  0,  0},
    { 1,  2,  1}
};


/*
 * Worker function.
 *
 * Each thread performs the complete Sobel computation
 * for its assigned range of image rows.
 */
void *worker(void *arg)
{
    thread_data_t *data = (thread_data_t *)arg;

    /*
     * Each thread owns a contiguous range of rows.
     *
     * Example:
     *
     * Thread 0 -> rows 1 - 100
     * Thread 1 -> rows 101 - 200
     * ...
     */
    for (int i = data->start_row;
         i < data->end_row;
         i++) {

        /*
         * Skip the left and right border pixels because
         * the 3x3 Sobel kernel needs neighboring pixels.
         */
        for (int j = data->k_offset;
             j < data->width - data->k_offset;
             j++) {

            /*
             * Process each color channel separately:
             *
             * 0 = Red
             * 1 = Green
             * 2 = Blue
             */
            for (int c = 0;
                 c < data->channels;
                 c++) {

                float sum_x = 0.0f;
                float sum_y = 0.0f;

                /*
                 * Apply the 3x3 Sobel kernels around
                 * the current pixel.
                 */
                for (int ki = 0; ki < 3; ki++) {

                    for (int kj = 0; kj < 3; kj++) {

                        int pixel_row =
                            i + (ki - data->k_offset);

                        int pixel_col =
                            j + (kj - data->k_offset);

                        /*
                         * RGB image is stored as one flat,
                         * interleaved array:
                         *
                         * R G B R G B R G B ...
                         */
                        int pixel_idx =
                            (pixel_row * data->width + pixel_col)
                            * data->channels + c;

                        unsigned char pixel_val =
                            data->input[pixel_idx];

                        sum_x +=
                            (float)pixel_val * Gx[ki][kj];

                        sum_y +=
                            (float)pixel_val * Gy[ki][kj];
                    }
                }

                /*
                 * Compute Sobel gradient magnitude.
                 */
                float magnitude =
                    sqrtf((sum_x * sum_x) +
                          (sum_y * sum_y));

                /*
                 * Increase edge intensity for the
                 * neon-like visual effect.
                 */
                magnitude *= 2.0f;

                if (magnitude > 255.0f)
                    magnitude = 255.0f;

                if (magnitude < 0.0f)
                    magnitude = 0.0f;

                /*
                 * Each thread writes only to its own
                 * assigned rows, so no mutex is needed.
                 */
                int out_idx =
                    (i * data->width + j)
                    * data->channels + c;

                data->output[out_idx] =
                    (unsigned char)magnitude;
            }
        }
    }

    return NULL;
}


/*
 * Parallel Sobel implementation using pthreads.
 *
 * The usable image rows are divided as evenly as
 * possible among the worker threads.
 *
 * If the number of rows does not divide evenly,
 * the first "remainder" threads receive one extra row.
 */
int convolve_sobel_color(
    unsigned char *input,
    unsigned char *output,
    int width,
    int height,
    int num_threads)
{
    const int k_offset = 1;
    const int channels = 3;

    /*
     * Border rows are not processed.
     *
     * For example:
     *
     * height = 100
     *
     * row 0      -> skipped
     * rows 1-98  -> processed
     * row 99     -> skipped
     *
     * usable_rows = 98
     */
    int usable_rows =
        height - (2 * k_offset);

    /*
     * Nothing to process if the image is too small
     * for a 3x3 Sobel kernel.
     */
    if (usable_rows <= 0 ||
        width <= 2 * k_offset) {

        fprintf(stderr,
                "Error: Image is too small for Sobel processing.\n");

        return -1;
    }

    /*
     * There is no reason to create more threads
     * than there are usable rows.
     */
    if (num_threads > usable_rows) {
        num_threads = usable_rows;
    }

    pthread_t *threads =
        malloc(num_threads * sizeof(pthread_t));

    thread_data_t *thread_data =
        malloc(num_threads * sizeof(thread_data_t));

    if (threads == NULL || thread_data == NULL) {

        fprintf(stderr,
                "Error: Could not allocate thread data.\n");

        free(threads);
        free(thread_data);

        return -1;
    }

    /*
     * Divide rows evenly.
     *
     * Example:
     *
     * usable_rows = 11
     * num_threads = 4
     *
     * base_rows = 11 / 4 = 2
     * remainder = 11 % 4 = 3
     *
     * T0 -> 3 rows
     * T1 -> 3 rows
     * T2 -> 3 rows
     * T3 -> 2 rows
     */
    int base_rows =
        usable_rows / num_threads;

    int remainder =
        usable_rows % num_threads;

    int current_row = k_offset;
    int created_threads = 0;


    /*
     * Create worker threads.
     */
    for (int i = 0;
         i < num_threads;
         i++) {

        /*
         * The first "remainder" threads get
         * one additional row.
         */
        int rows_for_thread =
            base_rows +
            (i < remainder ? 1 : 0);

        thread_data[i].start_row =
            current_row;

        thread_data[i].end_row =
            current_row + rows_for_thread;

        thread_data[i].width =
            width;

        thread_data[i].channels =
            channels;

        thread_data[i].k_offset =
            k_offset;

        thread_data[i].input =
            input;

        thread_data[i].output =
            output;

        /*
         * Next thread begins immediately after
         * this thread's range.
         */
        current_row += rows_for_thread;


        int result =
            pthread_create(
                &threads[i],
                NULL,
                worker,
                &thread_data[i]
            );

        if (result != 0) {

            fprintf(
                stderr,
                "Error: pthread_create failed "
                "for thread %d: %s\n",
                i,
                strerror(result)
            );

            /*
             * Wait for any threads that were
             * successfully created before the failure.
             */
            for (int j = 0;
                 j < created_threads;
                 j++) {

                pthread_join(
                    threads[j],
                    NULL
                );
            }

            free(threads);
            free(thread_data);

            return -1;
        }

        created_threads++;
    }


    /*
     * Wait for every worker to finish before
     * returning to main.
     */
    int join_failed = 0;

    for (int i = 0;
         i < created_threads;
         i++) {

        int result =
            pthread_join(
                threads[i],
                NULL
            );

        if (result != 0) {

            fprintf(
                stderr,
                "Error: pthread_join failed "
                "for thread %d: %s\n",
                i,
                strerror(result)
            );

            join_failed = 1;
        }
    }


    free(threads);
    free(thread_data);

    return join_failed ? -1 : 0;
}


int main(int argc, char *argv[])
{
    /*
     * Assignment format:
     *
     * ./sobel_pthread NGGYU.jpg <num_threads>
     */
    if (argc < 3) {

        fprintf(
            stderr,
            "Usage: %s "
            "<input_image_path> "
            "<number_of_threads>\n",
            argv[0]
        );

        return EXIT_FAILURE;
    }


    char *input_path =
        argv[1];

    int num_threads =
        atoi(argv[2]);


    if (num_threads <= 0) {

        fprintf(
            stderr,
            "Error: Number of threads "
            "must be greater than 0.\n"
        );

        return EXIT_FAILURE;
    }


    printf(
        "Using %d threads for parallel processing.\n",
        num_threads
    );


    int width;
    int height;
    int actual_channels;


    printf(
        "Loading color image: %s...\n",
        input_path
    );


    /*
     * Force image to RGB.
     */
    unsigned char *input_image =
        stbi_load(
            input_path,
            &width,
            &height,
            &actual_channels,
            3
        );


    if (input_image == NULL) {

        fprintf(
            stderr,
            "Error: Could not load image file.\n"
        );

        return EXIT_FAILURE;
    }


    /*
     * Allocate output image.
     *
     * calloc() initializes the image to zero,
     * which leaves the unprocessed border pixels black.
     */
    size_t image_size =
        (size_t)width *
        (size_t)height *
        3;

    unsigned char *output_image =
        calloc(
            image_size,
            sizeof(unsigned char)
        );


    if (output_image == NULL) {

        fprintf(
            stderr,
            "Error: Could not allocate output image.\n"
        );

        stbi_image_free(input_image);

        return EXIT_FAILURE;
    }


    printf("Running Sobel operator...\n");


    /*
     * Measure only the Sobel computation,
     * not image loading or file writing.
     */
    struct timespec start;
    struct timespec end;

    clock_gettime(
        CLOCK_MONOTONIC,
        &start
    );


    if (convolve_sobel_color(
            input_image,
            output_image,
            width,
            height,
            num_threads) != 0) {

        stbi_image_free(input_image);
        free(output_image);

        return EXIT_FAILURE;
    }


    clock_gettime(
        CLOCK_MONOTONIC,
        &end
    );


    double elapsed_time =
        (end.tv_sec - start.tv_sec) +
        (end.tv_nsec - start.tv_nsec)
        / 1e9;


    printf(
        "Time taken with pthreads (%d threads): "
        "%.6f seconds\n",
        num_threads,
        elapsed_time
    );


    /*
     * Save the resulting edge-detection image.
     */
    char *output_path =
        "output_sobel_pthreads.bmp";


    if (!stbi_write_bmp(
            output_path,
            width,
            height,
            3,
            output_image)) {

        fprintf(
            stderr,
            "Error: Could not save output image.\n"
        );

        stbi_image_free(input_image);
        free(output_image);

        return EXIT_FAILURE;
    }


    printf(
        "Saved edge visual to '%s'\n",
        output_path
    );


    stbi_image_free(input_image);
    free(output_image);


    return EXIT_SUCCESS;
}