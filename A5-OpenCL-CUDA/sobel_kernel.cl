__constant int Gx[3][3] = {
    {-1, 0, 1},
    {-2, 0, 2},
    {-1, 0, 1}
};

__constant int Gy[3][3] = {
    {-1, -2, -1},
    { 0,  0,  0},
    { 1,  2,  1}
};

__kernel void convolve_sobel_color(
    __global const unsigned char *input,
    __global unsigned char *output,
    int width,
    int height,
    int channels)
{
    int j = get_global_id(0);
    int i = get_global_id(1);

    // Border pixels stay black because a 3x3 kernel needs neighboring pixels
    if (i == 0 || i >= height - 1 || j == 0 || j >= width - 1) {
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

        float magnitude = sqrt((sum_x * sum_x) + (sum_y * sum_y));
        magnitude *= 2.0f;
        magnitude = clamp(magnitude, 0.0f, 255.0f);

        int out_idx = (i * width + j) * channels + c;
        output[out_idx] = (unsigned char)magnitude;
    }
}
