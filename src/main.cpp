/*
 * SERVERGUARD IoT - Versao 1 (local, sem AWS)
 * Placa: ESP32-S3 | Programacao: Arduino
 *
 * Bibliotecas necessarias (Gerenciador de Bibliotecas):
 *  - hd44780 (Bill Perry)
 *  - DHT sensor library (Adafruit) + Adafruit Unified Sensor
 *  - ArduinoJson v7
 *
 * Comandos no Monitor Serial (115200 baud) para simular temperatura:
 *   a = 30 C (acima) | b = 15 C (abaixo) | n = 22 C (normal) | r = sensor real
 */
#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <hd44780.h>
#include <hd44780ioClass/hd44780_I2Cexp.h>
#include <ConectividadeESP32.h>
#include <time.h>
#include <PubSubClient.h>

//* Prototipos das funções 
void iniciarConexao();
void aoSalvarPortal(const String& ssid);
void aoConectarWifi();
void aoDesconectarWiFi();
void aoCoenctarMQTT();
void aoDesconectarMQTT();
void aoReceberMensagemMQTT(const char* topico, const String& mensagem);
void enviarTelemetria();
time_t tempoAgora_posix();

//*--- Configurações do portal Cativo (Modo Acess Point)---
#define NOME_PORTAL "Portal_Hideki"
#define SENHA_PORTAL nullptr
const uint8_t QNT_FALHAS_ABRIR_PORTAL = 3;
const uint8_t TEMPO_PORTAL_SEG = 120;

//*--- AWS IOT CORE ---
#define BROKER "a2srpzgglid9ol-ats.iot.us-east-1.amazonaws.com"
#define PORTA_BROKER 8883
#define CLIENT_ID "esp32-serverGuard"
#define CERT_CA "/certs/AmazonRootCA1.pem"
#define CERT_DISPOSITIVO "/certs/dispositivo.crt"
#define CERT_CHAVE "/certs/privada.key"

#define BASE_TOPICO "senai134/guard"
const uint32_t INTERVALO_ENVIO_MS = 5000;

//*--- Relogio ---
#define FUSO_HORARIO_LOCAL "<-03>3"
#define SERVIDOR_NTP_1 "pool.ntp.org"
#define SERVIDOR_NTP_2 "time.google.com"
const time_t TS_MINIMO = 1767225600;

//*--- Topicos Globais ---
const char* TOPICO_PUB [] = {
  BASE_TOPICO "/telemetria", //* indice 0 -> envia dados da telemetria 
  BASE_TOPICO "/resposta"    //* inidce 1 -> confirma o comando
};

const char* TOPICO_SUB [] = {
  BASE_TOPICO "/comando"     //* indice 0 -> recebe o comando 
};

ConfigTopicos topicos = {TOPICO_PUB, 2, TOPICO_SUB, 1};

//*--- Configuracoes do Hardware ---
const int PINO_BOOT = 0;
const uint32_t TEMPO_BOTAO_ABRIR_PORTAL_MS = 3000;

void iniciarConexao()
{
  //* Configurar o comportamento de emergencia caso o WiFi conhecido falhe
  conectividade.definirPortalAutomatico(true, NOME_PORTAL, SENHA_PORTAL, QNT_FALHAS_ABRIR_PORTAL);

  //* Associa eventos da bilbioteca as funcoes criadas neste codigo (callbacks)
  conectividade.registrarCallbackPortalSalvo(aoSalvarPortal); //* Dispara ao salvar rede na pagina web
  conectividade.registrarCallbackWiFiConectado(aoConectarWifi); //* Dispara ao conseguir conectar o roteador
  conectividade.registrarCallbackWiFiDesconectado(aoDesconectarWiFi); //* Dispara se o sinal cair

  conectividade.registrarCallbackMQTTConectado(aoCoenctarMQTT);
  conectividade.registrarCallbackMQTTDesconectado(aoDesconectarMQTT);
  conectividade.registrarCallbackMensagem(aoReceberMensagemMQTT);
  conectividade.configurarStatus(BASE_TOPICO "/status");

  //* Inicia o modulo WiFi e conecta com o MQTT com certificado 
   ConfigAWS confAWS = {
        BROKER,
        PORTA_BROKER,
        CLIENT_ID,
        CERT_CA,
        CERT_DISPOSITIVO,
        CERT_CHAVE};
  conectividade.beginAWS(WIFI_SALVO, confAWS, topicos);

  conectividade.configurarBufferMQTT(512);
}

void aoSalvarPortal(const String& ssid)
{
  Serial.printf("Rede selecionada: %s\n", ssid.c_str());
}

void aoConectarWifi()
{
  Serial.printf("Conectado a %s - IP %s\n\r", conectividade.ssidAtual().c_str(), WiFi.localIP().toString().c_str());
  configTzTime(FUSO_HORARIO_LOCAL, SERVIDOR_NTP_1, SERVIDOR_NTP_2);
}

void aoDesconectarWiFi()
{
  Serial.printf("WiFi desconectado - tentando reconectar. \n");
}

void aoCoenctarMQTT()
{
  Serial.printf("Conectado ao BROKER %s:%d como %s\n\r", BROKER, PORTA_BROKER, CLIENT_ID);
}

void aoDesconectarMQTT()
{
  Serial.println("Broker desconectado - as mensagens vão ser salvas em fila");
}

void aoReceberMensagemMQTT(const char* topico, const String& mensagem)
{
  Serial.printf("Recebido em %s: %s\n\r", topico, mensagem.c_str());
}

time_t tempoAgora_posix()
{
  time_t agora = time(nullptr);

  //* Guarda 1: antes do servidor NTP responder nao aceitar tempo inferior ao minimo 
  if(agora < TS_MINIMO) return 0;

  return agora;
}

// ====================== CONFIGURACOES ======================
// --- Wi-Fi ---
const char* WIFI_SSID  = "SENAI EDUCACIONAL";
const char* WIFI_SENHA = "info@134";

// --- Localizacao (Sao Caetano do Sul - SP). Altere se necessario ---
const float LATITUDE  = -23.6229;
const float LONGITUDE = -46.5548;

// --- Pinos dos componentes ---
// DHT22: GPIO 4 | LDR AO: GPIO 5 | LDR DO: GPIO 15
// Buzzer: GPIO 18 | Botao: GPIO 16
// LED vermelho: GPIO 11 | LED amarelo: GPIO 12 | LED verde: GPIO 13
// LCD I2C: SDA GPIO 8 e SCL GPIO 9 (mantidos do projeto original)
const int PIN_DHT    = 4;
const int PIN_LDR    = 5;
const int PIN_LDR_D0 = 15;
const int PIN_LED_V  = 13;
const int PIN_LED_R  = 11;
const int PIN_LED_A  = 12;
const int PIN_BUZZER = 18;
const int PIN_BOTAO  = 16;
const int PIN_SDA    = 8;
const int PIN_SCL    = 9;

// --- Limites de temperatura (graus Celsius) ---
const float TEMP_MIN  = 18.0;
const float TEMP_MAX  = 27.0;
const float HISTERESE = 0.0;   // retorno ao normal dentro de 18 a 27 graus

// --- Limites do LDR (0 a 4095). Ajuste depois de testar o sensor ---
const int  LDR_LIMITE_ESCURO = 800;   // abaixo disso: ESCURO
const int  LDR_LIMITE_CLARO  = 2500;  // acima disso: CLARO
const bool LDR_INVERTIDO     = false; // true se o módulo der valor MAIOR no escuro

// --- Intervalos de tempo (milissegundos) ---
const unsigned long INTERVALO_DHT        = 2500;
const unsigned long INTERVALO_LDR        = 200;
const unsigned long INTERVALO_LCD        = 500;
const unsigned long INTERVALO_TROCA_TELA = 4000;
const unsigned long INTERVALO_API        = 10UL * 60UL * 1000UL; // 10 min
const unsigned long INTERVALO_API_ERRO   = 30UL * 1000UL;        // retry após falha
const unsigned long VALIDADE_API         = 30UL * 60UL * 1000UL; // dado externo vale 30 min
const unsigned long INTERVALO_WIFI_RETRY = 15UL * 1000UL;
const unsigned long DEBOUNCE_MS          = 50;
const uint8_t       MAX_FALHAS_DHT       = 5;

// --- Piscadas (ms) ---
const unsigned long PERIODO_LED_R = 500;
const unsigned long PERIODO_LED_A = 300;

// Ajuste conforme a ligacao dos seus modulos:
// true = aciona com HIGH; false = aciona com LOW.
const bool LED_ACENDE_COM_HIGH = true;

// Buzzer:
// BUZZER_PASSIVO = false para buzzer ativo (modulo que toca ao receber nivel).
// BUZZER_PASSIVO = true para buzzer passivo (precisa de frequencia).
// Se o modulo tocar com LOW, altere BUZZER_ATIVO_HIGH para false.
const bool BUZZER_PASSIVO = false;
const bool BUZZER_ATIVO_HIGH = true;
const unsigned int BUZZER_FREQUENCIA = 2200;

// ====================== OBJETOS E VARIAVEIS ======================
DHT dht(PIN_DHT, DHT22);
hd44780_I2Cexp lcd;

enum Estado { NORMAL, ALERTA, RESFRIANDO, ERRO_SENSOR };
Estado estado = NORMAL;
bool silenciado = false;

float tempInt = NAN, umidInt = NAN;
bool  sensorOk = false;
bool  iniciando = true;           // true até a 1ª leitura válida (ou falha definitiva)
uint8_t falhasDHT = 0;
float simulTemp = NAN;            // temperatura simulada via Serial

int  ldrValor = 0;
bool ldrDigital = HIGH; // Estado do pino D0 do modulo LDR
const char* ldrEstado = "---";

// Dados da API (escritos pela tarefa, lidos pelo loop)
volatile float tempExt = NAN;
volatile bool  extValido = false;
volatile bool  apiOk = false;
volatile unsigned long extUltima = 0;

// Botão
bool botaoUltimaLeitura = HIGH, botaoEstado = HIGH;
unsigned long botaoTempo = 0;

// LCD
char cacheLinha[4][21];
uint8_t telaIdx = 0;
unsigned long tTrocaTela = 0, tLCD = 0, tDHT = 0, tLDR = 0, tSerial = 0;

void enviarTelemetria()
{
    static uint16_t sequencia = 0;

    JsonDocument doc;

    // Identificacao do projeto
    doc["dispositivo"] = CLIENT_ID;
    doc["projeto"] = "ServerGuard IoT";

    // Dados do DHT22
    if (sensorOk && !isnan(tempInt)) {
        doc["temperatura_interna"] = tempInt;
        doc["umidade"] = umidInt;
    } else {
        doc["temperatura_interna"] = nullptr;
        doc["umidade"] = nullptr;
    }

    // Dados do LDR
    doc["luminosidade"] = ldrValor;
    doc["luminosidade_estado"] = ldrEstado;
    doc["luminosidade_digital"] = ldrDigital;

    // Temperatura externa da API Open-Meteo
    if (extValido) {
        doc["temperatura_externa"] = (float)tempExt;
    } else {
        doc["temperatura_externa"] = nullptr;
    }

    // Situacao do ambiente
    switch (estado) {
        case NORMAL:
            doc["estado"] = "NORMAL";
            break;

        case ALERTA:
            doc["estado"] = "ALERTA";
            break;

        case RESFRIANDO:
            doc["estado"] = "RESFRIANDO";
            break;

        case ERRO_SENSOR:
            doc["estado"] = "ERRO_SENSOR";
            break;
    }

    // Informacoes do dispositivo
    doc["sensor_ok"] = sensorOk;
    doc["wifi_rssi"] = WiFi.status() == WL_CONNECTED
                       ? WiFi.RSSI() : 0;

    doc["sequencia"] = sequencia++;
    doc["timestamp"] = (uint32_t)tempoAgora_posix();

    // Conversao para JSON
    String json;
    serializeJson(doc, json);

    // Publicacao na AWS IoT Core
    bool enviouMsg = conectividade.publicar(0, json);

    Serial.printf(
        "[SERVERGUARD] Telemetria %s: %s\n",
        enviouMsg ? "ENVIADA" : "NA FILA",
        json.c_str()
    );
}

// ====================== FUNCOES AUXILIARES ======================
bool foraDaFaixa(float t)   { return t < TEMP_MIN || t > TEMP_MAX; }
bool dentroComFolga(float t){ return t >= TEMP_MIN && t <= TEMP_MAX; }
bool piscar(unsigned long periodo) { return (millis() / periodo) % 2; }

const char* textoEstadoTemp() {
  if (tempInt < TEMP_MIN) return "ABAIXO";
  if (tempInt > TEMP_MAX) return "ACIMA";
  return "NORMAL";
}

// Declaracao antecipada: a funcao e definida mais abaixo.
void mudarEstado(Estado novo);

// ====================== LEITURA DOS COMPONENTES ======================
// Leitura do sensor DHT22, que mede temperatura e umidade
void lerDHT() {
  if (millis() - tDHT < INTERVALO_DHT) return;
  tDHT = millis();

  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (isnan(t) || isnan(h)) {
    if (falhasDHT < 255) falhasDHT++;
    Serial.println("[DHT22] Falha na leitura");
    if (falhasDHT >= MAX_FALHAS_DHT) { sensorOk = false; iniciando = false; }
  } else {
    falhasDHT = 0;
    sensorOk = true;
    iniciando = false;
    tempInt = t;
    umidInt = h;
  }

  // Modo de simulacao: troca a temperatura real por um valor de teste
  if (!isnan(simulTemp)) { tempInt = simulTemp; sensorOk = true; iniciando = false; }
}

// Leitura do LDR usando o pino analogico AO
void lerLDR() {
  if (millis() - tLDR < INTERVALO_LDR) return;
  tLDR = millis();

  long soma = 0;
  for (int i = 0; i < 8; i++) soma += analogRead(PIN_LDR);
  ldrValor = soma / 8;
  ldrDigital = digitalRead(PIN_LDR_D0); // Leitura digital do modulo (D0)
  int v = LDR_INVERTIDO ? (4095 - ldrValor) : ldrValor;  // v maior = mais luz

  if (v < LDR_LIMITE_ESCURO)      ldrEstado = "ESCURO";
  else if (v < LDR_LIMITE_CLARO)  ldrEstado = "POUCO ILUMINADO";
  else                            ldrEstado = "CLARO";
}

// Acao do botao: silencia o alarme e inicia a simulacao de resfriamento
void tratarBotao() {
  Serial.println("[BOTAO] Pressionado");
  if (estado == ALERTA) {
    silenciado = true;

    // O resfriamento simulado so e iniciado quando a temperatura esta alta.
    if (tempInt > TEMP_MAX) {
      mudarEstado(RESFRIANDO);
    }
  }
}

// Leitura do botao com protecao contra varios acionamentos seguidos
void lerBotao() {
  bool leitura = digitalRead(PIN_BOTAO);
  if (leitura != botaoUltimaLeitura) { botaoTempo = millis(); botaoUltimaLeitura = leitura; }
  if (millis() - botaoTempo > DEBOUNCE_MS && leitura != botaoEstado) {
    botaoEstado = leitura;
    if (botaoEstado == LOW) tratarBotao();
  }
}

// Comandos no Monitor Serial para simular a temperatura
void lerSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'a')      { simulTemp = 30.0; Serial.println("[SIM] 30 C (acima)"); }
    else if (c == 'b') { simulTemp = 15.0; Serial.println("[SIM] 15 C (abaixo)"); }
    else if (c == 'n') { simulTemp = 22.0; Serial.println("[SIM] 22 C (normal)"); }
    else if (c == 'r') { simulTemp = NAN;  Serial.println("[SIM] Sensor real"); }
    if (c == 'a' || c == 'b' || c == 'n' || c == 'r') tDHT = 0; // força releitura imediata
  }
}

// ====================== CONTROLE DOS ESTADOS ======================
void mudarEstado(Estado novo) {
  if (novo == estado) return;
  Serial.printf("[ESTADO] %d -> %d\n", estado, novo);
  // Ao voltar ao normal ou entrar em um novo alerta, o buzzer pode tocar novamente
  if (novo == NORMAL || novo == ALERTA) silenciado = false;
  estado = novo;
  telaIdx = 2; tTrocaTela = millis();   // mostra a tela de situacao
}

void atualizarEstado() {
  if (iniciando) return;                       // aguardando 1ª leitura do DHT22
  if (!sensorOk) { mudarEstado(ERRO_SENSOR); return; }

  switch (estado) {
    case ERRO_SENSOR:
      mudarEstado(foraDaFaixa(tempInt) ? ALERTA : NORMAL); break;
    case NORMAL:
      if (foraDaFaixa(tempInt)) mudarEstado(ALERTA); break;
    case ALERTA:
      if (dentroComFolga(tempInt)) mudarEstado(NORMAL); break;
    case RESFRIANDO:
      // Encerra o resfriamento assim que a temperatura voltar para 18 a 27 graus.
      // Ao mudar para NORMAL, o amarelo apaga e o verde acende automaticamente.
      if (tempInt >= TEMP_MIN && tempInt <= TEMP_MAX) {
        silenciado = false;
        mudarEstado(NORMAL);
        Serial.println("[SISTEMA] Temperatura voltou ao padrao. Resfriamento encerrado.");
      } else if (tempInt < TEMP_MIN) {
        // Se a temperatura ficar abaixo de 18 graus, gera alerta de temperatura baixa.
        mudarEstado(ALERTA);
      }
      break;
  }
}

// ====================== CONTROLE DAS SAIDAS ======================

// Liga ou desliga os LEDs respeitando a polaridade configurada.
void escreverLED(int pino, bool aceso) {
  bool nivelLigado = LED_ACENDE_COM_HIGH ? HIGH : LOW;
  bool nivelDesligado = LED_ACENDE_COM_HIGH ? LOW : HIGH;
  digitalWrite(pino, aceso ? nivelLigado : nivelDesligado);
}

// Liga ou desliga o buzzer.
// Para buzzer passivo, gera um tom. Para buzzer ativo, apenas liga/desliga.
void controlarBuzzer(bool ligado) {
  if (BUZZER_PASSIVO) {
    if (ligado) {
      tone(PIN_BUZZER, BUZZER_FREQUENCIA);
    } else {
      noTone(PIN_BUZZER);
    }
  } else {
    bool nivelLigado = BUZZER_ATIVO_HIGH ? HIGH : LOW;
    bool nivelDesligado = BUZZER_ATIVO_HIGH ? LOW : HIGH;
    digitalWrite(PIN_BUZZER, ligado ? nivelLigado : nivelDesligado);
  }
}

void atualizarSaidas() {
  bool ledVerde = false;
  bool ledVermelho = false;
  bool ledAmarelo = false;
  bool buzzerLigado = false;

  // Pisca os LEDs sem usar delay(), para nao travar os sensores.
  bool piscaVermelho = ((millis() / PERIODO_LED_R) % 2) == 0;
  bool piscaAmarelo = ((millis() / PERIODO_LED_A) % 2) == 0;

  switch (estado) {
    case NORMAL:
      // Verde fica aceso continuamente enquanto o sensor estiver funcionando.
      ledVerde = sensorOk && !iniciando;
      break;

    case ALERTA:
      // Alerta: vermelho pisca e buzzer toca enquanto nao for silenciado.
      ledVerde = false;
      ledAmarelo = false;
      ledVermelho = piscaVermelho;
      buzzerLigado = !silenciado && (millis() % 1000 < 700);
      break;

    case RESFRIANDO:
      // Resfriamento: somente o amarelo pisca.
      // O vermelho e o buzzer ficam desligados.
      ledAmarelo = piscaAmarelo;
      break;

    case ERRO_SENSOR:
      // Falha no sensor: vermelho pisca para indicar problema.
      ledVermelho = piscaVermelho;
      break;
  }

  escreverLED(PIN_LED_V, ledVerde);
  escreverLED(PIN_LED_R, ledVermelho);
  escreverLED(PIN_LED_A, ledAmarelo);
  controlarBuzzer(buzzerLigado);
}

// ====================== DISPLAY LCD ======================
// Escreve uma linha do LCD somente quando o texto muda
void escreverLinha(uint8_t linha, const char* txt) {
  char buf[21];
  snprintf(buf, sizeof(buf), "%-20.20s", txt);
  if (strcmp(buf, cacheLinha[linha]) != 0) {
    lcd.setCursor(0, linha);
    lcd.print(buf);
    strcpy(cacheLinha[linha], buf);
  }
}

void telaInterna() {
  char b[32];
  escreverLinha(0, "= SERVERGUARD IoT =");
  if (iniciando) {
    escreverLinha(1, "Lendo sensor...");
    escreverLinha(2, "");
    escreverLinha(3, "");
  } else if (sensorOk) {
    snprintf(b, sizeof(b), "Temp. interna: %.1f%cC", tempInt, (char)223); escreverLinha(1, b);
    if (isnan(umidInt)) snprintf(b, sizeof(b), "Umid. interna: --");
    else                snprintf(b, sizeof(b), "Umid. interna: %.0f %%", umidInt);
    escreverLinha(2, b);
    snprintf(b, sizeof(b), "Estado: %s", textoEstadoTemp());        escreverLinha(3, b);
  } else {
    escreverLinha(1, "Temp. interna: --");
    escreverLinha(2, "Umid. interna: --");
    escreverLinha(3, "Falha no sensor DHT22");
  }
}

void telaExterna() {
  char b[32];
  escreverLinha(0, "== AMBIENTE ==");
  if (extValido) snprintf(b, sizeof(b), "Temp. externa: %.1f%cC", (float)tempExt, (char)223);
  else           snprintf(b, sizeof(b), "Temp. externa: --");
  escreverLinha(1, b);
  snprintf(b, sizeof(b), "Luz: %s", ldrEstado);  escreverLinha(2, b);
  snprintf(b, sizeof(b), "WiFi:%s API:%s",
           WiFi.status() == WL_CONNECTED ? "OK" : "OFF", apiOk ? "OK" : "OFF");
  escreverLinha(3, b);
}

void telaSituacao() {
  char b[32];
  escreverLinha(0, "== SITUACAO ==");
  switch (estado) {
    case NORMAL:
      escreverLinha(1, "NORMAL");
      escreverLinha(2, "Sala no padrao");
      snprintf(b, sizeof(b), "Ideal: %.0f a %.0f C", TEMP_MIN, TEMP_MAX); escreverLinha(3, b);
      break;
    case ALERTA:
      escreverLinha(1, "ALERTA!");
      if (tempInt > TEMP_MAX) escreverLinha(2, "Temperatura ACIMA");
      else                    escreverLinha(2, "Temperatura ABAIXO");
      escreverLinha(3, silenciado ? "Alarme desligado" : "Botao: silenciar");
      break;
    case RESFRIANDO:
      escreverLinha(1, "RESFRIANDO AMBIENTE");
      snprintf(b, sizeof(b), "Aguardando <= %.0f%cC", TEMP_MAX, (char)223); escreverLinha(2, b);
      escreverLinha(3, "Alarme desligado");
      break;
    case ERRO_SENSOR:
      escreverLinha(1, "ERRO NO DHT22");
      escreverLinha(2, "Verifique a ligacao");
      escreverLinha(3, "no GPIO 4");
      break;
  }
}

void atualizarLCD() {
  // Quando existe alerta, a tela de situacao aparece mais vezes
  static const uint8_t seqNormal[] = {0, 1, 2};
  static const uint8_t seqAlerta[] = {2, 0, 2, 1};
  static uint8_t pos = 0;

  if (millis() - tTrocaTela >= INTERVALO_TROCA_TELA) {
    tTrocaTela = millis();
    pos++;
    if (estado == NORMAL) telaIdx = seqNormal[pos % 3];
    else                  telaIdx = seqAlerta[pos % 4];
  }
  if (millis() - tLCD < INTERVALO_LCD) return;
  tLCD = millis();

  switch (telaIdx) {
    case 0:  telaInterna();  break;
    case 1:  telaExterna();  break;
    default: telaSituacao(); break;
  }
}

// ====================== WI-FI E API OPEN-METEO ======================
bool buscarTemperaturaExterna() {
  WiFiClientSecure client;
  client.setInsecure();  // Simplificacao para demonstracao: nao valida o certificado HTTPS
  HTTPClient http;

  String url = "https://api.open-meteo.com/v1/forecast?latitude=" + String(LATITUDE, 4) +
               "&longitude=" + String(LONGITUDE, 4) + "&current=temperature_2m";
  if (!http.begin(client, url)) return false;
  http.setTimeout(5000);

  int codigo = http.GET();
  if (codigo != 200) { Serial.printf("[API] HTTP %d\n", codigo); http.end(); return false; }

  String payload = http.getString();
  http.end();

  JsonDocument doc;
  if (deserializeJson(doc, payload)) { Serial.println("[API] JSON invalido"); return false; }
  if (doc["current"]["temperature_2m"].isNull()) return false;

  tempExt = doc["current"]["temperature_2m"].as<float>();
  extValido = true;
  extUltima = millis();
  Serial.printf("[API] Temp externa: %.1f C\n", (float)tempExt);
  return true;
}

void tarefaClimaExterno(void* param) {
  unsigned long proximaBusca = 0, ultimaTentativaWifi = 0;
  for (;;) {
    if (WiFi.status() != WL_CONNECTED) {
      apiOk = false;
      if (millis() - ultimaTentativaWifi > INTERVALO_WIFI_RETRY) {
        ultimaTentativaWifi = millis();
        Serial.println("[WIFI] Reconectando...");
      }
    } else if (millis() >= proximaBusca) {
      apiOk = buscarTemperaturaExterna();
      proximaBusca = millis() + (apiOk ? INTERVALO_API : INTERVALO_API_ERRO);
    }
    // Se o dado externo ficar muito antigo, ele deixa de ser exibido
    if (extValido && millis() - extUltima > VALIDADE_API) extValido = false;
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

// ====================== INICIALIZACAO E REPETICAO ======================
void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED_V, OUTPUT); pinMode(PIN_LED_R, OUTPUT); pinMode(PIN_LED_A, OUTPUT);
  pinMode(PIN_LDR_D0, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  escreverLED(PIN_LED_V, false);
  escreverLED(PIN_LED_R, false);
  escreverLED(PIN_LED_A, false);
  controlarBuzzer(false);
  pinMode(PIN_BOTAO, INPUT_PULLUP);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_LDR, ADC_11db);

  Wire.begin(PIN_SDA, PIN_SCL);
  if (lcd.begin(20, 4)) { Serial.println("Display LCD nao encontrado!"); }
  lcd.backlight();
  for (int i = 0; i < 4; i++) cacheLinha[i][0] = '\0';
  escreverLinha(0, "SERVERGUARD IoT");
  escreverLinha(1, "Iniciando...");
  dht.begin();

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  iniciarConexao();

  // Tarefa de rede em outro núcleo: nunca trava sensores/LCD
  xTaskCreatePinnedToCore(tarefaClimaExterno, "clima", 8192, NULL, 1, NULL, 0);

  delay(2000);  // única espera, só na abertura
  tDHT = 0;
}


void loop() {
    conectividade.update();

    lerSerial();
    lerBotao();
    lerDHT();
    lerLDR();

    atualizarEstado();
    atualizarSaidas();
    atualizarLCD();

    // Envio periodico para AWS IoT Core
    static uint32_t ultimoEnvio = 0;

    if (millis() - ultimoEnvio >= INTERVALO_ENVIO_MS) {
        ultimoEnvio = millis();
        enviarTelemetria();
    }

    // Log para depuracao
    if (millis() - tSerial > 2000) {
        tSerial = millis();

        Serial.printf(
            "Temp=%.1f Umid=%.0f LDR=%d Estado=%d\n",
            tempInt,
            umidInt,
            ldrValor,
            estado
        );
    }
}
