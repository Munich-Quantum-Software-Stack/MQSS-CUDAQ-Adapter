# Explicit CUDA-Q Pulse portal adapter

<!-- Author: Jorge Echavarria; Tracking: GTC27 -->

Experimental pulse submission path, separate from the existing gate-level CUDA-Q integrations.
Generate a static MLIR module from the NVIDIA `cudaq_pulse` kernel's `lower(...).mlir()` API, then
use this executable to submit it through the real MQSS Client REST interface. No claim is made that
the existing gate target or CUDA-Q `sample()` transparently dispatches pulses. Use only the
synthetic offline target until station approval.

```sh
cmake -S pulse -B build-pulse -DMQSS_CLIENT_SOURCE_DIR=/path/to/MQSS-Client
cmake --build build-pulse
# Set the authorized portal token in GTC27_PORTAL_TOKEN.
build-pulse/mqss-pulse-submit http://127.0.0.1:18080/v1/ gtc27-iqm-pulse-offline input.mlir
```

The helper requests 16 shots, submits once, polls status with a bounded wait, validates result
availability, and produces JSON timing/count data. The end-to-end harness verifies histogram
cardinality and shot totals.
