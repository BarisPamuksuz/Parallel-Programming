#include "EasyBMP.hpp" // Referenced: https://github.com/izanbf1803/EasyBMP
#include <complex>
#include "../include/CS426HW1.h"


void mandelbrot_serial(const int dim, const double zoom, const double offsetX, const double offsetY, const bool save_img_f) {
    double r;
    double m;
    int iterCount;
    const int MAX_ITER = 1000;
    std::complex z(0.0,0.0);
    std::complex<double> c;
    std::vector<int> iterationCounts(dim * dim);
    for(int y = 0; y < dim; y++){
        for (int x = 0; x < dim; x++){
            iterCount = 0;
            z.real(0.0);
            z.imag(0.0);
            r = (4.0 * x / dim - 2.0) / zoom + offsetX;
            m = (4.0 * y / dim - 2.0) / zoom + offsetY;
            c.real(r);
            c.imag(m);
            while( abs(z) <= 2.0 && iterCount < MAX_ITER){
                z = z*z + c;
                iterCount++;
            }
            iterationCounts[y * dim + x] = iterCount;
        }
    }
    
    EasyBMP::Image img(dim, dim, "mandelbrotImg_serial.png");
    int red, green, blue;
    for(int y = 0; y < dim; y++){
        int curIterCount;
        for(int x = 0; x < dim; x++){
            curIterCount = iterationCounts.at(y * dim + x);
            if (curIterCount == MAX_ITER) {
                img.SetPixel(x, y, EasyBMP::RGBColor(0 , 0, 0)); 
            }
            else{
                red = (curIterCount * 15) % 256;
                green = (curIterCount * 7) % 256;
                blue = (curIterCount * 4) % 256;
                
                img.SetPixel(x, y, EasyBMP::RGBColor(red, green, blue));
            }
           
        }
    }
    if(save_img_f){
        img.Write();
    }
}

void mandelbrot_parallel(const int dim, const double zoom, const double offsetX, const double offsetY, const bool save_img) {
    // todo
    long long dimSq = dim * dim;
    const int MAX_ITER = 1000;
    std::vector<int> iterationCounts(dim * dim);
    #pragma omp parallel for schedule(runtime)
    for(int y = 0; y < dim; y++){
        for (int x = 0; x < dim; x++){
            
            double r = (4.0 * x / dim - 2.0) / zoom + offsetX;
            double m = (4.0 * y / dim - 2.0) / zoom + offsetY;
            
            std::complex<double> c(r, m);
            std::complex<double> z(0.0, 0.0);
            
            int iterCount = 0;
            while( abs(z) <= 2.0  && iterCount < MAX_ITER){
                z = z*z + c;
                iterCount++;
            }
            iterationCounts[y * dim + x] = iterCount;
        }
    }

    EasyBMP::Image img(dim, dim, "mandelbrotImg_parallel.png");
    int red, green, blue;
    int curIterCount = 0;
    #pragma omp parallel for schedule(runtime) firstprivate(curIterCount)
    for(int y = 0; y < dim; y++){
        for(int x = 0; x < dim; x++){
            curIterCount = iterationCounts.at(y * dim + x);
            if (curIterCount == MAX_ITER) {
                img.SetPixel(x, y, EasyBMP::RGBColor(0 , 0, 0)); 
            }
            else{
                red = (curIterCount * 15) % 256;
                green = (curIterCount * 7) % 256;
                blue = (curIterCount * 4) % 256;
                
                img.SetPixel(x, y, EasyBMP::RGBColor(red, green, blue));
            }
           
        }
    }
    if(save_img){
        img.Write();
    }
}
