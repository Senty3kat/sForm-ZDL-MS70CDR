# ZDL toolchain (vendored)

The Python modules and binary blobs in this folder come from
**ZoomMultistompZDL** by Roman Rusinov, MIT License (`LICENSE.upstream`).
Only what the effects in `effects/` need is kept: the ELF → ZDL linker and the
screen/cover/parameter helpers.

| file | upstream path |
|---|---|
| `linker.py`, `lcd_geometry.py`, `parameter_display.py`, `screen_image.py`, `selector_metadata.py` | `build/` |
| `divf_rts.bin`, `linesel_handlers.bin`, `air_knob3_edit.bin`, `c6xabi_attributes.bin` | `build/` |
| `custom_covers.py`, `lab_details.py`, `manifest_params.py`, `pack_covers.py`, `stock_style_covers.py` | `src/airwindows/common/` |
| `../../effects/include/zoom_params.h` | `src/airwindows/common/` |

## Local changes

- `linker.py`: PCR_S21 relocations against undefined symbols clear the low 5 bits
  of the fetch-packet address (`if sym['shndx'] == 0: pce1 &= ~31`); without it Pi 1.03
  crashed the pedal. Plus the earlier fixes shipped as `toolchain-patches/` in the
  XDuck / sForm / Vocowder repositories.
- `pack_covers.py`: art for XDuck, sForm, Vocowder, FrogHM5 is read from `effects/<name>/`.
- `custom_covers.py`: imports its neighbours from this folder.
