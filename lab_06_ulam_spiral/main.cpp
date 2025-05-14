#include <iostream>
#include <vector>
#include <omp.h>
#include <cmath>
#include <algorithm>

// pamiętać o omp set nested
// OpenMP Ulam Spiral

const int MAX_SIZE = 400; // Maximum size of the spiral
const int NUM_OUTER_THREADS = 2;
const int NUM_INNER_THREADS = 2;
const int TOTAL_COLORS = NUM_OUTER_THREADS * NUM_INNER_THREADS;
const int MAX_COLORS = 6; // Maximum number of colors

// sprawdzić czy nie będzie szybciej na ciągłej tablicy rozmiar MAX_SIZE * MAX_SIZE * 3
unsigned char image[MAX_SIZE][MAX_SIZE][3];
const unsigned char WHITE[3] = {255, 255, 255};
const unsigned char THREAD_COLORS[][3] = {
    {255, 0, 0},
    {255, 0, 255},
    {0, 204, 0},
    {0, 0, 204},
    {255, 255, 0},
    {0, 255, 255}};

using namespace std;

// Function to check if a number is prime
int isprime(int n)
{
    int p;
    for (p = 2; p * p <= n; p++)
        if (n % p == 0)
            return 0;
    return n > 2;
}

// Function to get the Ulam spiral mapping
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
    FILE *fp;
    char *filename = "new1.ppm";
    char *comment = "# ";
    fp = fopen(filename, "wb");
    fprintf(fp, "P6\n %s\n %d\n %d\n %d\n", comment, MAX_SIZE, MAX_SIZE, 255);

    // Sprawdzić o co chodzi z tym nested - wiem jedynie, że musi być
    omp_set_nested(1);

#pragma omp parallel for num_threads(2)
    for (int i = 0; i < MAX_SIZE; i++)
    {
        const int outer_thread_id = omp_get_thread_num();
#pragma omp parallel for num_threads(2)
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

    // Write the image data to the file
    for (int i = 0; i < MAX_SIZE; i++)
    {
        for (int j = 0; j < MAX_SIZE; j++)
        {
            fwrite(image[i][j], sizeof(unsigned char), 3, fp);
        }
    }

    fclose(fp);
}