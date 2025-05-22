#include <stdio.h>
#include <math.h>
#include <omp.h>
#include <iostream>

#define NUM_THREADS 12

const int iXmax = 24000;
const int iYmax = iXmax;
unsigned char color[iYmax][iXmax][3];

unsigned char threadColors[][3] = {
    {255, 0, 0},
    {0, 255, 0},
    {0, 0, 255},
    {255, 255, 0},
    {0, 255, 255},
    {255, 0, 255},
    {192, 192, 192},
    {255, 165, 0},
    {128, 0, 128},
    {0, 128, 0},
    {128, 128, 0},
    {0, 0, 128},
    {128, 128, 128},
    {255, 20, 147},
    {255, 105, 180},
    {255, 228, 181},
    {255, 228, 225},
    {240, 230, 140},
    {255, 222, 173},
    {255, 160, 122},
    {255, 127, 80}};

int main()
{
    /* screen ( integer) coordinate */
    int iX, iY;
    /* world ( double) coordinate = parameter plane*/
    double Cx, Cy;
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
    FILE *fp;
    char *filename = "new1.ppm";
    char *comment = "# "; /* comment should start with # */
    /* Z=Zx+Zy*i  ;   Z0 = 0 */
    double Zx, Zy;
    double Zx2, Zy2; /* Zx2=Zx*Zx;  Zy2=Zy*Zy  */
    /*  */
    int Iteration;
    const int IterationMax = 200;
    /* bail-out value , radius of circle ;  */
    const double EscapeRadius = 2;
    double ER2 = EscapeRadius * EscapeRadius;
    /*create new file,give it a name and open it in binary mode  */
    fp = fopen(filename, "wb"); /* b -  binary mode */
    /*write ASCII header to the file*/
    fprintf(fp, "P6\n %s\n %d\n %d\n %d\n", comment, iXmax, iYmax, MaxColorComponentValue);
    /* compute and write image data bytes to the file*/

    double start = omp_get_wtime();

/* parallelize the outer loop with OpenMP */
#pragma omp parallel num_threads(NUM_THREADS) private(iX, Cx, Zx, Zy, Zx2, Zy2, Iteration) shared(color)
    {
        int tid = omp_get_thread_num();
        
        unsigned char r = threadColors[tid][0];
        unsigned char g = threadColors[tid][1];
        unsigned char b = threadColors[tid][2];

#pragma omp for schedule(dynamic, 10)
        for (iY = 0; iY < iYmax; iY++)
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
                /* */
                for (Iteration = 0; Iteration < IterationMax && ((Zx2 + Zy2) < ER2); Iteration++)
                {
                    Zy = 2 * Zx * Zy + Cy;
                    Zx = Zx2 - Zy2 + Cx;
                    Zx2 = Zx * Zx;
                    Zy2 = Zy * Zy;
                };
   
                if (Iteration == IterationMax)
                {
                    color[iY][iX][0] = 0;
                    color[iY][iX][1] = 0;
                    color[iY][iX][2] = 0;
                }
                else
                {
                    color[iY][iX][0] = r; 
                    color[iY][iX][1] = g; 
                    color[iY][iX][2] = b; 
                }
            }
        }
    }

    double end = omp_get_wtime();

    std::cout << "Czas: " << end - start << " s\n";

    /*write color to the file*/
    // fwrite(color, 1, 3 * iYmax * iXmax, fp);
    fclose(fp);
    return 0;
}