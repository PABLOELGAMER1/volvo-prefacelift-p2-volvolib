# Firmware

| File | Size | SHA-256 |
|---|---|---|
| `Volvo_29f010.BIN` | 128 KB, raw dump of the AM29F010 flash | `d6f3cd7761e33f339e1f4470af04dbe4ca92a498d058c6adb928f8a3f22e6025` |
| `Volvo_29f010_compactado_64k.bin` | 64 KB CPU image (`compactar.py` output, verified identical) | `c19c85b3cff45ca236ea2d5bc69c7de1322f9b749cc89650071f34554ecc671f` |

`Volvo_29f010_compactado_64k.bin` is the 64 KB image the CPU of this DIM sees (Volvo S80 P2, 1999, green connector), taken from its AM29F010 flash. Reset vector at 0xFFFE → 0xF01B. Addresses in `docs/CAN_FRAMES.md` refer to this image.

The firmware's copyright belongs to Volvo Cars. It is included only for research and interoperability, and it is **not** covered by this repository's GPL-3.0 license.

*Imagen de 64 KB que ve la CPU de este DIM. Los derechos de autor son de Volvo Cars; se incluye solo para investigación e interoperabilidad y no está cubierta por la licencia GPL-3.0 del repositorio.*

```
pip install capstone
python d68.py Volvo_29f010_compactado_64k.bin 85A0 40
python compactar.py Volvo_29f010.BIN image_64k.bin     # 128 KB -> 64 KB (keeps bytes where A0 == A2)
```
