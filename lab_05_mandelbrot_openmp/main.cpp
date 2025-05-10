#include <stdio.h>
#include <math.h>
#include <vector>
#include <thread>
#include <chrono>
#include <iostream>

// kazdy watek ma zmierzyc swoj czas obliczen, na koncu program glowny ma odjac czas

using namespace std;
using namespace std::chrono;

const int iYmax = 3200;
const int iXmax = iYmax;
unsigned char color[iYmax][iXmax][3];


int N = iYmax;
int T = 10;

std::vector<double> times(T);

/* world ( double) coordinate = parameter plane*/
const double CxMin = -2.5;
const double CxMax = 1.5;
const double CyMin = -2.0;
const double CyMax = 2.0;
/* */
double PixelWidth = (CxMax - CxMin) / iXmax;
double PixelHeight = (CyMax - CyMin) / iYmax;
/* color component ( R or G or B) is coded from 0 to 255 */
/* it is 24 bit color RGB file */
const int MaxColorComponentValue = 255;
/*  */
const int IterationMax = 200;
/* bail-out value , radius of circle ;  */
const double EscapeRadius = 2;
double ER2 = EscapeRadius * EscapeRadius;

void func(int tid)
{
    double Zx, Zy;
    double Zx2, Zy2; /* Zx2=Zx*Zx;  Zy2=Zy*Zy  */
    double Cx, Cy;
    /* screen ( integer) coordinate */
    int iX, iY;
    int Iteration;

    int lb = tid * (N / T);
    int ub = lb + (N / T) - 1;

    const auto start(steady_clock::now());
    /* compute and write image data bytes to the file*/
    for (iY = lb; iY <= ub; iY++)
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
            /* liczba iteracji nie jest z gory ustalona*/
            for (Iteration = 0; Iteration < IterationMax && ((Zx2 + Zy2) < ER2); Iteration++)
            {
                Zy = 2 * Zx * Zy + Cy;
                Zx = Zx2 - Zy2 + Cx;
                Zx2 = Zx * Zx;
                Zy2 = Zy * Zy;
            };
            /* compute  pixel color (24 bit = 3 bytes) */
            if (Iteration == IterationMax)
            { /*  interior of Mandelbrot set = black */
                color[iY][iX][0] = 0;
                color[iY][iX][1] = 0;
                color[iY][iX][2] = 0;
            }
            else
            {                           /* exterior of Mandelbrot set = white */
                color[iY][iX][0] = tid * 25; /* Red*/
                color[iY][iX][1] = tid * 25;  /* Green */
                color[iY][iX][2] = tid * 25;  /* Blue */
            };
        }
    }

    const auto finish(steady_clock::now());
    const auto elapsed(duration_cast<milliseconds>(finish - start).count());

    times[tid] = elapsed;
}

int main()
{
    std::vector<std::thread> threads;

    FILE *fp;
    char *filename = "new1.ppm";
    char *comment = "# "; /* comment should start with # */
    /* Z=Zx+Zy*i  ;   Z0 = 0 */
    /*create new file,give it a name and open it in binary mode  */
    fp = fopen(filename, "wb"); /* b -  binary mode */
    /*write ASCII header to the file*/
    fprintf(fp, "P6\n %s\n %d\n %d\n %d\n", comment, iXmax, iYmax, MaxColorComponentValue);

    cout << "Ready to start...\n";
    const auto start(steady_clock::now());
    for (int i = 0; i < T; i++)
    {
        threads.push_back(std::thread(func, i));
    }

    for (auto &th : threads)
    {
        th.join();
    }

    const auto finish(steady_clock::now());
    const auto elapsed(duration_cast<milliseconds>(finish - start).count());
    cout << "\nN = " << N << " T = " << T << " elapsed time = " << elapsed << " ms\n";

    for (int i = 0; i < T; i++)
    {
        cout << "Thread " << i << " time = " << times[i] << " ms\n";
    }

    /*write color to the file*/
    fwrite(color, 1, 3 * iYmax * iXmax, fp);
    fclose(fp);
    return 0;
}