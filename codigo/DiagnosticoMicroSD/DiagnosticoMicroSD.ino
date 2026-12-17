#include <Arduino.h>
#include <FS.h>
#include <SD.h>
#include <SPI.h>

// Adaptado do SD_Test / Random Nerd Tutorials para ESP32-S3.
constexpr int CS_SD = 10, MOSI_SD = 11, CLK_SD = 12, MISO_SD = 13;

void testarCartao() {
  Serial.println("\n=== Teste microSD ESP32-S3 ===");
  Serial.println("CS=10 MOSI=11 CLK=12 MISO=13");
  SD.end();
  SPI.end();
  pinMode(CS_SD, OUTPUT);
  digitalWrite(CS_SD, HIGH);
  SPI.begin(CLK_SD, MISO_SD, MOSI_SD, CS_SD);
  bool montado = false;
  for (uint32_t hz : {400000UL}) {
    Serial.printf("Tentando SPI a %lu Hz...\n", (unsigned long)hz);
    uint32_t inicio = millis();
    bool resultado = SD.begin(CS_SD, SPI, hz, "/sd", 5, false);
    Serial.printf("Montagem: %s; tempo: %lu ms\n", resultado ? "OK" : "FALHA",
                  (unsigned long)(millis() - inicio));
    if (resultado) {
      montado = true;
      break;
    }
    SD.end();
  }
  if (!montado) {
    Serial.println("FALHA: nao foi possivel montar o cartao.");
    return;
  }
  if (SD.cardType() == CARD_NONE) {
    Serial.println("FALHA: nenhum cartao detectado.");
    return;
  }
  Serial.printf("Cartao: %llu MB; usado: %llu MB\n",
                (unsigned long long)(SD.cardSize() / 1048576),
                (unsigned long long)(SD.usedBytes() / 1048576));
  File raiz = SD.open("/");
  if (!raiz || !raiz.isDirectory()) {
    Serial.println("FALHA ao abrir a raiz.");
    return;
  }
  for (File item = raiz.openNextFile(); item; item = raiz.openNextFile()) {
    Serial.printf("%s %s (%lu bytes)\n", item.isDirectory() ? "PASTA" : "ARQUIVO",
                  item.name(), (unsigned long)item.size());
    item.close();
  }
  raiz.close();
  // Nome exclusivo para preservar arquivos existentes no cartao.
  String caminho;
  for (unsigned i = 0; i < 1000; ++i) {
    caminho = "/teste_esp32s3_" + String(i) + ".txt";
    if (!SD.exists(caminho)) break;
  }
  if (SD.exists(caminho)) {
    Serial.println("FALHA: nao ha nome livre para o arquivo de teste.");
    return;
  }
  const String mensagem = "Teste microSD ESP32-S3 OK\n";
  File arquivo = SD.open(caminho, FILE_WRITE);
  if (!arquivo) {
    Serial.println("FALHA ao criar arquivo de teste.");
    return;
  }
  size_t escritos = arquivo.print(mensagem);
  arquivo.close();
  arquivo = SD.open(caminho, FILE_APPEND);
  const String complemento = "Gravacao e leitura verificadas.\n";
  bool anexado = arquivo && arquivo.print(complemento) == complemento.length();
  arquivo.close();
  arquivo = SD.open(caminho);
  bool aberto = bool(arquivo);
  String lido = arquivo ? arquivo.readString() : String();
  arquivo.close();
  bool ok = escritos == mensagem.length() && anexado && aberto && lido == mensagem + complemento;
  Serial.println(ok ? "SUCESSO: gravacao, anexacao e leitura conferidas." : "FALHA na verificacao dos dados.");
  Serial.println(SD.remove(caminho) ? "Arquivo temporario removido." : "FALHA ao remover arquivo temporario.");
  Serial.println("Teste concluido. Envie t no Monitor Serial para repetir.");
}

void setup() {
  Serial.begin(115200);
  delay(3000);
  Serial.setDebugOutput(true);
  Serial.printf("Chip: %s; flash: %lu bytes; PSRAM: %lu bytes\n",
                ESP.getChipModel(), (unsigned long)ESP.getFlashChipSize(),
                (unsigned long)ESP.getPsramSize());
  testarCartao();
}

void loop() {
  if (Serial.available() && Serial.read() == 't') testarCartao();
  delay(10);
}
