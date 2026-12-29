# SUPY Security Policy

SUPY is experimental. Do not run untrusted source or bytecode, and do not use it for production workloads yet.

## Reporting
Please use GitHub's private vulnerability reporting feature when enabled. Avoid posting exploitable details in public issues.

## Current boundaries
- The bootstrap VM implements only local values, string concatenation, and output.
- It exposes no filesystem, process, network, native FFI, dynamic library loading, package installation, or SQL execution.
- Source, bytecode, string, and instruction sizes are bounded.
- Bytecode headers, versions, flags, opcodes, operand lengths, truncation, trailing bytes, and HALT are validated.
- This VM is not a security sandbox. Resource exhaustion and implementation bugs remain possible.

Any feature adding I/O, concurrency, native calls, memory access, package installation, or SQL requires a threat model, negative tests, resource limits, and review.
