// =====================================================================
//  GVOXX HUB  v1.990  -  servidor web com login no HW-724 (ESP32 + OLED)
//  Visual anos 90: tela de BIOS, janelas estilo Win9x no OLED e uma
//  pagina web com cara de Geocities / area de trabalho retro.
//
//  Botoes: Sobe = 15, Desce = 13, OK = 14 (ate o GND, INPUT_PULLUP).
//    Sobe/Desce: troca de janela (ou move o cursor dentro dela)
//    OK curto  : acao da janela
//    OK longo  : volta / acao alternativa
//    Sobe+Desce ao ligar: entra no modo de instalacao (Wi-Fi e senha)
//
//  Gravar com a particao "Minimal SPIFFS (1.9MB APP with OTA)":
//    FQBN esp32:esp32:esp32:PartitionScheme=min_spiffs
// =====================================================================
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <NetworkUdp.h>
#include <Preferences.h>
#include <Update.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <SHA2Builder.h>
#include <PBKDF2_HMACBuilder.h>
#include <time.h>
#include "ping/ping_sock.h"
#include "web.h"

// Tipos ficam logo depois dos #include (a IDE gera prototipos antes das funcoes)
enum Janela { J_INICIO, J_RECADOS, J_PC, J_POMO, J_HABITOS, J_REDE, N_JANELAS };
enum Modo { M_JANELAS, M_LER_RECADO, M_RESPONDER, M_HABITO, M_CONFIRMA_PC, M_DESCANSO };
enum Evento { NADA, CURTO, LONGO };

struct Botao {
  uint8_t pino;
  bool apertado;
  bool longo;
  uint32_t desde;
};

struct Recado {
  uint32_t id;
  time_t quando;
  int8_t resp;  // -1 = sem resposta, senao indice em RESPOSTAS
  bool lido;
  String texto;
};

struct Sessao {
  char token[33];
  uint32_t ate;  // millis() em que expira
};

// ==================== Constantes ====================
#define BT_SOBE  15
#define BT_DESCE 13
#define BT_OK    14

#define AP_NOME  "GvoxxHub-Setup"
#define HOSTNAME "gvoxxhub"

const long FUSO = -3 * 3600;                 // Brasilia, sem horario de verao
const uint32_t SESSAO_MS = 7UL * 24 * 3600 * 1000;
const uint32_t DESCANSO_MS = 120000;         // protetor de tela
const int MAX_RECADOS = 8;
const int MAX_SESSOES = 4;
const int N_HIST = 120;                      // 1 amostra/min = 2 horas
const uint32_t PBKDF2_ITER = 4000;

const char *RESPOSTAS[] = { "Sim", "Não", "Me liga", "Visto" };
const int N_RESPOSTAS = 4;
const char *NOMES_JANELA[] = { "GVOXX HUB", "RECADOS", "MEU PC", "POMODORO", "HABITOS", "REDE" };

#define F_TITULO u8g2_font_5x8_tf
#define F_TEXTO  u8g2_font_6x12_tf
#define F_PIXEL  u8g2_font_pressstart2p_8f
#define F_RELOGIO u8g2_font_profont29_mn
#define F_MEDIA  u8g2_font_profont22_mf

// ==================== Globais ====================
U8G2_SSD1306_128X64_NONAME_F_HW_I2C tela(U8G2_R0, U8X8_PIN_NONE);
Preferences mem;
WebServer server(80);
DNSServer dns;

Botao botoes[3] = { { BT_SOBE, false, false, 0 }, { BT_DESCE, false, false, 0 }, { BT_OK, false, false, 0 } };

bool modoSetup = false;
String apSenha;  // senha da rede de instalacao, sorteada a cada vez
String cfgSsid, cfgWpass, cfgUser, cfgSalt, cfgHash;
String pcNome, pcMacTxt;
IPAddress pcIp;
uint8_t pcMac[6];
bool pcMacOk = false;
String habNome[3];
uint16_t focoMin = 25, pausaMin = 5;
uint32_t visitas = 0;

Recado recados[MAX_RECADOS];
int nRecados = 0;
uint32_t proximoId = 1;

Sessao sessoes[MAX_SESSOES];
int falhasLogin = 0;
uint32_t bloqueadoAte = 0;

// Habitos: contagem de hoje e dos 7 dias anteriores
struct Habitos {
  uint16_t hoje[3];
  uint16_t hist[3][7];
  int32_t dia;
} hab;

// Pomodoro
uint8_t pomoFase = 0;  // 0 parado, 1 foco, 2 pausa
bool pomoPausado = false;
uint32_t pomoFim = 0, pomoResta = 0;
uint16_t pomoCiclos = 0;
int32_t pomoDia = -1;

// Rede (atualizado pela tarefa de rede)
volatile bool netConhecida = false, netOk = false, pcOn = false;
volatile int netMs = -1, pcMs = -1;
volatile uint32_t quedas = 0;
volatile time_t ultimaQueda = 0;
uint8_t hist[N_HIST];  // 0..250 ms, 254 = sem dado, 255 = sem internet
volatile int histPos = 0;
TaskHandle_t tarefaRedeH = nullptr;
uint32_t pcLigandoDesde = 0;

// Avisos para a pagina
time_t chamadoEm = 0;     // alguem apertou o botao do Hub
uint32_t versaoEvento = 0; // muda a cada resposta/alerta (a pagina toca um "ding")

// Interface
Modo modo = M_JANELAS;
int janela = J_INICIO;
int cursor = 0;        // cursor dentro de janelas
int recadoSel = 0;
uint32_t ultimaAtividade = 0;
uint32_t avisoAte = 0;
String avisoTexto;
uint32_t piscaAte = 0;  // inverte a tela para chamar atencao

// ==================== Utilidades ====================
time_t agora() { return time(nullptr); }
bool temHora() { return agora() > 1700000000; }
int32_t diaAtual() { return temHora() ? (int32_t)((agora() + FUSO) / 86400) : -1; }

String hhmm(time_t t) {
  if (t < 1700000000) return "--:--";
  struct tm tm;
  localtime_r(&t, &tm);
  char b[8];
  snprintf(b, sizeof(b), "%02d:%02d", tm.tm_hour, tm.tm_min);
  return b;
}

String duracao(uint32_t seg) {
  char b[24];
  if (seg >= 86400) snprintf(b, sizeof(b), "%lud %luh", seg / 86400, (seg % 86400) / 3600);
  else snprintf(b, sizeof(b), "%luh%02lum", seg / 3600, (seg % 3600) / 60);
  return b;
}

String limpaTexto(String s, int maxCp) {
  s.replace("\t", " ");
  s.replace("\r", " ");
  s.replace("\n", " ");
  s.trim();
  // corta em maxCp caracteres (UTF-8)
  int cp = 0;
  for (unsigned i = 0; i < s.length(); i++) {
    if (((uint8_t)s[i] & 0xC0) != 0x80) {
      if (cp == maxCp) return s.substring(0, i);
      cp++;
    }
  }
  return s;
}

void jsonStr(String &o, const String &s) {
  o += '"';
  for (unsigned i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if ((uint8_t)c < 0x20) { char b[8]; snprintf(b, sizeof(b), "\\u%04x", c); o += b; }
    else o += c;
  }
  o += '"';
}

bool lerMac(const String &s, uint8_t mac[6]) {
  int v[6];
  if (sscanf(s.c_str(), "%x%*c%x%*c%x%*c%x%*c%x%*c%x", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5]) != 6) return false;
  for (int i = 0; i < 6; i++) {
    if (v[i] < 0 || v[i] > 255) return false;
    mac[i] = v[i];
  }
  return true;
}

String hexAleatorio(int bytes) {
  String s;
  char b[3];
  for (int i = 0; i < bytes; i++) {
    snprintf(b, sizeof(b), "%02x", (uint8_t)(esp_random() & 0xFF));
    s += b;
  }
  return s;
}

String hashSenha(const String &senha, const String &salt) {
  SHA256Builder sha;
  PBKDF2_HMACBuilder p(&sha, senha, salt, PBKDF2_ITER);
  p.calculate();  // nao chamar begin(): ele apaga senha e salt
  return p.toString();
}

bool iguais(const String &a, const String &b) {  // comparacao em tempo constante
  if (a.length() != b.length()) return false;
  uint8_t d = 0;
  for (unsigned i = 0; i < a.length(); i++) d |= a[i] ^ b[i];
  return d == 0;
}

// ==================== Memoria (Preferences) ====================
void salvaRecados() {
  String s;
  for (int i = 0; i < nRecados; i++) {
    Recado &r = recados[i];
    s += String(r.id) + "\t" + String((uint32_t)r.quando) + "\t" + String(r.resp) + "\t" + (r.lido ? "1" : "0") + "\t" + r.texto + "\n";
  }
  mem.putString("rec", s);
  mem.putUInt("recid", proximoId);
}

void carregaRecados() {
  String s = mem.getString("rec", "");
  proximoId = mem.getUInt("recid", 1);
  nRecados = 0;
  int ini = 0;
  while (ini < (int)s.length() && nRecados < MAX_RECADOS) {
    int fim = s.indexOf('\n', ini);
    if (fim < 0) fim = s.length();
    String l = s.substring(ini, fim);
    ini = fim + 1;
    int a = l.indexOf('\t'), b = l.indexOf('\t', a + 1), c = l.indexOf('\t', b + 1), d = l.indexOf('\t', c + 1);
    if (a < 0 || b < 0 || c < 0 || d < 0) continue;
    Recado &r = recados[nRecados++];
    r.id = l.substring(0, a).toInt();
    r.quando = (time_t)strtoul(l.substring(a + 1, b).c_str(), nullptr, 10);
    r.resp = l.substring(b + 1, c).toInt();
    r.lido = l.substring(c + 1, d) == "1";
    r.texto = l.substring(d + 1);
  }
}

void salvaHabitos() { mem.putBytes("hab", &hab, sizeof(hab)); }

void carregaConfig() {
  cfgSsid = mem.getString("ssid", "");
  cfgWpass = mem.getString("wpass", "");
  cfgUser = mem.getString("user", "");
  cfgSalt = mem.getString("salt", "");
  cfgHash = mem.getString("hash", "");
  pcNome = mem.getString("pcnome", "Meu PC");
  pcMacTxt = mem.getString("pcmac", "");
  pcMacOk = lerMac(pcMacTxt, pcMac);
  if (!pcIp.fromString(mem.getString("pcip", ""))) pcIp = IPAddress((uint32_t)0);
  habNome[0] = mem.getString("h0", "Agua");
  habNome[1] = mem.getString("h1", "Remedio");
  habNome[2] = mem.getString("h2", "Exercicio");
  focoMin = constrain(mem.getUShort("foco", 25), 1, 120);
  pausaMin = constrain(mem.getUShort("pausa", 5), 1, 60);
  visitas = mem.getUInt("visitas", 0);
  memset(&hab, 0, sizeof(hab));
  hab.dia = -1;
  if (mem.getBytesLength("hab") == sizeof(hab)) mem.getBytes("hab", &hab, sizeof(hab));
  carregaRecados();
}

// Vira o dia dos habitos e do pomodoro
void confereDia() {
  int32_t d = diaAtual();
  if (d < 0) return;
  if (hab.dia < 0) { hab.dia = d; salvaHabitos(); }
  if (d != hab.dia) {
    int passou = constrain(d - hab.dia, 1, 8);
    for (int k = 0; k < passou; k++) {
      for (int h = 0; h < 3; h++) {
        for (int i = 6; i > 0; i--) hab.hist[h][i] = hab.hist[h][i - 1];
        hab.hist[h][0] = k == 0 ? hab.hoje[h] : 0;
      }
    }
    memset(hab.hoje, 0, sizeof(hab.hoje));
    hab.dia = d;
    salvaHabitos();
  }
  if (pomoDia != d) { pomoDia = d; pomoCiclos = 0; }
}

// ==================== Rede: ping, Wake-on-LAN ====================
struct PingRes {
  SemaphoreHandle_t fim;
  int ms;
};

static void pingSucesso(esp_ping_handle_t h, void *arg) {
  uint32_t t;
  esp_ping_get_profile(h, ESP_PING_PROF_TIMEGAP, &t, sizeof(t));
  ((PingRes *)arg)->ms = t;
}
static void pingFim(esp_ping_handle_t h, void *arg) { xSemaphoreGive(((PingRes *)arg)->fim); }

// Retorna a latencia em ms ou -1 se nao respondeu
int pingar(IPAddress ip, uint32_t timeout) {
  PingRes res = { xSemaphoreCreateBinary(), -1 };
  esp_ping_config_t cfg = ESP_PING_DEFAULT_CONFIG();
  cfg.count = 1;
  cfg.timeout_ms = timeout;
  cfg.data_size = 32;
  IP_ADDR4(&cfg.target_addr, ip[0], ip[1], ip[2], ip[3]);
  esp_ping_callbacks_t cbs = { &res, pingSucesso, nullptr, pingFim };
  esp_ping_handle_t h;
  int ms = -1;
  if (esp_ping_new_session(&cfg, &cbs, &h) == ESP_OK) {
    esp_ping_start(h);
    if (xSemaphoreTake(res.fim, pdMS_TO_TICKS(timeout + 2000)) == pdTRUE) ms = res.ms;
    esp_ping_stop(h);
    esp_ping_delete_session(h);
  }
  vSemaphoreDelete(res.fim);
  return ms;
}

void tarefaRede(void *) {
  uint32_t ultimaAmostra = 0;
  for (;;) {
    if (WiFi.isConnected()) {
      int ms = pingar(IPAddress(1, 1, 1, 1), 1500);
      if (ms < 0) ms = pingar(IPAddress(8, 8, 8, 8), 1500);
      bool ok = ms >= 0;
      if (netConhecida && netOk && !ok) { quedas = quedas + 1; ultimaQueda = agora(); }
      netOk = ok;
      netMs = ms;
      netConhecida = true;
      if (ultimaAmostra == 0 || millis() - ultimaAmostra >= 60000) {
        ultimaAmostra = millis();
        hist[histPos] = ok ? (uint8_t)min(ms, 250) : 255;
        histPos = (histPos + 1) % N_HIST;
      }
      if ((uint32_t)pcIp != 0) {
        int p = pingar(pcIp, 1000);
        pcMs = p;
        pcOn = p >= 0;
      } else {
        pcOn = false;
        pcMs = -1;
      }
    }
    // dorme 30 s, ou menos se alguem pedir (ex.: logo depois de ligar o PC)
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(pcLigandoDesde && millis() - pcLigandoDesde < 120000 ? 5000 : 30000));
  }
}

bool ligarPC() {
  if (!pcMacOk || !WiFi.isConnected()) return false;
  uint8_t pkt[102];
  memset(pkt, 0xFF, 6);
  for (int i = 1; i <= 16; i++) memcpy(pkt + i * 6, pcMac, 6);
  IPAddress bc = WiFi.broadcastIP();
  NetworkUDP udp;
  for (int k = 0; k < 3; k++) {
    udp.beginPacket(IPAddress(255, 255, 255, 255), 9);
    udp.write(pkt, sizeof(pkt));
    udp.endPacket();
    udp.beginPacket(bc, 9);
    udp.write(pkt, sizeof(pkt));
    udp.endPacket();
    delay(20);
  }
  pcLigandoDesde = millis();
  if (tarefaRedeH) xTaskNotifyGive(tarefaRedeH);
  versaoEvento++;
  return true;
}

// ==================== Pomodoro ====================
uint32_t pomoRestaMs() {
  if (pomoFase == 0) return 0;
  if (pomoPausado) return pomoResta;
  int32_t r = (int32_t)(pomoFim - millis());
  return r > 0 ? r : 0;
}

void pomoIniciar(uint8_t fase) {
  pomoFase = fase;
  pomoPausado = false;
  pomoFim = millis() + (uint32_t)(fase == 1 ? focoMin : pausaMin) * 60000UL;
}

void pomoAlternar() {  // OK: iniciar / pausar / continuar
  if (pomoFase == 0) pomoIniciar(1);
  else if (pomoPausado) { pomoPausado = false; pomoFim = millis() + pomoResta; }
  else { pomoResta = pomoRestaMs(); pomoPausado = true; }
}

void pomoZerar() { pomoFase = 0; pomoPausado = false; }

void avisar(const String &t, uint32_t ms = 2500) {
  avisoTexto = t;
  avisoAte = millis() + ms;
  ultimaAtividade = millis();
  if (modo == M_DESCANSO) modo = M_JANELAS;
}

void pomoTick() {
  if (pomoFase == 0 || pomoPausado || pomoRestaMs() > 0) return;
  if (pomoFase == 1) {
    pomoCiclos++;
    pomoIniciar(2);
    avisar("FOCO CONCLUIDO!\nHora da pausa", 5000);
  } else {
    pomoFase = 0;
    avisar("PAUSA ACABOU!\nOK p/ focar", 5000);
  }
  piscaAte = millis() + 3000;
  versaoEvento++;
}

// ==================== Sessoes e login ====================
String tokenDaRequisicao() {
  if (!server.hasHeader("Cookie")) return "";
  String c = server.header("Cookie");
  int i = c.indexOf("gh=");
  if (i < 0) return "";
  return c.substring(i + 3, i + 3 + 32);
}

bool logado() {
  String t = tokenDaRequisicao();
  if (t.length() != 32) return false;
  for (auto &s : sessoes) {
    if (s.token[0] && iguais(t, String(s.token))) {
      if ((int32_t)(s.ate - millis()) <= 0) { s.token[0] = 0; return false; }
      s.ate = millis() + SESSAO_MS;
      return true;
    }
  }
  return false;
}

String criaSessao() {
  int livre = 0;
  for (int i = 0; i < MAX_SESSOES; i++) {
    if (!sessoes[i].token[0]) { livre = i; break; }
    if ((int32_t)(sessoes[i].ate - sessoes[livre].ate) < 0) livre = i;  // substitui a mais antiga
  }
  String t = hexAleatorio(16);
  strncpy(sessoes[livre].token, t.c_str(), 33);
  sessoes[livre].ate = millis() + SESSAO_MS;
  return t;
}

void redireciona(const String &para) {
  server.sendHeader("Location", para);
  server.send(302, "text/plain", "");
}

bool exigeLogin() {  // para a API
  if (logado()) return true;
  server.send(401, "application/json", "{\"erro\":\"login\"}");
  return false;
}

void semCache() { server.sendHeader("Cache-Control", "no-store"); }

void rotaRaiz() {
  semCache();
  if (logado()) server.send_P(200, "text/html; charset=utf-8", PAGINA_HUB);
  else server.send_P(200, "text/html; charset=utf-8", PAGINA_LOGIN);
}

void rotaLogin() {
  if ((int32_t)(bloqueadoAte - millis()) > 0) { redireciona("/?e=2"); return; }
  String u = server.arg("u"), p = server.arg("p");
  bool ok = u == cfgUser && iguais(hashSenha(p, cfgSalt), cfgHash);
  if (!ok) {
    if (++falhasLogin >= 5) { falhasLogin = 0; bloqueadoAte = millis() + 5 * 60000; }
    Serial.printf("[WEB] login falhou (%s)\n", server.client().remoteIP().toString().c_str());
    redireciona("/?e=1");
    return;
  }
  falhasLogin = 0;
  visitas++;
  mem.putUInt("visitas", visitas);
  server.sendHeader("Set-Cookie", "gh=" + criaSessao() + "; Path=/; Max-Age=604800; HttpOnly; SameSite=Strict");
  Serial.printf("[WEB] login ok (%s)\n", server.client().remoteIP().toString().c_str());
  avisar("LOGIN OK\nvisitante " + String(visitas));
  redireciona("/");
}

void rotaSair() {
  String t = tokenDaRequisicao();
  for (auto &s : sessoes) if (s.token[0] && t == s.token) s.token[0] = 0;
  server.sendHeader("Set-Cookie", "gh=; Path=/; Max-Age=0");
  redireciona("/");
}

// ==================== API ====================
void apiEstado() {
  if (!exigeLogin()) return;
  confereDia();
  String o;
  o.reserve(3500);
  o += "{\"hora\":";
  jsonStr(o, hhmm(agora()));
  o += ",\"agora\":" + String((uint32_t)(temHora() ? agora() : 0));
  o += ",\"uptime\":" + String(millis() / 1000);
  o += ",\"visitas\":" + String(visitas);
  o += ",\"evento\":" + String(versaoEvento);
  o += ",\"heap\":" + String(ESP.getFreeHeap());
  o += ",\"wifi\":{\"ssid\":";
  jsonStr(o, WiFi.SSID());
  o += ",\"rssi\":" + String(WiFi.RSSI()) + ",\"ip\":\"" + WiFi.localIP().toString() + "\"}";
  o += ",\"net\":{\"ok\":" + String(netOk ? "true" : "false") + ",\"conhecida\":" + String(netConhecida ? "true" : "false");
  o += ",\"ms\":" + String(netMs) + ",\"quedas\":" + String(quedas) + ",\"ultimaQueda\":" + String((uint32_t)ultimaQueda);
  o += ",\"hist\":[";
  for (int i = 0; i < N_HIST; i++) {
    if (i) o += ',';
    o += String(hist[(histPos + i) % N_HIST]);
  }
  o += "]}";
  o += ",\"pc\":{\"nome\":";
  jsonStr(o, pcNome);
  o += ",\"ip\":\"" + ((uint32_t)pcIp ? pcIp.toString() : String("")) + "\",\"mac\":";
  jsonStr(o, pcMacTxt);
  o += ",\"on\":" + String(pcOn ? "true" : "false") + ",\"ms\":" + String(pcMs);
  o += ",\"ligando\":" + String(pcLigandoDesde && millis() - pcLigandoDesde < 120000 && !pcOn ? "true" : "false") + "}";
  o += ",\"pomo\":{\"fase\":" + String(pomoFase) + ",\"pausado\":" + String(pomoPausado ? "true" : "false");
  o += ",\"resta\":" + String(pomoRestaMs() / 1000) + ",\"ciclos\":" + String(pomoCiclos);
  o += ",\"foco\":" + String(focoMin) + ",\"pausa\":" + String(pausaMin) + "}";
  o += ",\"hab\":[";
  for (int h = 0; h < 3; h++) {
    if (h) o += ',';
    o += "{\"n\":";
    jsonStr(o, habNome[h]);
    o += ",\"c\":" + String(hab.hoje[h]) + ",\"h\":[";
    for (int i = 0; i < 7; i++) { if (i) o += ','; o += String(hab.hist[h][i]); }
    o += "]}";
  }
  o += "],\"rec\":[";
  for (int i = 0; i < nRecados; i++) {
    Recado &r = recados[i];
    if (i) o += ',';
    o += "{\"id\":" + String(r.id) + ",\"t\":" + String((uint32_t)r.quando) + ",\"lido\":" + String(r.lido ? "true" : "false");
    o += ",\"resp\":";
    if (r.resp >= 0) jsonStr(o, RESPOSTAS[r.resp]); else o += "null";
    o += ",\"txt\":";
    jsonStr(o, r.texto);
    o += "}";
  }
  o += "],\"chamado\":" + String((uint32_t)chamadoEm) + "}";
  semCache();
  server.send(200, "application/json", o);
}

void ok() { server.send(200, "application/json", "{\"ok\":true}"); }
void erro(const char *m) { server.send(400, "application/json", String("{\"erro\":\"") + m + "\"}"); }

void apiRecado() {
  if (!exigeLogin()) return;
  String t = limpaTexto(server.arg("texto"), 140);
  if (!t.length()) { erro("vazio"); return; }
  if (nRecados == MAX_RECADOS) nRecados--;  // descarta o mais antigo
  for (int i = nRecados; i > 0; i--) recados[i] = recados[i - 1];
  recados[0] = { proximoId++, agora(), -1, false, t };
  nRecados++;
  salvaRecados();
  avisar("NOVO RECADO!\nOK p/ ler", 4000);
  piscaAte = millis() + 2000;
  janela = J_RECADOS;
  ok();
}

void apiApagaRecado() {
  if (!exigeLogin()) return;
  uint32_t id = server.arg("id").toInt();
  for (int i = 0; i < nRecados; i++) {
    if (recados[i].id == id) {
      for (int k = i; k < nRecados - 1; k++) recados[k] = recados[k + 1];
      nRecados--;
      break;
    }
  }
  recadoSel = 0;
  if (modo == M_LER_RECADO || modo == M_RESPONDER) modo = M_JANELAS;
  salvaRecados();
  ok();
}

void apiLigaPC() {
  if (!exigeLogin()) return;
  if (!ligarPC()) { erro("Configure o MAC do PC no Painel de Controle"); return; }
  avisar("WAKE-ON-LAN\nenviado!");
  ok();
}

void apiPomo() {
  if (!exigeLogin()) return;
  String a = server.arg("acao");
  if (a == "alternar") pomoAlternar();
  else if (a == "zerar") pomoZerar();
  else if (a == "pausa") pomoIniciar(2);
  ok();
}

void apiHabito() {
  if (!exigeLogin()) return;
  confereDia();
  int i = server.arg("i").toInt(), d = server.arg("d").toInt();
  if (i < 0 || i > 2) { erro("habito"); return; }
  int v = (int)hab.hoje[i] + (d < 0 ? -1 : 1);
  hab.hoje[i] = constrain(v, 0, 999);
  salvaHabitos();
  ok();
}

void apiChamadoVisto() {
  if (!exigeLogin()) return;
  chamadoEm = 0;
  ok();
}

void apiConfig() {
  if (!exigeLogin()) return;
  if (server.hasArg("pcnome")) { pcNome = limpaTexto(server.arg("pcnome"), 20); mem.putString("pcnome", pcNome); }
  if (server.hasArg("pcip")) {
    String s = server.arg("pcip");
    s.trim();
    IPAddress ip;
    if (s.length() && !ip.fromString(s)) { erro("IP do PC invalido"); return; }
    pcIp = s.length() ? ip : IPAddress((uint32_t)0);
    mem.putString("pcip", s);
  }
  if (server.hasArg("pcmac")) {
    String s = server.arg("pcmac");
    s.trim();
    s.toUpperCase();
    uint8_t m[6];
    if (s.length() && !lerMac(s, m)) { erro("MAC invalido (use AA:BB:CC:DD:EE:FF)"); return; }
    pcMacTxt = s;
    pcMacOk = s.length() && lerMac(s, pcMac);
    mem.putString("pcmac", s);
  }
  for (int h = 0; h < 3; h++) {
    String k = "h" + String(h);
    if (server.hasArg(k)) {
      String n = limpaTexto(server.arg(k), 12);
      if (n.length()) { habNome[h] = n; mem.putString(k.c_str(), n); }
    }
  }
  if (server.hasArg("foco")) { focoMin = constrain(server.arg("foco").toInt(), 1, 120); mem.putUShort("foco", focoMin); }
  if (server.hasArg("pausa")) { pausaMin = constrain(server.arg("pausa").toInt(), 1, 60); mem.putUShort("pausa", pausaMin); }
  if (tarefaRedeH) xTaskNotifyGive(tarefaRedeH);
  ok();
}

void apiSenha() {
  if (!exigeLogin()) return;
  String atual = server.arg("atual"), nova = server.arg("nova");
  if (!iguais(hashSenha(atual, cfgSalt), cfgHash)) { erro("Senha atual incorreta"); return; }
  if (nova.length() < 6) { erro("A nova senha precisa ter 6+ caracteres"); return; }
  cfgSalt = hexAleatorio(16);
  cfgHash = hashSenha(nova, cfgSalt);
  mem.putString("salt", cfgSalt);
  mem.putString("hash", cfgHash);
  for (auto &s : sessoes) s.token[0] = 0;  // derruba todas as sessoes
  ok();
}

void apiReiniciar() {
  if (!exigeLogin()) return;
  ok();
  delay(300);
  ESP.restart();
}

void apiTrocarWifi() {
  if (!exigeLogin()) return;
  mem.putString("ssid", "");
  ok();
  delay(300);
  ESP.restart();
}

// Atualizacao de firmware pela web (OTA)
bool otaAutorizado = false;
void otaFim() {
  if (!otaAutorizado) { server.send(401, "text/plain", "login"); return; }
  bool falhou = Update.hasError();
  server.send(200, "text/plain", falhou ? "FALHOU" : "OK");
  if (!falhou) {
    avisar("FIRMWARE OK\nreiniciando...", 5000);
    delay(800);
    ESP.restart();
  }
}

void otaUpload() {
  HTTPUpload &up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    otaAutorizado = logado();
    if (!otaAutorizado) return;
    Serial.printf("[OTA] %s\n", up.filename.c_str());
    Update.begin(UPDATE_SIZE_UNKNOWN);
  } else if (!otaAutorizado) {
    return;
  } else if (up.status == UPLOAD_FILE_WRITE) {
    Update.write(up.buf, up.currentSize);
  } else if (up.status == UPLOAD_FILE_END) {
    Update.end(true);
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
  }
}

void configuraRotas() {
  const char *cab[] = { "Cookie" };
  server.collectHeaders(cab, 1);
  server.on("/", HTTP_GET, rotaRaiz);
  server.on("/login", HTTP_POST, rotaLogin);
  server.on("/sair", HTTP_GET, rotaSair);
  server.on("/api/estado", HTTP_GET, apiEstado);
  server.on("/api/recado", HTTP_POST, apiRecado);
  server.on("/api/recado/apagar", HTTP_POST, apiApagaRecado);
  server.on("/api/pc/ligar", HTTP_POST, apiLigaPC);
  server.on("/api/pomo", HTTP_POST, apiPomo);
  server.on("/api/habito", HTTP_POST, apiHabito);
  server.on("/api/chamado/visto", HTTP_POST, apiChamadoVisto);
  server.on("/api/config", HTTP_POST, apiConfig);
  server.on("/api/senha", HTTP_POST, apiSenha);
  server.on("/api/reiniciar", HTTP_POST, apiReiniciar);
  server.on("/api/wifi", HTTP_POST, apiTrocarWifi);
  server.on("/update", HTTP_POST, otaFim, otaUpload);
  server.onNotFound([]() { server.send(404, "text/plain", "404 - Pagina nao encontrada. Volte para /"); });
}

// ==================== Modo instalacao (ponto de acesso) ====================
void setupRaiz() { server.send_P(200, "text/html; charset=utf-8", PAGINA_SETUP); }

void setupScan() {
  int n = WiFi.scanNetworks();
  String o = "[";
  for (int i = 0; i < n && i < 20; i++) {
    if (i) o += ',';
    o += "{\"s\":";
    jsonStr(o, WiFi.SSID(i));
    o += ",\"r\":" + String(WiFi.RSSI(i)) + ",\"a\":" + String(WiFi.encryptionType(i) != WIFI_AUTH_OPEN ? 1 : 0) + "}";
  }
  o += "]";
  WiFi.scanDelete();
  server.send(200, "application/json", o);
}

void setupSalvar() {
  String ssid = server.arg("ssid"), wpass = server.arg("wpass"), u = server.arg("u"), p = server.arg("p");
  ssid.trim();
  u.trim();
  if (!ssid.length() || !u.length() || p.length() < 6) {
    server.send(400, "text/plain; charset=utf-8", "Preencha a rede, o usuário e uma senha com 6+ caracteres. Volte e tente de novo.");
    return;
  }
  String salt = hexAleatorio(16);
  mem.putString("ssid", ssid);
  mem.putString("wpass", wpass);
  mem.putString("user", u);
  mem.putString("salt", salt);
  mem.putString("hash", hashSenha(p, salt));
  server.send_P(200, "text/html; charset=utf-8", PAGINA_SETUP_OK);
  delay(1500);
  ESP.restart();
}

// ==================== Tela (OLED) ====================
// Janela estilo Win9x: barra de titulo invertida com os botoes _ [] x
void moldura(const char *titulo, int pos = -1) {
  tela.drawFrame(0, 0, 128, 64);
  tela.drawBox(0, 0, 128, 10);
  tela.setDrawColor(0);
  tela.setFont(F_TITULO);
  tela.drawUTF8(3, 8, titulo);
  for (int i = 0; i < 3; i++) {
    int x = 103 + i * 8;
    tela.setDrawColor(1);
    tela.drawBox(x, 1, 7, 8);
    tela.setDrawColor(0);
    if (i == 0) tela.drawHLine(x + 1, 6, 4);
    if (i == 1) tela.drawFrame(x + 1, 2, 5, 5);
    if (i == 2) { tela.drawLine(x + 1, 2, x + 5, 6); tela.drawLine(x + 5, 2, x + 1, 6); }
  }
  tela.setDrawColor(1);
  // barra de rolagem com a posicao da janela
  if (pos >= 0) {
    tela.drawVLine(121, 10, 54);
    for (int y = 12; y < 62; y += 2) tela.drawPixel(124, y);
    int ty = 11 + pos * (51 - 8) / (N_JANELAS - 1);
    tela.drawBox(122, ty, 6, 9);
    tela.setDrawColor(0);
    tela.drawHLine(123, ty + 4, 4);
    tela.setDrawColor(1);
  }
}

// Quebra texto UTF-8 em linhas de ate n caracteres
int quebraLinhas(const String &s, String linhas[], int maxLinhas, int n) {
  int nl = 0;
  String atual, palavra;
  auto cps = [](const String &x) { int c = 0; for (unsigned i = 0; i < x.length(); i++) if (((uint8_t)x[i] & 0xC0) != 0x80) c++; return c; };
  String t = s + " ";
  for (unsigned i = 0; i < t.length() && nl < maxLinhas; i++) {
    char c = t[i];
    if (c == ' ') {
      if (cps(atual) + cps(palavra) + (atual.length() ? 1 : 0) > n) {
        if (atual.length()) { linhas[nl++] = atual; atual = ""; }
        while (cps(palavra) > n && nl < maxLinhas) {  // palavra gigante
          int corte = 0, cp = 0;
          for (unsigned k = 0; k < palavra.length(); k++) {
            if (((uint8_t)palavra[k] & 0xC0) != 0x80) { if (cp == n) { corte = k; break; } cp++; }
          }
          linhas[nl++] = palavra.substring(0, corte);
          palavra = palavra.substring(corte);
        }
      }
      if (nl >= maxLinhas) break;
      if (atual.length()) atual += ' ';
      atual += palavra;
      palavra = "";
    } else {
      palavra += c;
    }
  }
  if (atual.length() && nl < maxLinhas) linhas[nl++] = atual;
  return nl;
}

int naoLidos() {
  int n = 0;
  for (int i = 0; i < nRecados; i++) if (!recados[i].lido) n++;
  return n;
}

void iconeWifi(int x, int y) {  // 4 barrinhas
  int r = WiFi.RSSI();
  int b = !WiFi.isConnected() ? 0 : r > -55 ? 4 : r > -65 ? 3 : r > -75 ? 2 : 1;
  for (int i = 0; i < 4; i++) {
    int h = 2 + i * 2;
    if (i < b) tela.drawBox(x + i * 3, y - h, 2, h);
    else tela.drawPixel(x + i * 3, y - 1);
  }
}

void desenhaInicio() {
  moldura("GVOXX HUB", J_INICIO);
  time_t t = agora();
  tela.setFont(F_RELOGIO);
  String h = hhmm(t);
  tela.drawStr((120 - tela.getStrWidth(h.c_str())) / 2, 40, h.c_str());
  tela.setFont(F_TITULO);
  if (temHora()) {
    struct tm tm;
    localtime_r(&t, &tm);
    const char *dias[] = { "DOM", "SEG", "TER", "QUA", "QUI", "SEX", "SAB" };
    char b[20];
    snprintf(b, sizeof(b), "%s %02d/%02d", dias[tm.tm_wday], tm.tm_mday, tm.tm_mon + 1);
    tela.drawStr(4, 50, b);
  }
  // "bandeja" de status, como a do canto da barra de tarefas
  tela.drawHLine(1, 53, 120);
  iconeWifi(4, 62);
  tela.drawStr(19, 62, !netConhecida ? "NET ?" : netOk ? "NET OK" : "S/NET");
  int n = naoLidos();
  if (n) {
    char b[8];
    snprintf(b, sizeof(b), "\xE2\x9C\x89%d", n);  // envelope
    tela.setFont(u8g2_font_6x12_t_symbols);
    tela.drawUTF8(56, 63, b);
    tela.setFont(F_TITULO);
  }
  tela.drawStr(80, 62, pcOn ? "PC:ON" : "PC:--");
}

void desenhaRecados() {
  moldura("RECADOS.TXT", J_RECADOS);
  tela.setFont(F_TEXTO);
  if (!nRecados) {
    tela.drawUTF8(6, 30, "Nenhum recado.");
    tela.setFont(F_TITULO);
    tela.drawStr(6, 46, "Mande pelo celular");
    return;
  }
  int n = naoLidos();
  char b[32];
  snprintf(b, sizeof(b), "%d recado%s, %d novo%s", nRecados, nRecados > 1 ? "s" : "", n, n == 1 ? "" : "s");
  tela.setFont(F_TITULO);
  tela.drawStr(4, 20, b);
  String l[2];
  int nl = quebraLinhas(recados[0].texto, l, 2, 19);
  tela.setFont(F_TEXTO);
  for (int i = 0; i < nl; i++) tela.drawUTF8(4, 33 + i * 11, l[i].c_str());
  tela.setFont(F_TITULO);
  tela.drawStr(4, 61, "[OK] abrir");
}

void desenhaLerRecado() {
  if (recadoSel >= nRecados) recadoSel = 0;
  Recado &r = recados[recadoSel];
  char tit[24];
  snprintf(tit, sizeof(tit), "RECADO %d/%d %s", recadoSel + 1, nRecados, hhmm(r.quando).c_str());
  moldura(tit);
  String l[12];
  int nl = quebraLinhas(r.texto, l, 12, 20);
  int vis = 3;
  int topo = nl > vis ? (millis() / 2000) % (nl - vis + 1) : 0;  // rola sozinho
  tela.setFont(F_TEXTO);
  for (int i = 0; i < vis && topo + i < nl; i++) tela.drawUTF8(3, 22 + i * 11, l[topo + i].c_str());
  tela.drawHLine(1, 53, 126);
  tela.setFont(F_TITULO);
  if (r.resp >= 0) tela.drawUTF8(3, 62, (String("Resp: ") + RESPOSTAS[r.resp]).c_str());
  else tela.drawStr(3, 62, "[OK] responder");
}

void desenhaResponder() {
  moldura("RESPONDER");
  tela.setFont(F_TEXTO);
  for (int i = 0; i < N_RESPOSTAS; i++) {
    int y = 22 + i * 11;
    if (i == cursor) {
      tela.drawBox(3, y - 9, 122, 11);
      tela.setDrawColor(0);
    }
    tela.drawUTF8(8, y, RESPOSTAS[i]);
    tela.setDrawColor(1);
  }
}

void desenhaPC() {
  moldura("MEU PC", J_PC);
  // monitor de tubo em pixel art
  tela.drawRFrame(6, 16, 30, 22, 2);
  tela.drawFrame(9, 19, 24, 16);
  if (pcOn) for (int y = 21; y < 33; y += 3) tela.drawHLine(11, y, 8 + (y * 7) % 12);
  tela.drawBox(17, 38, 8, 3);
  tela.drawHLine(12, 41, 18);
  tela.setFont(F_TEXTO);
  tela.drawUTF8(42, 24, limpaTexto(pcNome, 12).c_str());
  tela.setFont(F_PIXEL);
  bool ligando = pcLigandoDesde && millis() - pcLigandoDesde < 120000 && !pcOn;
  tela.drawStr(42, 38, pcOn ? "LIGADO" : ligando ? "BOOT..." : "OFF");
  tela.setFont(F_TITULO);
  if ((uint32_t)pcIp == 0) tela.drawStr(4, 52, "IP nao configurado");
  else if (pcOn) { char b[20]; snprintf(b, sizeof(b), "ping %dms", (int)pcMs); tela.drawStr(42, 48, b); }
  tela.drawStr(4, 61, pcMacOk ? "[OK] ligar (WoL)" : "Config. o MAC na web");
}

void desenhaConfirmaPC() {
  moldura("CONFIRMAR");
  tela.setFont(F_PIXEL);
  tela.drawStr(8, 28, "LIGAR O PC?");
  tela.setFont(F_TITULO);
  tela.drawFrame(10, 40, 46, 14);
  tela.drawStr(20, 50, "OK=SIM");
  tela.drawFrame(66, 40, 52, 14);
  tela.drawStr(70, 50, "LONGO=NAO");
}

void desenhaPomo() {
  moldura("POMODORO.EXE", J_POMO);
  uint32_t s = pomoFase ? pomoRestaMs() / 1000 : focoMin * 60;
  char b[8];
  snprintf(b, sizeof(b), "%02lu:%02lu", s / 60, s % 60);
  tela.setFont(F_RELOGIO);
  if (!(pomoPausado && (millis() / 500) % 2)) tela.drawStr((120 - tela.getStrWidth(b)) / 2, 40, b);
  tela.setFont(F_TITULO);
  const char *fase = pomoFase == 0 ? "PARADO" : pomoFase == 1 ? "FOCO" : "PAUSA";
  tela.drawStr(4, 50, fase);
  if (pomoPausado) tela.drawStr(40, 50, "(pausado)");
  // barra de progresso em blocos, estilo instalador
  uint32_t total = (uint32_t)(pomoFase == 2 ? pausaMin : focoMin) * 60;
  int blocos = pomoFase ? (int)((total - s) * 14 / max(total, (uint32_t)1)) : 0;
  tela.drawFrame(3, 53, 116, 9);
  for (int i = 0; i < blocos; i++) tela.drawBox(5 + i * 8, 55, 6, 5);
  if (!pomoFase) { char c[16]; snprintf(c, sizeof(c), "hoje: %d", pomoCiclos); tela.drawStr(70, 50, c); }
}

void desenhaHabitos(bool editando) {
  moldura(editando ? "HABITOS: +1" : "HABITOS", editando ? -1 : J_HABITOS);
  tela.setFont(F_TEXTO);
  for (int h = 0; h < 3; h++) {
    int y = 23 + h * 13;
    if (editando && h == cursor) {
      tela.drawBox(2, y - 10, 118, 12);
      tela.setDrawColor(0);
    }
    tela.drawUTF8(6, y, limpaTexto(habNome[h], 12).c_str());
    char b[8];
    snprintf(b, sizeof(b), "%3d", hab.hoje[h]);
    tela.drawStr(98, y, b);
    tela.setDrawColor(1);
  }
  tela.setFont(F_TITULO);
  if (!editando) tela.drawStr(4, 62, "[OK] marcar");
}

void desenhaRede() {
  moldura("REDE", J_REDE);
  tela.setFont(F_TITULO);
  char b[32];
  tela.drawStr(3, 19, ("IP " + WiFi.localIP().toString()).c_str());
  snprintf(b, sizeof(b), "WiFi %ddBm", (int)WiFi.RSSI());
  tela.drawStr(3, 28, b);
  if (!netConhecida) snprintf(b, sizeof(b), "Internet: testando");
  else if (netOk) snprintf(b, sizeof(b), "Internet: %dms", (int)netMs);
  else snprintf(b, sizeof(b), "Internet: FORA!");
  tela.drawStr(3, 37, b);
  snprintf(b, sizeof(b), "Quedas: %lu  Up %s", (unsigned long)quedas, duracao(millis() / 1000).c_str());
  tela.drawStr(3, 46, b);
  // mini grafico das ultimas 30 amostras
  for (int i = 0; i < 30; i++) {
    uint8_t v = hist[(histPos + N_HIST - 30 + i) % N_HIST];
    int x = 3 + i * 4;
    if (v == 254) continue;
    if (v == 255) { tela.drawBox(x, 50, 3, 12); continue; }
    int h = 1 + min((int)v, 200) * 10 / 200;
    tela.drawBox(x, 62 - h, 3, h);
  }
}

// Protetor de tela: logo quicando, como nos anos 90
float pX = 20, pY = 20, vX = 0.7, vY = 0.45;
void desenhaDescanso() {
  int n = naoLidos();
  String txt = n ? String(n) + " RECADO" + (n > 1 ? "S" : "") : "GVOXX";
  tela.setFont(F_PIXEL);
  int w = tela.getStrWidth(txt.c_str());
  pX += vX;
  pY += vY;
  if (pX < 0 || pX > 128 - w) { vX = -vX; pX = constrain(pX, 0, 128 - w); }
  if (pY < 8 || pY > 63) { vY = -vY; pY = constrain(pY, 8, 63); }
  tela.drawStr((int)pX, (int)pY, txt.c_str());
  // estrelinhas
  randomSeed(millis() / 400);
  for (int i = 0; i < 6; i++) tela.drawPixel(random(128), random(64));
}

void desenhaAviso() {
  // caixa de dialogo com "!" no meio da tela
  tela.setDrawColor(0);
  tela.drawBox(8, 12, 112, 42);
  tela.setDrawColor(1);
  tela.drawFrame(8, 12, 112, 42);
  tela.drawFrame(9, 13, 110, 40);
  tela.drawDisc(24, 32, 8);
  tela.setDrawColor(0);
  tela.drawBox(23, 26, 3, 7);
  tela.drawBox(23, 35, 3, 2);
  tela.setDrawColor(1);
  tela.setFont(F_TITULO);
  int i = avisoTexto.indexOf('\n');
  String a = i < 0 ? avisoTexto : avisoTexto.substring(0, i);
  String b = i < 0 ? "" : avisoTexto.substring(i + 1);
  tela.drawUTF8(38, 30, a.c_str());
  tela.drawUTF8(38, 42, b.c_str());
}

void desenha() {
  tela.clearBuffer();
  if (modo == M_DESCANSO) desenhaDescanso();
  else if (modo == M_LER_RECADO) desenhaLerRecado();
  else if (modo == M_RESPONDER) desenhaResponder();
  else if (modo == M_HABITO) desenhaHabitos(true);
  else if (modo == M_CONFIRMA_PC) desenhaConfirmaPC();
  else {
    switch (janela) {
      case J_INICIO: desenhaInicio(); break;
      case J_RECADOS: desenhaRecados(); break;
      case J_PC: desenhaPC(); break;
      case J_POMO: desenhaPomo(); break;
      case J_HABITOS: desenhaHabitos(false); break;
      case J_REDE: desenhaRede(); break;
    }
  }
  if ((int32_t)(avisoAte - millis()) > 0 && modo != M_DESCANSO) desenhaAviso();
  tela.sendBuffer();
  bool inverte = (int32_t)(piscaAte - millis()) > 0 && (millis() / 250) % 2;
  static bool invertida = false;
  if (inverte != invertida) {
    tela.sendF("c", inverte ? 0xA7 : 0xA6);
    invertida = inverte;
  }
}

// Tela de BIOS do boot
String bootLinhas[7];
int nBoot = 0;
void boot(const String &l, bool substitui = false) {
  if (substitui && nBoot) nBoot--;
  if (nBoot == 7) { for (int i = 0; i < 6; i++) bootLinhas[i] = bootLinhas[i + 1]; nBoot = 6; }
  bootLinhas[nBoot++] = l;
  tela.clearBuffer();
  tela.setFont(F_TITULO);
  for (int i = 0; i < nBoot; i++) tela.drawUTF8(0, 8 + i * 9, bootLinhas[i].c_str());
  if ((millis() / 300) % 2) tela.drawBox(tela.getUTF8Width(bootLinhas[nBoot - 1].c_str()) + 1, 1 + (nBoot - 1) * 9, 4, 7);
  tela.sendBuffer();
  Serial.println("[BOOT] " + l);
}

// ==================== Botoes ====================
Evento lerBotao(Botao &b) {
  bool baixo = digitalRead(b.pino) == LOW;
  uint32_t t = millis();
  if (baixo && !b.apertado) {
    if (t - b.desde < 40) return NADA;  // debounce
    b.apertado = true;
    b.longo = false;
    b.desde = t;
  } else if (baixo && b.apertado && !b.longo && t - b.desde >= 600) {
    b.longo = true;
    return LONGO;
  } else if (!baixo && b.apertado) {
    b.apertado = false;
    bool foiCurto = !b.longo && t - b.desde >= 40;
    b.desde = t;
    if (foiCurto) return CURTO;
  }
  return NADA;
}

void trataBotoes() {
  Evento eSobe = lerBotao(botoes[0]), eDesce = lerBotao(botoes[1]), eOk = lerBotao(botoes[2]);
  if (eSobe == NADA && eDesce == NADA && eOk == NADA) return;
  ultimaAtividade = millis();
  if (modo == M_DESCANSO) { modo = M_JANELAS; return; }  // o toque que acorda e ignorado
  if ((int32_t)(avisoAte - millis()) > 0) { avisoAte = millis(); return; }  // fecha o aviso
  bool sobe = eSobe == CURTO, desce = eDesce == CURTO, okC = eOk == CURTO, okL = eOk == LONGO;

  switch (modo) {
    case M_JANELAS:
      if (sobe) janela = (janela + N_JANELAS - 1) % N_JANELAS;
      if (desce) janela = (janela + 1) % N_JANELAS;
      if (okC) {
        switch (janela) {
          case J_INICIO:
            chamadoEm = agora() ? agora() : 1;
            versaoEvento++;
            avisar("CHAMADO\nenviado ao celular!");
            break;
          case J_RECADOS:
            if (nRecados) { recadoSel = 0; modo = M_LER_RECADO; recados[0].lido = true; salvaRecados(); }
            break;
          case J_PC:
            if (pcMacOk) modo = M_CONFIRMA_PC;
            else avisar("SEM MAC\nconfigure na web");
            break;
          case J_POMO: pomoAlternar(); break;
          case J_HABITOS: cursor = 0; modo = M_HABITO; break;
          case J_REDE: if (tarefaRedeH) xTaskNotifyGive(tarefaRedeH); avisar("TESTANDO\na rede..."); break;
        }
      }
      if (okL && janela == J_POMO) { pomoZerar(); avisar("POMODORO\nzerado"); }
      break;

    case M_LER_RECADO:
      if (sobe || desce) {
        recadoSel = (recadoSel + (desce ? 1 : nRecados - 1)) % max(nRecados, 1);
        recados[recadoSel].lido = true;
        salvaRecados();
      }
      if (okC) { cursor = 0; modo = M_RESPONDER; }
      if (okL) modo = M_JANELAS;
      break;

    case M_RESPONDER:
      if (sobe) cursor = (cursor + N_RESPOSTAS - 1) % N_RESPOSTAS;
      if (desce) cursor = (cursor + 1) % N_RESPOSTAS;
      if (okC) {
        recados[recadoSel].resp = cursor;
        salvaRecados();
        versaoEvento++;
        modo = M_LER_RECADO;
        avisar(String("RESPOSTA\n") + RESPOSTAS[cursor] + " enviada");
      }
      if (okL) modo = M_LER_RECADO;
      break;

    case M_HABITO:
      if (sobe) cursor = (cursor + 2) % 3;
      if (desce) cursor = (cursor + 1) % 3;
      if (okC) {
        confereDia();
        if (hab.hoje[cursor] < 999) hab.hoje[cursor]++;
        salvaHabitos();
        avisar(limpaTexto(habNome[cursor], 12) + "\n+1 (hoje " + hab.hoje[cursor] + ")", 1200);
      }
      if (okL) modo = M_JANELAS;
      break;

    case M_CONFIRMA_PC:
      if (okC) { modo = M_JANELAS; avisar(ligarPC() ? "WAKE-ON-LAN\nenviado!" : "FALHOU\nsem Wi-Fi?"); }
      if (okL || sobe || desce) modo = M_JANELAS;
      break;

    default: break;
  }
}

// ==================== Inicializacao ====================
// Senha aleatoria de 10 caracteres, sem letras/numeros que se confundem (0/O, 1/l/I)
String senhaAleatoria() {
  const char *abc = "abcdefghjkmnpqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ23456789";
  int n = strlen(abc);
  String s;
  for (int i = 0; i < 10; i++) s += abc[esp_random() % n];
  return s;
}

void iniciaSetup() {
  modoSetup = true;
  WiFi.mode(WIFI_AP_STA);
  apSenha = senhaAleatoria();  // depois de ligar o radio: o esp_random fica realmente aleatorio
  WiFi.softAP(AP_NOME, apSenha.c_str());
  delay(200);
  IPAddress ip = WiFi.softAPIP();
  dns.start(53, "*", ip);
  server.on("/", HTTP_GET, setupRaiz);
  server.on("/scan", HTTP_GET, setupScan);
  server.on("/salvar", HTTP_POST, setupSalvar);
  server.onNotFound([ip]() { redireciona("http://" + ip.toString() + "/"); });
  server.begin();
  Serial.printf("[SETUP] Wi-Fi %s / senha %s / http://%s\n", AP_NOME, apSenha.c_str(), ip.toString().c_str());
}

void desenhaSetup() {
  tela.clearBuffer();
  moldura("INSTALACAO");
  tela.setFont(F_TITULO);
  tela.drawStr(3, 19, "1. Conecte no Wi-Fi:");
  tela.drawStr(9, 28, AP_NOME);
  tela.drawStr(9, 37, ("senha: " + apSenha).c_str());
  tela.drawStr(3, 47, "2. Abra no navegador:");
  tela.drawStr(9, 56, ("http://" + WiFi.softAPIP().toString()).c_str());
  if ((millis() / 500) % 2) tela.drawBox(118, 56, 4, 2);
  tela.sendBuffer();
}

void setup() {
  Serial.begin(115200);
  for (auto &b : botoes) pinMode(b.pino, INPUT_PULLUP);
  Wire.begin(5, 4);  // SDA, SCL
  tela.begin();
  tela.setContrast(200);
  memset(hist, 254, sizeof(hist));
  memset(sessoes, 0, sizeof(sessoes));

  boot("GVOXX BIOS v1.990");
  delay(300);
  boot("CPU ESP32 @" + String(getCpuFrequencyMhz()) + "MHz");
  delay(250);
  boot("Memoria " + String(ESP.getFreeHeap() / 1024) + "K OK");
  delay(250);

  mem.begin("hub", false);
  carregaConfig();

  bool forcaSetup = digitalRead(BT_SOBE) == LOW && digitalRead(BT_DESCE) == LOW;
  if (forcaSetup || cfgSsid.isEmpty() || cfgHash.isEmpty()) {
    boot(forcaSetup ? "Sobe+Desce: instalar" : "Sem config: instalar");
    delay(800);
    iniciaSetup();
    return;
  }

  boot("WiFi: " + limpaTexto(cfgSsid, 14));
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.setAutoReconnect(true);
  WiFi.begin(cfgSsid.c_str(), cfgWpass.c_str());
  uint32_t ini = millis();
  int pontos = 0;
  boot("Conectando");
  while (!WiFi.isConnected() && millis() - ini < 20000) {
    delay(300);
    boot("Conectando" + String("......").substring(0, ++pontos % 7), true);
  }
  if (WiFi.isConnected()) {
    boot("IP " + WiFi.localIP().toString(), true);
  } else {
    boot("Sem WiFi! tentando...", true);
    boot("(Sobe+Desce ao ligar");
    boot(" = trocar a rede)");
    delay(2500);
  }

  configTime(FUSO, 0, "a.st1.ntp.br", "pool.ntp.org");
  MDNS.begin(HOSTNAME);
  MDNS.addService("http", "tcp", 80);
  configuraRotas();
  server.begin();
  xTaskCreatePinnedToCore(tarefaRede, "rede", 4096, nullptr, 1, &tarefaRedeH, 0);
  boot("http://" HOSTNAME ".local");
  delay(1200);
  ultimaAtividade = millis();
}

void loop() {
  if (modoSetup) {
    dns.processNextRequest();
    server.handleClient();
    desenhaSetup();
    delay(10);
    return;
  }
  server.handleClient();
  trataBotoes();
  pomoTick();
  static uint32_t ultimoDia = 0;
  if (millis() - ultimoDia > 30000) { ultimoDia = millis(); confereDia(); }
  if (modo != M_DESCANSO && millis() - ultimaAtividade > DESCANSO_MS) modo = M_DESCANSO;
  static uint32_t ultimoQuadro = 0;
  if (millis() - ultimoQuadro >= 40) { ultimoQuadro = millis(); desenha(); }
  delay(2);
}
