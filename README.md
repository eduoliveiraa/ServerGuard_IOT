# ServerGuard IoT 🌡️💡

### Sistema inteligente de monitoramento de ambiente para salas de servidores utilizando ESP32-S3 e Internet das Coisas (IoT).

## 📌 Sobre o projeto

O **ServerGuard IoT** é um projeto desenvolvido com o objetivo de monitorar as condições ambientais de uma sala de servidores, utilizando sensores e componentes eletrônicos conectados a uma placa ESP32-S3.

O sistema realiza a leitura da temperatura, umidade e luminosidade do ambiente, apresenta as informações em um display LCD e utiliza uma API externa para consultar a temperatura do ambiente externo.

Além disso, possui um sistema de alerta visual e sonoro para identificar quando a temperatura interna está fora dos limites estabelecidos.

O projeto foi desenvolvido inicialmente para funcionamento local, utilizando o ESP32-S3, com possibilidade de integração futura com serviços AWS IoT Core, MQTT e DynamoDB.

## 🎯 Funcionalidades

- Monitoramento de temperatura e umidade através do sensor DHT22.
- Identificação da luminosidade utilizando o módulo LDR.
- Consulta da temperatura externa através da API Open-Meteo.
- Exibição das informações em um display LCD 20x4.
- LED verde indicando funcionamento normal.
- LED vermelho piscando quando a temperatura está fora do padrão.
- LED amarelo piscando durante a simulação de resfriamento.
- Buzzer para emissão de alertas sonoros.
- Botão para silenciar o alerta e iniciar a simulação de resfriamento.
- Retorno automático ao estado normal quando a temperatura volta à faixa adequada.

## 🧰 Componentes utilizados

| Componente | Quantidade |
|---|---:|
| ESP32-S3 | 1 |
| Sensor de temperatura e umidade DHT22 | 1 |
| Módulo LDR | 1 |
| Display LCD 20x4 I2C | 1 |
| Módulo Buzzer ativo | 1 |
| Botão de pressão | 1 |
| LED vermelho | 1 |
| LED amarelo | 1 |
| LED verde | 1 |
| Resistores de 220 Ω | 3 |
| Protoboard | 1 |
| Jumpers | Conforme necessário |
| Cabo USB | 1 |

## 🔌 Montagem e conexões

A montagem utiliza uma protoboard para conectar os componentes ao ESP32-S3.

### Mapeamento dos pinos

| Componente | Pino ESP32-S3 |
|---|---|
| DHT22 – DATA | GPIO 4 |
| LDR – AO | GPIO 5 |
| LDR – DO | GPIO 15 |
| Buzzer – I/O | GPIO 18 |
| Botão de pressão | GPIO 16 |
| LED vermelho | GPIO 11 |
| LED amarelo | GPIO 12 |
| LED verde | GPIO 13 |
| LCD – SDA | GPIO 8 |
| LCD – SCL | GPIO 9 |

### Como realizar as conexões

**1. Sensor DHT22**
- VCC conectado ao 3V3.
- DATA conectado ao GPIO 4.
- GND conectado ao GND.

**2. Módulo LDR**
- VCC conectado ao 3V3.
- GND conectado ao GND.
- AO conectado ao GPIO 5.
- DO conectado ao GPIO 15.

**3. Módulo Buzzer**
- VCC conectado à alimentação compatível do módulo.
- I/O conectado ao GPIO 18.
- GND conectado ao GND.

**4. Botão de pressão**
- Um terminal conectado ao GPIO 16.
- Outro terminal conectado ao GND.
- O código utiliza `INPUT_PULLUP` para realizar a leitura do botão.

**5. LEDs**
- LED vermelho conectado ao GPIO 11.
- LED amarelo conectado ao GPIO 12.
- LED verde conectado ao GPIO 13.
- Utilizar um resistor de 220 Ω em série com cada LED.

**6. Display LCD 20x4**
- SDA conectado ao GPIO 8.
- SCL conectado ao GPIO 9.
- VCC e GND conectados à alimentação adequada do módulo.

**Atenção:** todos os componentes devem compartilhar o GND. Confira a tensão de alimentação dos módulos e não aplique 5 V diretamente aos GPIOs do ESP32-S3. Caso o LCD seja alimentado em 5 V, verifique se as linhas I2C possuem proteção de nível lógico compatível com 3,3 V.

## 💻 Tecnologias e ferramentas

- Linguagem C++.
- Arduino Framework.
- PlatformIO.
- ESP32-S3.
- API Open-Meteo.
- Comunicação Wi-Fi.
- Protocolo HTTPS.
- Display LCD com comunicação I2C.

## 📚 Bibliotecas utilizadas

As bibliotecas utilizadas no projeto são:

| Biblioteca | Função |
|---|---|
| DHT sensor library | Comunicação com o DHT22 |
| Adafruit Unified Sensor | Dependência do sensor DHT |
| hd44780 | Controle do display LCD |
| ArduinoJson | Leitura e interpretação dos dados da API |
| WiFi | Conexão com a rede Wi-Fi |
| HTTPClient | Requisições HTTP/HTTPS |
| WiFiClientSecure | Comunicação HTTPS |
| Wire | Comunicação I2C |

### Instalação pelo PlatformIO

No arquivo `platformio.ini`, adicione as dependências:

```ini
lib_deps =
    adafruit/DHT sensor library
    adafruit/Adafruit Unified Sensor
    duinoWitchery/hd44780
    bblanchon/ArduinoJson
```

As bibliotecas nativas do ESP32, como WiFi, HTTPClient e Wire, já fazem parte do ambiente de desenvolvimento utilizado.

## ⚙️ Como configurar e executar o projeto

### 1. Preparar o ambiente

Instale o Visual Studio Code e a extensão PlatformIO IDE.

Crie ou abra o projeto configurado para a placa ESP32-S3 utilizando o Arduino Framework.

### 2. Configurar a placa

No arquivo `platformio.ini`, configure a placa utilizada:

```ini
[env:esp32-s3-devkitc-1]
platform = espressif32
board = esp32-s3-devkitc-1
framework = arduino
monitor_speed = 115200

lib_deps =
    adafruit/DHT sensor library
    adafruit/Adafruit Unified Sensor
    duinoWitchery/hd44780
    bblanchon/ArduinoJson
```

Caso sua placa seja de outro modelo, ajuste a identificação em `board`.

### 3. Configurar a rede Wi-Fi

No arquivo `main.cpp`, localize as configurações:

```cpp
const char* WIFI_SSID  = "NOME_DA_REDE";
const char* WIFI_SENHA = "SENHA_DA_REDE";
```

Substitua pelos dados da rede Wi-Fi que será utilizada.

**Importante:** não publique senhas ou credenciais reais no GitHub. Utilize um arquivo de configuração separado ou variáveis locais para manter essas informações privadas.

### 4. Configurar a localização da API

O projeto utiliza a API Open-Meteo para consultar a temperatura externa.

As coordenadas podem ser configuradas no código:

```cpp
const float LATITUDE  = -23.6229;
const float LONGITUDE = -46.5548;
```

Altere os valores conforme a localização desejada.

Documentação da API: https://open-meteo.com/

### 5. Compilar e enviar o código

Com o ESP32-S3 conectado ao computador:

1. Abra o projeto no Visual Studio Code.
2. Aguarde a instalação das bibliotecas.
3. Clique em **Build** para compilar o código.
4. Clique em **Upload** para enviar o programa ao ESP32-S3.
5. Abra o **Monitor Serial** com velocidade de 115200 baud.

Após a inicialização, o sistema começará a realizar as leituras dos sensores e atualizar as informações no display LCD.

## 🚦 Funcionamento do sistema

A temperatura de referência foi configurada entre **18 °C e 27 °C**.

| Estado | Funcionamento |
|---|---|
| Normal | LED verde aceso e buzzer desligado |
| Alerta | LED vermelho piscando e buzzer acionado |
| Resfriando | LED amarelo piscando e buzzer silenciado |
| Retorno ao normal | LED amarelo desligado e LED verde aceso automaticamente |

Quando a temperatura ultrapassa 27 °C, ou fica abaixo de 18 °C, o sistema identifica uma condição fora do padrão.

Quando ocorre um alerta de temperatura alta, o botão pode ser pressionado para silenciar o buzzer e iniciar a simulação de resfriamento.

Quando a temperatura retorna à faixa adequada, o sistema encerra automaticamente a simulação e volta ao estado normal.

## 🧪 Testes pelo Monitor Serial

O projeto possui comandos para simular diferentes temperaturas sem precisar alterar fisicamente a temperatura do ambiente.

Abra o Monitor Serial em 115200 baud e envie os seguintes comandos:

| Comando | Temperatura simulada | Resultado esperado |
|---|---:|---|
| `n` | 22 °C | Estado normal |
| `a` | 30 °C | Alerta de temperatura alta |
| `b` | 15 °C | Alerta de temperatura baixa |
| `r` | Sensor real | Retorna à leitura do DHT22 |

Esses comandos facilitam os testes dos LEDs, do buzzer, do botão e da lógica de funcionamento.

## 🌐 API Open-Meteo

O projeto utiliza a API Open-Meteo para obter informações atualizadas da temperatura externa.

A consulta é realizada pela conexão Wi-Fi do ESP32-S3, e os dados são apresentados no display LCD.

A temperatura externa é utilizada apenas para monitoramento e comparação ambiental. Os alertas de segurança são definidos pela temperatura interna captada pelo DHT22.

## 📁 Estrutura sugerida do repositório

```text
ServerGuard-IoT/
│
├── src/
│   └── main.cpp
│
├── include/
│
├── lib/
│
├── platformio.ini
│
├── README.md
│
└── docs/
    ├── imagens/
    └── diagramas/
```

## 🚀 Próximas melhorias

Como evolução do projeto, estão previstas:

- Integração com AWS IoT Core.
- Comunicação entre dispositivos utilizando MQTT.
- Armazenamento dos dados no Amazon DynamoDB.
- Monitoramento remoto das condições ambientais.
- Desenvolvimento de um painel para visualização dos dados.
- Implementação de notificações para situações de alerta.

## 👨‍💻 Desenvolvimento

Projeto desenvolvido como atividade prática de aprendizagem no SENAI, envolvendo conhecimentos de eletrônica, programação embarcada, sensores, comunicação Wi-Fi e Internet das Coisas (IoT).

**Projeto: ServerGuard IoT**

*Monitoramento inteligente para ambientes de servidores.*
