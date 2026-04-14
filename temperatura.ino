/*
 * ============================================================
 *  AVALIAÇÃO – MONITORAMENTO DE TEMPERATURA INDUSTRIAL
 *  Disciplina : Instrumentação Industrial
 *  Plataforma : Arduino Uno + Tinkercad Circuits
 * ============================================================
 *
 *  SENSOR SIMULADO:
 *    Sensor real: LM35 (10 mV/°C, 0 a 150 °C → 0 V a 1,5 V)
 *    Simulação  : Potenciômetro 10 kΩ → pino A0
 *                 0 V = 0 °C  |  1,5 V = 150 °C
 *                 (gire até ~30% do curso máximo para 150 °C)
 *
 *  CONVERSÃO (LM35):
 *    Vout (V)  = Temperatura (°C) × 0.010
 *    Temp (°C) = (ADC × 5.0 / 1023.0) / 0.010
 *    Temp (°C) = ADC × (5.0 / 1023.0) × 100.0
 *
 *  LIMIARES DE ALARME:
 *    T < 80 °C       → Normal        (LED Verde  – pino 6)
 *    80 ≤ T < 100 °C → TSH  Alarme   (LED Amarelo– pino 7)
 *    T ≥ 100 °C      → TSHH Intertrav(LED Vermelho– pino 8)
 *
 *  PINAGEM LCD (modo 4 bits):
 *    RS=12 | EN=11 | D4=5 | D5=4 | D6=3 | D7=2
 *
 *  PINAGEM LEDS:
 *    Verde   → D6    Amarelo → D7    Vermelho → D8
 *
 *  SENSOR / POTENCIÔMETRO:
 *    Terminal Esquerdo → GND
 *    Terminal Central  → A0
 *    Terminal Direito  → 5V
 * ============================================================
 */

#include <LiquidCrystal.h>

// ── Pinos ────────────────────────────────────────────────────
const int PIN_SENSOR   = A0;   // Potenciômetro simula o LM35
const int LED_VERDE    = 6;    // Normal (T < 80 °C)
const int LED_AMARELO  = 7;    // TSH  (80 ≤ T < 100 °C)
const int LED_VERMELHO = 8;    // TSHH (T ≥ 100 °C)

// LCD: RS, Enable, D4, D5, D6, D7
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

// ── Constantes de processo ───────────────────────────────────
const float V_REF     = 5.0;      // Tensão de referência ADC (V)
const float ADC_MAX   = 1023.0;   // Resolução 10 bits
const float MV_POR_C  = 0.010;    // Sensibilidade LM35: 10 mV/°C
const float TSH_LIMIAR  = 80.0;   // °C – Alarme
const float TSHH_LIMIAR = 100.0;  // °C – Intertravamento

// ── Variáveis globais ─────────────────────────────────────────
float tensao_V   = 0.0;
float temp_C     = 0.0;
int   leitura_adc = 0;

// ─────────────────────────────────────────────────────────────
void desligarLEDs() {
  digitalWrite(LED_VERDE,    LOW);
  digitalWrite(LED_AMARELO,  LOW);
  digitalWrite(LED_VERMELHO, LOW);
}

// ─────────────────────────────────────────────────────────────
void setup() {
  pinMode(LED_VERDE,    OUTPUT);
  pinMode(LED_AMARELO,  OUTPUT);
  pinMode(LED_VERMELHO, OUTPUT);

  Serial.begin(9600);

  lcd.begin(16, 2);
  lcd.print("Monit. Temp.");
  lcd.setCursor(0, 1);
  lcd.print("Iniciando...");
  delay(2000);
  lcd.clear();
}

// ─────────────────────────────────────────────────────────────
void loop() {

  // ── 1. Leitura ADC (média de 5 amostras → reduz ruído) ────
  long soma = 0;
  for (int i = 0; i < 5; i++) {
    soma += analogRead(PIN_SENSOR);
    delay(2);
  }
  leitura_adc = soma / 5;

  // ── 2. ADC → Tensão (V) ───────────────────────────────────
  // Resolução: 5V / 1023 passos ≈ 4,887 mV por passo
  tensao_V = leitura_adc * (V_REF / ADC_MAX);

  // ── 3. Tensão → Temperatura (°C) ─────────────────────────
  // LM35: Vout = T × 10 mV/°C  →  T = Vout / 0.010
  temp_C = tensao_V / MV_POR_C;

  // ── 4. Limita valores dentro da faixa do sensor ──────────
  if (temp_C < 0.0)   temp_C = 0.0;
  if (temp_C > 150.0) temp_C = 150.0;

  // ── 5. Lógica de alarme e LEDs ───────────────────────────
  desligarLEDs();

  String status;
  if (temp_C >= TSHH_LIMIAR) {
    digitalWrite(LED_VERMELHO, HIGH);
    status = "TSHH!!!";
  } else if (temp_C >= TSH_LIMIAR) {
    digitalWrite(LED_AMARELO, HIGH);
    status = "TSH!   ";
  } else {
    digitalWrite(LED_VERDE, HIGH);
    status = "OK     ";
  }

  // ── 6. Atualiza LCD ──────────────────────────────────────
  // Linha 0: "Temp: XXX.X C  "
  lcd.setCursor(0, 0);
  lcd.print("Temp:");
  lcd.print(temp_C, 1);
  lcd.print((char)223);   // símbolo de grau °
  lcd.print("C   ");      // espaços limpam resíduos

  // Linha 1: "Status: TSHH!!!"
  lcd.setCursor(0, 1);
  lcd.print("Status:");
  lcd.print(status);

  // ── 7. Log no Monitor Serial ─────────────────────────────
  // Use estes dados para preencher a tabela de coleta!
  Serial.print("ADC=");
  Serial.print(leitura_adc);
  Serial.print(" | Vout=");
  Serial.print(tensao_V, 4);
  Serial.print(" V | Temp=");
  Serial.print(temp_C, 1);
  Serial.print(" C | Status=");
  Serial.println(status);

  delay(500);  // atualiza a cada 500 ms
}
