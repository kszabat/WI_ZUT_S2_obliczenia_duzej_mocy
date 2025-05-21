#include <stdio.h>
#include <math.h>
#include <vector>
#include <chrono>
#include <iostream>
#include <tbb/tbb.h>
// #include <tbb/parallel_for.h>
// #include <tbb/blocked_range.h>

using namespace std;
using namespace std::chrono;

const int iYmax = 3200;
const int iXmax = iYmax;
unsigned char color[iYmax][iXmax][3];

/* world ( double) coordinate = parameter plane*/
const double CxMin = -2.5;
const double CxMax = 1.5;
const double CyMin = -2.0;
const double CyMax = 2.0;

/* */
double PixelWidth = (CxMax - CxMin) / iXmax;
double PixelHeight = (CyMax - CyMin) / iYmax;
/* color component ( range or G or B) is coded from 0 to 255 */
/* it is 24 bit color RGB file */
const int MaxColorComponentValue = 255;
/* */
const int IterationMax = 200;
/* bail-out value, radius of circle */
const double EscapeRadius = 2;
double ER2 = EscapeRadius * EscapeRadius;

int main()
{
    FILE *fp;
    char *filename = "new1.ppm";
    char *comment = "# "; /* comment should start with # */
    /* Z=Zx+Zy*i  ;   Z0 = 0 */
    /*create new file,give it a name and open it in binary mode  */
    fp = fopen(filename, "wb"); /* b -  binary mode */
    /*write ASCII header to the file*/
    fprintf(fp, "P6\n %s\n %d\n %d\n %d\n", comment, iXmax, iYmax, MaxColorComponentValue);

    tbb::tick_count start = tbb::tick_count::now();

    // Nie musi być [&] go tablica color jest już globalna
    tbb::parallel_for(tbb::blocked_range<int>(0, iYmax), [](const tbb::blocked_range<int> &range) {
        // std::thread::id this_id = std::this_thread::get_id();
        // std::cout << "Thread ID: " << this_id << "\n";
        double Zx, Zy;
        double Zx2, Zy2; /* Zx2=Zx*Zx;  Zy2=Zy*Zy  */
        double Cx, Cy;
        /* screen ( integer) coordinate */
        int iX, iY;
        int Iteration;

        for (iY = range.begin(); iY < range.end(); iY++)
        {
            Cy = CyMin + iY * PixelHeight;
            if (fabs(Cy) < PixelHeight / 2)
                Cy = 0.0; /* Main antenna */
            for (iX = 0; iX < iXmax; iX++)
            {
                Cx = CxMin + iX * PixelWidth;
                /* initial value of orbit = critical point Z= 0 */
                Zx = 0.0;
                Zy = 0.0;
                Zx2 = Zx * Zx;
                Zy2 = Zy * Zy;

                /* compute orbit of critical point */
                for (Iteration = 0; Iteration < IterationMax && ((Zx2 + Zy2) < ER2); Iteration++)
                {
                    Zy = 2 * Zx * Zy + Cy;
                    Zx = Zx2 - Zy2 + Cx;
                    Zx2 = Zx * Zx;
                    Zy2 = Zy * Zy;
                };
                /* compute pixel color (24 bit = 3 bytes) */
                if (Iteration == IterationMax)
                { /* interior of Mandelbrot set = black */
                    color[iY][iX][0] = 0;
                    color[iY][iX][1] = 0;
                    color[iY][iX][2] = 0;
                }
                else
                {                           /* exterior of Mandelbrot set = white */
                    color[iY][iX][0] = MaxColorComponentValue; /* Red*/
                    color[iY][iX][1] = MaxColorComponentValue; /* Green */
                    color[iY][iX][2] = MaxColorComponentValue; /* Blue */
                };
            }
        }
    });

    tbb::tick_count finish = tbb::tick_count::now();
    double elapsed = (finish - start).seconds() * 1000; // Convert to milliseconds

    cout << "Elapsed time: " << elapsed << " ms\n";

    fwrite(color, 1, 3 * iYmax * iXmax, fp);
    fclose(fp);
    return 0;
}