#!/usr/bin/env python3
"""
Build-time patcher for Chromium x86 SystemWebView on PowerVR SGX544MP2 (GLES 2.0 only).

Chromium 146+ sets allow_es_version_fallback = false in GLContextEGL::Initialize()
for GPU info collection, failing EGL context creation on OpenGL ES 2.0-only GPUs
("GLES3 is unsupported and ES version fallback is disabled"), which forces WebView
into software rasterization and triggers tile memory limit exhaustion.

The GLES 2.0 fallback code path still exists immediately after the flag check:
    cmp BYTE PTR [edi+0x14], 0x1        ; 80 7f 14 01
    jne <error_log_and_return_false>    ; 0f 85 xx xx 00 00
    mov DWORD PTR [ebp-0x20], 0x2       ; c7 45 e0 02 00 00 00  (major = 2)
    mov DWORD PTR [ebp-0x28], 0x0       ; c7 45 d8 00 00 00 00  (minor = 0)

Replacing the 6-byte `jne` with 6x NOP re-enables hardware GLES 2.0 fallback cleanly.
"""

import os
import re
import sys
import zipfile


NEEDLE_STR = b"GLES3 is unsupported and ES version fallback is disabled"
# cmp byte ptr [edi+0x14], 1 ; jne rel32 ; mov dword ptr [ebp-0x20], 2 ; mov dword ptr [ebp-0x28], 0
PATTERN = re.compile(
    rb"\x80\x7f\x14\x01(\x0f\x85..\x00\x00)\xc7\x45\xe0\x02\x00\x00\x00\xc7\x45\xd8\x00\x00\x00\x00",
    re.DOTALL,
)


def patch_so(data: bytes) -> bytes:
    if NEEDLE_STR not in data:
        raise RuntimeError(
            "Expected Chromium GLContextEGL fallback error string not found in libwebviewchromium.so"
        )
    matches = list(PATTERN.finditer(data))
    if len(matches) != 1:
        raise RuntimeError(
            f"Expected exactly 1 GLContextEGL ES2 fallback check, found {len(matches)}"
        )
    m = matches[0]
    jne_start, jne_end = m.start(1), m.end(1)
    assert jne_end - jne_start == 6
    patched = data[:jne_start] + (b"\x90" * 6) + data[jne_end:]
    print(
        f"patch_webview_gles2: patched {data[jne_start:jne_end].hex()} -> 909090909090 "
        f"at offset {hex(jne_start)}"
    )
    return patched


def main() -> int:
    if len(sys.argv) != 3:
        print(f"Usage: {sys.argv[0]} <src_webview.apk> <dst_webview.apk>", file=sys.stderr)
        return 2

    src_apk, dst_apk = sys.argv[1], sys.argv[2]
    tmp_apk = dst_apk + ".tmp"
    os.makedirs(os.path.dirname(os.path.abspath(dst_apk)), exist_ok=True)

    patched_flag = False
    with zipfile.ZipFile(src_apk, "r") as zin, zipfile.ZipFile(tmp_apk, "w") as zout:
        for item in zin.infolist():
            if item.filename.startswith("META-INF/"):
                continue
            data = zin.read(item.filename)
            if item.filename == "lib/x86/libwebviewchromium.so":
                data = patch_so(data)
                patched_flag = True
            zi = zipfile.ZipInfo(item.filename, item.date_time)
            zi.compress_type = item.compress_type
            zi.external_attr = item.external_attr
            zout.writestr(zi, data)

    if not patched_flag:
        os.remove(tmp_apk)
        raise RuntimeError("lib/x86/libwebviewchromium.so not found in " + src_apk)

    os.replace(tmp_apk, dst_apk)
    return 0


if __name__ == "__main__":
    sys.exit(main())
