#include "Image/ImageND.h"
#include "FFT/CuFFTWrapper.h"

class Convolution{
private:
    ImageND* m_kernel;
    ImageND* m_noisepattern;
    int m_width;
    int m_height;
    int m_depth;
public:
    Convolution
}