#include <OneWire.h>
#include <DallasTemperature.h>
#include <EmonLib.h>
#include "Vibration.h"
 
// Definições dos pinos
const int pino_rele_ativar = 2;        // Pino do relé para ativar
const int pino_rele_desativar = 3;     // Pino do relé para desativar
const int PINO_ONEWIRE = 12;           // Pino do sensor de temperatura
const int sensorVibracaoPin = A0;      // Pino do sensor de vibração
const int pinSCT = A1;                 // Pino analógico conectado ao SCT-013
#define PINO_SENSOR A2   // Pino analógico conectado ao sensor de tensão AC
#define NUM_AMOSTRAS 10  // Número de amostras para suavizar a leitura
 
// Constantes de calibração
const float VREF = 5.0;            // Tensão de referência do Arduino (5V)
const float MAX_VOLTAGE = 127.0;   // Tensão nominal em volts (ajustado para 127V)
const float CALIBRACAO = 1.0;      // Fator de calibração (ajustar se necessário)
const float AJUSTE_TENSAO = 37.3;  // Fator de ajuste para calibrar a tensão (adicione o * aqui para ajustar)
const float AJUSTE_CORRENTE = 14.0;  // Fator de ajuste para calibrar a corrente
 
// Inicialização do sensor de temperatura
OneWire oneWire(PINO_ONEWIRE);
DallasTemperature sensor(&oneWire);
DeviceAddress endereco_temp;
 
// Inicialização do monitor de energia
EnergyMonitor SCT013;
int tensao = 127; // Tensão nominal em volts
float potencia;    // Variável de potência
 
// Inicialização do sensor de vibração
VibrationSensor VBS(A0);  // Configura o sensor de vibração no pino A0
 
// Declaração das funções
float lerTemperatura();
float lerVibracao();
void lerEnergia();
float lerTensao();
float lerCorrente();
void verificarSensorConectado();
float filtroExponencial(float leituraAtual, float leituraAnterior, float fatorDeSuavizacao);
 
unsigned long tempo = millis();
unsigned long tempoReleAtivado = 0;
bool releAtivado = false;
 
unsigned long tempoRele2Ativado = 0;
bool rele2Ativado = false;
 
void setup() {
  pinMode(pino_rele_ativar, OUTPUT);     // Configura pino do relé de ativação
  pinMode(pino_rele_desativar, OUTPUT);  // Configura pino do relé de desativação
  Serial.begin(115200);
  sensor.begin();
 
  // Verificar endereço do sensor de temperatura
  if (sensor.getAddress(endereco_temp, 0)) {
    Serial.print("Endereço do sensor: ");
    for (int i = 0; i < 8; i++) {
      Serial.print(endereco_temp[i], HEX);
      if (i < 7) Serial.print(":");
    }
    Serial.println();
  } else {
    Serial.println("Nenhum sensor encontrado.");
  }
 
  // Inicialização do monitor de energia
  SCT013.current(pinSCT, 6.0606);  // Configuração do SCT013 para medição de corrente
}
 
void loop() {
  if ((millis() - tempo) < 2000) {
    // Ler sensores
    float temperatura = lerTemperatura();
    float mediaVibracao = lerVibracao();  // Função agora retorna a média (avg) da vibração
    lerEnergia();
    float tensaoValue = lerTensao();  // Ler a tensão AC
    float correnteValue = lerCorrente();  // Ler corrente AC
 
    // Se a corrente for menor que 1A, define como 0
    if (correnteValue < 1.0) {
      correnteValue = 0.0;
    }
 
    // Calcular a potência
    potencia = tensaoValue * correnteValue; // Potência em Watts
 
    // Enviar dados via Serial com quebras de linha para tópicos separados
    Serial.println("### Dados do Sistema ###");
    Serial.print("temperatura: ");
    Serial.print(temperatura);
    Serial.println(" °C");
    Serial.print("vibracao: ");
    Serial.print(mediaVibracao);  // Exibe o valor médio da vibração
    Serial.println(" (média das amostras)");
    Serial.print("potencia: ");
    Serial.print(potencia);
    Serial.println(" VA");
    Serial.print("tensao: ");
    Serial.print(tensaoValue);
    Serial.println(" V");
    Serial.print("corrente: ");
    Serial.print(correnteValue, 2); // Exibe a corrente com duas casas decimais
    Serial.println(" A");
    Serial.println();  // Linha em branco para separar os conjuntos de dados
 
    tempo = millis();
  }
}
 
// Funções Implementadas
 
float lerTemperatura() {
  sensor.requestTemperatures();
  if (!sensor.getAddress(endereco_temp, 0)) {
    Serial.println("Erro ao obter endereço do sensor de temperatura.");
    return -1; // Indica erro
  }
  return sensor.getTempC(endereco_temp);
}
 
float lerVibracao() {
  return analogRead(sensorVibracaoPin);  // Lê o valor analógico do sensor de vibração
}
 
void lerEnergia() {
  SCT013.calcIrms(1480);  // Calcula a corrente RMS
}
 
float lerTensao() {
  int leitura = analogRead(PINO_SENSOR);  // Lê o valor analógico do sensor de tensão
  float tensao = (leitura * VREF) / 1024.0; // Converte para a tensão
  return tensao * AJUSTE_TENSAO;  // Ajusta a tensão conforme necessário
}
 
float lerCorrente() {
  // Calcula a corrente RMS com o sensor SCT013
  float corrente = SCT013.Irms;  // Retorna a corrente calculada
  return corrente * AJUSTE_CORRENTE;  // Ajusta a corrente conforme necessário
}
 
 
 
ESP32:
#include "BluetoothSerial.h"
 
// Definições dos pinos para os relés
const int pino_rele_ativar = 18;        // Pino do relé para ativar (D18)
const int pino_rele_desativar = 19;     // Pino do relé para desativar (D19)
 
unsigned long tempoReleAtivado = 0;
bool releAtivado = false;
 
unsigned long tempoRele2Ativado = 0;
bool rele2Ativado = false;
 
String device_name = "ESP32-BT-Slave";  // Nome do dispositivo Bluetooth
 
// Verifique se o Bluetooth está disponível
#if !defined(CONFIG_BT_ENABLED) || !defined(CONFIG_BLUEDROID_ENABLED)
#error Bluetooth não está habilitado! Ative no menu de configuração
#endif
 
BluetoothSerial SerialBT;
 
void setup() {
  // Inicializar comunicação serial
  Serial.begin(115200);                  // Para monitor serial
  SerialBT.begin(device_name);           // Nome do dispositivo Bluetooth
  Serial.println("O dispositivo começou, agora você pode parear com o Bluetooth!");
 
  // Configura pinos dos relés como saída
  pinMode(pino_rele_ativar, OUTPUT);     // Pino do relé de ativação
  pinMode(pino_rele_desativar, OUTPUT);  // Pino do relé de desativação
}
 
void loop() {
  // Verificar o tempo para desativar o relé de ativação após 2 segundos
  if (releAtivado && (millis() - tempoReleAtivado >= 2000)) {
    desativarRele();  // Desativa o relé de ativação após 2 segundos
    releAtivado = false;  // Reseta o flag do relé
  }
 
  // Verificar o tempo para desativar o relé de desativação após 2 segundos
  if (rele2Ativado && (millis() - tempoRele2Ativado >= 2000)) {
    desativarReleDesligar();  // Desativa o relé de desativação após 2 segundos
    rele2Ativado = false;  // Reseta o flag do relé 2
  }
 
  // **Leitura e retransmissão de dados Bluetooth para o monitor serial**
  if (SerialBT.available()) {
    char c = SerialBT.read();  // Lê byte do buffer Bluetooth
    Serial.print(c);  // Envia para o monitor serial
    SerialBT.print(c);  // Envia de volta para o dispositivo Bluetooth
 
    // Se o caractere 'a' for recebido, ativa o relé
    if (c == 'l') {
      ativarRele();  // Chama a função para ativar o relé 1
    }
    // Se o caractere 'b' for recebido, ativa o relé 2
    if (c == 'd') {
      ativarRele2();  // Chama a função para ativar o relé 2
    }
  }
 
  // **Leitura e retransmissão de dados do monitor serial para o Bluetooth**
  if (Serial.available()) {
    char c = Serial.read();  // Lê byte do buffer serial
    SerialBT.print(c);  // Envia para o Bluetooth
  }
 
  // Evita o uso de delay, só usa millis para o controle de tempo
  // Isso vai permitir que o loop continue rodando sem bloqueio.
 
}
 
void ativarRele() {
  digitalWrite(pino_rele_ativar, HIGH);  // Ativa o relé de ativação
  Serial.println("Relé 1 ATIVADO");
  tempoReleAtivado = millis();  // Salva o tempo de ativação do relé 1
  releAtivado = true;  // Marca que o relé 1 foi ativado
}
 
void desativarRele() {
  digitalWrite(pino_rele_ativar, LOW);   // Desativa o relé de ativação
  Serial.println("Relé 1 DESATIVADO");
}
 
void ativarRele2() {
  digitalWrite(pino_rele_desativar, HIGH);  // Ativa o relé de desativação
  Serial.println("Relé 2 ATIVADO");
  tempoRele2Ativado = millis();  // Salva o tempo de ativação do relé 2
  rele2Ativado = true;  // Marca que o relé 2 foi ativado
}
 
void desativarReleDesligar() {
  digitalWrite(pino_rele_desativar, LOW);  // Desativa o relé de desativação
  Serial.println("Relé 2 DESATIVADO");
}