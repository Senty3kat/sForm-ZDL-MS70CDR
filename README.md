# sForm 3.3m

Формируемый LFO для Zoom MS-70CDR. По умолчанию волна уходит в общий почтовый
ящик памяти, откуда её читают XDuck и другие эффекты. Ручкой `Mode` можно также
направить LFO A на любую ручку любого слота — в том числе штатного эффекта.

![sForm на экране MS-70CDR](docs/screen.png)

**Версия 3.3m.** Файл `sForm.ZDL` лежит в корне репозитория. Исходники — в `effects/`.
Номер эффекта 502, категория Dynamics. Только MS-70CDR: для связки с XDuck нужны
два раздельных входа.

## Установка

1. Скопируй `sForm.ZDL` и `sForm.png` рядом в Effect Manager. PNG — превью эффекта.
2. Перед установкой удали старый sForm: Effect Manager не заменяет эффект с тем же номером.
   Старые тестовые сборки 0.11 и раньше имели номер 488 в категории Delay — убери их вручную.
3. Для связки ставь sForm первым, XDuck сразу после него. Для 3.3m возьми XDuck 1.8m.
4. Прямой режим `Mode > 0` требует прошивки с хуком expression (как для ExprPedal).
5. Если педаль зависла: выключи питание, зажми левую ручку, включи питание,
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
| 3 | Mode | `Mem` — только почтовый ящик; `S1K1` … `S6K9` — LFO A дополнительно идёт на выбранную ручку выбранного слота. |
| 3 | Depth | Глубина волны 0–1: в почтовом ящике и на выбранной ручке. |
| 3 | Note | Off, ноты C0–B6, сдвиги in-48…in+24, аккордные p-48…p+12 и poly, а также invS, invM, invF. |

### Прямой режим (Mode = S1K1 … S6K9)

Одна ручка заменяет две ручки ExprPedal: `S` — номер слота 1–6, `K` — номер
ручки 1–9. Значения идут по порядку: 1 = S1K1, 9 = S1K9, 10 = S2K1, …, 54 = S6K9.

sForm пишет конфиг по адресу `0xC00F18A0`: активный флаг, слот, номер ручки,
диапазон 0–100, линейную кривую, без сглаживания и текущее значение LFO A.
Хук прошивки expression вызывает `fx_set_param` и крутит выбранную ручку.
Почтовый ящик при этом пишется как обычно; LFO B не меняется. При возврате
в `Mem` sForm один раз снимает активный флаг, чтобы хук больше не трогал ручку.

### Что важно знать

- sForm считает только те волны и данные, которые запросили другие эффекты;
  в прямом режиме LFO A считается всегда.
- Трекинг по IN L ловит одиночные ноты. Вверх высота идёт свободно, вниз — только
  по новой громкой ноте; между нотами держится последняя.
- Звук с IN L проходит на выход без изменений.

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

# sForm 3.3m (English)

A shapeable LFO for Zoom MS-70CDR. By default the wave goes into the shared
mailbox for XDuck and other effects. With `Mode` it can also drive any knob of
any slot — including a stock effect.

![sForm on the MS-70CDR screen](docs/screen.png)

**Version 3.3m.** The ZDL file is at the repository root; sources are in `effects/`.
Effect ID 502, category Dynamics. Made for MS-70CDR: XDuck needs the pedal's two
separate inputs.

## Install

1. Copy `sForm.ZDL` and `sForm.png` together into Effect Manager; the PNG is the thumbnail.
2. Delete an older sForm first — Effect Manager does not replace an effect with the same ID.
   Old test builds 0.11 and earlier used ID 488 in Delay; remove those too.
3. Put sForm first and XDuck right after it. Use XDuck 1.8m with 3.3m.
4. Direct mode (`Mode > 0`) needs firmware with the expression hook, as used by ExprPedal.
5. If the pedal hangs: power off, hold the left knob, power on, All Initialize, footswitch.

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
| 3 | Mode | `Mem` — mailbox only; `S1K1` … `S6K9` — LFO A also drives the chosen knob on the chosen slot. |
| 3 | Depth | Wave depth 0 to 1, both in the mailbox and on the driven knob. |
| 3 | Note | Off, notes C0–B6, in-48…in+24 shifts, poly notes p-48…p+12, plus invS, invM, invF. |

### Direct mode (Mode = S1K1 … S6K9)

One knob replaces ExprPedal's two knobs: `S` is slot 1–6, `K` is knob 1–9.
Values run in order: 1 = S1K1, 9 = S1K9, 10 = S2K1, …, 54 = S6K9.

sForm writes ExprConfig at `0xC00F18A0`: active flag, slot, knob number, range
0–100, linear curve, no extra smoothing and the current LFO A value. The CFW
expression hook calls `fx_set_param` and turns that knob. The mailbox keeps
being written; LFO B is unchanged. Returning to `Mem` clears the active flag
once so the hook stops touching the knob.

### Behaviour worth knowing

- sForm computes only the waves and data other effects request; LFO A always
  runs in direct mode.
- Pitch tracking on IN L handles single notes. Pitch follows upward moves freely,
  downward only on a new strong note, and the last pitch is held between notes.
- The audio from IN L passes through unchanged.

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
