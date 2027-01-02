# Procedência do runtime de terceiros

Binários e bibliotecas de terceiros que vão no pacote Windows do Tarzan Untamed. Avisos copiados do port do Disney's Extreme Skate Adventure (auditoria de 27/11/2026), que usa o mesmo pacote de FFmpeg. Não autoriza a redistribuição do código recompilado do jogo, da ISO nem dos dados extraídos.

O pacote leva só as DLLs de que o runtime depende: `avcodec`, `avutil`, `swscale`, `swresample`, `libwebp`, `libwebpmux`, `libsharpyuv`, `libjxl` (`jxl`, `jxl_cms`, `jxl_threads`), Brotli e `zlib1`. A lista está em `scripts/Empacotar-Release.ps1`. A tabela abaixo descreve o pacote de origem inteiro.

## Conjunto FFmpeg entregue

- Projeto de empacotamento: [System233/ffmpeg-msvc-prebuilt](https://github.com/System233/ffmpeg-msvc-prebuilt), commit [`26dba63b3c0563bb9c01288a1682b1e03b6ef92d`](https://github.com/System233/ffmpeg-msvc-prebuilt/tree/26dba63b3c0563bb9c01288a1682b1e03b6ef92d).
- Release: [`n7.1-241205`](https://github.com/System233/ffmpeg-msvc-prebuilt/releases/tag/n7.1-241205).
- Arquivo de origem: [ffmpeg-n7.1-241205-lgpl-amd64-shared.zip](https://github.com/System233/ffmpeg-msvc-prebuilt/releases/download/n7.1-241205/ffmpeg-n7.1-241205-lgpl-amd64-shared.zip).
- Tamanho: **35.240.955 bytes**.
- SHA-256: `b985887dbca8c0a9a4c47f9d2bac7ec3ab994335b1b7fe7000bdb1dcd772ac68`.
- Variante **LGPL**, amd64, DLLs compartilhadas. O pacote não usa a variante GPL nem x264/x265.
- Licença do conjunto de build: `FFmpeg-prebuilt-LICENSE` (MIT).
- Licença do FFmpeg: `FFmpeg-COPYING.LGPLv2.1` (LGPL-2.1-or-later).

As DLLs vêm de `tools\ffmpeg`, a cópia versionada desse pacote. O runtime é distribuído como executável próprio e essas bibliotecas permanecem em DLLs substituíveis, sem vinculação estática do FFmpeg.

## Commits exatos das fontes

Os commits abaixo são os submodules registrados no commit de empacotamento indicado acima.

| Componente | Licença no pacote | Commit/tag | Aviso incluído |
| --- | --- | --- | --- |
| FFmpeg | LGPL-2.1-or-later | [`b08d7969c550a804a59511c7b83f2dd8cc0499b8`](https://github.com/FFmpeg/FFmpeg/tree/b08d7969c550a804a59511c7b83f2dd8cc0499b8) | `FFmpeg-COPYING.LGPLv2.1` |
| SDL2 | zlib | [`c98c4fbff6d8f3016a3ce6685bf8f43433c3efcc`](https://github.com/libsdl-org/SDL/tree/c98c4fbff6d8f3016a3ce6685bf8f43433c3efcc) | `SDL2-LICENSE.txt` |
| FreeType | FTL ou GPL-2.0 | [`42608f77f20749dd6ddc9e0536788eaad70ea4b5`](https://gitlab.freedesktop.org/freetype/freetype/-/tree/42608f77f20749dd6ddc9e0536788eaad70ea4b5) | `FreeType-FTL.txt`, `FreeType-GPLv2.txt` |
| FriBidi | LGPL-2.1-or-later | [`68162babff4f39c4e2dc164a5e825af93bda9983`](https://github.com/fribidi/fribidi/tree/68162babff4f39c4e2dc164a5e825af93bda9983) | `FriBidi-COPYING` |
| HarfBuzz | MIT | [`9ef44a2d67ac870c1f7f671f6dc98d08a2579865`](https://github.com/harfbuzz/harfbuzz/tree/9ef44a2d67ac870c1f7f671f6dc98d08a2579865) | `HarfBuzz-COPYING` |
| libass | ISC | [`e46aedea0a0d17da4c4ef49d84b94a7994664ab5`](https://github.com/libass/libass/tree/e46aedea0a0d17da4c4ef49d84b94a7994664ab5) | `libass-COPYING` |
| libjxl | BSD-3-Clause | [`538c140df1e5390ce51b90a81058c53ca5af5aad`](https://github.com/libjxl/libjxl/tree/538c140df1e5390ce51b90a81058c53ca5af5aad) | `libjxl-LICENSE` |
| libvpx | BSD-3-Clause | [`6f0c446c7b88d384a1c09caf33ec132e7ee24aea`](https://github.com/webmproject/libvpx/tree/6f0c446c7b88d384a1c09caf33ec132e7ee24aea) | `libvpx-LICENSE` |
| libwebp e sharpyuv | BSD-3-Clause | [`4c85d860ea4ebddd47e4718880036268a80c1492`](https://github.com/webmproject/libwebp/tree/4c85d860ea4ebddd47e4718880036268a80c1492) | `libwebp-COPYING` |
| nv-codec-headers | MIT | [`c69278340ab1d5559c7d7bf0edf615dc33ddbba7`](https://github.com/FFmpeg/nv-codec-headers/tree/c69278340ab1d5559c7d7bf0edf615dc33ddbba7) | `nv-codec-headers-NOTICE.txt` |
| OpenEXR | BSD-3-Clause | [`55d1a1404cec5b4b187009d9f7fe55a5622ac4e5`](https://github.com/AcademySoftwareFoundation/openexr/tree/55d1a1404cec5b4b187009d9f7fe55a5622ac4e5) | `OpenEXR-LICENSE.md` |
| zlib | zlib | [`51b7f2abdade71cd9bb0e7a373ef2610ec6f9daf`](https://github.com/madler/zlib/tree/51b7f2abdade71cd9bb0e7a373ef2610ec6f9daf) | `zlib-LICENSE` |

Dependências transitivas identificadas na árvore de build:

| Componente | Licença no pacote | Commit/tag | Aviso incluído |
| --- | --- | --- | --- |
| Brotli | MIT | [`36533a866ed1ca4b75cf049f4521e4ec5fe24727`](https://github.com/google/brotli/tree/36533a866ed1ca4b75cf049f4521e4ec5fe24727) | `Brotli-LICENSE` |
| Imath | BSD-3-Clause | [`v3.1.12`](https://github.com/AcademySoftwareFoundation/Imath/tree/v3.1.12) | `Imath-LICENSE.md` |

O sharpyuv não possui arquivo de licença separado neste commit; `sharpyuv/` integra a árvore do libwebp e coberto pelo `COPYING` principal.

## Ligados dentro do runtime

| Componente | Licença | Origem |
| --- | --- | --- |
| PS2Recomp | GPL-3.0 | `tools/PS2Recomp/LICENSE` |
| Renderizador GS e recompilador de VU1 (port do Skate) | GPL-3.0 | `native/original/graphics/gpu`, `tools/vu-aot` |
| rcheevos | MIT | `vendor/rcheevos/LICENSE` |
| raylib | zlib | `raylib-license.txt` |

## Microsoft Visual C++ CRT

`msvcp140.dll`, `vcruntime140.dll` e `vcruntime140_1.dll` vão sem modificação em `runtime/`, copiadas da pasta `VC\Redist\MSVC` do Visual Studio ([termos](MSVC-REDIST.txt)). O launcher usa a CRT estática.

## Oferta de código-fonte e substituição das DLLs

O código-fonte correspondente está público nos links de commit/tag acima. O conjunto de scripts usado para gerar os binários está em [`.github/workflows`](https://github.com/System233/ffmpeg-msvc-prebuilt/tree/26dba63b3c0563bb9c01288a1682b1e03b6ef92d/.github/workflows), [build.sh](https://github.com/System233/ffmpeg-msvc-prebuilt/blob/26dba63b3c0563bb9c01288a1682b1e03b6ef92d/build.sh), [build-ffmpeg.sh](https://github.com/System233/ffmpeg-msvc-prebuilt/blob/26dba63b3c0563bb9c01288a1682b1e03b6ef92d/build-ffmpeg.sh), [patches](https://github.com/System233/ffmpeg-msvc-prebuilt/tree/26dba63b3c0563bb9c01288a1682b1e03b6ef92d/patches) e [.gitmodules](https://github.com/System233/ffmpeg-msvc-prebuilt/blob/26dba63b3c0563bb9c01288a1682b1e03b6ef92d/.gitmodules).

Para cumprir os termos LGPL, a distribuição deve conservar estes avisos e os links de fonte, não impedir a substituição ou engenharia reversa das DLLs para depuração de modificações e disponibilizar o código-fonte correspondente pelo mesmo canal do binário. A lista de DLLs e o SHA-256 do ZIP de origem permitem auditar uma build. O `BUILD-INFO.txt` do pacote registra o commit do port e o SHA-256 do executável AOT, sem incluir dados do jogo.
