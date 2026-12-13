# sForm 3.2m

Формируемый LFO для Zoom MS-70CDR. Волна уходит в общий почтовый ящик памяти,
откуда её читают XDuck и другие эффекты. Входной звук не меняется.

![sForm на экране MS-70CDR](docs/screen.png)

**Версия 3.2m.** Файл `sForm.ZDL` лежит в корне репозитория. Исходники — в `effects/`.
Номер эффекта 502, категория Dynamics. Только MS-70CDR: XDuck нужны два раздельных входа.

## Установка

1. Скопируй `sForm.ZDL` и `sForm.png` рядом в Effect Manager. PNG — превью эффекта.
2. Перед установкой удали старый sForm: Effect Manager не заменяет эффект с тем же номером.
   Старые тестовые сборки 0.11 и раньше имели номер 488 в категории Delay — убери их вручную.
3. Для связки ставь sForm первым, XDuck сразу после него. Для 3.2m возьми XDuck 1.8m.
4. Если педаль зависла: выключи питание, зажми левую ручку, включи питание,
   выбери All Initialize, нажми футсвич.

## Экран

Одно окошко внизу слева показывает первую ручку текущей страницы. На 1-й странице
это Wave — её форма нарисована в окошке: синус, треугольник, пилы, квадрат, S&H, дрейф.

## Режимы работы

Девять ручек на трёх страницах.

| Стр. | Ручка | Что делает |
|---|---|---|
| 1 | Wave | Sine, Tri, SawUp, SawDn, Squar (ширина импульса задаётся ручкой Skew), S&H (случайные ступеньки), Drift (плавный случайный). |
| 1 | Rate | 0.1–10.0 Гц с шагом 0.1 при Note = Off. Значения 100–126 повторяют 27 длительностей заводских дилеев: один цикл волны на эту длительность в темпе sForm. |
| 1 | Mult | Множитель от x0.01 до x100. Rate × Mult даёт от 0.001 Гц до 1 кГц. При Note ≠ Off ручка не действует. |
| 2 | Skew | Симметрия формы: где вершина у Sine/Tri/Saw; для Square — ширина импульса. |
| 2 | Curve | Изгиб формы: меньше 50 — круглее, 50 — как есть, больше 50 — резче. |
| 2 | Smth | Сглаживание 0–200 мс: скругляет углы Square и S&H. |
| 3 | Out | Только `Mem`: волна и её копия со сдвигом на 180° уходят в почтовый ящик. Звук L и R не трогается. |
| 3 | Depth | Глубина волны в почтовом ящике: от 0 до 1. |
| 3 | Note | Off, ноты C0–B6, сдвиги in-48…in+24, аккордные p-48…p+12 и poly, а также invS, invM, invF. |

### Что важно знать

- sForm считает только те волны и данные, которые запросили другие эффекты.
  Невостребованные LFO продолжают фазу без щелчка.
- Трекинг по IN L ловит одиночные ноты. Вверх высота идёт свободно, вниз — только
  по новой громкой ноте; между нотами держится последняя.
- Звук с IN L проходит на выход без изменений: с 3.2m эффект работает только как
  источник волны для связки, а не как дрон или синтезатор.

## Экосистема

- [dialup5-cfw](https://github.com/Senty3kat/dialup5-cfw) — прошивка DialUp 5.90 для Zoom MS
- [zoom-ms-emulator](https://github.com/Senty3kat/zoom-ms-emulator) — эмулятор C674x
- [zdl-pseudo](https://github.com/Senty3kat/zdl-pseudo) — декодер ZDL в псевдокод
- [XDuck-ZDL-MS70CDR](https://github.com/Senty3kat/XDuck-ZDL-MS70CDR) — дакер и гейт, работает в паре с sForm
- [Vocowder-ZDL-MS70CDR](https://github.com/Senty3kat/Vocowder-ZDL-MS70CDR) — канальный вокодер
- [zoom-ms-doom-cfw](https://github.com/Senty3kat/zoom-ms-doom-cfw) — Doom на педали Zoom MultiStomp

## Сборка из исходников

Кроме компилятора TI C6000 CGT 8.5.0.LTS всё лежит в репозитории: `effects/sform/`,
общие заголовки в `effects/include/`, линкер ZDL и помощники экрана в `toolchain/zdl/`.

1. Установи TI CGT 8.5.0.LTS или укажи путь в `TI_CGT_C6000` (`paths.py`).
2. Запусти `python effects/sform/build.py` — он пишет `sForm.ZDL` и `sForm.png`
   в корень. Папку меняет переменная `ZDL_OUT`.

## История

См. [CHANGELOG.md](CHANGELOG.md).

## Лицензия

MIT — см. [LICENSE](LICENSE). Тулчейн ZDL тоже MIT (ZoomMultistompZDL, `LICENSE.upstream`).

---

# sForm 3.2m (English)

A shapeable LFO for Zoom MS-70CDR. The wave is written into the shared mailbox
for XDuck and other effects. The audio inputs are left untouched.

![sForm on the MS-70CDR screen](docs/screen.png)

**Version 3.2m.** The ZDL file is at the repository root; sources are in `effects/`.
Effect ID 502, category Dynamics. Made for MS-70CDR: XDuck needs the pedal's two
separate inputs.

## Install

1. Copy `sForm.ZDL` and `sForm.png` together into Effect Manager; the PNG is the thumbnail.
2. Delete an older sForm first — Effect Manager does not replace an effect with the same ID.
   Old test builds 0.11 and earlier used ID 488 in Delay; remove those too.
3. Put sForm first and XDuck right after it. Use XDuck 1.8m with 3.2m.
4. If the pedal hangs: power off, hold the left knob, power on, All Initialize, footswitch.

## Screen

One value box at the bottom left shows the first knob of the current page. On page 1
that is Wave, drawn as its shape: sine, triangle, saws, square, S&H, drift.

## Modes

Nine knobs on three pages.

| Page | Knob | What it does |
|---|---|---|
| 1 | Wave | Sine, Tri, SawUp, SawDn, Squar (duty set by Skew), S&H (random steps), Drift (smooth random). |
| 1 | Rate | 0.1–10.0 Hz in 0.1 Hz steps when Note = Off. Values 100–126 repeat the 27 stock delay note lengths: one wave cycle per note at the sForm BPM. |
| 1 | Mult | Multiplier x0.01 to x100. Rate × Mult gives 0.001 Hz to 1 kHz. Ignored when Note is not Off. |
| 2 | Skew | Symmetry of the shape; pulse width for Square. |
| 2 | Curve | Bend: below 50 rounder, 50 linear, above 50 snappier. |
| 2 | Smth | Smoothing 0–200 ms, rounds corners of Square and S&H. |
| 3 | Out | `Mem` only: the wave and its 180-degree copy go to the mailbox. Audio L/R are untouched. |
| 3 | Depth | Wave depth in the mailbox, 0 to 1. |
| 3 | Note | Off, notes C0–B6, in-48…in+24 shifts, poly notes p-48…p+12, plus invS, invM, invF. |

### Behaviour worth knowing

- sForm computes only the waves and data other effects request. Unused LFOs
  keep their phase and resume without a click.
- Pitch tracking on IN L handles single notes. Pitch follows upward moves freely,
  downward only on a new strong note, and the last pitch is held between notes.
- The audio from IN L passes through unchanged: 3.2m is a wave source for a chain,
  not a drone or a synth.

## Related projects

- [dialup5-cfw](https://github.com/Senty3kat/dialup5-cfw) — DialUp 5.90 firmware for Zoom MS
- [zoom-ms-emulator](https://github.com/Senty3kat/zoom-ms-emulator) — C674x emulator
- [zdl-pseudo](https://github.com/Senty3kat/zdl-pseudo) — ZDL-to-pseudocode decoder
- [XDuck-ZDL-MS70CDR](https://github.com/Senty3kat/XDuck-ZDL-MS70CDR) — duck/gate effect that pairs with sForm
- [Vocowder-ZDL-MS70CDR](https://github.com/Senty3kat/Vocowder-ZDL-MS70CDR) — channel vocoder
- [zoom-ms-doom-cfw](https://github.com/Senty3kat/zoom-ms-doom-cfw) — Doom on a Zoom MultiStomp pedal

## Building from source

Everything except the TI C6000 CGT 8.5.0.LTS compiler is here: `effects/sform/`,
shared headers in `effects/include/`, the ZDL linker and screen helpers in `toolchain/zdl/`.

1. Install TI CGT 8.5.0.LTS or set `TI_CGT_C6000` (`paths.py`).
2. Run `python effects/sform/build.py` — it writes `sForm.ZDL` and `sForm.png`
   into the root. `ZDL_OUT` changes the folder.

## History

See [CHANGELOG.md](CHANGELOG.md).

## License

MIT — see [LICENSE](LICENSE). The ZDL toolchain is MIT as well (ZoomMultistompZDL, `LICENSE.upstream`).
