#include <stdio.h>
#include <math.h>
#include <omp.h>
#include <iostream>
#include <cstdlib>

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

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        std::cerr << "Użycie: " << argv[0] << " <rozmiar_obrazka> <liczba_wątków>\n";
        return 1;
    }

    const int iXmax = atoi(argv[1]);
    const int iYmax = atoi(argv[1]);
    const int num_threads = atoi(argv[2]);

    // Alokacja pamięci dla tablicy kolorów
    unsigned char ***color = new unsigned char **[iYmax];
    for (int i = 0; i < iYmax; ++i)
    {
        color[i] = new unsigned char *[iXmax];
        for (int j = 0; j < iXmax; ++j)
        {
            color[i][j] = new unsigned char[3];
        }
    }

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
    const int MaxColorComponentValue = 255;
    FILE *fp;
    char *filename = "new1.ppm";
    char *comment = "# "; /* comment should start with # */
    /* Z=Zx+Zy*i  ;   Z0 = 0 */
    double Zx, Zy;
    double Zx2, Zy2; /* Zx2=Zx*Zx;  Zy2=Zy*Zy  */
    int Iteration;
    const int IterationMax = 200;
    const double EscapeRadius = 2;
    double ER2 = EscapeRadius * EscapeRadius;
    /*create new file,give it a name and open it in binary mode  */
    fp = fopen(filename, "wb"); /* b - binary mode */
    /*write ASCII header to the file*/
    fprintf(fp, "P6\n %s\n %d\n %d\n %d\n", comment, iXmax, iYmax, MaxColorComponentValue);

    double start = omp_get_wtime();

    omp_set_num_threads(num_threads);

    // Alokacja tablicy na statystyki iteracji
    long long *iterations_count = new long long[num_threads];
    for (int i = 0; i < num_threads; i++)
        iterations_count[i] = 0;

    // parallelize the outer loop with OpenMP
#pragma omp parallel private(iX, Cx, Zx, Zy, Zx2, Zy2, Iteration) shared(color, iterations_count)
    {
        int tid = omp_get_thread_num();

        unsigned char r = threadColors[tid][0];
        unsigned char g = threadColors[tid][1];
        unsigned char b = threadColors[tid][2];

        long long my_iter_count = 0; // lokalne zliczanie iteracji

#pragma omp for schedule(dynamic, 100)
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

                for (Iteration = 0; Iteration < IterationMax && ((Zx2 + Zy2) < ER2); Iteration++)
                {
                    Zy = 2 * Zx * Zy + Cy;
                    Zx = Zx2 - Zy2 + Cx;
                    Zx2 = Zx * Zx;
                    Zy2 = Zy * Zy;
                    // my_iter_count++; // zliczamy każdą iterację pętli wewnętrznej
                }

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

        // zapisanie lokalnej liczby iteracji do tablicy globalnej
        iterations_count[tid] += my_iter_count;
    }

    double end = omp_get_wtime();
    double elapsed = end - start;

    std::cout << "Rozmiar obrazka: " << iXmax << "x" << iYmax << "\n";
    std::cout << "Liczba wątków: " << num_threads << "\n";
    std::cout << "Czas wykonania: " << elapsed << " s\n";

    // wypisanie statystyk iteracji
    // std::cout << "\nStatystyka iteracji pętli wewnętrznej:\n";
    // long long total = 0;
    // for (int i = 0; i < num_threads; i++) {
    //     std::cout << "Wątek " << i << ": " << iterations_count[i] << " iteracji\n";
    //     total += iterations_count[i];
    // }
    // std::cout << "Suma wszystkich iteracji: " << total << "\n";

    delete[] iterations_count;

    // write color to the file (jeśli chcesz generować obrazek, odkomentuj)

    for (int iY = 0; iY < iYmax; iY++)
    {
        for (int iX = 0; iX < iXmax; iX++)
        {
            fwrite(color[iY][iX], 1, 3, fp);
        }
    }

    fclose(fp);

    // Zwolnienie pamięci
    for (int i = 0; i < iYmax; ++i)
    {
        for (int j = 0; j < iXmax; ++j)
        {
            delete[] color[i][j];
        }
        delete[] color[i];
    }
    delete[] color;

    return 0;
}
