#include <stdio.h>
#include <math.h>
#include <vector>
#include <thread>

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
    {0, 255, 255}};

// globalne dane obrazka
std::vector<unsigned char> image(iXmax *iYmax * 3); // 3 bajty na pixel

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
                int color_id = thread_number % 3;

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

const int NUM_THREADS = 4;
int main()
{
    std::vector<std::thread> threads;

    int rows_per_thread = iYmax / NUM_THREADS;
    for (int i = 0; i < NUM_THREADS; ++i)
    {
        int startY = i * rows_per_thread;
        int endY = (i + 1) * rows_per_thread;
        if (i == NUM_THREADS - 1)
        {
            endY = iYmax; // Last thread takes the remaining rows
        }
        threads.push_back(std::thread(calculate_mandelbrot__thread, startY, endY, i));
    }

    for (auto &t : threads)
    {
        t.join();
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