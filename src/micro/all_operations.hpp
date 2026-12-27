/// @file
/// Every TensorFlow Lite Micro operation, except the audio processing ones.
///
/// On the chip, each program registers only the ones it uses, to save flash. Here the question
/// is whether the library knows the operation, so all of them are included.
#pragma once

#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"

namespace boardcheck {

inline constexpr unsigned OPERATION_COUNT = 101;
using OperationResolver = tflite::MicroMutableOpResolver<OPERATION_COUNT>;

/// Adds every operation to the ones the interpreter can run.
inline void registerAllOperations(OperationResolver& resolver) {
    resolver.AddAbs();
    resolver.AddAdd();
    resolver.AddAddN();
    resolver.AddArgMax();
    resolver.AddArgMin();
    resolver.AddAssignVariable();
    resolver.AddAveragePool2D();
    resolver.AddBasicClassifier();
    resolver.AddBatchMatMul();
    resolver.AddBatchToSpaceNd();
    resolver.AddBroadcastArgs();
    resolver.AddBroadcastTo();
    resolver.AddCallOnce();
    resolver.AddCast();
    resolver.AddCeil();
    resolver.AddConcatenation();
    resolver.AddConv2D();
    resolver.AddCos();
    resolver.AddCumSum();
    resolver.AddDepthToSpace();
    resolver.AddDepthwiseConv2D();
    resolver.AddDequantize();
    resolver.AddDiv();
    resolver.AddDynamicUpdateSlice();
    resolver.AddElu();
    resolver.AddEmbeddingLookup();
    resolver.AddEqual();
    resolver.AddExp();
    resolver.AddExpandDims();
    resolver.AddFill();
    resolver.AddFloor();
    resolver.AddFloorDiv();
    resolver.AddFloorMod();
    resolver.AddFullyConnected();
    resolver.AddGather();
    resolver.AddGatherNd();
    resolver.AddGreater();
    resolver.AddGreaterEqual();
    resolver.AddHardSwish();
    resolver.AddIf();
    resolver.AddL2Normalization();
    resolver.AddL2Pool2D();
    resolver.AddLeakyRelu();
    resolver.AddLess();
    resolver.AddLessEqual();
    resolver.AddLog();
    resolver.AddLogSoftmax();
    resolver.AddLogicalAnd();
    resolver.AddLogicalNot();
    resolver.AddLogicalOr();
    resolver.AddLogistic();
    resolver.AddMaxPool2D();
    resolver.AddMaximum();
    resolver.AddMean();
    resolver.AddMinimum();
    resolver.AddMirrorPad();
    resolver.AddMul();
    resolver.AddNeg();
    resolver.AddNotEqual();
    resolver.AddPack();
    resolver.AddPad();
    resolver.AddPadV2();
    resolver.AddPrelu();
    resolver.AddQuantize();
    resolver.AddReadVariable();
    resolver.AddReduceAll();
    resolver.AddReduceMax();
    resolver.AddReduceMin();
    resolver.AddRelu();
    resolver.AddRelu6();
    resolver.AddReshape();
    resolver.AddResizeBilinear();
    resolver.AddResizeNearestNeighbor();
    resolver.AddReverseV2();
    resolver.AddRound();
    resolver.AddRsqrt();
    resolver.AddSelectV2();
    resolver.AddShape();
    resolver.AddSin();
    resolver.AddSlice();
    resolver.AddSoftmax();
    resolver.AddSpaceToBatchNd();
    resolver.AddSpaceToDepth();
    resolver.AddSplit();
    resolver.AddSplitV();
    resolver.AddSqrt();
    resolver.AddSquare();
    resolver.AddSquaredDifference();
    resolver.AddSqueeze();
    resolver.AddStridedSlice();
    resolver.AddSub();
    resolver.AddSum();
    resolver.AddSvdf();
    resolver.AddTanh();
    resolver.AddTranspose();
    resolver.AddTransposeConv();
    resolver.AddUnidirectionalSequenceLSTM();
    resolver.AddUnpack();
    resolver.AddVarHandle();
    resolver.AddWhile();
    resolver.AddZerosLike();
}

}
