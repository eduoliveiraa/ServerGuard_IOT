# ServerGuard_IOT
📌 1. Sobre o Projeto

O ServerGuard IoT é um projeto de Internet das Coisas (IoT) desenvolvido com a placa ESP32-S3, com o objetivo de realizar o monitoramento inteligente de salas de servidores.

O sistema utiliza sensores para monitorar continuamente as condições ambientais do ambiente, coletando informações de temperatura, umidade e luminosidade.

Os dados coletados são processados pelo ESP32-S3 e apresentados localmente em um display LCD I2C. Além disso, o dispositivo realiza a comunicação com a plataforma AWS IoT Core por meio do protocolo MQTT com conexão segura TLS, permitindo o envio de informações em tempo real e seu armazenamento no Amazon DynamoDB.

O projeto também utiliza a API Open-Meteo para obter informações meteorológicas externas, possibilitando comparar as condições internas da sala de servidores com as condições do ambiente externo.

O objetivo principal é identificar possíveis condições ambientais inadequadas, permitindo o acompanhamento das condições da sala e auxiliando na prevenção de problemas relacionados ao superaquecimento e à umidade.

## Autores do projeto :
 - Renato
 - Jeferson
 - Guilherme Hideki
 - Eduardo Do Carmo

##
