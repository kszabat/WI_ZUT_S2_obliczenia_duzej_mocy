#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <random>
#include <fstream>

std::ofstream file("results.txt");

int MATRIX_SIZE = 2048;
int THREADS_NUMBER;

std::vector<std::vector<int>> left_matrix;
std::vector<std::vector<int>> right_matrix;
std::vector<std::vector<int>> transposed_right_matrix;
std::vector<std::vector<int>> result_matrix;

void generate_matrices(int size = MATRIX_SIZE) {
    left_matrix = std::vector<std::vector<int>>(size, std::vector<int>(size));
    right_matrix = std::vector<std::vector<int>>(size, std::vector<int>(size));
    transposed_right_matrix = std::vector<std::vector<int>>(size, std::vector<int>(size));
    result_matrix = std::vector<std::vector<int>>(size, std::vector<int>(size));

    std::random_device random_device;
    std::mt19937 generator(random_device());
    std::uniform_int_distribution<int> distribution(0, 128);

    for (int i = 0; i < size; i++) {
        for (int j = 0; j < size; j++) {
            left_matrix[i][j] = distribution(generator);

            const int random_number = distribution(generator);
            right_matrix[i][j] = random_number;
            transposed_right_matrix[j][i] = random_number;
        }
    }
}

void multiply_matrices(int start = 0, int end = MATRIX_SIZE, bool transposed = false) {
    
    for (int i = start; i < end; i++) {
        for (int j = 0; j < MATRIX_SIZE; j++) {
            int sum = 0;
            for (int k = 0; k < MATRIX_SIZE; k++) {
                if (transposed) {
                    sum += left_matrix[i][k] * transposed_right_matrix[j][k];
                } else {
                    sum += left_matrix[i][k] * right_matrix[k][j];
                }
            }
            result_matrix[i][j] = sum;
        }
    }
}

void multiply_matrices_standard(int start = 0, int end = MATRIX_SIZE) {
    for (int i = start; i < end; i++) {
        for (int j = 0; j < MATRIX_SIZE; j++) {
            int sum = 0;
            for (int k = 0; k < MATRIX_SIZE; k++) {
                sum += left_matrix[i][k] * right_matrix[k][j];
            }
            result_matrix[i][j] = sum;
        }
    }
}

void multiply_matrices_transposed(int start = 0, int end = MATRIX_SIZE) {
    for (int i = start; i < end; i++) {
        for (int j = 0; j < MATRIX_SIZE; j++) {
            int sum = 0;
            for (int k = 0; k < MATRIX_SIZE; k++) {
                sum += left_matrix[i][k] * transposed_right_matrix[j][k];
            }
            result_matrix[i][j] = sum;
        }
    }
}


void multiply_matrices_threads(bool transposed = false) {
    std::thread threads[THREADS_NUMBER];

    const int rows_per_thread = MATRIX_SIZE / THREADS_NUMBER;
    const int remaining_rows = MATRIX_SIZE % THREADS_NUMBER;

    void (*multiply_function)(int, int) = transposed ? multiply_matrices_transposed : multiply_matrices_standard;

    for (int i = 0; i < THREADS_NUMBER; i++) {
        const int start = i * rows_per_thread;
        int end = (i + 1) * rows_per_thread;

        if (i == THREADS_NUMBER - 1) {
            end += remaining_rows;
        }

        // threads[i] = std::thread(multiply_matrices, start, end, transposed);
        // if (transposed) {
        //     threads[i] = std::thread(multiply_matrices_transposed, start, end);
        // } else {
        //     threads[i] = std::thread(multiply_matrices_standard, start, end);
        // }

        threads[i] = std::thread(multiply_function, start, end);
    }

    for (int i = 0; i < THREADS_NUMBER; i++) {
        threads[i].join();
    }
}

void main_threads_func() {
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

void display_matrices() {
    std::cout << "Left matrix:\n";
    for (const auto& row : left_matrix) {
        for (const auto& elem : row) {
            std::cout << elem << " ";
        }
        std::cout << "\n";
    }

    std::cout << "Right matrix:\n";
    for (const auto& row : right_matrix) {
        for (const auto& elem : row) {
            std::cout << elem << " ";
        }
        std::cout << "\n";
    }

    std::cout << "Result matrix:\n";
    for (const auto& row : result_matrix) {
        for (const auto& elem : row) {
            std::cout << elem << " ";
        }
        std::cout << "\n";
    }
}


int main() {
    generate_matrices();

    // sequential
    // auto start = std::chrono::high_resolution_clock::now();
    // multiply_matrices_standard();
    // auto end = std::chrono::high_resolution_clock::now();

    // std::chrono::duration<double> elapsed_seconds = end - start;
    // std::cout << "Elapsed time (sequential): " << elapsed_seconds.count() << "s\n";
    // file << "Elapsed time (sequential): " << elapsed_seconds.count() << "s\n";

    // start = std::chrono::high_resolution_clock::now();
    // multiply_matrices_transposed();
    // end = std::chrono::high_resolution_clock::now();

    // elapsed_seconds = end - start;
    // std::cout << "Elapsed time (sequential, transposed): " << elapsed_seconds.count() << "s\n";
    // file << "Elapsed time (sequential, transposed): " << elapsed_seconds.count() << "s\n";


    THREADS_NUMBER = 1;
    main_threads_func();
    // threads
    for (int i = 2; i <= 12; i += 2) {
        THREADS_NUMBER = i;
        main_threads_func();
    }

    file.close();

    // display_matrices();

    return 0;
}