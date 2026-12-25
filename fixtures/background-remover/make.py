"""Makes source.png and the two small models. Needs numpy, onnx and Pillow. Run it in this folder."""
import numpy as np
import onnx
from onnx import TensorProto, helper as h
from PIL import Image

y, x = np.mgrid[0:61, 0:97]
px = np.zeros((61, 97, 4), np.uint8)
px[..., 0] = x * 255 // 96
px[..., 1] = y * 255 // 60
px[..., 2] = ((x // 7 + y // 5) % 2) * 200 + 20
inside = (x - 48) ** 2 + (y - 30) ** 2 < 24 ** 2
px[inside, :3] = (240, 200, 30)
px[..., 3] = np.where(x < 20, x * 12, 255)
Image.fromarray(px, "RGBA").save("source.png")


def save(name, shape, out, axis, extra):
    nodes = [h.make_node("ReduceMean", ["in"], ["mean"], axes=[axis], keepdims=1)] + extra
    graph = h.make_graph(nodes, name, [h.make_tensor_value_info("in", TensorProto.FLOAT, shape)],
                         [h.make_tensor_value_info("out", TensorProto.FLOAT, out)])
    model = h.make_model(graph, opset_imports=[h.make_opsetid("", 13)], producer_name="sharex-blood")
    model.ir_version = 8
    onnx.checker.check_model(model)
    onnx.save(model, name + ".onnx")


save("first", [1, 3, 40, 60], [1, 1, 40, 60], 1, [h.make_node("Identity", ["mean"], ["out"])])
save("last", [1, 72, 128, 3], [1, 72, 128, 1], 3, [h.make_node("Sigmoid", ["mean"], ["out"])])
