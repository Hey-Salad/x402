# HeySalad Terminal Wiring Diagram

## XIAO ESP32-S3 Sense Pinout

```
                    ┌─────────────────┐
                    │ XIAO ESP32-S3   │
                    │     Sense       │
              3.3V ─┤ 3V3         5V  ├─ 5V (USB)
               GND ─┤ GND        GND  ├─ GND
               D0 ─┤ GPIO1     GPIO44├─ D10
    (Display CS) D1 ─┤ GPIO2     GPIO43├─ D9
    (LED)       D2 ─┤ GPIO3     GPIO7 ├─ D8 (SCK)
    (Display DC) D3 ─┤ GPIO4     GPIO8 ├─ D7
    (Buzzer)    D4 ─┤ GPIO5     GPIO9 ├─ D6 (MOSI)
               D5 ─┤ GPIO6     GPIO45├─ (Backlight)
                    │                 │
                    │    [USB-C]      │
                    └─────────────────┘
```

## GC9A01A Round Display Connection (240x240)

```
┌─────────────────────────────────────────────────────────┐
│                                                         │
│   XIAO ESP32-S3              GC9A01A Round Display     │
│   ┌─────────┐                ┌─────────────────┐       │
│   │         │                │                 │       │
│   │    3V3 ─┼────────────────┼─ VCC            │       │
│   │         │                │                 │       │
│   │    GND ─┼────────────────┼─ GND            │       │
│   │         │                │                 │       │
│   │  GPIO7 ─┼────────────────┼─ SCK (Clock)    │       │
│   │   (D8)  │                │                 │       │
│   │  GPIO9 ─┼────────────────┼─ MOSI (Data)    │       │
│   │   (D6)  │                │                 │       │
│   │  GPIO2 ─┼────────────────┼─ CS (Chip Sel)  │       │
│   │   (D1)  │                │                 │       │
│   │  GPIO4 ─┼────────────────┼─ DC (Data/Cmd)  │       │
│   │   (D3)  │                │                 │       │
│   │ GPIO45 ─┼────────────────┼─ BL (Backlight) │       │
│   │         │                │                 │       │
│   └─────────┘                └─────────────────┘       │
│                                                         │
└─────────────────────────────────────────────────────────┘
```

## Button Connection (Boot Button)

```
┌─────────────────────────────────────────────────────────┐
│                                                         │
│   The XIAO ESP32-S3 has a built-in BOOT button on      │
│   GPIO0 which is used to trigger payments.              │
│                                                         │
│   No external button wiring required!                   │
│                                                         │
└─────────────────────────────────────────────────────────┘
```

## Optional Buzzer

```
┌─────────────────────────────────────────────────────────┐
│                                                         │
│   XIAO ESP32-S3                    Passive Buzzer      │
│   ┌─────────┐                      ┌───────┐           │
│   │         │                      │   +   │           │
│   │  GPIO5 ─┼──────────────────────┤ BUZZ  │           │
│   │   (D4)  │                      │   -   │           │
│   │         │                      └───┬───┘           │
│   │    GND ─┼──────────────────────────┘               │
│   │         │                                          │
│   └─────────┘                                          │
│                                                         │
└─────────────────────────────────────────────────────────┘
```

## Optional Status LED

```
┌─────────────────────────────────────────────────────────┐
│                                                         │
│   XIAO ESP32-S3                         LED            │
│   ┌─────────┐                      ┌─────────┐         │
│   │         │                      │    +    │         │
│   │  GPIO3 ─┼───────[220Ω]─────────┤   LED   │         │
│   │   (D2)  │                      │    -    │         │
│   │         │                      └────┬────┘         │
│   │    GND ─┼───────────────────────────┘              │
│   │         │                                          │
│   └─────────┘                                          │
│                                                         │
└─────────────────────────────────────────────────────────┘
```

## Full Assembly

```
                    ┌─────────────────────────────────────┐
                    │         HeySalad Terminal          │
                    │                                     │
                    │   ┌─────────────────────────┐      │
                    │   │                         │      │
                    │   │    ╭───────────────╮    │      │
                    │   │   ╱                 ╲   │      │
                    │   │  │    QR CODE       │  │      │
                    │   │  │                  │  │      │
                    │   │  │     $5.00        │  │      │
                    │   │   ╲                 ╱   │      │
                    │   │    ╰───────────────╯    │      │
                    │   │   GC9A01A Round 240x240 │      │
                    │   └─────────────────────────┘      │
                    │                                     │
                    │   ┌─────────────────────────┐      │
                    │   │   XIAO ESP32-S3 Sense   │      │
                    │   │        [USB-C]          │      │
                    │   └─────────────────────────┘      │
                    │                                     │
                    │      [BOOT] ← Built-in Button      │
                    │                                     │
                    └─────────────────────────────────────┘
```

## Pin Summary

| Function | GPIO | Pin Label | Notes |
|----------|------|-----------|-------|
| Display SCK | GPIO7 | D8 | SPI Clock |
| Display MOSI | GPIO9 | D6 | SPI Data |
| Display CS | GPIO2 | D1 | Chip Select |
| Display DC | GPIO4 | D3 | Data/Command |
| Display BL | GPIO45 | - | Backlight |
| Button | GPIO0 | BOOT | Built-in boot button |
| LED | GPIO3 | D2 | Optional status LED |
| Buzzer | GPIO5 | D4 | Optional audio feedback |

## Parts List

| Part | Quantity | Approx Cost |
|------|----------|-------------|
| Seeed XIAO ESP32-S3 Sense | 1 | $14 |
| GC9A01A Round Display 240x240 | 1 | $8 |
| Passive Buzzer (optional) | 1 | $0.50 |
| Jumper Wires | 6-8 | $1 |
| USB-C Cable | 1 | $2 |
| **Total** | | **~$25** |

## Power Options

1. **USB-C** - Connect to any USB power source (5V)
2. **Battery** - LiPo battery via XIAO battery pads (3.7V)
3. **5V Pin** - External 5V power supply

## Notes

- The XIAO ESP32-S3 Sense has built-in PSRAM (8MB) for display framebuffer
- The round display uses SPI interface at 60MHz
- Boot button (GPIO0) is used to trigger payments - no external button needed
- Hold boot button while pressing reset to enter bootloader mode
