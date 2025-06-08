
#define CL_TARGET_OPENCL_VERSION 300

#include <CL/cl.h>
#include <iostream>
#include <vector>
#include <cstring>
#include <chrono>

char *readKernelSource(const char *filename, size_t *length)
{
    FILE *fp = fopen(filename, "r");
    if (!fp)
    {
        fprintf(stderr, "Nie można otworzyć pliku: %s\n", filename);
        return NULL;
    }

    fseek(fp, 0, SEEK_END);
    *length = ftell(fp);
    rewind(fp);

    char *source = (char *)malloc(*length + 1); // +1 na \0
    fread(source, 1, *length, fp);
    source[*length] = '\0'; // zakończ jako string

    fclose(fp);
    return source;
}

cl_platform_id getOpenCLPlatformByIndex(int index)
{
    cl_int err;
    cl_uint platformCount = 0;
    // Pobierz liczbę dostępnych platform
    err = clGetPlatformIDs(0, nullptr, &platformCount);
    if (err != CL_SUCCESS)
    {
        std::cerr << "Nie udało się uzyskać liczby platform OpenCL!" << std::endl;
        return nullptr;
    }
    // Sprawdź, czy żądany indeks jest w zakresie
    if (index >= platformCount)
    {
        std::cerr << "Indeks platformy poza zakresem!" << std::endl;
        return nullptr;
    }
    // Pobierz wszystkie platformy
    std::vector<cl_platform_id> platforms(platformCount);
    err = clGetPlatformIDs(platformCount, platforms.data(), nullptr);
    if (err != CL_SUCCESS)
    {
        std::cerr << "Nie udało się pobrać listy platform OpenCL!" << std::endl;
        return nullptr;
    }
    // Zwróć platformę na zadanym indeksie (np. 3 = 3 platforma)
    return platforms[index];
}

int main()
{
    // Inicjalizacja danych macierzy
    const unsigned int M = 12800, N = 12800, K = 12800; // Wymiary macierzy
    std::vector<float> A(N * N, 1.0f); // Macierz A
    std::vector<float> B(N * N, 1.0f); // Macierz B
    std::vector<float> C(N * N, 0.0f); // Macierz wynikowa C
    // Inicjalizacja OpenCL
    cl_int err;
    cl_platform_id platform = getOpenCLPlatformByIndex(0); // Wybierz pierwszą platformę OpenCL
    if (!platform)
    {
        std::cerr << "Nie udało się uzyskać platformy OpenCL!" << std::endl;
        return -1;
    }
    cl_device_id device;
    clGetDeviceIDs(platform, CL_DEVICE_TYPE_GPU, 1, &device, nullptr);
    char deviceName[1024];
    clGetDeviceInfo(device, CL_DEVICE_NAME, sizeof(deviceName), deviceName, nullptr);
    std::cout << "Selected Platform Device: " << deviceName << std::endl;
    size_t wg_size;
    cl_ulong local_mem;

    clGetDeviceInfo(device, CL_DEVICE_MAX_WORK_GROUP_SIZE, sizeof(size_t), &wg_size, NULL);
    clGetDeviceInfo(device, CL_DEVICE_LOCAL_MEM_SIZE, sizeof(cl_ulong), &local_mem, NULL);
    std::cout << "Max Work Group Size: " << wg_size << std::endl;
    std::cout << "Local Memory Size: " << local_mem / 1024 << " KB" << std::endl;
    // global memory size
    cl_ulong global_mem;
    clGetDeviceInfo(device, CL_DEVICE_GLOBAL_MEM_SIZE, sizeof(cl_ulong), &global_mem, NULL);
    std::cout << "Global Memory Size: " << global_mem / (1024 * 1024) << " MB" << std::endl;
    // compute units
    cl_uint compute_units;
    clGetDeviceInfo(device, CL_DEVICE_MAX_COMPUTE_UNITS, sizeof(cl_uint), &compute_units, NULL);
    std::cout << "Compute Units: " << compute_units << std::endl;

    cl_context context = clCreateContext(nullptr, 1, &device, nullptr, nullptr, &err);
    cl_queue_properties properties[] = {0}; // Brak specjalnych właściwości
    cl_command_queue queue = clCreateCommandQueueWithProperties(context, device, properties, &err);
    // Alokacja pamięci na dane
    cl_mem bufferA = clCreateBuffer(context, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR, sizeof(float) * N * N, A.data(), &err);
    cl_mem bufferB = clCreateBuffer(context, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR, sizeof(float) * N * N, B.data(), &err);
    cl_mem bufferC = clCreateBuffer(context, CL_MEM_WRITE_ONLY, sizeof(float) * N * N, nullptr, &err);
    // Załadowanie kodu kernelu
    size_t sourceSize;
    const char *kernelSource = readKernelSource("kernel.cl", &sourceSize);
    cl_program program = clCreateProgramWithSource(context, 1, &kernelSource, &sourceSize, &err);
    clBuildProgram(program, 1, &device, nullptr, nullptr, nullptr);
    if (err != CL_SUCCESS)
    {
        // Obsługa błędu
        size_t logSize;
        clGetProgramBuildInfo(program, device, CL_PROGRAM_BUILD_LOG, 0, nullptr, &logSize);
        std::vector<char> buildLog(logSize);
        clGetProgramBuildInfo(program, device, CL_PROGRAM_BUILD_LOG, logSize, buildLog.data(), nullptr);
        std::cerr << "Build Error:" << std::endl;
        std::cerr << buildLog.data() << std::endl;
    }

    cl_kernel kernel = clCreateKernel(program, "matrix_multiply_2d", &err);
    // Przekazanie danych do kernela
    clSetKernelArg(kernel, 0, sizeof(cl_mem), &bufferA);
    clSetKernelArg(kernel, 1, sizeof(cl_mem), &bufferB);
    clSetKernelArg(kernel, 2, sizeof(cl_mem), &bufferC);
    clSetKernelArg(kernel, 3, sizeof(unsigned int), &N);

    // Ustawienie rozmiaru grupy roboczej i globalnego rozmiaru
    size_t globalSize[] = {M, N};
    size_t ls = 8;                 // Rozmiar lokalnej grupy roboczej
    size_t localSize[] = {ls, ls}; // Wymiary grupy roboczej
    // Uruchomienie kernela
    auto start = std::chrono::high_resolution_clock::now();
    err = clEnqueueNDRangeKernel(queue, kernel, 2, nullptr, globalSize, localSize, 0, nullptr, nullptr);
    clFinish(queue);
    auto end = std::chrono::high_resolution_clock::now();
    // Pobranie wyników
    err = clEnqueueReadBuffer(queue, bufferC, CL_TRUE, 0, sizeof(float) * M * N, C.data(), 0, nullptr, nullptr);
    // Wyświetlenie wyników12
    std::cout << "C[0] = " << C[0] << std::endl;
    // Obliczenie czasu wykonania
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    std::cout << "Czas wykonania: " << duration << " ms" << std::endl;
    // Czyszczenie zasobów
    clReleaseMemObject(bufferA);
    clReleaseMemObject(bufferB);
    clReleaseMemObject(bufferC);
    clReleaseKernel(kernel);
    clReleaseProgram(program);
    clReleaseCommandQueue(queue);
    clReleaseContext(context);
    return 0;
}

// z zadania 1 wybrać najszybsze wyniki