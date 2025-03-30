#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <random>
#include <fstream>
#include <Eigen/Dense>

std::ofstream file("results.txt");

const int MATRIX_SIZE = 2048;
int THREADS_NUMBER;

// Dynamic (fragmented)
std::vector<std::vector<int>> left_matrix_fragmented;
std::vector<std::vector<int>> right_matrix_fragmented;
std::vector<std::vector<int>> transposed_right_matrix_fragmented;
std::vector<std::vector<int>> result_matrix_fragmented;

// Dynamic (linear)
std::vector<int> left_matrix_linear;
std::vector<int> right_matrix_linear;
std::vector<int> transposed_right_matrix_linear;
std::vector<int> result_matrix_linear;

// Static
int left_matrix_static[MATRIX_SIZE][MATRIX_SIZE];
int right_matrix_static[MATRIX_SIZE][MATRIX_SIZE];
int transposed_right_matrix_static[MATRIX_SIZE][MATRIX_SIZE];
int result_matrix_static[MATRIX_SIZE][MATRIX_SIZE];

// Eigen matrices
Eigen::MatrixXi left_matrix_eigen(MATRIX_SIZE, MATRIX_SIZE);
Eigen::MatrixXi right_matrix_eigen(MATRIX_SIZE, MATRIX_SIZE);
Eigen::MatrixXi transposed_right_matrix_eigen(MATRIX_SIZE, MATRIX_SIZE);
Eigen::MatrixXi result_matrix_eigen(MATRIX_SIZE, MATRIX_SIZE);

void generate_matrices(int size = MATRIX_SIZE)
{
    // Dynamic (fragmented)
    left_matrix_fragmented = std::vector<std::vector<int>>(size, std::vector<int>(size));
    right_matrix_fragmented = std::vector<std::vector<int>>(size, std::vector<int>(size));
    transposed_right_matrix_fragmented = std::vector<std::vector<int>>(size, std::vector<int>(size));
    result_matrix_fragmented = std::vector<std::vector<int>>(size, std::vector<int>(size));

    // Dynamic (linear)
    left_matrix_linear = std::vector<int>(size * size);
    right_matrix_linear = std::vector<int>(size * size);
    transposed_right_matrix_linear = std::vector<int>(size * size);
    result_matrix_linear = std::vector<int>(size * size);

    std::random_device random_device;
    std::mt19937 generator(random_device());
    std::uniform_int_distribution<int> distribution(0, 128);

    for (int i = 0; i < size; i++)
    {
        for (int j = 0; j < size; j++)
        {
            const int random_number1 = distribution(generator);
            const int random_number2 = distribution(generator);

            // Dynamic (fragmented)
            left_matrix_fragmented[i][j] = random_number1;
            right_matrix_fragmented[i][j] = random_number2;
            transposed_right_matrix_fragmented[j][i] = random_number2;

            // Dynamic (linear)
            left_matrix_linear[i * size + j] = random_number1;
            right_matrix_linear[i * size + j] = random_number2;
            transposed_right_matrix_linear[j * size + i] = random_number2;

            // Static
            left_matrix_static[i][j] = random_number1;
            right_matrix_static[i][j] = random_number2;
            transposed_right_matrix_static[j][i] = random_number2;

            // Eigen
            left_matrix_eigen(i, j) = random_number1;
            right_matrix_eigen(i, j) = random_number2;
            transposed_right_matrix_eigen(j, i) = random_number2;
        }
    }
}

void multiply_matrices_static(int start = 0, int end = MATRIX_SIZE)
{
    for (int i = start; i < end; i++)
    {
        for (int j = 0; j < MATRIX_SIZE; j++)
        {
            int sum = 0;
            for (int k = 0; k < MATRIX_SIZE; k++)
            {
                sum += left_matrix_static[i][k] * right_matrix_static[k][j];
            }
            result_matrix_static[i][j] = sum;
        }
    }
}

void multiply_matrices_dynamic_fragmented(int start = 0, int end = MATRIX_SIZE)
{
    for (int i = start; i < end; i++)
    {
        for (int j = 0; j < MATRIX_SIZE; j++)
        {
            int sum = 0;
            for (int k = 0; k < MATRIX_SIZE; k++)
            {
                sum += left_matrix_fragmented[i][k] * right_matrix_fragmented[k][j];
            }
            result_matrix_fragmented[i][j] = sum;
        }
    }
}

void multiply_matrices_dynamic_linear(int start = 0, int end = MATRIX_SIZE)
{
    for (int i = start; i < end; i++)
    {
        for (int j = 0; j < MATRIX_SIZE; j++)
        {
            int sum = 0;
            for (int k = 0; k < MATRIX_SIZE; k++)
            {
                sum += left_matrix_linear[i * MATRIX_SIZE + k] * right_matrix_linear[k * MATRIX_SIZE + j];
            }
            result_matrix_linear[i * MATRIX_SIZE + j] = sum;
        }
    }
}

void multiply_matrices_dynamic_linear_transposed(int start = 0, int end = MATRIX_SIZE)
{
    for (int i = start; i < end; i++)
    {
        for (int j = 0; j < MATRIX_SIZE; j++)
        {
            int sum = 0;
            for (int k = 0; k < MATRIX_SIZE; k++)
            {
                sum += left_matrix_linear[i * MATRIX_SIZE + k] * transposed_right_matrix_linear[j * MATRIX_SIZE + k];
            }
            result_matrix_linear[i * MATRIX_SIZE + j] = sum;
        }
    }
}

void multiply_matrices_eigen(int start = 0, int end = MATRIX_SIZE)
{
    for (int i = start; i < end; i++)
    {
        result_matrix_eigen.row(i) = left_matrix_eigen.row(i) * right_matrix_eigen;
    }
}

void multiply_matrices_threads(
    int start = 0,
    int end = MATRIX_SIZE,
    void (*multiply_matrices_func)(int, int) = multiply_matrices_dynamic_fragmented)
{
    std::vector<std::thread> threads = std::vector<std::thread>(THREADS_NUMBER);

    const int rows_per_thread = MATRIX_SIZE / THREADS_NUMBER;
    const int remaining_rows = MATRIX_SIZE % THREADS_NUMBER;

    for (int i = 0; i < THREADS_NUMBER; i++)
    {
        const int start_row = i * rows_per_thread;
        int end_row = (i + 1) * rows_per_thread;

        if (i == THREADS_NUMBER - 1)
        {
            end_row += remaining_rows;
        }

        threads[i] = std::thread(multiply_matrices_func, start_row, end_row);
    }

    for (int i = 0; i < THREADS_NUMBER; i++)
    {
        threads[i].join();
    }
}

void main_threads_func()
{
    std::cout << "Number of threads: " << THREADS_NUMBER << std::endl;
    file << "Number of threads: " << THREADS_NUMBER << std::endl;

    // Dynamic (fragmented)
    auto start = std::chrono::high_resolution_clock::now();
    multiply_matrices_threads(0, MATRIX_SIZE, multiply_matrices_static);
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed_seconds = end - start;
    std::cout << "Elapsed time (static): " << elapsed_seconds.count() << "s\n";
    file << "Elapsed time (static): " << elapsed_seconds.count() << "s\n";

    // Dynamic (fragmented)
    start = std::chrono::high_resolution_clock::now();
    multiply_matrices_threads(0, MATRIX_SIZE, multiply_matrices_dynamic_fragmented);
    end = std::chrono::high_resolution_clock::now();
    elapsed_seconds = end - start;
    std::cout << "Elapsed time (dynamic, fragmented): " << elapsed_seconds.count() << "s\n";
    file << "Elapsed time (dynamic, fragmented): " << elapsed_seconds.count() << "s\n";

    // Dynamic (linear)
    start = std::chrono::high_resolution_clock::now();
    multiply_matrices_threads(0, MATRIX_SIZE, multiply_matrices_dynamic_linear);
    end = std::chrono::high_resolution_clock::now();
    elapsed_seconds = end - start;
    std::cout << "Elapsed time (dynamic, linear): " << elapsed_seconds.count() << "s\n";
    file << "Elapsed time (dynamic, linear): " << elapsed_seconds.count() << "s\n";

    // Dynamic (linear, transposed)
    start = std::chrono::high_resolution_clock::now();
    multiply_matrices_threads(0, MATRIX_SIZE, multiply_matrices_dynamic_linear_transposed);
    end = std::chrono::high_resolution_clock::now();
    elapsed_seconds = end - start;
    std::cout << "Elapsed time (dynamic, linear, transposed): " << elapsed_seconds.count() << "s\n";
    file << "Elapsed time (dynamic, linear, transposed): " << elapsed_seconds.count() << "s\n";

    // Eigen
    start = std::chrono::high_resolution_clock::now();
    multiply_matrices_threads(0, MATRIX_SIZE, multiply_matrices_eigen);
    end = std::chrono::high_resolution_clock::now();
    elapsed_seconds = end - start;
    std::cout << "Elapsed time (Eigen): " << elapsed_seconds.count() << "s\n";
    file << "Elapsed time (Eigen): " << elapsed_seconds.count() << "s\n";
}

int main()
{
    generate_matrices();

    for (int i = 1; i <= 8; i += 1)
    {
        THREADS_NUMBER = i;
        main_threads_func();
    }

    file.close();

    return 0;
}