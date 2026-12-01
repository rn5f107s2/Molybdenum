#ifndef MOLYBDENUM_EVAL_H
#define MOLYBDENUM_EVAL_H

#include "Position.h"
#include "nnue.h"

inline int evaluate(Position &pos) {
    pos.net->initAccumulator(pos);

    int val = pos.sideToMove == WHITE ? pos.net->calculate<WHITE>(pos)
                                      : pos.net->calculate<BLACK>(pos);

    
    // Net* net = new Net();
    // net->loadDefaultNet();
    // net->initAccumulator(pos);

    // int eval2 = net->calculate(pos.sideToMove, pos.sideToMove == WHITE ? pos.getOccupied() : __builtin_bswap64(pos.getOccupied()), &pos.pieceLocations[0]);

    // if (eval2 != val) {
    //     std::cout << "EVAL: " << val << " FRESH EVAL: " << eval2 << std::endl;
    //     pos.printBoard();
    // }

    // delete net;

    return std::clamp(val, -MAXMATE + 1, MAXMATE - 1);
}           

#endif //MOLYBDENUM_EVAL_H
