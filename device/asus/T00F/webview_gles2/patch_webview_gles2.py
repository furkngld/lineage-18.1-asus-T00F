#!/usr/bin/env python3
"""
Build-time patcher for Chromium x86 SystemWebView on PowerVR SGX544MP2 (GLES 2.0 only).

Chromium 146+ sets allow_es_version_fallback = false in GLContextEGL::Initialize()
for GPU info collection, failing EGL context creation on OpenGL ES 2.0-only GPUs
("GLES3 is unsupported and ES version fallback is disabled"), which forces WebView
into software rasterization and triggers tile memory limit exhaustion.

The GLES 2.0 fallback code path still exists immediately after the flag check:
    cmp BYTE PTR [reg+off], 0x1         ; 80 78..7f xx 01
    jne <error_log_and_return_false>    ; 0f 85 <rel32>  -> block referencing NEEDLE_STR
    mov DWORD PTR [ebp+off1], 0x2       ; c7 45 xx 02 00 00 00  (major = 2)
    mov DWORD PTR [ebp+off2], 0x0       ; c7 45 yy 00 00 00 00  (minor = 0)

Replacing the 6-byte `jne` with 6x NOP re-enables hardware GLES 2.0 fallback cleanly
across Chromium versions even if Clang shifts stack frame slots or registers.
"""

import os
import re
import struct
import sys
import zipfile
from typing import List


NEEDLE_STR = b"GLES3 is unsupported and ES version fallback is disabled"
# cmp byte ptr [reg+disp8], 1 ; jne rel32 ; mov dword ptr [ebp+disp8], 2 ; mov dword ptr [ebp+disp8], 0
PATTERN = re.compile(
    rb"\x80[\x78-\x7f].\x01(\x0f\x85....)\xc7\x45.\x02\x00\x00\x00\xc7\x45.\x00\x00\x00\x00",
    re.DOTALL,
)


def find_needle_code_refs(data: bytes) -> List[int]:
    """Return file offsets of PIC GOT-relative references to NEEDLE_STR in ELF32."""
    str_off = data.find(NEEDLE_STR)
    if str_off < 0:
        raise RuntimeError(
            "Expected Chromium GLContextEGL fallback error string not found in libwebviewchromium.so"
        )
    if data[:4] != b"\x7fELF" or data[4] != 1:
        raise RuntimeError("libwebviewchromium.so is not a 32-bit ELF binary")

    e_phoff, e_shoff = struct.unpack_from("<II", data, 28)
    e_phentsize, e_phnum, e_shentsize, e_shnum, e_shstrndx = struct.unpack_from("<HHHHH", data, 42)

    str_vaddr = None
    for i in range(e_phnum):
        p_type, p_offset, p_vaddr, _p_paddr, p_filesz = struct.unpack_from(
            "<IIIII", data, e_phoff + i * e_phentsize
        )
        if p_type == 1 and p_offset <= str_off < p_offset + p_filesz:
            str_vaddr = p_vaddr + (str_off - p_offset)
            break
    if str_vaddr is None:
        return []

    shstr_off, = struct.unpack_from("<I", data, e_shoff + e_shstrndx * e_shentsize + 16)
    got_vaddr = None
    for i in range(e_shnum):
        sh_name, _sh_type, _sh_flags, sh_addr = struct.unpack_from(
            "<IIII", data, e_shoff + i * e_shentsize
        )
        end = data.find(b"\0", shstr_off + sh_name)
        name = data[shstr_off + sh_name : end]
        if name == b".got.plt":
            got_vaddr = sh_addr
            break
    if got_vaddr is None:
        return []

    disp_bytes = struct.pack("<I", (str_vaddr - got_vaddr) & 0xFFFFFFFF)
    return [m.start() for m in re.finditer(re.escape(disp_bytes), data)]


def patch_so(data: bytes) -> bytes:
    refs = find_needle_code_refs(data)
    candidates = list(PATTERN.finditer(data))

    verified = []
    for m in candidates:
        jne_start, jne_end = m.start(1), m.end(1)
        rel32, = struct.unpack_from("<i", data, jne_start + 2)
        target = jne_end + rel32
        if any(0 < (ref - target) < 0x100 for ref in refs):
            verified.append(m)

    if len(verified) != 1:
        raise RuntimeError(
            f"Expected exactly 1 verified GLContextEGL ES2 fallback check, "
            f"found {len(verified)} (raw pattern matches={len(candidates)}, string refs={len(refs)})"
        )

    m = verified[0]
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
    with zipfile.ZipFile(src_apk, "r") as zin, zipfile.ZipFile(
        tmp_apk, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9
    ) as zout:
        for item in zin.infolist():
            if item.filename.startswith("META-INF/"):
                continue
            data = zin.read(item.filename)
            if item.filename == "lib/x86/libwebviewchromium.so":
                data = patch_so(data)
                patched_flag = True
            zi = zipfile.ZipInfo(item.filename, item.date_time)
            # Preserve STORED entries (libwebviewchromium.so requires page-aligned
            # uncompressed mmap for extractNativeLibs=false, icudtl.dat/*.pak use
            # AssetManager.openFd(), resources.arsc must stay STORED on API 30+).
            # Deflate classes.dex and already-compressed entries at level 9.
            if item.filename.endswith(".dex"):
                zi.compress_type = zipfile.ZIP_DEFLATED
            else:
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
