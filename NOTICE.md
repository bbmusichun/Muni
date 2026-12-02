# Notices and license boundaries

Muni's original files are MIT unless a file carries another SPDX header.
The control-demo application and hardware/control base are imported from
[miniuniverse-open](https://github.com/sereneware-releases/miniuniverse-open)
under their existing file-level licences. The linker script remains MPL-2.0.
The felucca-bsp submodule is MPL-2.0 and is pinned in .gitmodules/gitlink.

The imported project states that its packaging inputs come from the JieLi
fw-AC79_AIoT_SDK under Apache-2.0 and jl-uboot-tool under MIT. Those binary
inputs are fetched at build time with pinned hashes and are not committed.

OpenPocket is GPL-3.0-only. No OpenPocket source file is copied into Muni.
Pocket-Onyx is GPL-3.0-only. No Pocket-Onyx source file is copied into Muni.
We use public hardware facts and independent implementation only, with
provenance tracked in docs/REFERENCES.md.

This project is unofficial and is not affiliated with M-VAVE or JieLi.

The Mini Universe audio test links the JieLi WL82 I2S driver bitcode
(`vendor/iis.bc`), extracted from `iis.c.o` in the official
`fw-AC79_AIoT_SDK` CPU archive. The binary is fetched from a pinned mirror
commit at build time and verified by size and SHA-256. It is Apache-2.0; see
`LICENSES/Apache-2.0-JieLi.txt`. No OpenPocket GPL source code is copied.
