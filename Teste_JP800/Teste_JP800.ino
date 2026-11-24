#include <Arduino.h>

// ESP32-S3 -> lado TTL do MAX3232. Nunca ligar GPIO diretamente ao DB9.
constexpr int RX_PIN = 17;
constexpr int TX_PIN = 18;
constexpr uint32_t BAUD_IMPRESSORA = 115200;
constexpr uint32_t INTERVALO_TESTE_MS = 5000;

HardwareSerial impressora(1);
uint32_t contador = 0;

// LED RGB da placa ESP32S3 Dev Module (normalmente GPIO48).
// Se a sua revisao usar outro GPIO, ajuste apenas esta constante.
constexpr uint8_t LED_RGB_PIN = RGB_BUILTIN;

void indicarComunicacao(bool respondeu) {
  // Pulso verde: consulta respondida. Pulso vermelho: sem resposta valida.
  rgbLedWrite(LED_RGB_PIN, respondeu ? 0 : 24, respondeu ? 24 : 0, 0);
  delay(150);
  rgbLedWrite(LED_RGB_PIN, 0, 0, 0);
}

bool consultarStatus() {
  // Exibe bytes pendentes sem atribui-los a nova consulta.
  while (impressora.available() > 0) {
    Serial.printf("RX anterior a consulta: 0x%02X\n", impressora.read());
  }

  // DLE EOT 1: mesma consulta usada em getStatusDrawer no exemplo Delphi.
  const uint8_t consulta[] = {0x10, 0x04, 0x01};
  impressora.write(consulta, sizeof(consulta));
  impressora.flush();

  const uint32_t inicio = millis();
  while (millis() - inicio < 1000) {
    if (impressora.available() > 0) {
      const uint8_t resposta = static_cast<uint8_t>(impressora.read());
      Serial.printf("RX apos consulta: 0x%02X\n", resposta);
      // DLE EOT: bits fixos 0 e 7 = 0, 1 e 4 = 1 (manual JP-800).
      if ((resposta & 0x93) == 0x12) {
        indicarComunicacao(true);
        Serial.printf("COMUNICACAO OK: JP-800 respondeu ao status: 0x%02X\n", resposta);
        return true;
      }
      Serial.printf("Byte inesperado ignorado: 0x%02X\n", resposta);
    }
    delay(1);
  }
  indicarComunicacao(false);
  Serial.println("RETORNO: nenhum status valido recebido em 1000 ms.");
  Serial.println("O envio do texto ocorreu; este resultado nao confirma nem nega a impressao.");
  return false;
}

void setup() {
  // Console USB/serial de diagnostico, independente da UART da impressora.
  Serial.begin(115200);
  // Nao bloquear a impressao se o computador nao abrir o console.
  delay(2000);

  // Ultimo argumento false: sem inversao logica por software.
  impressora.begin(BAUD_IMPRESSORA, SERIAL_8N1, RX_PIN, TX_PIN, false);
  rgbLedWrite(LED_RGB_PIN, 0, 0, 16);  // Azul: iniciando, ainda sem consulta.

  Serial.println("\nTESTE JETWAY JP-800 | ESP32-S3 + MAX3232");
  Serial.printf("Console: 115200 | Impressora: %lu, 8N1\n",
                (unsigned long)BAUD_IMPRESSORA);
  Serial.println("TX: GPIO18 | RX: GPIO17");
  Serial.println("A velocidade da impressora deve coincidir com o autoteste.");

  // Inicializa ESC/POS antes dos testes.
  const uint8_t inicializar[] = {0x1B, 0x40};
  impressora.write(inicializar, sizeof(inicializar));
  impressora.flush();
  delay(200);
  rgbLedWrite(LED_RGB_PIN, 0, 0, 0);
}

void loop() {
  ++contador;
  Serial.printf("Enviando teste %lu...\n", (unsigned long)contador);

  // ASCII simples para testar a comunicacao sem depender de acentuacao.
  // Pequena pausa entre bytes para este diagnostico sem controle de fluxo.
  const char texto[] = "TESTE 1234567890\r\n\r\n";
  for (size_t i = 0; i < sizeof(texto) - 1; ++i) {
    impressora.write(static_cast<uint8_t>(texto[i]));
    impressora.flush();
    delay(30);
  }

  Serial.println("Texto enviado pela UART.");
  Serial.println("Consultando retorno da impressora apos o envio...");
  consultarStatus();
  delay(INTERVALO_TESTE_MS);
}
