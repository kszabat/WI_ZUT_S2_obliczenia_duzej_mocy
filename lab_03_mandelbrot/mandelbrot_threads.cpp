#include <stdio.h>
#include <math.h>
#include <vector>
#include <thread>
#include <chrono>

const int iXmax = 800;
const int iYmax = 800;

const double CxMin = -2.5;
const double CxMax = 1.5;
const double CyMin = -2.0;
const double CyMax = 2.0;

const int MaxColorComponentValue = 255;

const int IterationMax = 200;

const double EscapeRadius = 2;
const double ER2 = EscapeRadius * EscapeRadius;

const double PixelWidth = (CxMax - CxMin) / iXmax;
const double PixelHeight = (CyMax - CyMin) / iYmax;

unsigned char theme[][3] = {
    {255, 255, 0},
    {255, 0, 255},
    {0, 255, 255},
    {255, 0, 0},
    {0, 255, 0},
    {0, 0, 255},
    {255, 255, 255},
    {0, 0, 0}};

std::vector<unsigned char> image(iXmax *iYmax * 3);

void calculate_mandelbrot__thread(int startY, int endY, int thread_number)
{
    double Zx, Zy;
    double Zx2, Zy2; /* Zx2=Zx*Zx;  Zy2=Zy*Zy  */
    int Iteration;
    unsigned char color[3];

    for (int iY = startY; iY < endY; iY++)
    {
        double Cy = CyMin + iY * PixelHeight;
        if (fabs(Cy) < PixelHeight / 2)
            Cy = 0.0; /* Main antenna */
        for (int iX = 0; iX < iXmax; iX++)
        {
            double Cx = CxMin + iX * PixelWidth;
            /* initial value of orbit = critical point Z= 0 */
            Zx = 0.0;
            Zy = 0.0;
            Zx2 = Zx * Zx;
            Zy2 = Zy * Zy;

            /* */
            for (Iteration = 0; Iteration < IterationMax && ((Zx2 + Zy2) < ER2); Iteration++)
            {
                Zy = 2 * Zx * Zy + Cy;
                Zx = Zx2 - Zy2 + Cx;
                Zx2 = Zx * Zx;
                Zy2 = Zy * Zy;
            };
            /* compute  pixel color (24 bit = 3 bytes) */
            int pixel_id = (iY * iXmax + iX) * 3;

            if (Iteration == IterationMax)
            { /*  interior of Mandelbrot set = black */
                color[0] = 0;
                color[1] = 0;
                color[2] = 0;
            }
            else
            { /* exterior of Mandelbrot set = white */
                int color_id = thread_number % 7;

                color[0] = theme[color_id][0];
                color[1] = theme[color_id][1];
                color[2] = theme[color_id][2];
            };
            /*write color to the file*/
            image[(iY * iXmax + iX) * 3 + 0] = color[0];
            image[(iY * iXmax + iX) * 3 + 1] = color[1];
            image[(iY * iXmax + iX) * 3 + 2] = color[2];
        }
    }
}

void run_mandelbrot(int num_threads)
{
    std::vector<std::thread> threads;

    int rows_per_thread = iYmax / num_threads;

    for (int i = 0; i < num_threads; ++i)
    {
        int startY = i * rows_per_thread;
        int endY = (i + 1) * rows_per_thread;
        if (i == num_threads - 1)
        {
            endY = iYmax;
        }
        threads.push_back(std::thread(calculate_mandelbrot__thread, startY, endY, i));
    }

    for (std::thread &t : threads)
    {
        t.join();
    }
}

// const int NUM_THREADS = 4;
int main()
{
    std::vector<int> thread_c = {1, 2, 4, 6, 8, 10, 12, 14, 16};

    for (auto num_threads : thread_c)
    {
        auto start_time = std::chrono::high_resolution_clock::now();
        run_mandelbrot(num_threads);
        run_mandelbrot(num_threads);
        run_mandelbrot(num_threads);
        auto end_time = std::chrono::high_resolution_clock::now();

        auto elapsed_time = end_time - start_time;

        auto elapsed_time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(elapsed_time).count();

        printf("%d threads:\t%ld ms\n", num_threads, elapsed_time_ms);
    }

    // Save the image to a file
    FILE *fp;
    char *filename = "new1_threads.ppm";
    char *comment = "# "; /* comment should start with # */
    /*create new file,give it a name and open it in binary mode  */
    fp = fopen(filename, "wb"); /* b -  binary mode */
    /*write ASCII header to the file*/
    fprintf(fp, "P6\n %s\n %d\n %d\n %d\n", comment, iXmax, iYmax, MaxColorComponentValue);
    /* compute and write image data bytes to the file*/
    fwrite(image.data(), 1, image.size(), fp);
    fclose(fp);

    return 0;
}