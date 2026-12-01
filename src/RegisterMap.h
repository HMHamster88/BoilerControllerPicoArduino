#ifndef RegisterMap_h
#define RegisterMap_h

// ---------------------------------------------------------------------------
// Карта Modbus-регистров. Адреса — смещения в 16-битных словах (не байтах).
//
// Это единственное место, где заданы адреса. Из этого файла:
//   * берут значения static_assert'ы в src/ModbusRegisters.h (проверка на
//     этапе компиляции, что адреса совпадают с реальной раскладкой структур);
//   * скрипт scripts/register_map.py собирает docs/register-map.md.
//
// Формат строки: #define <ИМЯ> <АДРЕС> // <описание>
// ---------------------------------------------------------------------------

// --- Holding registers (функции 03 / 06 / 16) ---
#define H_REG_SERVO_VALUE 0x00        // Положение заслонки, % (0…100)
#define H_REG_SERVO_MIN_ANGLE 0x02    // Минимальный угол сервы, ° (0…180)
#define H_REG_SERVO_MAX_ANGLE 0x03    // Максимальный угол сервы, ° (0…180)
#define H_REG_SERVO_START_ANGLE 0x04  // Стартовое положение заслонки, %
#define H_REG_SHUTTER_CLOSE_TEMP 0x06 // Порог перегрева (float32), °C
#define H_REG_SENSOR_ID_0 0x08        // Адрес DS18B20 №0 (8 байт, датчик котла)
#define H_REG_SENSOR_ID_1 0x0C        // Адрес DS18B20 №1 (8 байт, улица)
#define H_REG_COUNT 0x10              // Всего регистров

// --- Input registers (функция 04) ---
#define I_REG_DS_TEMP_0 0x00     // Температура DS18B20 №0 (float32), °C
#define I_REG_DS_TEMP_1 0x02     // Температура DS18B20 №1 (float32), °C
#define I_REG_THERMOCOUPLE 0x04  // Температура термопары (float32), °C
#define I_REG_SENSOR_ID_0 0x06   // Адрес подключённого DS18B20 №0 (8 байт)
#define I_REG_SENSOR_ID_1 0x0A   // Адрес подключённого DS18B20 №1 (8 байт)
#define I_REG_COUNT 0x0E         // Всего регистров

#endif
