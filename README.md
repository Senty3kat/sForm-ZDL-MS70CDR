# sForm 3.1m

Гибко настраиваемый LFO, дрон и гитарный синт на одном генераторе для Zoom MS-70CDR.
Один генератор с формой волны работает трём целям: источник модуляции для XDuck,
дрон на ноте и одноголосный синт, который идёт за высотой сыгранной ноты.

![sForm на экране MS-70CDR](docs/screen.png)

**Версия 3.1m.** Файл `sForm.ZDL` лежит в корне репозитория. Исходники — в `effects/`.
Номер эффекта 502, категория Dynamics. Только MS-70CDR: эффект пишет служебную волну
в правый канал, а XDuck нужны два раздельных входа.

## Установка

1. Скопируй `sForm.ZDL` и `sForm.png` рядом в Effect Manager. PNG — превью эффекта.
2. Перед установкой удали старый sForm: Effect Manager не заменяет эффект с тем же номером.
   Старые тестовые сборки 0.11 и раньше имели номер 488 в категории Delay — убери их вручную.
3. Для связки ставь sForm первым, XDuck сразу после него. Для 3.1m возьми XDuck 1.8m.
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
| 1 | Rate | 0.1–10.0 Гц с шагом 0.1 при Note = Off. Значения 100–126 повторяют 27 длительностей заводских дилеев: один цикл LFO на эту длительность в темпе sForm. |
| 1 | Mult | Множитель от x0.01 до x100. Rate × Mult даёт от 0.001 Гц до 1 кГц. При Note ≠ Off ручка не действует. |
| 2 | Skew | Симметрия формы: где вершина у Sine/Tri/Saw; для Square — ширина импульса. |
| 2 | Curve | Изгиб формы: меньше 50 — круглее, 50 — как есть, больше 50 — резче. |
| 2 | Smth | Сглаживание 0–200 мс: скругляет углы Square и S&H; на ноте синта работает как фильтр. |
| 3 | Out | Выход: Drone, DrnSt, Mem, Dr+M или DS+M (см. ниже). |
| 3 | Depth | Для Mem — глубина волны 0–1. Для Drone и DrnSt — микс: 0 только гитара, 50 гитара и синт оба полностью, 100 только синт. |
| 3 | Note | Off, ноты C0–B6, сдвиги in-48…in+24, аккордные p-48…p+12 и poly, а также invS, invM, invF. |

### Выход (Out)

| Режим | Что делает |
|---|---|
| Drone | Гитара без изменений в левом канале; в правом — микс гитары и синта по Depth. На педали с одним входом микс пишется в оба выхода. |
| DrnSt | Микс гитары и синта идёт в оба выхода. |
| Mem | Звук не меняется; волна и её копия со сдвигом на 180° уходят в почтовый ящик памяти для других эффектов. |
| Dr+M | Drone плюс волна в почтовом ящике на полной глубине. |
| DS+M | DrnSt плюс волна в почтовом ящике на полной глубине. |

### Что важно знать

- sForm считает только те LFO, которые запросили другие эффекты. Невостребованные
  LFO продолжают фазу без щелчка. Старые сборки XDuck, Endless и Pi запросов не пишут —
  их нужно пересобрать.
- Трекинг по IN L ловит одиночные ноты. Вверх высота идёт свободно, вниз — только
  по новой громкой ноте; между нотами держится последняя.
- Версия 3.1m исправляет перехват светодиода: sForm в первом слоте больше не мешает
  эффекту в третьем слоте. Звук при этом не изменился и совпадает с 3.0m побитно.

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

# sForm 3.1m (English)

A shapeable LFO, drone and single-oscillator guitar synth for Zoom MS-70CDR.
One waveform generator serves three jobs: a modulation source for XDuck, a drone
at any note, and a mono synth that tracks the note played on IN L.

![sForm on the MS-70CDR screen](docs/screen.png)

**Version 3.1m.** The ZDL file is at the repository root; sources are in `effects/`.
Effect ID 502, category Dynamics. Made for MS-70CDR: the wave is written to the
right channel, and XDuck needs the pedal's two separate inputs.

## Install

1. Copy `sForm.ZDL` and `sForm.png` together into Effect Manager; the PNG is the thumbnail.
2. Delete an older sForm first — Effect Manager does not replace an effect with the same ID.
   Old test builds 0.11 and earlier used ID 488 in Delay; remove those too.
3. Put sForm first and XDuck right after it. Use XDuck 1.8m with 3.1m.
4. If the pedal hangs: power off, hold the left knob, power on, All Initialize, footswitch.

## Screen

One value box at the bottom left shows the first knob of the current page. On page 1
that is Wave, drawn as its shape: sine, triangle, saws, square, S&H, drift.

## Modes

Nine knobs on three pages.

| Page | Knob | What it does |
|---|---|---|
| 1 | Wave | Sine, Tri, SawUp, SawDn, Squar (duty set by Skew), S&H (random steps), Drift (smooth random). |
| 1 | Rate | 0.1–10.0 Hz in 0.1 Hz steps when Note = Off. Values 100–126 repeat the 27 stock delay note lengths: one LFO cycle per note at the sForm BPM. |
| 1 | Mult | Multiplier x0.01 to x100. Rate × Mult gives 0.001 Hz to 1 kHz. Ignored when Note is not Off. |
| 2 | Skew | Symmetry of the shape; pulse width for Square. |
| 2 | Curve | Bend: below 50 rounder, 50 linear, above 50 snappier. |
| 2 | Smth | Smoothing 0–200 ms, rounds corners of Square and S&H; acts like a filter on a synth note. |
| 3 | Out | Drone, DrnSt, Mem, Dr+M or DS+M (below). |
| 3 | Depth | For Mem, wave depth 0–1. For Drone and DrnSt, the mix: 0 guitar only, 50 both at full level, 100 synth only. |
| 3 | Note | Off, notes C0–B6, in-48…in+24 shifts, poly notes p-48…p+12, plus invS, invM, invF. |

### Output (Out)

| Mode | What it does |
|---|---|
| Drone | Guitar unchanged on the left; guitar/synth mix by Depth on the right. On a single-input pedal the mix goes to both outputs. |
| DrnSt | Guitar/synth mix sent to both outputs. |
| Mem | Audio untouched; the wave and its 180-degree copy go to the shared mailbox for other effects. |
| Dr+M | Drone plus the wave in the mailbox at full depth. |
| DS+M | DrnSt plus the wave in the mailbox at full depth. |

### Behaviour worth knowing

- sForm only computes the LFOs other effects request. Unused LFOs keep their phase
  and resume without a click. Older XDuck, Endless and Pi builds do not write requests —
  rebuild them.
- Pitch tracking on IN L handles single notes. Pitch follows upward moves freely,
  downward only on a new strong note, and the last pitch is held between notes.
- Version 3.1m fixes the LED mix-up: sForm in the first slot no longer affects the
  effect in the third slot. The audio is unchanged and bit-exact against 3.0m.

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
