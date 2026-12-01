#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <time.h>

// ==========================================
// 1. CONFIGURACOES
// ==========================================

// WIFI - PREENCHA SUAS CREDENCIAIS
const char* WIFI_SSID = "DANILLO";
const char* WIFI_PASSWORD = "DN7662$$pn";

// FIREBASE
const char* API_KEY = "AIzaSyC6XTiUbNIHbcPgZjgcXNdFPVvnZ2vcvTE";

const char* DATABASE_URL =
  "https://rfidsystem-d54f9-default-rtdb.firebaseio.com";

// FIREBASE AUTHENTICATION
const char* USER_EMAIL = "rc692837@gmail.com";
const char* USER_PASSWORD = "222222";

// IDENTIFICACAO DO ESP32
const char* DEVICE_ID = "ESP32_01";

// ==========================================
// 2. PINOS
// ==========================================

// RFID
#define SS_PIN 5
#define RST_PIN 4

// OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

// LEDS E BUZZER
#define BUZZER_PIN 17
#define LED_VERMELHO 2
#define LED_VERDE 15

// ==========================================
// 3. OBJETOS
// ==========================================

MFRC522 rfid(SS_PIN, RST_PIN);

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

WiFiClientSecure secureClient;

// ==========================================
// 4. FIREBASE AUTHENTICATION
// ==========================================

String idToken = "";
unsigned long tokenExpiry = 0;

// ==========================================
// 5. OLED
// ==========================================

void mostrarTela(
  String linha1,
  String linha2 = "",
  String linha3 = "",
  String linha4 = ""
) {

  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setTextWrap(true);

  display.setCursor(0, 0);
  display.println(linha1);

  display.setCursor(0, 15);
  display.println(linha2);

  display.setCursor(0, 30);
  display.println(linha3);

  display.setCursor(0, 45);
  display.println(linha4);

  display.display();
}

void telaInicial() {

  mostrarTela(
    "NEXACCESS",
    "Controle de acesso",
    "Firebase: ONLINE",
    "Aproxime o cartao"
  );
}

// ==========================================
// 6. SONS
// ==========================================

void somAutorizado() {

  digitalWrite(BUZZER_PIN, HIGH);
  delay(120);

  digitalWrite(BUZZER_PIN, LOW);
  delay(100);

  digitalWrite(BUZZER_PIN, HIGH);
  delay(120);

  digitalWrite(BUZZER_PIN, LOW);
}

void somNegado() {

  digitalWrite(BUZZER_PIN, HIGH);
  delay(700);

  digitalWrite(BUZZER_PIN, LOW);
}

// ==========================================
// 7. LEDS
// ==========================================

void desligarLeds() {

  digitalWrite(LED_VERDE, LOW);
  digitalWrite(LED_VERMELHO, LOW);
}

void acessoLiberado() {

  digitalWrite(LED_VERDE, HIGH);
  digitalWrite(LED_VERMELHO, LOW);

  somAutorizado();
}

void acessoNegado() {

  digitalWrite(LED_VERDE, LOW);
  digitalWrite(LED_VERMELHO, HIGH);

  somNegado();
}

// ==========================================
// 8. WIFI
// ==========================================

void conectarWiFi() {

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  mostrarTela(
    "CONECTANDO WIFI",
    "Aguarde..."
  );

  Serial.println("Conectando ao WiFi...");

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi conectado!");
  WiFi.setSleep(false); // reduz latencia em comunicacoes frequentes

  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
}

// ==========================================
// 9. AUTENTICACAO FIREBASE
// ==========================================

bool autenticarFirebase() {

  if (WiFi.status() != WL_CONNECTED) {
    return false;
  }

  HTTPClient http;

  String url =
    "https://identitytoolkit.googleapis.com/v1/"
    "accounts:signInWithPassword?key=" +
    String(API_KEY);

  secureClient.setInsecure();

  http.setConnectTimeout(4000);
  http.setTimeout(5000);
  if (!http.begin(secureClient, url)) {
    return false;
  }

  http.addHeader(
    "Content-Type",
    "application/json"
  );

  StaticJsonDocument<256> request;

  request["email"] = USER_EMAIL;
  request["password"] = USER_PASSWORD;
  request["returnSecureToken"] = true;

  String payload;

  serializeJson(request, payload);

  int code = http.POST(payload);

  if (code != 200) {

    Serial.print("Erro autenticacao: ");
    Serial.println(code);

    Serial.println(http.getString());

    http.end();

    return false;
  }

  String response = http.getString();

  http.end();

  StaticJsonDocument<2048> doc;

  if (deserializeJson(doc, response)) {
    return false;
  }

  idToken = doc["idToken"].as<String>();

  int expiresIn = doc["expiresIn"].as<int>();

  tokenExpiry =
    millis() +
    (unsigned long)(expiresIn - 60) * 1000UL;

  Serial.println("Firebase autenticado!");

  return idToken.length() > 0;
}

// ==========================================
// 10. GARANTIR TOKEN VALIDO
// ==========================================

bool garantirAutenticacao() {

  if (
    idToken.length() > 0 &&
    (long)(tokenExpiry - millis()) > 0
  ) {

    return true;
  }

  Serial.println("Renovando autenticacao...");

  return autenticarFirebase();
}

// ==========================================
// 11. CONSULTAR USUARIO
//
// RETORNO:
//  1 = encontrado
//  0 = nao cadastrado
// -1 = erro de comunicacao
// ==========================================

int consultarUsuario(
  String uid,
  String &nome,
  bool &ativo
) {

  if (!garantirAutenticacao()) {
    return -1;
  }

  HTTPClient http;

  String url =
    String(DATABASE_URL) +
    "/usuarios/" + uid +
    ".json?auth=" + idToken;

  http.setConnectTimeout(4000);
  http.setTimeout(5000);
  if (!http.begin(secureClient, url)) {
    return -1;
  }

  int code = http.GET();

  if (code != 200) {

    Serial.print("Erro consulta: ");
    Serial.println(code);

    http.end();

    return -1;
  }

  String response = http.getString();

  http.end();

  if (response == "null") {
    return 0;
  }

  StaticJsonDocument<512> doc;

  if (deserializeJson(doc, response)) {
    return -1;
  }

  nome = doc["nome"] | "Sem nome";
  ativo = doc["ativo"] | false;

  return 1;
}

// ==========================================
// 12. REGISTRAR ACESSO NEGADO
// ==========================================

bool registrarAcesso(
  String uid,
  String nome,
  String motivo
) {

  if (!garantirAutenticacao()) {
    return false;
  }

  String dataHora;
  unsigned long timestamp;

  struct tm timeInfo;

  if (!getLocalTime(&timeInfo, 3000)) {
    return false;
  }

  char buffer[25];

  strftime(
    buffer,
    sizeof(buffer),
    "%Y-%m-%d %H:%M:%S",
    &timeInfo
  );

  dataHora = String(buffer);

  timestamp = (unsigned long)mktime(&timeInfo);

  HTTPClient http;

  String url =
    String(DATABASE_URL) +
    "/acessos.json?auth=" + idToken;

  http.setConnectTimeout(4000);
  http.setTimeout(5000);
  if (!http.begin(secureClient, url)) {
    return false;
  }

  http.addHeader(
    "Content-Type",
    "application/json"
  );

  StaticJsonDocument<512> doc;

  doc["uid"] = uid;
  doc["nome"] = nome;
  doc["status"] = "negado";
  doc["motivo"] = motivo;
  doc["dispositivo"] = DEVICE_ID;
  doc["dataHora"] = dataHora;
  doc["timestamp"] = timestamp;

  String payload;

  serializeJson(doc, payload);

  int code = http.POST(payload);

  http.end();

  return code == 200;
}

// ==========================================
// 13. NORMALIZAR UID
// ==========================================

String obterUID() {

  String uid = "";

  for (byte i = 0; i < rfid.uid.size; i++) {

    if (rfid.uid.uidByte[i] < 0x10) {
      uid += "0";
    }

    uid += String(
      rfid.uid.uidByte[i],
      HEX
    );
  }

  uid.toUpperCase();

  return uid;
}

// ==========================================
// 14. OBTER DATA E HORA
// ==========================================

bool obterHorario(
  String &dataHora,
  unsigned long &timestamp
) {

  struct tm timeInfo;

  if (!getLocalTime(&timeInfo, 5000)) {
    return false;
  }

  char buffer[25];

  strftime(
    buffer,
    sizeof(buffer),
    "%Y-%m-%d %H:%M:%S",
    &timeInfo
  );

  dataHora = String(buffer);

  timestamp = (unsigned long)mktime(&timeInfo);

  return timestamp > 1700000000UL;
}

// ==========================================
// 15. CONSULTAR ESTADO DO USUARIO
// ==========================================

bool consultarEstado(
  String uid,
  bool &estaDentro,
  unsigned long &entradaTimestamp,
  String &entradaDataHora
) {

  if (!garantirAutenticacao()) {
    return false;
  }

  HTTPClient http;

  String url =
    String(DATABASE_URL) +
    "/estadoAcesso/" + uid +
    ".json?auth=" + idToken;

  http.setConnectTimeout(4000);
  http.setTimeout(5000);
  if (!http.begin(secureClient, url)) {
    return false;
  }

  int code = http.GET();

  if (code != 200) {

    http.end();

    return false;
  }

  String response = http.getString();

  http.end();

  if (response == "null") {

    estaDentro = false;
    entradaTimestamp = 0;
    entradaDataHora = "";

    return true;
  }

  StaticJsonDocument<512> doc;

  if (deserializeJson(doc, response)) {
    return false;
  }

  estaDentro = doc["dentro"] | false;

  entradaTimestamp =
    doc["entradaTimestamp"] | 0UL;

  entradaDataHora =
    doc["entradaDataHora"] | "";

  if (
    estaDentro &&
    entradaTimestamp == 0
  ) {
    return false;
  }

  return true;
}

// ==========================================
// 16. SALVAR ESTADO DE ENTRADA
// ==========================================

bool salvarEstadoEntrada(
  String uid,
  unsigned long timestamp,
  String dataHora
) {

  if (!garantirAutenticacao()) {
    return false;
  }

  HTTPClient http;

  String url =
    String(DATABASE_URL) +
    "/estadoAcesso/" + uid +
    ".json?auth=" + idToken;

  http.setConnectTimeout(4000);
  http.setTimeout(5000);
  if (!http.begin(secureClient, url)) {
    return false;
  }

  http.addHeader(
    "Content-Type",
    "application/json"
  );

  StaticJsonDocument<256> doc;

  doc["dentro"] = true;
  doc["entradaTimestamp"] = timestamp;
  doc["entradaDataHora"] = dataHora;

  String payload;

  serializeJson(doc, payload);

  int code = http.PUT(payload);

  http.end();

  return code == 200;
}

// ==========================================
// 17. LIMPAR ESTADO DE ENTRADA
// ==========================================

bool limparEstadoEntrada(String uid) {

  if (!garantirAutenticacao()) {
    return false;
  }

  HTTPClient http;

  String url =
    String(DATABASE_URL) +
    "/estadoAcesso/" + uid +
    ".json?auth=" + idToken;

  http.setConnectTimeout(4000);
  http.setTimeout(5000);
  if (!http.begin(secureClient, url)) {
    return false;
  }

  int code = http.sendRequest("DELETE");

  http.end();

  return code == 200;
}

// ==========================================
// 18. REGISTRAR MOVIMENTACAO
// ==========================================

bool registrarMovimentacao(
  String uid,
  String nome,
  String tipo,
  String dataHora,
  unsigned long timestamp,
  unsigned long entradaTimestamp,
  String entradaDataHora,
  unsigned long permanencia
) {

  if (!garantirAutenticacao()) {
    return false;
  }

  HTTPClient http;

  String url =
    String(DATABASE_URL) +
    "/acessos.json?auth=" + idToken;

  http.setConnectTimeout(4000);
  http.setTimeout(5000);
  if (!http.begin(secureClient, url)) {
    return false;
  }

  http.addHeader(
    "Content-Type",
    "application/json"
  );

  StaticJsonDocument<512> doc;

  doc["uid"] = uid;
  doc["nome"] = nome;
  doc["tipo"] = tipo;
  doc["status"] = "liberado";
  doc["dispositivo"] = DEVICE_ID;
  doc["dataHora"] = dataHora;
  doc["timestamp"] = timestamp;

  if (tipo == "entrada") {

    doc["motivo"] = "Entrada autorizada";

  } else {

    doc["motivo"] = "Saida autorizada";

    doc["entradaTimestamp"] = entradaTimestamp;
    doc["entradaDataHora"] = entradaDataHora;

    doc["permanenciaSegundos"] = permanencia;
    doc["permanenciaMinutos"] = permanencia / 60;
    doc["permanenciaHoras"] = permanencia / 3600.0;
  }

  String payload;

  serializeJson(doc, payload);

  int code = http.POST(payload);

  if (code != 200) {

    Serial.print("Erro movimentacao: ");
    Serial.println(code);

    Serial.println(http.getString());

    http.end();

    return false;
  }

  http.end();

  return true;
}

// ==========================================
// 19. PROCESSAR ENTRADA E SAIDA
// ==========================================

// ==========================================
// 19. PROCESSAR ENTRADA E SAIDA (OTIMIZADO)
// ==========================================
// Mantem os mesmos caminhos do banco: /estadoAcesso e /acessos.
// Usa um PATCH multipath para gravar estado + historico atomicamente.

bool registrarMovimentacaoAtomica(
  String uid,
  String nome,
  String tipo,
  String dataHora,
  unsigned long timestamp,
  unsigned long entradaTimestamp,
  String entradaDataHora,
  unsigned long permanencia
) {
  if (!garantirAutenticacao()) return false;

  // Chave deterministica: timestamp + UID. Evita uma chamada POST extra.
  String chaveHistorico = String(timestamp) + "_" + uid;
  String url = String(DATABASE_URL) + "/.json?auth=" + idToken;

  StaticJsonDocument<1024> doc;
  JsonObject historico = doc.createNestedObject("acessos/" + chaveHistorico);
  historico["uid"] = uid;
  historico["nome"] = nome;
  historico["tipo"] = tipo;
  historico["status"] = "liberado";
  historico["dispositivo"] = DEVICE_ID;
  historico["dataHora"] = dataHora;
  historico["timestamp"] = timestamp;

  if (tipo == "entrada") {
    historico["motivo"] = "Entrada autorizada";

    JsonObject estado = doc.createNestedObject("estadoAcesso/" + uid);
    estado["dentro"] = true;
    estado["entradaTimestamp"] = timestamp;
    estado["entradaDataHora"] = dataHora;
  } else {
    historico["motivo"] = "Saida autorizada";
    historico["entradaTimestamp"] = entradaTimestamp;
    historico["entradaDataHora"] = entradaDataHora;
    historico["permanenciaSegundos"] = permanencia;
    historico["permanenciaMinutos"] = permanencia / 60;
    historico["permanenciaHoras"] = permanencia / 3600.0;

    // null remove o estado de entrada no Realtime Database.
    doc["estadoAcesso/" + uid] = nullptr;
  }

  String payload;
  serializeJson(doc, payload);

  HTTPClient http;
  http.setConnectTimeout(4000);
  http.setTimeout(5000);
  if (!http.begin(secureClient, url)) return false;
  http.addHeader("Content-Type", "application/json");

  int code = http.sendRequest("PATCH", payload);
  if (code != 200) {
    Serial.print("Erro PATCH Firebase: ");
    Serial.println(code);
    Serial.println(http.getString());
  }
  http.end();
  return code == 200;
}

bool processarMovimentacao(String uid, String nome) {
  bool estaDentro = false;
  unsigned long entradaTimestamp = 0;
  String entradaDataHora = "";

  if (!consultarEstado(uid, estaDentro, entradaTimestamp, entradaDataHora)) {
    mostrarTela("ERRO FIREBASE", "Falha ao consultar", "estado do usuario");
    return false;
  }

  String dataHora;
  unsigned long timestamp = 0;
  if (!obterHorario(dataHora, timestamp)) {
    mostrarTela("ERRO DE HORARIO", "Sincronize o relogio", "NTP indisponivel");
    return false;
  }

  if (!estaDentro) {
    Serial.println("REGISTRANDO ENTRADA...");

    if (!registrarMovimentacaoAtomica(
          uid, nome, "entrada", dataHora, timestamp, 0, "", 0)) {
      mostrarTela("ERRO FIREBASE", "Entrada nao registrada");
      return false;
    }

    acessoLiberado();
    mostrarTela("BEM-VINDO!", nome, "Entrada registrada", dataHora);
    Serial.println("ENTRADA REGISTRADA!");
    return true;
  }

  Serial.println("REGISTRANDO SAIDA...");
  if (timestamp < entradaTimestamp) {
    mostrarTela("ERRO DE HORARIO", "Saida anterior", "a entrada");
    return false;
  }

  unsigned long permanencia = timestamp - entradaTimestamp;
  if (!registrarMovimentacaoAtomica(
        uid, nome, "saida", dataHora, timestamp,
        entradaTimestamp, entradaDataHora, permanencia)) {
    mostrarTela("ERRO FIREBASE", "Saida nao registrada");
    return false;
  }

  acessoLiberado();
  unsigned long horas = permanencia / 3600;
  unsigned long minutos = (permanencia % 3600) / 60;
  String tempo = String(horas) + "h " + String(minutos) + "min";
  mostrarTela("VOLTE SEMPRE!", nome, "Permanencia:", tempo);
  Serial.println("SAIDA REGISTRADA!");
  Serial.print("Permanencia: ");
  Serial.println(tempo);
  return true;
}

// ==========================================
// 20. PROCESSAR CARTAO
// ==========================================

void processarCartao() {

  String uid = obterUID();

  Serial.println("====================");
  Serial.print("UID: ");
  Serial.println(uid);

  mostrarTela(
    "CARTAO DETECTADO",
    "UID:",
    uid,
    "Consultando..."
  );

  String nome = "Desconhecido";

  bool ativo = false;

  int resultado = consultarUsuario(
    uid,
    nome,
    ativo
  );

  // ERRO DE COMUNICACAO
  if (resultado == -1) {

    mostrarTela(
      "ERRO FIREBASE",
      "Falha na consulta",
      "Acesso nao validado"
    );

    Serial.println("ERRO FIREBASE");

    acessoNegado();
  }

  // USUARIO NAO CADASTRADO
  else if (resultado == 0) {

    acessoNegado();

    mostrarTela(
      "ACESSO NEGADO",
      "Usuario inexistente",
      "UID: " + uid
    );

    registrarAcesso(
      uid,
      nome,
      "Usuario nao cadastrado"
    );

    Serial.println("USUARIO NAO CADASTRADO");
  }

  // USUARIO INATIVO
  else if (!ativo) {

    acessoNegado();

    mostrarTela(
      "ACESSO NEGADO",
      nome,
      "Usuario inativo"
    );

    registrarAcesso(
      uid,
      nome,
      "Usuario inativo"
    );

    Serial.println("USUARIO INATIVO");
  }

  // USUARIO AUTORIZADO
  else {

    processarMovimentacao(
      uid,
      nome
    );
  }

  delay(3500);

  desligarLeds();

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  telaInicial();
}

// ==========================================
// 21. SETUP
// ==========================================

void setup() {

  Serial.begin(115200);

  // PINOS
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_VERDE, OUTPUT);
  pinMode(LED_VERMELHO, OUTPUT);

  digitalWrite(BUZZER_PIN, LOW);

  desligarLeds();

  // OLED
  Wire.begin(21, 22);

  if (!display.begin(
    SSD1306_SWITCHCAPVCC,
    0x3C
  )) {

    Serial.println("Erro OLED");

    while (true) {
      delay(1000);
    }
  }

  mostrarTela(
    "INICIANDO",
    "NexAccess",
    "Aguarde..."
  );

  // RFID
  SPI.begin();
  rfid.PCD_Init();

  // WIFI
  conectarWiFi();

  // HORARIO DE BRASILIA UTC-3
  configTime(
    -3 * 3600,
    0,
    "pool.ntp.org",
    "time.nist.gov"
  );

  mostrarTela(
    "SINCRONIZANDO",
    "Horario..."
  );

  struct tm timeInfo;

  if (!getLocalTime(&timeInfo, 15000)) {

    mostrarTela(
      "ERRO DE HORARIO",
      "Verifique internet"
    );

    Serial.println("Falha NTP");

    while (true) {
      delay(1000);
    }
  }

  // FIREBASE
  mostrarTela(
    "CONECTANDO",
    "Firebase..."
  );

  if (autenticarFirebase()) {

    Serial.println("FIREBASE ONLINE!");

    telaInicial();

  } else {

    mostrarTela(
      "ERRO FIREBASE",
      "Verifique credenciais"
    );

    Serial.println("Falha Firebase!");
  }
}

// ==========================================
// 22. LOOP
// ==========================================

void loop() {

  // WIFI
  if (WiFi.status() != WL_CONNECTED) {

    mostrarTela(
      "SEM INTERNET",
      "Reconectando WiFi..."
    );

    WiFi.reconnect();

    delay(1000);

    return;
  }

  // TOKEN
  if (!garantirAutenticacao()) {

    mostrarTela(
      "FIREBASE OFFLINE",
      "Tentando conectar..."
    );

    delay(3000);

    return;
  }

  // RFID
  if (!rfid.PICC_IsNewCardPresent()) {
    return;
  }

  if (!rfid.PICC_ReadCardSerial()) {
    return;
  }

  processarCartao();
}
