#include "../nnue.h"

#include <fstream>

#ifdef _MSC_VER
#define PUSHED_MACRO
#pragma push_macro("_MSC_VER")
#undef _MSC_VER
#endif

#include "../incbin/incbin.h"

#ifdef PUSHED_MACRO
#pragma pop_macro("_MSC_VER")
#undef PUSHED_MACRO
#endif

#ifndef EVALFILE
#define EVALFILE // silence syntax highlighting
#endif

INCBIN(network, EVALFILE);

const RawWeights weights = *reinterpret_cast<const RawWeights*>(gnetworkData);

void preprocess(std::ofstream& outfile) {
    Weights* pp = new Weights();
    Weights& preprocessed = *pp;

    int16_t packus_map[MINI_ACC_SIZE];
    int16_t a[I16_PER_REG    ];
    int16_t b[I16_PER_REG    ];
    int8_t  c[I16_PER_REG * 2];

    for (int i = 0; i < I16_PER_REG; i++) {
        a[i] = i;
        b[i] = i + I16_PER_REG;
    }

    vec_t v_a = vec_loadu((vec_t*) a);
    vec_t v_b = vec_loadu((vec_t*) b);
    vec_storeu((vec_t*) &c[0], _mm256_packus_epi16(v_a, v_b));

    for (int i = 0; i < MINI_ACC_SIZE; i++)
        packus_map[i] = c[i % (I16_PER_REG * 2)] + i / (I16_PER_REG * 2);


    for (int blocking = 0; blocking < 2; blocking++)
        for (int fpc = 0; fpc < 12; fpc++)
            for (int fsq = 0; fsq < 64; fsq++)
                for (int bpc = 0; bpc < 12; bpc++)
                    for (int bsq = 0; bsq < 64; bsq++)
                        for (int n = 0; n < MINI_ACC_SIZE; n++)
                            if (!(bsq & 4)) {
                                if (!blocking)
                                    preprocessed.weights0[index_new<WHITE>(bpc, bsq, fpc, fsq, false) + n] = weights.weights0[index_old<WHITE>(bpc, bsq, fpc, fsq) + n];
                                else
                                    preprocessed.weights0[index_new<WHITE>(bpc, bsq, fpc, fsq, true ) + n] 
                                        = weights.weights0[index_old<WHITE>(bpc, bsq, fpc, fsq) + n] + weights.weights0[index_old<WHITE>(bpc, bsq, fpc, fsq) + n + RawWeights::N_WEIGHTS0 / 2];
                            }

    for (int sq = 0; sq < 64; sq++) {
        for (int c = 0; c < 2; c++) {
            for (int n = 0; n < MINI_ACC_SIZE; n++) {
                for (int m = 0; m < L2_SIZE; m++) {
                    int np = packus_map[n];

                    int oldSTM = L1_SIZE *  c + (sq * MINI_ACC_SIZE) + n;
                    int oldNTM = L1_SIZE * !c + ((sq ^ 56) * MINI_ACC_SIZE) + n;

                    int newSTM = L1_SIZE * 2 * c + (sq * MINI_ACC_SIZE * 2);
                    int newNTM = L1_SIZE * 2 * c + (sq * MINI_ACC_SIZE * 2) + MINI_ACC_SIZE;

                    int perm = (np / 4) * L2_SIZE * 4 + m * 4 + np % 4;

                    preprocessed.weights1[L2_SIZE * newSTM + perm] = weights.weights1[L2_SIZE * oldSTM + m];
                    preprocessed.weights1[L2_SIZE * newNTM + perm] = weights.weights1[L2_SIZE * oldNTM + m + L1_SIZE * L2_SIZE * 2];
                }
            }
        }
    }

    for (int sq = 0; sq < 64; sq++)
        for (int pc = 0; pc < 12; pc++)
            for (int n = 0; n < MINI_ACC_SIZE; n++)
                preprocessed.bias0[L1_SIZE * 2 * typeOf(pc) + (colorOf(pc) ? sq : sq ^ 56) * MINI_ACC_SIZE * 2 + MINI_ACC_SIZE * (!colorOf(pc)) + n]
                = preprocessed.weights0[index_new<WHITE>(pc, sq, pc, sq) + n];

    for (size_t i = 0; i < weights.bias1.size(); i++)
        preprocessed.bias1[i] = weights.bias1[i] * 255 * 193 / 127 / 512;

    for (size_t i = 0; i < weights.weights2.size(); i++)
        preprocessed.weights2[i] = float(weights.weights2[i]) / 8192.0f;

    for (size_t i = 0; i < weights.bias2.size(); i++)
        preprocessed.bias2[i] = float(weights.bias2[i]) / 8192.0f;

    for (size_t i = 0; i < weights.weights3.size(); i++)
        preprocessed.weights3[i] = float(weights.weights3[i]) / 8192.0f;

    for (size_t i = 0; i < weights.bias3.size(); i++)
        preprocessed.bias3[i] = float(weights.bias3[i]) / 8192.0f;

    outfile.write(reinterpret_cast<char*>(preprocessed.weights0.data()), preprocessed.weights0.size() * sizeof(int16_t));
    outfile.write(reinterpret_cast<char*>(preprocessed.bias0.data()), preprocessed.bias0.size() * sizeof(int16_t));
    outfile.write(reinterpret_cast<char*>(preprocessed.weights1.data()), preprocessed.weights1.size() * sizeof(int8_t));
    outfile.write(reinterpret_cast<char*>(preprocessed.bias1.data()), preprocessed.bias1.size() * sizeof(int));
    outfile.write(reinterpret_cast<char*>(preprocessed.weights2.data()), preprocessed.weights2.size() * sizeof(float));
    outfile.write(reinterpret_cast<char*>(preprocessed.bias2.data()), preprocessed.bias2.size() * sizeof(float));
    outfile.write(reinterpret_cast<char*>(preprocessed.weights3.data()), preprocessed.weights3.size() * sizeof(float));
    outfile.write(reinterpret_cast<char*>(preprocessed.bias3.data()), preprocessed.bias3.size() * sizeof(float));
}

int main(int argc, char** argv) {
    std::ofstream out(argv[1], std::ios::binary);

    preprocess(out);
}
