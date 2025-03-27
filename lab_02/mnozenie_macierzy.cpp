#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <random>
#include <fstream>
#include <Eigen/Dense>

std::ofstream file("results.txt");

const int MATRIX_SIZE = 1024;
int THREADS_NUMBER;

std::string dynamiczna = "pofragmentowana";

// pamięć dynamiczna pofragmentowana
// std::vector<std::vector<int>> left_matrix;
// std::vector<std::vector<int>> right_matrix;
// std::vector<std::vector<int>> transposed_right_matrix;
// std::vector<std::vector<int>> result_matrix;

// pamięć dynamiczna liniowa
// std::vector<int> left_matrix;
// std::vector<int> right_matrix;
// std::vector<int> transposed_right_matrix;
// std::vector<int> result_matrix;

// pamięć statyczna
// int left_matrix[MATRIX_SIZE][MATRIX_SIZE];
// int right_matrix[MATRIX_SIZE][MATRIX_SIZE];
// int transposed_right_matrix[MATRIX_SIZE][MATRIX_SIZE];
// int result_matrix[MATRIX_SIZE][MATRIX_SIZE];

// Eigen
Eigen::MatrixXi left_matrix(MATRIX_SIZE, MATRIX_SIZE);
Eigen::MatrixXi right_matrix(MATRIX_SIZE, MATRIX_SIZE);
Eigen::MatrixXi transposed_right_matrix(MATRIX_SIZE, MATRIX_SIZE);
Eigen::MatrixXi result_matrix(MATRIX_SIZE, MATRIX_SIZE);

void generate_eigen_matrices(int size = MATRIX_SIZE)
{
    std::random_device random_device;
    std::mt19937 generator(random_device());
    std::uniform_int_distribution<int> distribution(0, 128);

    left_matrix = Eigen::MatrixXi::Random(MATRIX_SIZE, MATRIX_SIZE);
    right_matrix = Eigen::MatrixXi::Random(MATRIX_SIZE, MATRIX_SIZE);
    transposed_right_matrix = right_matrix.transpose();
    result_matrix = Eigen::MatrixXi::Zero(MATRIX_SIZE, MATRIX_SIZE);
}

void multiple_eigen() {
    result_matrix = left_matrix * right_matrix;
}

void generate_matrices(int size = MATRIX_SIZE)
{
    std::random_device random_device;
    std::mt19937 generator(random_device());
    std::uniform_int_distribution<int> distribution(0, 128);

    // pamięć dynamiczna pofragmentowana
    // left_matrix = std::vector<std::vector<int>>(size, std::vector<int>(size));
    // right_matrix = std::vector<std::vector<int>>(size, std::vector<int>(size));
    // transposed_right_matrix = std::vector<std::vector<int>>(size, std::vector<int>(size));
    // result_matrix = std::vector<std::vector<int>>(size, std::vector<int>(size));

    // pamięć dynamiczna liniowa
    left_matrix = std::vector<int>(size * size);
    right_matrix = std::vector<int>(size * size);
    transposed_right_matrix = std::vector<int>(size * size);
    result_matrix = std::vector<int>(size * size);

    for (int i = 0; i < size; i++)
    {
        for (int j = 0; j < size; j++)
        {
            // pamięć dynamiczna pofragmentowana
            // left_matrix[i][j] = distribution(generator);

            // const int random_number = distribution(generator);
            // right_matrix[i][j] = random_number;
            // transposed_right_matrix[j][i] = random_number;

            // pamięć dynamiczna liniowa
            left_matrix[i * size + j] = distribution(generator);

            const int random_number = distribution(generator);
            right_matrix[i * size + j] = random_number;
            transposed_right_matrix[j * size + i] = random_number;
        }
    }
}

void multiply_matrices_standard(int start = 0, int end = MATRIX_SIZE)
{
    for (int i = start; i < end; i++)
    {
        for (int j = 0; j < MATRIX_SIZE; j++)
        {
            int sum = 0;
            for (int k = 0; k < MATRIX_SIZE; k++)
            {
                // pamięć dynamiczna pofragmentowana
                // sum += left_matrix[i][k] * right_matrix[k][j];

                // pamieć dynamiczna liniowa
                sum += left_matrix[i * MATRIX_SIZE + k] * right_matrix[k * MATRIX_SIZE + j];
            }
            // pamięć dynamiczna pofragmentowana
            // result_matrix[i][j] = sum;
            // pamięć dynamiczna liniowa
            result_matrix[i * MATRIX_SIZE + j] = sum;
        }
    }
}

void multiply_matrices_transposed(int start = 0, int end = MATRIX_SIZE)
{
    for (int i = start; i < end; i++)
    {
        for (int j = 0; j < MATRIX_SIZE; j++)
        {
            int sum = 0;
            for (int k = 0; k < MATRIX_SIZE; k++)
            {
                // pamięć dynamiczna pofragmentowana
                // sum += left_matrix[i][k] * transposed_right_matrix[j][k];
            }
            // pamięć dynamiczna pofragmentowana
            // result_matrix[i][j] = sum;
            // pamięć dynamiczna liniowa
            result_matrix[i * MATRIX_SIZE + j] = sum;
        }
    }
}

void multiply_matrices_threads(bool transposed = false)
{
    // std::thread threads[THREADS_NUMBER];
    std::vector<std::thread> threads(THREADS_NUMBER);

    const int rows_per_thread = MATRIX_SIZE / THREADS_NUMBER;
    const int remaining_rows = MATRIX_SIZE % THREADS_NUMBER;

    void (*multiply_function)(int, int) = transposed ? multiply_matrices_transposed : multiply_matrices_standard;

    for (int i = 0; i < THREADS_NUMBER; i++)
    {
        const int start = i * rows_per_thread;
        int end = (i + 1) * rows_per_thread;

        if (i == THREADS_NUMBER - 1)
        {
            end += remaining_rows;
        }

        threads[i] = std::thread(multiply_function, start, end);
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

    auto start = std::chrono::high_resolution_clock::now();
    multiply_matrices_threads(false);
    auto end = std::chrono::high_resolution_clock::now();

    std::chrono::duration<double> elapsed_seconds = end - start;
    std::cout << "Elapsed time (threads): " << elapsed_seconds.count() << "s\n";
    file << "Elapsed time (threads): " << elapsed_seconds.count() << "s\n";

    start = std::chrono::high_resolution_clock::now();
    multiply_matrices_threads(true);
    end = std::chrono::high_resolution_clock::now();

    elapsed_seconds = end - start;
    std::cout << "Elapsed time (threads, transposed): " << elapsed_seconds.count() << "s\n";
    file << "Elapsed time (threads, transposed): " << elapsed_seconds.count() << "s\n";
}

int main_dynamiczna_pofragmentowana()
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

int main()
{
    main_dynamiczna_pofragmentowana();

    return 0;
}