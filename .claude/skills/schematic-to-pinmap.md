---
name: schematic-to-pinmap
description: Convert a schematic (PNG, CSV, or XLSX) into a structured pin map markdown file and verify it against code
---

# Schematic to Pin Map

Convert hardware schematic data into a structured markdown pin map document, then optionally verify it matches the codebase.

## Instructions

The user provides a file path as the argument, e.g.:
- `/schematic-to-pinmap docs/PIC32CM-LE_SchematicSnip.png`
- `/schematic-to-pinmap pic32cm-le_bridge/config.mcc/src/config/default/pin_configurations.csv`

### Step 1: Determine input format and read

**PNG/image file:**
- Read the image using the Read tool
- Extract MCU pin numbers, port IDs, net names, and functions from the schematic
- Group pins by function: I2C buses, GPIO (enable/interrupt/control), UART, USB, power, debug
- Note any pull-up resistors, decoupling capacitors, or other passive components visible

**CSV file (MCC pin_configurations.csv format):**
- Parse the CSV directly — columns: Pin Number, Pin ID, Custom Name, Function, Mode, Direction, Latch, Pull Up, Pull Down, Drive Strength
- Group by function type (GPIO, SERCOM, USB, TC, Available)

**XLSX file:**
- Convert to CSV first using Python:
  ```
  python -I -c "import openpyxl; wb=openpyxl.load_workbook('INPUT.xlsx'); ws=wb.active; import csv; w=csv.writer(open('OUTPUT.csv','w',newline='')); [w.writerow([c.value for c in r]) for r in ws.iter_rows()]"
  ```
- Then parse as CSV

### Step 2: Generate markdown pin map

Create a structured markdown file in `docs/` with these sections:

```markdown
# [Device Name] Pin Map

**Device:** [part number]

## I2C Buses
| Bus | Pins | SERCOM | Connected To | Addresses |

## GPIO — Enable Pins
| Pin | Port | Net Name | Direction |

## GPIO — Interrupt Pins
| Pin | Port | Net Name | Direction | Pull-Up |

## UART
| Function | Pin | Port | Baud |

## USB
| Function | Pin | Net Name |

## Other Peripherals
| Function | Pin | Port | Config |

## Debug
| Function | Pin |

## Power
| Rail | Pins | Decoupling |

## PORTMUX Configuration (if available)
| Register | Value | Routing |
```

Adapt sections based on what's present in the input. Omit empty sections.

### Step 3: Verify against code (optional but recommended)

After generating the pin map, launch parallel fork agents to verify it against the codebase:

**Agent 1: Check I2C mapping**
- Compare I2C bus assignments in the pin map against `avr_cap_touch.c` avrConfig table
- Verify SERCOM-to-DRV_I2C_INDEX mapping in `initialization.c`
- Check I2C addresses match `avr_cap_touch.h` defines

**Agent 2: Check GPIO naming**
- Compare GPIO custom names against code references (e.g., `GPIO_AVR1_EN_Get()` calls)
- Verify interrupt pin assignments match `AVR_CAP_TOUCH_IntPinLow()` switch cases
- Check enable pin assignments

**Agent 3: Check peripheral config**
- Verify PMUX values in `plib_port.c` match expected SERCOM function codes
- Check pull-up settings (PINCFG PULLEN bits) match pin map
- Verify PORTMUX routing values if AVR project

Report mismatches as:
```
MISMATCH: PA12 is SERCOM4_PAD0 in pin map but code maps AVR1 to DRV_I2C_INDEX_2 (SERCOM2)
```

### Step 4: Output

- Write the markdown file to `docs/[DeviceName]_Pin_Map.md`
- Print a summary of the pin map (pin count by category)
- If verification was run, print the mismatch report

### Reference: existing pin maps

The project already has verified pin maps that can serve as format examples:
- `docs/PIC32CM-LE_Pin_Map.md` — PIC32CM bridge pin assignments
- `docs/AVR-LA_Pin_Map.md` — AVR-LA client pin assignments
