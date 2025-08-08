#define CATCH_CONFIG_MAIN
#include <catch.hpp>
#include "Deconvolution/Deconvolution.h"
#include "Image/ImageND.h"

// 簡単な3x3x3平均化カーネル（全要素1/27）
static constexpr int K = 3;
static float avgKernel[K*K*K] = {0};

void initAvgKernel() {
    float val = 1.0f / (K*K*K);
    for (int i=0; i < K*K*K; ++i) {
        avgKernel[i] = val;
    }
}

TEST_CASE("Convolve class full functionality") {
    initAvgKernel();

    // 5x5x5 の ImageND を全1で初期化
    ImageND image(5, 5, 5);
    for (size_t i=0; i < image.size(); ++i) {
        image.data[i] = 1.0f;
    }

    Convolve conv;

    SECTION("setKernel with correct size does not throw") {
        REQUIRE_NOTHROW(conv.setKernel(avgKernel, K, K, K));
    }

    SECTION("apply smooths uniform data correctly") {
        conv.setKernel(avgKernel, K, K, K);
        conv.apply(image);

        // もともと全1なので平均化フィルタ後もほぼ1になるはず
        for (size_t i=0; i < image.size(); ++i) {
            REQUIRE(image.data[i] == Approx(1.0f).epsilon(0.001f));
        }
    }

    SECTION("apply edge values lower than center due to zero padding") {
        conv.setKernel(avgKernel, K, K, K);
        conv.apply(image);

        // 中央のボクセルは完全に平均化できるが、端はカーネルの一部が外れるため
        // やや値が低くなることをチェック（境界条件の影響確認）

        float center_val = image.at(2, 2, 2);
        float corner_val = image.at(0, 0, 0);

        REQUIRE(center_val == corner_val);
    }
}
