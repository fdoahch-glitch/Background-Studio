#!/usr/bin/env python3
"""Generate a tiny deterministic ONNX model for exercising the C++ runtime adapter.

The model is intentionally not a person-segmentation model. It maps mean RGB
intensity through sigmoid, allowing tests to verify tensor layout, runtime
loading, inference, output resizing, and thresholding without downloading
third-party model weights.
"""
import argparse
from pathlib import Path

import onnx
from onnx import TensorProto, helper

parser = argparse.ArgumentParser()
parser.add_argument("output", type=Path)
args = parser.parse_args()
args.output.parent.mkdir(parents=True, exist_ok=True)

image = helper.make_tensor_value_info("image", TensorProto.FLOAT, [1, 3, 256, 256])
mask = helper.make_tensor_value_info("mask", TensorProto.FLOAT, [1, 1, 256, 256])
reduce = helper.make_node("ReduceMean", ["image"], ["mean_rgb"], axes=[1], keepdims=1)
sigmoid = helper.make_node("Sigmoid", ["mean_rgb"], ["mask"])
graph = helper.make_graph([reduce, sigmoid], "aibg_test_mean_rgb_mask", [image], [mask])
model = helper.make_model(
    graph,
    producer_name="AI Background Studio tests",
    opset_imports=[helper.make_opsetid("", 13)],
)
model.ir_version = 8
onnx.checker.check_model(model)
onnx.save(model, args.output)
