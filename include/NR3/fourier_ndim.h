#pragma once
#include "nr3.h"

#define Tora

void fourn(Doub *data, VecInt_I &nn, const Int isign);

void fourn(VecDoub_IO &data, VecInt_I &nn, const Int isign);



void rlft3(Doub *data, Doub *speq, const Int isign,
           const Int nn1, const Int nn2, const Int nn3);

void rlft3(Mat3DDoub_IO &data, MatDoub_IO &speq, const Int isign);

void rlft3(MatDoub_IO &data, VecDoub_IO &speq, const Int isign);