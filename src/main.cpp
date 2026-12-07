/*
 * MONITOR DE AMBIENTE - ESP32-S3
 *
 * - Temperatura e umidade via API Open-Meteo (Wi-Fi)
 * - Sensor de luz (LDR) para detectar ambiente escuro
 * - LCD 16x2 I2C
 * - LED verde, LED vermelho, buzzer e botão
 *
 * BIBLIOTECAS NECESSÁRIAS:
 * - LiquidCrystal I2C
 * - ArduinoJson
 * - WiFi e HTTPClient (já inclusas no core do ESP32)
 */

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ======================= CONFIGURAÇÕES =======================

// Dados da rede Wi-Fi
const char* NOME_WIFI = "SENAI EDUCACIONAL";
const char* SENHA_WIFI = "info@134";

// Coordenadas da localidade
const float LATITUDE  = -23.6229;
const float LONGITUDE = -46.5548;

// Faixa ideal de temperatura
const float TEMPERATURA_MIN = 18.0;
const float TEMPERATURA_MAX = 27.0;

// Definição dos pinos
const int PINO_SDA     = 8;
const int PINO_SCL     = 9;
const int PINO_LED_VERMELHO = 4;
const int PINO_LED_VERDE    = 5;
const int PINO_BUZZER       = 6;
const int PINO_BOTAO        = 7;
const int PINO_LDR          = 1;

// Configuração do sensor LDR
// Valores de leitura entre 0 e 4095
// Abaixo do limite = ambiente escuro

const int LIMITE_ESCURO = 1000;

// Altere para true caso a leitura aumente no escuro
const bool LDR_INVERTIDO = false;

// Intervalo de atualização da API: 2 minutos
const unsigned long INTERVALO_API = 2UL * 60UL * 1000UL;

// Configuração do LCD I2C
LiquidCrystal_I2C lcd(0x27, 16, 2);

// =============================================================

// Variáveis de temperatura e umidade
float temperatura = NAN;
float umidade = NAN;

bool dadosValidos = false;

// Controle do alerta
bool alertaSilenciado = false;
bool estadoAnteriorAlerta = false;

// Controle de tempo
unsigned long ultimaConsultaAPI = 0;
unsigned long ultimaAtualizacaoLCD = 0;
unsigned long ultimoBipe = 0;

bool buzzerLigado = false;

// Controle do botão (debounce)
bool ultimaLeituraBotao = HIGH;
bool estadoBotao = HIGH;

unsigned long ultimoDebounce = 0;

// ---------------------------------------------------------------
// CONEXÃO COM A REDE WI-FI
// ---------------------------------------------------------------

void conectarWiFi() {

  lcd.clear();
  lcd.print("Conectando WiFi");

  WiFi.mode(WIFI_STA);
  WiFi.begin(NOME_WIFI, SENHA_WIFI);

  unsigned long inicio = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - inicio < 15000) {

    Serial.printf("Status WiFi: %d\n", WiFi.status());
    delay(300);
    Serial.print(".");
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {

    Serial.print("WiFi conectado! IP: ");
    Serial.println(WiFi.localIP());
    Serial.print("Gateway/RSSI: ");
    Serial.print(WiFi.gatewayIP());
    Serial.printf(" / %d dBm\n", WiFi.RSSI());

  } else {

    Serial.printf("Falha na conexao WiFi. Status final: %d\n",
                  WiFi.status());
  }
}

// ---------------------------------------------------------------
// BUSCAR TEMPERATURA E UMIDADE NA API
// ---------------------------------------------------------------

bool buscarClima() {

  if (WiFi.status() != WL_CONNECTED) {

    conectarWiFi();

    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("API cancelada: WiFi desconectado");
      return false;
    }
  }

  IPAddress enderecoIP;
  if (!WiFi.hostByName("api.open-meteo.com", enderecoIP)) {
    Serial.println("Falha DNS: api.open-meteo.com nao resolvido");
    return false;
  }

  Serial.print("DNS: api.open-meteo.com = ");
  Serial.println(enderecoIP);

  String endereco = "https://api.open-meteo.com/v1/forecast?latitude=" +
                    String(LATITUDE, 4) +
                    "&longitude=" +
                    String(LONGITUDE, 4) +
                    "&current=temperature_2m,relative_humidity_2m&timezone=auto";

  Serial.print("Consultando API: ");
  Serial.println(endereco);

  WiFiClientSecure cliente;
  cliente.setInsecure();

  HTTPClient http;
  http.setTimeout(15000);
  http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
  http.setReuse(false);

  if (!http.begin(cliente, endereco)) {
    Serial.println("Falha ao iniciar a requisicao HTTPS");
    return false;
  }

  http.addHeader("Accept", "application/json");
  http.addHeader("Connection", "close");

  int codigoHTTP = http.GET();

  if (codigoHTTP != HTTP_CODE_OK) {

    Serial.printf("Erro HTTP: %d (free heap: %u)\n",
                  codigoHTTP,
                  (unsigned)ESP.getFreeHeap());

    http.end();
    return false;
  }

  String resposta = http.getString();
  http.end();

  if (resposta.length() == 0) {
    Serial.println("Resposta da API vazia");
    return false;
  }

  JsonDocument documento;
  DeserializationError erro = deserializeJson(documento, resposta);

  if (erro) {

    Serial.print("Erro no JSON: ");
    Serial.println(erro.c_str());
    Serial.print("Inicio da resposta: ");
    Serial.println(resposta.substring(0, 200));

    return false;
  }

  JsonVariant valorTemperatura =
      documento["current"]["temperature_2m"];

  JsonVariant valorUmidade =
      documento["current"]["relative_humidity_2m"];

  if (valorTemperatura.is<float>() || valorTemperatura.is<int>() ||
      valorTemperatura.is<double>()) {
    temperatura = valorTemperatura.as<float>();
  } else {
    temperatura = NAN;
  }

  if (valorUmidade.is<float>() || valorUmidade.is<int>() ||
      valorUmidade.is<double>()) {
    umidade = valorUmidade.as<float>();
  } else {
    umidade = NAN;
  }

  if (!isnan(temperatura) && !isnan(umidade)) {

    Serial.printf(
        "Temperatura: %.1f C | Umidade: %.0f %%\n",
        temperatura,
        umidade
    );

    return true;
  }

  Serial.println("JSON recebido sem temperature_2m ou relative_humidity_2m");
  Serial.println(resposta.substring(0, 300));
  return false;
}

// ---------------------------------------------------------------
// VERIFICAR SE O AMBIENTE ESTÁ ESCURO
// ---------------------------------------------------------------

bool verificarEscuridao() {

  int valorLDR = analogRead(PINO_LDR);

  bool escuro = LDR_INVERTIDO
                ? (valorLDR > LIMITE_ESCURO)
                : (valorLDR < LIMITE_ESCURO);

  return escuro;
}

// ---------------------------------------------------------------
// LEITURA DO BOTÃO
// ---------------------------------------------------------------

void lerBotao() {

  bool leitura = digitalRead(PINO_BOTAO);

  if (leitura != ultimaLeituraBotao) {
    ultimoDebounce = millis();
  }

  if (millis() - ultimoDebounce > 40 &&
      leitura != estadoBotao) {

    estadoBotao = leitura;

    if (estadoBotao == LOW) {

      // Silencia o alerta quando o botão é pressionado
      alertaSilenciado = true;

      Serial.println("Alerta silenciado pelo botao");
    }
  }

  ultimaLeituraBotao = leitura;
}

// ---------------------------------------------------------------
// ATUALIZAÇÃO DAS INFORMAÇÕES NO LCD
// ---------------------------------------------------------------

void atualizarLCD(
    bool alertaTemperatura,
    bool escuro,
    bool alertaAtivo
) {

  lcd.setCursor(0, 0);

  if (dadosValidos) {

    char linha[17];

    snprintf(
        linha,
        sizeof(linha),
        "T:%.1fC U:%.0f%%   ",
        temperatura,
        umidade
    );

    lcd.print(linha);

  } else {

    lcd.print("Sem dados API   ");
  }

  lcd.setCursor(0, 1);

  if (!alertaAtivo) {

    lcd.print("Ambiente normal ");

  } else if (alertaSilenciado) {

    lcd.print("Alerta silenc.  ");

  } else if (alertaTemperatura && escuro) {

    lcd.print("TEMP + ESCURO!  ");

  } else if (alertaTemperatura) {

    lcd.print("TEMP FORA PADRAO");

  } else {

    lcd.print("AMBIENTE ESCURO ");
  }
}

// ---------------------------------------------------------------
// CONFIGURAÇÃO INICIAL DO SISTEMA
// ---------------------------------------------------------------

void setup() {

  Serial.begin(115200);

  // Configuração dos pinos
  pinMode(PINO_LED_VERMELHO, OUTPUT);
  pinMode(PINO_LED_VERDE, OUTPUT);
  pinMode(PINO_BUZZER, OUTPUT);

  pinMode(PINO_BOTAO, INPUT_PULLUP);

  analogReadResolution(12);

  // Inicialização do LCD
  Wire.begin(PINO_SDA, PINO_SCL);

  lcd.init();
  lcd.backlight();

  lcd.print("Iniciando...");

  // Conexão Wi-Fi e consulta inicial da API
  conectarWiFi();

  dadosValidos = buscarClima();

  ultimaConsultaAPI = millis();
}

// ---------------------------------------------------------------
// PROGRAMA PRINCIPAL
// ---------------------------------------------------------------

void loop() {

  unsigned long agora = millis();

  // Atualização periódica dos dados da API
  if (agora - ultimaConsultaAPI >= INTERVALO_API) {

    ultimaConsultaAPI = agora;

    dadosValidos = buscarClima();
  }

  // Leitura do botão
  lerBotao();

  // Verificação das condições de alerta
  bool alertaTemperatura =
      dadosValidos &&
      (temperatura < TEMPERATURA_MIN ||
       temperatura > TEMPERATURA_MAX);

  bool ambienteEscuro = verificarEscuridao();

  bool alertaAtivo =
      alertaTemperatura || ambienteEscuro;

  // Se o alerta desaparecer, libera o silenciamento
  if (!alertaAtivo) {

    alertaSilenciado = false;
  }

  // Um novo alerta libera o buzzer novamente
  if (alertaAtivo && !estadoAnteriorAlerta) {

    alertaSilenciado = false;
  }

  estadoAnteriorAlerta = alertaAtivo;

  // -------------------------------------------------------------
  // CONTROLE DOS LEDS E DO BUZZER
  // -------------------------------------------------------------

  if (!alertaAtivo) {

    // Ambiente normal: LED verde ligado
    digitalWrite(PINO_LED_VERDE, HIGH);
    digitalWrite(PINO_LED_VERMELHO, LOW);
    digitalWrite(PINO_BUZZER, LOW);

    buzzerLigado = false;

  } else if (alertaSilenciado) {

    // Alerta ativo, mas silenciado pelo botão
    digitalWrite(PINO_LED_VERDE, LOW);
    digitalWrite(PINO_LED_VERMELHO, LOW);
    digitalWrite(PINO_BUZZER, LOW);

    buzzerLigado = false;

  } else {

    // Alerta ativo: LED vermelho e buzzer intermitente
    digitalWrite(PINO_LED_VERDE, LOW);
    digitalWrite(PINO_LED_VERMELHO, HIGH);

    if (agora - ultimoBipe >= 300) {

      ultimoBipe = agora;

      buzzerLigado = !buzzerLigado;

      digitalWrite(PINO_BUZZER, buzzerLigado);
    }
  }

  // -------------------------------------------------------------
  // ATUALIZAÇÃO DO LCD A CADA 500 MILISSEGUNDOS
  // -------------------------------------------------------------

  if (agora - ultimaAtualizacaoLCD >= 500) {

    ultimaAtualizacaoLCD = agora;

    atualizarLCD(
        alertaTemperatura,
        ambienteEscuro,
        alertaAtivo
    );
  }
}
