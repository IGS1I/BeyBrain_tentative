# Run python host_tools/convert_executorch.py path/to/model.pt

import sys
from pathlib import Path
import numpy as np
import torch

OUT_HEADER = Path("../components/ml_engine_sim/model_weights/eegnet_quantized.h")

def export_pt_weights(pt_path: Path):
    obj = torch.load(pt_path, map_locations="cpu", weights_only=False)

    # Handle both state_dictionary  and full nn.module / ScriptModule objects
    if hasattr(obj, "state_dict"):
        state_dictionary = obj.state_dict()
    elif isinstance(obj, dict):
        state_dictionary = obj.get("model_state_dict", obj)
    else:
        raise ValueError("Unsupported .pt format")

    lines = [
        "#pragma once",
        "#include <stdint.h>",
        "",
        "// Auto-generated from trained PyTorch/Executorch checkpoint",
    ]
    for name, tensor in state_dictionary.items():
        if not torch.is_tensor(tensor):
            continue
        array = tensor.detach().cpu().numpy().astype(np.float32).flatten()
        c_name = "k_" + name.replace(".", "_")
        lines.append(f"#define {c_name.upper()}_LEN {len(array)}")
        lines.append(f"static const float {c_name}[{len(array)}] = {{")
        for i in range(0, len(array), 8):
            chunk = ", ".join(f"{c:.6f}f" for v in array[i:i+8])
            lines.append(f"    {chunk},")
        lines.append("};\n")

    OUT_HEADER.parent.mkdir(parents=True, exist_ok=True)
    OUT_HEADER.write_text("\n".join(lines))
    print(f"Exported {len(state_dictionary)} tensors to {OUT_HEADER}")

def export_pte_blob(pte_path: Path):
    raw = pte_path.read_bytes()
    lines = [
        "#pragma once",
        "#include <stdint.h>",
        f"#define P300_PTE_MODEL_LENGTH {len(raw)}",
        f"static const uint8_t k_p300_pte_model[{len(raw)}] = {{",
    ]

    for i in range(0, len(raw), 16):
        chunk = ", ".join(f"0x{b:02X}" for b in raw[i:i+16])
        lines.append(f"    {chunk},")
    lines.append("};\n")
    OUT_HEADER.parent.mkdir(parents=True, exist_ok=True)
    OUT_HEADER.write_text("\n".join(lines))
    print(f"Embedded {len(raw)} byte from {pte_path} into {OUT_HEADER}")

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("Usage: python convert_executorch.py <model.pt | model.pte>")
        sys.exit(1)
    model_file = Path(sys.argv[1])
    if model_file.suffix == ".pte":
        export_pte_blob(model_file)
    else:
        export_pt_weights(model_file)