#include "nnue.h"
#include "Constants.h"
#include "BitStuff.h"
#include "Utility.h"
#include <cstring>
#include <fstream>
#include <tuple>
#include <cmath>

#ifdef _MSC_VER
#define PUSHED_MACRO
#pragma push_macro("_MSC_VER")
#undef _MSC_VER
#endif

#include "incbin/incbin.h"

#ifdef PUSHED_MACRO
#pragma pop_macro("_MSC_VER")
#undef PUSHED_MACRO
#endif

#ifndef EVALFILE
#define EVALFILE // silence syntax highlighting
#endif

#ifndef WDLFILE
#define WDLFILE // silence syntax highlighting
#endif

INCBIN(network, EVALFILE);
INCBIN(wdlHead, WDLFILE);

const Weights defaultWeights = *reinterpret_cast<const Weights*>(gnetworkData);
const WDLHead defaultWdl     = *reinterpret_cast<const WDLHead*>(gwdlHeadData);

void Net::loadDefaultNet() {
    for (int fpc = 0; fpc < 12; fpc++)
        for (int fsq = 0; fsq < 64; fsq++)
            for (int bpc = 0; bpc < 12; bpc++)
                for (int bsq = 0; bsq < 64; bsq++)
                    for (int i = 0; i < 32; i++) {
                        int flip = (bsq & 4) ? 7 : 0;

                        int indexWhite = index<WHITE>(fpc, fsq);
                        int offset = indexWhite * L1_SIZE * 12 + bsq * 32 + L1_SIZE * bpc;

                        int fOffset = index<WHITE>(fpc, fsq ^ flip) * L1_SIZE * 12 + (bsq ^ flip) * 32 + L1_SIZE * bpc;

                        weights0[offset + i] = defaultWeights.weights0[fOffset + i];
                    }


    weights1 = defaultWeights.weights1;
    bias0 = defaultWeights.bias0;

    for (size_t i = 0; i < bias1.size(); i++)
        bias1[i] = defaultWeights.bias1[i] * 255 * 193 / 127;

    for (size_t i = 0; i < weights2.size(); i++)
        weights2[i] = float(defaultWeights.weights2[i]) / 8192.0f;

    for (size_t i = 0; i < weights3.size(); i++)
        weights3[i] = float(defaultWeights.weights3[i]) / 8192.0f;

    for (size_t i = 0; i < bias2.size(); i++)
        bias2[i] = float(defaultWeights.bias2[i]) / 8192.0f;

    for (size_t i = 0; i < bias3.size(); i++)
        bias3[i] = float(defaultWeights.bias3[i]) / 8192.0f;

    wdlWeights = defaultWdl.weights1;
    wdlBias    = defaultWdl.bias1;
}

void Net::initAccumulator(Position &pos) {
    accumulatorStack.clear();

    memcpy(&accumulator[WHITE], &bias0[0], sizeof(int16_t) * L1_SIZE);
    memcpy(&accumulator[BLACK], &bias0[0], sizeof(int16_t) * L1_SIZE);

    uint64_t occupied = pos.getOccupied();

    while (occupied) {
        int sq = popLSB(occupied);

        refreshMiniAcc(pos, pos.pieceOn(sq), sq);
    }

    occupied = pos.getOccupied();

    pushAccToStack();
}

int Net::calculate(Color c, uint64_t occupied, Piece* mailbox) {
    std::array<int, L2_SIZE  > l1Out = bias1;
    std::array<float, L3_SIZE> l2Out = bias2;
    float output = bias3[0];

    while (occupied) {
        int sq = popLSB(occupied);
        int nextSq = lsb(occupied);

        int ourPiece   = mailbox[sq ^ (56 * (c == BLACK))];
        int theirPiece = makePiece(typeOf(ourPiece), !colorOf(ourPiece));

        if (c == BLACK) {
            int temp = ourPiece;
            ourPiece = theirPiece;
            theirPiece = temp;
        }

        const int o = (ourPiece < 6) * L1_SIZE / 2;
        const int t = (theirPiece < 6) * L1_SIZE / 2;

        for (int i = 0; i < 16; i++) {
            int nUs   = (sq * 32) + i;
            int nThem = ((sq ^ 56) * 32) + i;

            int nWU = o + (sq * 16) + i;
            int nWT = t + ((sq ^ 56) * 16) + i;

            for (int m = 0; m < L2_SIZE; m++) {
                l1Out[m] += crelu(accumulator[ c][nUs  ]) * crelu(accumulator[ c][nUs   + 16]) * weights1[nWU * L2_SIZE + m                    ];
                l1Out[m] += crelu(accumulator[!c][nThem]) * crelu(accumulator[!c][nThem + 16]) * weights1[nWT * L2_SIZE + m + L1_SIZE * L2_SIZE];
            }
        }
    }

    for (int n = 0; n < L2_SIZE; n++)
        for (int m = 0; m < L3_SIZE; m++) {
            l2Out[m] += std::max(float(l1Out[n]) / 255.0f / 255.0f / 193.0f, 0.0f) * weights2[n * L3_SIZE + m];
        }

    for (int i = 0; i < L3_SIZE; i++) {
        output += screlu(l2Out[i]) * weights3[i];
    }

    return output * 133;
}

std::tuple<float, float, float> Net::getWDL(Color c) {
    int output[3] = {0, 0, 0};
    std::tuple<float, float, float> tpl;

    for (int n = 0; n < L1_SIZE; n++) {
        for (int n2 = 0; n2 < 3; n2++) {
            output[n2] += screlu(accumulator[ c][n]) * wdlWeights[n * 3 + n2              ];
            output[n2] += screlu(accumulator[!c][n]) * wdlWeights[n * 3 + n2 + L1_SIZE * 3];
        }
    }

    float sum = 0.0f;
    float scores[3];

    for (int i = 0; i < 3; i++)
        sum += (scores[i] = std::exp(double((output[i] / 255) + wdlBias[i]) / double(64 * 255)));

    std::get<0>(tpl) = scores[0] / sum;
    std::get<1>(tpl) = scores[1] / sum;
    std::get<2>(tpl) = scores[2] / sum;

    return tpl;
}
