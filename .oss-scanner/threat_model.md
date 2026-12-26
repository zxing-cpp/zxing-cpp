# Threat model

zxing-cpp reads and creates barcodes. Treat pixel buffers and barcode payloads
passed to its C++ and C APIs as untrusted when sourced externally. Image-file
decoding is generally the caller's responsibility; do not attribute such bugs
to this project.

Prioritize core image/binary processing, readers, decoders, format parsers, and
public API boundaries. Include writers, bundled code, or wrappers when the flaw
is reachable in shipped functionality. Tests, examples, and fuzz targets are
not production attack surfaces by themselves.

Rate reachable memory-safety issues by impact and exploitability; attacker-driven
resource exhaustion is generally medium severity. A malformed-input rejection
or crash alone is not a security issue without meaningful impact in a consuming
application. Prefer a deterministic reproducer through the public API or a
focused existing test.