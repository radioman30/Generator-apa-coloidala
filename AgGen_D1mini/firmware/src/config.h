// config.h - pini si constante. Schema: ../schema_fritzing.html
#pragma once

#define FW_VERSION "1.0"

#define PIN_SCL   5    // D1
#define PIN_SDA   4    // D2
#define PIN_BTN   0    // D3, buton Start/Stop la GND (are pull-up pe placa)
#define PIN_LED   2    // D4, LED-ul de pe placa, aprins in 0
#define PIN_START 14   // D5 -> poarta IRLZ44N: 1 = sursa de 60 V pornita
#define PIN_POL   12   // D6 -> BC337 -> releul de polaritate
#define PIN_BUZ   15   // D8 -> difuzor piezo prin 100 ohm (D8 are pull-down 10k pe placa)
// A0: tensiunea dupa limitator, prin 6,8 Mohm (divizorul intern al D1 mini e 220k/100k)

#define INA_ADDR  0x40
#define OLED_ADDR 0x3C

#define AP_SSID "AgGen"
#define AP_PASS "argint123"

// legea lui Faraday pentru argint (z = 1): 107,8682 g/mol / 96485,33 C/mol
constexpr float MG_PER_COULOMB = 1.1179832f;
