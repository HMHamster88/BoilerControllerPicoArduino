"""
PlatformIO extra script: собирает карту Modbus-регистров из src/RegisterMap.h.

Результаты (перезаписываются при каждой сборке):
  * docs/register-map.md  — таблица для документации;
  * modbus_regs.yaml      — substitutions для ESPHome
                            (подключается в pumpcontroller.yaml через !include).

Адреса в src/RegisterMap.h дополнительно проверяются static_assert'ами в
src/ModbusRegisters.h при компиляции, поэтому файлы не могут разойтись с
реальной структурой регистров.

Скрипт запускается при каждой сборке (extra_scripts = pre:...).
"""

Import("env")  # noqa: F821

import re
from pathlib import Path

PROJECT_DIR = Path(env.subst("$PROJECT_DIR"))  # noqa: F821
HEADER = PROJECT_DIR / "src" / "RegisterMap.h"
MD_FILE = PROJECT_DIR / "docs" / "register-map.md"
YAML_FILE = PROJECT_DIR / "modbus_regs.yaml"

LINE_RE = re.compile(
    r"^#define\s+([HI])_REG_([A-Z0-9_]+)\s+(0x[0-9A-Fa-f]+)\s*(?://\s*(.*))?$"
)

# Соответствие макросов и путей в substitutions ESPHome.
YAML_PATHS = {
    "H_REG_SERVO_VALUE": ("h_regs", "servoValue"),
    "H_REG_SERVO_MIN_ANGLE": ("h_regs", "settings", "servoMinAngle"),
    "H_REG_SERVO_MAX_ANGLE": ("h_regs", "settings", "servoMaxAngle"),
    "H_REG_SERVO_START_ANGLE": ("h_regs", "settings", "servoStartAngle"),
    "H_REG_SHUTTER_CLOSE_TEMP": ("h_regs", "settings", "shutterCloseTemp"),
    "H_REG_SENSOR_ID_0": ("h_regs", "settings", "sensorIds_0"),
    "H_REG_SENSOR_ID_1": ("h_regs", "settings", "sensorIds_1"),
    "I_REG_DS_TEMP_0": ("i_regs", "dsTemp_0"),
    "I_REG_DS_TEMP_1": ("i_regs", "dsTemp_1"),
    "I_REG_THERMOCOUPLE": ("i_regs", "termocoupleTemp"),
    "I_REG_SENSOR_ID_0": ("i_regs", "sensorIds_0"),
    "I_REG_SENSOR_ID_1": ("i_regs", "sensorIds_1"),
}


def parse_registers():
    holding = []
    inputs = []

    for raw in HEADER.read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        if not re.match(r"#define\s+[HI]_REG_", line):
            continue

        match = LINE_RE.match(line)
        if match is None:
            raise RuntimeError(
                f"register_map.py: не удалось разобрать строку: {line!r}"
            )

        kind, name, address, description = match.groups()
        if name == "COUNT":
            continue

        item = (int(address, 16), f"{kind}_REG_{name}", (description or "").strip())
        (holding if kind == "H" else inputs).append(item)

    return holding, inputs


# --------------------------------------------------------------------------
# docs/register-map.md
# --------------------------------------------------------------------------
def make_table(title, items):
    rows = [
        f"## {title}",
        "",
        "| Адрес | Макрос | Что это |",
        "| --- | --- | --- |",
    ]
    for address, macro, description in items:
        rows.append(f"| `0x{address:02X}` | `{macro}` | {description} |")
    rows.append("")
    return rows


def write_markdown(holding, inputs):
    lines = [
        "<!-- Сгенерировано автоматически из src/RegisterMap.h. Не редактировать вручную. -->",
        "",
        "# Карта Modbus-регистров",
        "",
        "Адреса — смещения в 16-битных словах. `float` занимает два слова, порядок",
        "слов соответствует ESPHome `FP32_R`. Соответствие адресов реальной",
        "раскладке структур проверяется `static_assert` при компиляции.",
        "",
    ]
    lines += make_table("Holding registers (03 / 06 / 16)", holding)
    lines += make_table("Input registers (04)", inputs)
    lines.append("Если датчик не отвечает, в регистре температуры лежит `NaN`.")
    lines.append("")

    MD_FILE.parent.mkdir(parents=True, exist_ok=True)
    MD_FILE.write_bytes("\n".join(lines).encode("utf-8"))


# --------------------------------------------------------------------------
# modbus_regs.yaml (substitutions для ESPHome)
# --------------------------------------------------------------------------
def build_yaml_tree(items):
    root = {}

    for address, macro, _ in items:
        path = YAML_PATHS.get(macro)
        if path is None:
            raise RuntimeError(
                f"register_map.py: для {macro} не задан путь в modbus_regs.yaml"
            )

        node = root
        for key in path[:-1]:
            node = node.setdefault(key, {})
        node[path[-1]] = address

    return root


def dump_yaml(node, indent=0):
    lines = []
    pad = "  " * indent

    for key, value in node.items():
        if isinstance(value, dict):
            lines.append(f"{pad}{key}:")
            lines.extend(dump_yaml(value, indent + 1))
        else:
            lines.append(f"{pad}{key}: 0x{value:02X}")

    return lines


def write_yaml(holding, inputs):
    lines = [
        "# Сгенерировано автоматически из src/RegisterMap.h (scripts/register_map.py).",
        "# Не редактировать вручную.",
        "#",
        "# Подключение в pumpcontroller.yaml:",
        "#   substitutions: !include modbus_regs.yaml",
        "",
    ]
    lines += dump_yaml(build_yaml_tree(holding + inputs))

    YAML_FILE.write_bytes(("\n".join(lines) + "\n").encode("utf-8"))


def generate():
    if not HEADER.exists():
        print(f"[Modbus] register map: {HEADER} not found, skipped")
        return

    holding, inputs = parse_registers()
    write_markdown(holding, inputs)
    write_yaml(holding, inputs)

    print(
        f"[Modbus] register map: {MD_FILE.relative_to(PROJECT_DIR)} "
        f"({len(holding)} holding, {len(inputs)} input)"
    )
    print(f"[Modbus] ESPHome substitutions: {YAML_FILE.relative_to(PROJECT_DIR)}")


generate()
