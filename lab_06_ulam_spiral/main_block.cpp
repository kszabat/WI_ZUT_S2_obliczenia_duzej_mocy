#include <iostream>
#include <vector>
#include <omp.h>
#include <cmath>


const int MAX_SIZE = 400;
const int NUM_OUTER_THREADS = 2;
const int NUM_INNER_THREADS = 2;
const int TOTAL_COLORS = NUM_OUTER_THREADS * NUM_INNER_THREADS;

unsigned char image[MAX_SIZE][MAX_SIZE][3];
const unsigned char WHITE[3] = {255, 255, 255};
const unsigned char THREAD_COLORS[][3] = {
    {204, 0, 204},
    {255, 128, 0},
    {255, 255, 0},
    {54, 18, 128},
    {0, 255, 255},
    {0, 204, 204},
    {128, 0, 255},
    {128, 255, 0},
    {255, 0, 128},
    {18, 128, 54},
    {128, 128, 128},
    {192, 192, 192},
    {64, 64, 64},
    {128, 54, 18},
    {0, 128, 255},
    {255, 0, 255},
    {255, 0, 0},
    {0, 204, 0},
    {0, 0, 204},
    {204, 204, 0},
    {255, 255, 255},

};

using namespace std;

int isprime(int n)
{
    int p;
    for (p = 2; p * p <= n; p++)
        if (n % p == 0)
            return 0;
    return n > 2;
}

int ulam_get_map(int x, int y, int n)
{
    x -= (n - 1) / 2;
    y -= n / 2;
    int mx = abs(x), my = abs(y);
    int l = 2 * max(mx, my);
    int d = y >= x ? l * 3 + x + y : l - x - y;
    return pow(l - 1, 2) + d;
}

int main()
{
    double start_time, end_time;

    FILE *fp;
    char *filename = "new1.ppm";
    char *comment = "# ";
    fp = fopen(filename, "wb");
    fprintf(fp, "P6\n %s\n %d\n %d\n %d\n", comment, MAX_SIZE, MAX_SIZE, 255);

    omp_set_nested(1);

    start_time = omp_get_wtime();

#pragma omp parallel for num_threads(NUM_OUTER_THREADS)
    for (int i = 0; i < MAX_SIZE; i++)
    {
        const int outer_thread_id = omp_get_thread_num();
#pragma omp parallel for num_threads(NUM_INNER_THREADS)
        for (int j = 0; j < MAX_SIZE; j++)
        {
            const int inner_thread_id = omp_get_thread_num();
            const int combined_thread_id = outer_thread_id * NUM_INNER_THREADS + inner_thread_id;

            const int n = ulam_get_map(i, j, MAX_SIZE);
            const bool isPrime = isprime(n);

            if (isPrime)
            {
                image[i][j][0] = THREAD_COLORS[combined_thread_id % TOTAL_COLORS][0];
                image[i][j][1] = THREAD_COLORS[combined_thread_id % TOTAL_COLORS][1];
                image[i][j][2] = THREAD_COLORS[combined_thread_id % TOTAL_COLORS][2];
            }
            else
            {
                image[i][j][0] = WHITE[0];
                image[i][j][1] = WHITE[1];
                image[i][j][2] = WHITE[2];
            }
        }
    }

    end_time = omp_get_wtime();

    printf("Size of image: %d x %d\n", MAX_SIZE, MAX_SIZE);
    printf("Execution time: %f seconds\n", end_time - start_time);

    fwrite(image, sizeof(unsigned char), MAX_SIZE * MAX_SIZE * 3, fp);

    fclose(fp);
}