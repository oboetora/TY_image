#include "nr3.h"
#include "fourier.h"
#include "fourier_ndim.h"
#include <math.h>

void convlv(VecDoub_I &data, VecDoub_I &respns, const Int isign,
	VecDoub_O &ans, double EPSILON) {
	Int i,no2,n=data.size(),m=respns.size();
	Doub mag2,tmp;
	VecDoub temp(n);
	temp[0]=respns[0];
	for (i=1;i<(m+1)/2;i++) {
		temp[i]=respns[i];
		temp[n-i]=respns[m-i];
	}
	for (i=(m+1)/2;i<n-(m-1)/2;i++)
		temp[i]=0.0;
	for (i=0;i<n;i++)
		ans[i]=data[i];
	realft(ans,1);
	realft(temp,1);
	no2=n>>1;
	if (isign == 1) {
		for (i=2;i<n;i+=2) {
			tmp=ans[i];
			ans[i]=(ans[i]*temp[i]-ans[i+1]*temp[i+1])/no2;
			ans[i+1]=(ans[i+1]*temp[i]+tmp*temp[i+1])/no2;
		}
		ans[0]=ans[0]*temp[0]/no2;
		ans[1]=ans[1]*temp[1]/no2;
	} else if (isign == -1) {
		for (i=2;i<n;i+=2) {
			mag2 = SQR(temp[i]) + SQR(temp[i+1]);
            if (sqrt(mag2) < EPSILON) {
                ans[i] = 0.0;
                ans[i+1] = 0.0;
            } else {
				tmp = ans[i];
				ans[i] = (ans[i]*temp[i] + ans[i+1]*temp[i+1]) / mag2 / no2;
				ans[i+1] = (ans[i+1]*temp[i] - tmp*temp[i+1]) / mag2 / no2;
			}
		}
		if (SQR(temp[0])<EPSILON ||  SQR(temp[1]) < EPSILON) {
			ans[0] = 0.0;
			ans[1] = 0.0;
		} else {
			ans[0] = ans[0] / temp[0] / no2;
			ans[1] = ans[1] / temp[1] / no2;
		}
	} else throw("No meaning for isign in convlv");
	realft(ans,-1);
}


void convlv(VecFloa_I &data, VecFloa_I &respns, const Int isign,
	VecFloa_O &ans, double EPSILON) {
	Int i,no2,n=data.size(),m=respns.size();
	Floa mag2,tmp;
	VecFloa temp(n);
	temp[0]=respns[0];
	for (i=1;i<(m+1)/2;i++) {
		temp[i]=respns[i];
		temp[n-i]=respns[m-i];
	}
	for (i=(m+1)/2;i<n-(m-1)/2;i++)
		temp[i]=0.0;
	for (i=0;i<n;i++)
		ans[i]=data[i];
	realft(ans,1);
	realft(temp,1);
	no2=n>>1;
	if (isign == 1) {
		for (i=2;i<n;i+=2) {
			tmp=ans[i];
			ans[i]=(ans[i]*temp[i]-ans[i+1]*temp[i+1])/no2;
			ans[i+1]=(ans[i+1]*temp[i]+tmp*temp[i+1])/no2;
		}
		ans[0]=ans[0]*temp[0]/no2;
		ans[1]=ans[1]*temp[1]/no2;
	} else if (isign == -1) {
		for (i=2;i<n;i+=2) {
			mag2 = SQR(temp[i]) + SQR(temp[i+1]);
            if (mag2 < EPSILON) {
                ans[i] = 0.0;
                ans[i+1] = 0.0;
            } else {
				tmp = ans[i];
				ans[i] = (ans[i]*temp[i] + ans[i+1]*temp[i+1]) / mag2 / no2;
				ans[i+1] = (ans[i+1]*temp[i] - tmp*temp[i+1]) / mag2 / no2;
			}
		}
		if (SQR(temp[0])<EPSILON ||  SQR(temp[1]) < EPSILON) {
			ans[0] = 0.0;
			ans[1] = 0.0;
		} else {
			ans[0] = ans[0] / temp[0] / no2;
			ans[1] = ans[1] / temp[1] / no2;
		}
	} else throw("No meaning for isign in convlv");
	realft(ans,-1);
}

void convlv_LP(VecDoub_I &data, VecDoub_I &respns, const Int isign,
	VecDoub_O &ans, Doub EPSILON, Doub samp_F, Doub thresh) {
	Int i,no2,n=data.size(),m=respns.size();
	Doub mag2,tmp;
	VecDoub temp(n);
	temp[0]=respns[0];
	for (i=1;i<(m+1)/2;i++) {
		temp[i]=respns[i];
		temp[n-i]=respns[m-i];
	}
	for (i=(m+1)/2;i<n-(m-1)/2;i++)
		temp[i]=0.0;
	for (i=0;i<n;i++)
		ans[i]=data[i];
	realft(ans,1);
	realft(temp,1);
	no2=n>>1;
	if (isign == 1) {
		for (i=2;i<n;i+=2) {
			tmp=ans[i];
			ans[i]=(ans[i]*temp[i]-ans[i+1]*temp[i+1])/no2;
			ans[i+1]=(ans[i+1]*temp[i]+tmp*temp[i+1])/no2;
		}
		ans[0]=ans[0]*temp[0]/no2;
		ans[1]=ans[1]*temp[1]/no2;
	} else if (isign == -1) {
		for (i=2;i<n;i+=2) {
	        Doub spectol = (Doub) i * samp_F / (2*n);
			mag2 = SQR(temp[i]) + SQR(temp[i+1]);
			Doub dmag2=SQR(ans[i]) + SQR(ans[i+1]);
            if (spectol > thresh) {
				ans[i]=0;
				ans[i+1]=0;
            } else if(mag2 < EPSILON){
				Doub tmp_2 = ans[i-2];
				Doub tmp_1 = ans[i-1];
                ans[i] = tmp_2;
                ans[i+1] = tmp_1;
			} else{
				tmp = ans[i];
				ans[i] = (ans[i]*temp[i] + ans[i+1]*temp[i+1]) / mag2 / no2;
				ans[i+1] = (ans[i+1]*temp[i] - tmp*temp[i+1]) / mag2 / no2;
			}
		}
		if (SQR(temp[0]) < EPSILON ||  SQR(temp[1]) < EPSILON) {
			ans[0] = 0.0;
			ans[1] = 0.0;
		} else {
			ans[0] = ans[0] / temp[0] / no2;
			ans[1] = ans[1] / temp[1] / no2;
		}
	} else throw("No meaning for isign in convlv");
	realft(ans,-1);
}

void convlv_LP_Winner_const(VecDoub_I &data, VecDoub_I &respns, const Int isign,
	VecDoub_O &ans, Doub EPSILON, Doub samp_F, Doub thresh, Doub gamma) {
	Int i,no2,n=data.size(),m=respns.size();
	Doub mag2,tmp;
	VecDoub temp(n);
	temp[0]=respns[0];
	for (i=1;i<(m+1)/2;i++) {
		temp[i]=respns[i];
		temp[n-i]=respns[m-i];
	}
	for (i=(m+1)/2;i<n-(m-1)/2;i++)
		temp[i]=0.0;
	for (i=0;i<n;i++)
		ans[i]=data[i];
	realft(ans,1);
	realft(temp,1);
	no2=n>>1;
	if (isign == 1) {
		for (i=2;i<n;i+=2) {
			tmp=ans[i];
			ans[i]=(ans[i]*temp[i]-ans[i+1]*temp[i+1])/no2;
			ans[i+1]=(ans[i+1]*temp[i]+tmp*temp[i+1])/no2;
		}
		ans[0]=ans[0]*temp[0]/no2;
		ans[1]=ans[1]*temp[1]/no2;
	} else if (isign == -1) {
		for (i=2;i<n;i+=2) {
	        Doub spectol = (Doub) i * samp_F / (2*n);
			mag2 = SQR(temp[i]) + SQR(temp[i+1]) + gamma;
			// Doub dmag2=SQR(ans[i]) + SQR(ans[i+1]);
            if (spectol > thresh) {
				ans[i]=0;
				ans[i+1]=0;
            } else if(sqrt(mag2) < EPSILON){
				Doub tmp_2 = ans[i-2];
				Doub tmp_1 = ans[i-1];
                ans[i] = tmp_2;
                ans[i+1] = tmp_1;
			} else{
				tmp = ans[i];
				ans[i] = (ans[i]*temp[i] + ans[i+1]*temp[i+1]) / mag2 / no2;
				ans[i+1] = (ans[i+1]*temp[i] - tmp*temp[i+1]) / mag2 / no2;
			}
		}
		// if ((ans[0]/temp[0]) > EPSILON ||  (ans[1]/temp[1]) > EPSILON) {
		// 	ans[0] = 0.0;
		// 	ans[1] = 0.0;
		// } else {
			ans[0] = ans[0] / temp[0] / no2;
			ans[1] = ans[1] / temp[1] / no2;
		// }
	} else throw("No meaning for isign in convlv");
	realft(ans,-1);
}
void convlv_LP_Winner_Linear(VecDoub_I &data, VecDoub_I &respns, const Int isign,
	VecDoub_O &ans, Doub EPSILON, Doub samp_F, Doub thresh, Doub gamma_a, Doub gamma_b) {
	Int i,no2,n=data.size(),m=respns.size();
	Doub mag2,tmp;
	VecDoub temp(n);
	temp[0]=respns[0];
	for (i=1;i<(m+1)/2;i++) {
		temp[i]=respns[i];
		temp[n-i]=respns[m-i];
	}
	for (i=(m+1)/2;i<n-(m-1)/2;i++)
		temp[i]=0.0;
	for (i=0;i<n;i++)
		ans[i]=data[i];
	realft(ans,1);
	realft(temp,1);
	no2=n>>1;
	if (isign == 1) {
		for (i=2;i<n;i+=2) {
			tmp=ans[i];
			ans[i]=(ans[i]*temp[i]-ans[i+1]*temp[i+1])/no2;
			ans[i+1]=(ans[i+1]*temp[i]+tmp*temp[i+1])/no2;
		}
		ans[0]=ans[0]*temp[0]/no2;
		ans[1]=ans[1]*temp[1]/no2;
	} else if (isign == -1) {
		for (i=2;i<n;i+=2) {
	        Doub spectol = (Doub) i * samp_F / (2*n);
			Doub gamma = gamma_a*spectol + gamma_b;
			mag2 = SQR(temp[i]) + SQR(temp[i+1]) + gamma;
			Doub dmag2=SQR(ans[i]) + SQR(ans[i+1]);
            if (spectol > thresh) {
				ans[i]=0;
				ans[i+1]=0;
            } else if(sqrt(mag2) < EPSILON){
				Doub tmp_2 = ans[i-2];
				Doub tmp_1 = ans[i-1];
                ans[i] = tmp_2;
                ans[i+1] = tmp_1;
			} else{
				tmp = ans[i];
				ans[i] = (ans[i]*temp[i] + ans[i+1]*temp[i+1]) / mag2 / no2;
				ans[i+1] = (ans[i+1]*temp[i] - tmp*temp[i+1]) / mag2 / no2;
			}
		}
		// if ((ans[0]/temp[0]) > EPSILON ||  (ans[1]/temp[1]) > EPSILON) {
		// 	ans[0] = 0.0;
		// 	ans[1] = 0.0;
		// } else {
			ans[0] = ans[0] / temp[0] / no2;
			ans[1] = ans[1] / temp[1] / no2;
		// }
	} else throw("No meaning for isign in convlv");
	realft(ans,-1);
}

void convlv_LP_Winner_Log(VecDoub_I &data, VecDoub_I &respns, const Int isign,
	VecDoub_O &ans, Doub EPSILON, Doub samp_F, Doub thresh, Doub gamma_a, Doub gamma_b, Doub gamma_c) {
	Int i,no2,n=data.size(),m=respns.size();
	Doub mag2,tmp;
	VecDoub temp(n);
	temp[0]=respns[0];
	for (i=1;i<(m+1)/2;i++) {
		temp[i]=respns[i];
		temp[n-i]=respns[m-i];
	}
	for (i=(m+1)/2;i<n-(m-1)/2;i++)
		temp[i]=0.0;
	for (i=0;i<n;i++)
		ans[i]=data[i];
	realft(ans,1);
	realft(temp,1);
	no2=n>>1;
	if (isign == 1) {
		for (i=2;i<n;i+=2) {
			tmp=ans[i];
			ans[i]=(ans[i]*temp[i]-ans[i+1]*temp[i+1])/no2;
			ans[i+1]=(ans[i+1]*temp[i]+tmp*temp[i+1])/no2;
		}
		ans[0]=ans[0]*temp[0]/no2;
		ans[1]=ans[1]*temp[1]/no2;
	} else if (isign == -1) {
		for (i=2;i<n;i+=2) {
	        Doub spectol = (Doub) i * samp_F / (2*n);
			Doub gamma = gamma_a*log10(spectol+1) + gamma_b;
			mag2 = SQR(temp[i]) + SQR(temp[i+1]) + gamma;
			Doub dmag2=SQR(ans[i]) + SQR(ans[i+1]);
            if (spectol > thresh) {
				ans[i]=0;
				ans[i+1]=0;
            } else if(sqrt(mag2) < EPSILON){
				Doub tmp_2 = ans[i-2];
				Doub tmp_1 = ans[i-1];
                ans[i] = tmp_2;
                ans[i+1] = tmp_1;
			} else{
				tmp = ans[i];
				ans[i] = (ans[i]*temp[i] + ans[i+1]*temp[i+1]) / mag2 / no2;
				ans[i+1] = (ans[i+1]*temp[i] - tmp*temp[i+1]) / mag2 / no2;
			}
		}
		// if ((ans[0]/temp[0]) > EPSILON ||  (ans[1]/temp[1]) > EPSILON) {
		// 	ans[0] = 0.0;
		// 	ans[1] = 0.0;
		// } else {
			ans[0] = ans[0] / temp[0] / no2;
			ans[1] = ans[1] / temp[1] / no2;
		// }
	} else throw("No meaning for isign in convlv");
	realft(ans,-1);
}

void convlv2D(MatDoub_I &data, MatDoub_I &respns, const Int isign,
              MatDoub_O &ans, double EPSILON) {
    Int i, j, n1 = data.ncols(), n2 = data.nrows();
    Int m1 = respns.ncols(), m2 = respns.nrows();

    VecDoub speq(2 * n2, 0.0); // 周波数スペクトル用のベクトル
	VecDoub speq_a(2*n2, 0.0);
    VecDoub speq_r(2 * m2, 0.0); // 周波数スペクトル用のベクトル
    MatDoub temp(m2, m1); // ゼロ埋めした応答関数


	for(i=0;i<m1;i++)temp[i][0] = respns[i][0];

    for (i = 0; i < m1; i++){
        for (j = 1; j < (m2+1)/2; j++) {
            temp[i][j] = respns[i][j];
            temp[i][n2 - j] = respns[i][m2 - j];
        }
		for(j=(m2+1)/2;j<n2-(m2-1)/2;j++) temp[i][j]=0.0;
	}
	

    for(int i=0;i<n1;i++){
		for(int j=0;j<n2;j++){
			ans[i][j] = data[i][j]; // データのコピー
		}
	}

    rlft3(ans, speq, 1); // データのフーリエ変換
    rlft3(temp, speq_r, 1); // 応答関数のフーリエ変換
    Int no2 = n1 * n2 / 2;
    // 畳み込み計算
    if (isign == 1) {
        for (i = 0; i < n1; i++) {
            for (j = 2; j < n2; j+=2) {
                double temp_real = ans[i][j];
                ans[i][j] = (ans[i][j] * temp[i][j] - ans[i][j + 1] * temp[i][j + 1]) / no2;
                ans[i][j + 1] = (ans[i][j + 1] * temp[i][j] + temp_real * temp[i][j + 1]) / no2;
            }
			ans[i][0]=ans[i][0]*temp[i][0]/no2;
			ans[i][1]=ans[i][1]*temp[i][1]/no2;
        }
		// for(i=0;i<2*n1;i+=2){
		// 	speq_a[i]=(speq[i]*speq_r[i]-speq[i+1]*speq_r[i+1])/no2;
		// 	speq_a[i+1]=(speq[i+1]*speq_r[i]+speq[i]*speq_r[i+1])/no2;
		// }
    } else if (isign == -1) {
        for (i = 0; i < n1; i++) {
            for (j = 2; j < n2; j+=2) {
                double mag2 = temp[i][j] * temp[i][j] + temp[i][j + 1] * temp[i][j + 1];
                if (mag2 < EPSILON) {
                    ans[i][j] = 0.0;
                    ans[i][j + 1] = 0.0;
                } else {
                    double temp_real = ans[i][j];
                    ans[i][j] = (ans[i][j] * temp[i][j] + ans[i][j + 1] * temp[i][j + 1]) / mag2 / no2;
                    ans[i][j + 1] = (ans[i][j + 1] * temp[i][j] - temp_real * temp[i][j + 1]) / mag2 / no2;
                }
            }
			if (SQR(temp[i][0])<EPSILON ||  SQR(temp[i][1]) < EPSILON) {
				ans[i][0] = 0.0;
				ans[i][1] = 0.0;
			} else {
				ans[i][0] = ans[i][0] / temp[i][0] / no2;
				ans[i][1] = ans[i][1] / temp[i][1] / no2;
			}
        }
		// for(i=0;i<2*n1;i+=2){
		// 	double mag = SQR(speq[i])+SQR(speq[i+1]);
		// 	speq_a[i] = (speq[i]*speq_r[i] + speq[i+1]*speq_r[i+1]) / mag / no2;
		// 	speq_a[i+1] = (speq[i+1]*speq_r[i] - speq[i]*speq_r[i+1]) / mag / no2;
		// }

    } else {
        throw("Invalid value for isign");
    }
    rlft3(ans, speq_a, -1); // 逆フーリエ変換
}

void convlv3D(Mat3DDoub_I &data, Mat3DDoub_I &respns, const Int isign,
              Mat3DDoub_O &ans, double EPSILON)
{
	Int i, j, d, n1 = data.dim3(), n2 = data.dim2(), n3 = data.dim1(); 
    Int m1 = respns.dim3(), m2 = respns.dim2(), m3 = respns.dim1();

	MatDoub speq(n2, 2*n3, 0.0);
	MatDoub speq_a(n2, 2*n3, 0.0);
	MatDoub speq_r(m2, 2*m3, 0.0);
    Mat3DDoub temp(m1, m2, m3);


	for(d=0;d<m1;d++){
		for(i=0;i<m2;i++){
			temp[d][i][0] = respns[d][i][0];
		}
	}

	for(d=0;d<m1;d++){
		for (i=0;i<m2;i++){
			for (j=1;j<(m3+1)/2;j++) {
				temp[d][i][j] = respns[d][i][j];
				temp[d][i][n3 - j] = respns[d][i][m3 - j];
			}
			for(j=(m3+1)/2;j<n3-(m3-1)/2;j++) temp[d][i][j]=0.0;
		}
	}
	
	for(d=0;d<n1;d++){
		for(i=0;i<n2;i++){
			for(j=0;j<n3;j++){
				ans[d][i][j] = data[d][i][j]; // データのコピー
			}
		}
	}

    rlft3(ans, speq, 1); // データのフーリエ変換
    rlft3(temp, speq_r, 1); // 応答関数のフーリエ変換
    Int no2 = n1 * n2 * n3 / 2;
    // 畳み込み計算
    if (isign == 1) {
		for(d=0;d<n1;d++){
			for (i=0;i<n2;i++){
				for (j=2;j<n3;j+=2){
					double temp_real = ans[d][i][j];
					ans[d][i][j] = (ans[d][i][j] * temp[d][i][j] - ans[d][i][j + 1] * temp[d][i][j + 1]) / no2;
					ans[d][i][j + 1] = (ans[d][i][j + 1] * temp[d][i][j] + temp_real * temp[d][i][j + 1]) / no2;
				}
				ans[d][i][0]=ans[d][i][0]*temp[d][i][0]/no2;
				ans[d][i][1]=ans[d][i][1]*temp[d][i][1]/no2;
			}
		}
    } else if (isign == -1) {
		for(d=0;d<n1;d++){
			for (i=0;i<n2;i++){
				for (j=2;j<n3;j+=2){
					double mag2 = temp[d][i][j] * temp[d][i][j] + temp[d][i][j + 1] * temp[d][i][j + 1];
					if (mag2 < EPSILON) {
						ans[d][i][j] = 0.0;
						ans[d][i][j + 1] = 0.0;
					} else {
						double temp_real = ans[d][i][j];
						ans[d][i][j] = (ans[d][i][j] * temp[d][i][j] + ans[d][i][j+1] * temp[d][i][j+1]) / mag2 / no2;
						ans[d][i][j + 1] = (ans[d][i][j + 1] * temp[d][i][j] - temp_real * temp[d][i][j + 1]) / mag2 / no2;
					}
				}
				if (SQR(temp[d][i][0])<EPSILON ||  SQR(temp[d][i][1]) < EPSILON) {
					ans[d][i][0] = 0.0;
					ans[d][i][1] = 0.0;
				} else {
					ans[d][i][0] = ans[d][i][0] / temp[d][i][0] / no2;
					ans[d][i][1] = ans[d][i][1] / temp[d][i][1] / no2;
				}
			}
		}	

    } else {
        throw("Invalid value for isign");
    }
    rlft3(ans, speq_a, -1); // 逆フーリエ変換
}


void convlv3D_Wienner_const(Mat3DDoub_I &data, Mat3DDoub_I &respns, const Int isign,
              Mat3DDoub_O &ans, Doub EPSILON, Doub gamma)
{
	Int i, j, d, n1 = data.dim3(), n2 = data.dim2(), n3 = data.dim1(); 
    Int m1 = respns.dim3(), m2 = respns.dim2(), m3 = respns.dim1();

	MatDoub speq(n2, 2*n3, 0.0);
	MatDoub speq_a(n2, 2*n3, 0.0);
	MatDoub speq_r(m2, 2*m3, 0.0);
    Mat3DDoub temp(m1, m2, m3);


	for(d=0;d<m1;d++){
		for(i=0;i<m2;i++){
			temp[d][i][0] = respns[d][i][0];
		}
	}

	for(d=0;d<m1;d++){
		for (i=0;i<m2;i++){
			for (j=1;j<(m3+1)/2;j++) {
				temp[d][i][j] = respns[d][i][j];
				temp[d][i][n3 - j] = respns[d][i][m3 - j];
			}
			for(j=(m3+1)/2;j<n3-(m3-1)/2;j++) temp[d][i][j]=0.0;
		}
	}
	
	for(d=0;d<n1;d++){
		for(i=0;i<n2;i++){
			for(j=0;j<n3;j++){
				ans[d][i][j] = data[d][i][j]; // データのコピー
			}
		}
	}

    rlft3(ans, speq, 1); // データのフーリエ変換
    rlft3(temp, speq_r, 1); // 応答関数のフーリエ変換
    Int no2 = n1 * n2 * n3 / 2;
    // 畳み込み計算
    if (isign == 1) {
		for(d=0;d<n1;d++){
			for (i=0;i<n2;i++){
				for (j=2;j<n3;j+=2){
					double temp_real = ans[d][i][j];
					ans[d][i][j] = (ans[d][i][j] * temp[d][i][j] - ans[d][i][j + 1] * temp[d][i][j + 1]) / no2;
					ans[d][i][j + 1] = (ans[d][i][j + 1] * temp[d][i][j] + temp_real * temp[d][i][j + 1]) / no2;
				}
				ans[d][i][0]=ans[d][i][0]*temp[d][i][0]/no2;
				ans[d][i][1]=ans[d][i][1]*temp[d][i][1]/no2;
			}
		}
    } else if (isign == -1) {
		for(d=0;d<n1;d++){
			for (i=0;i<n2;i++){
				for (j=2;j<n3;j+=2){
					double mag2 = temp[d][i][j] * temp[d][i][j] + temp[d][i][j + 1] * temp[d][i][j + 1] + gamma;
					if (mag2 < EPSILON) {
						ans[d][i][j] = 0.0;
						ans[d][i][j + 1] = 0.0;
					} else {
						double temp_real = ans[d][i][j];
						ans[d][i][j] = (ans[d][i][j] * temp[d][i][j] + ans[d][i][j+1] * temp[d][i][j+1]) / mag2 / no2;
						ans[d][i][j + 1] = (ans[d][i][j + 1] * temp[d][i][j] - temp_real * temp[d][i][j + 1]) / mag2 / no2;
					}
				}
				if (SQR(temp[d][i][0])<EPSILON ||  SQR(temp[d][i][1]) < EPSILON) {
					ans[d][i][0] = 0.0;
					ans[d][i][1] = 0.0;
				} else {
					ans[d][i][0] = ans[d][i][0] / temp[d][i][0] / no2;
					ans[d][i][1] = ans[d][i][1] / temp[d][i][1] / no2;
				}
			}
		}	

    } else {
        throw("Invalid value for isign");
    }
    rlft3(ans, speq_a, -1); // 逆フーリエ変換
}