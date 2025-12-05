#include "FFT/CudaPhaseOnlyCorrection.h"

#include "FFT/CuFFTWrapper.h"
#include "FFT/CUDAPOCKernel.h"
#include "Image/CUImageND.h"
#include "Cluster/Cluster.h"
#include <cuda_runtime.h>
#include <cufft.h>


#include <iostream>
#include "utility.h"

CudaPhaseOnlyCorrection::CudaPhaseOnlyCorrection(int width, int height, int depth) : 
    m_width(width),
    m_height(height),
    m_depth(depth),
    m_fftdata1(width, height, depth/2+1, true),
    m_fftdata2(width, height, depth/2+1, true),
    m_fftPOCResult(width, height, depth/2+1, true),
    m_POCResult(width, height, depth, false),
    m_fftWrapper(width, height, depth)
{}

point CudaPhaseOnlyCorrection::POC(CUImageND& image1, CUImageND& image2){

    m_fftWrapper.forwardFFT(image1, m_fftdata1);
    m_fftWrapper.forwardFFT(image2, m_fftdata2);
    CUImageKernel::CrossSpectrum(m_fftdata1.getGpuComplexData(), m_fftdata2.getGpuComplexData(), m_fftPOCResult.getGpuComplexData(), m_width, m_height, m_depth/2+1);
    m_fftWrapper.inverseFFT(m_fftPOCResult, m_POCResult);
    
    voxel peak = m_POCResult.max_voxel();
    ImageND hostPOCImage(m_width,m_height,m_depth);
    m_POCResult.copyToHost(&hostPOCImage);

    point COG;
    Cluster clusterforCOGculc;

    int xmin = std::max(peak.x - 2, 0);
    int xmax = std::min(peak.x + 2, m_width  - 1);

    int ymin = std::max(peak.y - 2, 0);
    int ymax = std::min(peak.y + 2, m_height - 1);

    int zmin = std::max(peak.z - 2, 0);
    int zmax = std::min(peak.z + 2, m_depth  - 1);

    for (int z = zmin; z <= zmax; z++) {
        for (int y = ymin; y <= ymax; y++) {
            for (int x = xmin; x <= xmax; x++) {
                voxel tmp{x, y, z, hostPOCImage.at(x,y,z)};
                clusterforCOGculc.addVoxel(tmp);
            }
        }
    }

    COG = clusterforCOGculc.getCOG();
    return COG;

}