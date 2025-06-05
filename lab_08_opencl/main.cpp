#include <iostream>
#include <vector>
#include <CL/cl.h>

int main()
{
    // Inicjalizacja OpenCL
    cl_int err;
    cl_uint platformCount;
    std::vector<cl_platform_id> platforms;
    // Pobranie platform OpenCL
    err = clGetPlatformIDs(0, nullptr, &platformCount);
    if (err != CL_SUCCESS)
    {
        std::cerr << "Failed to get OpenCL platforms!" << std::endl;
        return -1;
    }
    platforms.resize(platformCount);
    clGetPlatformIDs(platformCount, platforms.data(), nullptr);
    std::cout << "Found " << platformCount << " OpenCL platforms." << std::endl;
    for (cl_uint i = 0; i < platformCount; ++i)
    {
        char buffer[1024];
        clGetPlatformInfo(platforms[i], CL_PLATFORM_NAME, 1024, buffer, nullptr);
        std::cout << "Platform " << i + 1 << ": " << buffer << std::endl;
    }

    cl_platform_id selectedPlatform = platforms[0]; // Wybierz AMD (pierwsza platforma w tablicy)
    cl_uint deviceCount;
    err = clGetDeviceIDs(selectedPlatform, CL_DEVICE_TYPE_ALL, 0, nullptr, &deviceCount);
    if (err != CL_SUCCESS || deviceCount == 0)
    {
        std::cerr << "Failed to get devices for selected platform!" << std::endl;
        return 1;
    }
    std::vector<cl_device_id> devices(deviceCount);
    err = clGetDeviceIDs(selectedPlatform, CL_DEVICE_TYPE_ALL, deviceCount, devices.data(), nullptr);
    if (err != CL_SUCCESS)
    {
        std::cerr << "Failed to get device IDs!" << std::endl;
        return 1;
    }
    // Wyświetlenie informacji o urządzeniach
    for (cl_uint i = 0; i < deviceCount; ++i)
    {
        char deviceName[1024];
        clGetDeviceInfo(devices[i], CL_DEVICE_NAME, sizeof(deviceName), deviceName, nullptr);
        std::cout << "Selected Platform Device " << i + 1 << ": " << deviceName << std::endl;
    }

    for (cl_uint i = 0; i < deviceCount; ++i)
    {
        char deviceName[1024];
        cl_ulong globalMem;
        cl_uint computeUnits;
        clGetDeviceInfo(devices[i], CL_DEVICE_NAME, sizeof(deviceName), deviceName, nullptr);
        clGetDeviceInfo(devices[i], CL_DEVICE_GLOBAL_MEM_SIZE, sizeof(globalMem), &globalMem, nullptr);
        clGetDeviceInfo(devices[i], CL_DEVICE_MAX_COMPUTE_UNITS, sizeof(computeUnits), &computeUnits, nullptr);
        std::cout << "Device " << i + 1 << ": " << deviceName << std::endl;
        std::cout << " Global Memory: " << globalMem / (1024 * 1024) << " MB" << std::endl;
        std::cout << " Compute Units: " << computeUnits << std::endl;
    }

    

    return 0;
    
}