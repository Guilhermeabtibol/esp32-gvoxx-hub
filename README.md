# Gvoxx Hub

Central caseira feita com um **ESP32 com tela OLED e 3 botões**, controlada por uma **página web com login e senha** que abre no celular, inclusive de fora de casa pelo **Tailscale**. O visual inteiro é **anos 90**: tela de BIOS, janelinhas estilo Windows 95 no OLED e uma página com cara de Geocities.

<p align="center">
  <img src="docs/hub.png" width="300" alt="Página principal do Gvoxx Hub">
  &nbsp;&nbsp;
  <img src="docs/login.png" width="300" alt="Tela de login">
</p>

---

## Sumário

1. [O que ele faz](#1-o-que-ele-faz)
2. [Hardware](#2-hardware)
3. [Como usar os botões](#3-como-usar-os-botões)
4. [Programas necessários](#4-programas-necessários)
5. [Gravar o firmware](#5-gravar-o-firmware)
6. [Primeira configuração](#6-primeira-configuração)
7. [Acesso de fora de casa (Tailscale)](#7-acesso-de-fora-de-casa-tailscale)
8. [Ligar o PC à distância (Wake-on-LAN)](#8-ligar-o-pc-à-distância-wake-on-lan)
9. [Segurança](#9-segurança)
10. [Como o código funciona](#10-como-o-código-funciona)
11. [Problemas comuns](#11-problemas-comuns)

---

## 1. O que ele faz

| Função | No aparelho (tela + botões) | No celular (página web) |
|---|---|---|
| **Início** | Relógio grande, data, sinal do Wi-Fi, internet, recados novos e PC ligado | Hora e ícones de status na barra de tarefas |
| **Chamado** | **OK** na tela inicial chama você no celular | Caixa "Chamado!" com som e vibração |
| **Recados** | Lê o recado e responde **Sim / Não / Me liga / Visto** | Escreve recados, vê se foram lidos e a resposta, apaga |
| **Meu PC** | Mostra se o PC está ligado e liga ele (Wake-on-LAN) | Botão "Ligar PC" e status ao vivo |
| **Pomodoro** | Inicia, pausa e zera o ciclo de foco/pausa | Contagem regressiva, barra de progresso, ciclos do dia e aviso no fim |
| **Hábitos** | Marca +1 em até 3 hábitos (água, remédio, exercício...) | Botões +/- e gráfico dos últimos 7 dias |
| **Rede** | IP, sinal, latência da internet, quedas e mini gráfico | Gráfico das últimas 2 horas, contagem de quedas e sinal |
| **Painel de Controle** | | Configura PC, hábitos e tempos do Pomodoro, troca a senha, atualiza o firmware e troca o Wi-Fi |

Extras:

- **Tela de BIOS** ao ligar, como um PC antigo.
- **Protetor de tela** com o logo quicando depois de 2 minutos parado. Se houver recado novo, ele mostra "1 RECADO".
- **Atualização de firmware pela própria página**: depois da primeira gravação, não precisa mais de cabo USB.
- Na página: letreiro correndo, contador de visitantes, faixa "em construção", menu **Iniciar** e janelas que minimizam e fecham. O estado das janelas fica salvo no navegador.

---

## 2. Hardware

**Placa:** HW-724, um ESP32-WROOM-32 com OLED 0,96" embutido, micro USB e conversor CP2102. É equivalente à WeMos LOLIN32 OLED.

| Item | Pino |
|---|---|
| Tela SSD1306 128x64 (I2C, endereço `0x3C`) | SDA = **5**, SCL = **4** (já ligados na placa) |
| Botão **Sobe** (▲) | **15** |
| Botão **Desce** (▼) | **13** |
| Botão **OK** | **14** |

Cada botão vai **do pino ao GND**, sem resistor. O código usa `INPUT_PULLUP`, então apertado = LOW.

```
GPIO 15 ──[ Sobe  ]──┐
GPIO 13 ──[ Desce ]──┼── GND
GPIO 14 ──[ OK    ]──┘
```

**Cuidados:**
- Não use os pinos SD1, CM, SO e CL, que são da memória flash, nem os pinos 4 e 5, que são da tela.
- Na protoboard, nunca encaixe a fileira de pinos da placa nos trilhos de alimentação (+/−). Isso põe todos os pinos em curto.
- O ESP32 **só conecta em Wi-Fi de 2,4 GHz**.

Para usar no dia a dia, basta deixar a placa ligada em um carregador de celular pela micro USB.

---

## 3. Como usar os botões

| Botão | Nas janelas | Dentro de uma janela (recado, hábitos...) |
|---|---|---|
| **▲ / ▼** | Troca de janela | Move o cursor ou passa o item |
| **OK** (toque) | Faz a ação da janela | Confirma |
| **OK** (segurar 0,6 s) | Ação alternativa (no Pomodoro, zera) | Volta |

O que o **OK** faz em cada janela:

- **Início:** manda um "chamado" para o celular.
- **Recados:** abre o recado mais novo. ▲/▼ passam entre os recados, **OK** abre as respostas e **OK** de novo envia a escolhida.
- **Meu PC:** pede confirmação. Um segundo **OK** liga o PC.
- **Pomodoro:** inicia, pausa ou continua. Segurar zera.
- **Hábitos:** entra na lista. ▲/▼ escolhem o hábito e **OK** soma +1.
- **Rede:** testa a internet na hora.

Qualquer botão acorda o protetor de tela. Esse toque é ignorado, para não disparar nada sem querer.

**Ligar segurando ▲ e ▼** apaga a configuração de Wi-Fi e login e volta para a instalação. Use isso se esquecer a senha ou trocar de rede.

---

## 4. Programas necessários

- **Arduino IDE 2** com o pacote de placas **esp32 da Espressif, versão 4.0.0** (ou o `arduino-cli`).
- Biblioteca **U8g2**, instalada pelo gerenciador de bibliotecas.
- Todo o resto (`WiFi`, `WebServer`, `DNSServer`, `ESPmDNS`, `Preferences`, `Update` e `Hash`) já vem no pacote esp32.
- No Linux, o usuário precisa estar no grupo `dialout` para acessar a porta serial.

---

## 5. Gravar o firmware

### Pela Arduino IDE

1. Abra `gvoxx_hub/gvoxx_hub.ino`. O nome da pasta e o do `.ino` precisam ser iguais.
2. **Ferramentas → Placa:** `ESP32 Dev Module`.
3. **Ferramentas → Partition Scheme:** `Minimal SPIFFS (1.9MB APP with OTA)`. Essa partição é necessária para a atualização pela web funcionar.
4. **Ferramentas → Porta:** a porta da placa (no Linux, normalmente `/dev/ttyUSB0`).
5. Clique em **Carregar**.

### Pelo terminal (`arduino-cli`)

```bash
arduino-cli compile --fqbn esp32:esp32:esp32:PartitionScheme=min_spiffs gvoxx_hub
arduino-cli upload  --fqbn esp32:esp32:esp32:PartitionScheme=min_spiffs -p /dev/ttyUSB0 gvoxx_hub
```

> Se você usa a Arduino IDE 2 em Flatpak, o `arduino-cli` vem dentro dela, em
> `/var/lib/flatpak/app/cc.arduino.IDE2/x86_64/stable/active/files/arduino-ide/resources/app/lib/backend/resources/arduino-cli`.

### Atualizar pela página (sem cabo)

1. Gere o arquivo `.bin`:
   ```bash
   arduino-cli compile --fqbn esp32:esp32:esp32:PartitionScheme=min_spiffs --output-dir build gvoxx_hub
   ```
2. Na página, abra **Painel de Controle → Atualizar firmware**, escolha `build/gvoxx_hub.ino.bin` e clique em **Enviar firmware**.
3. O Hub reinicia sozinho com a versão nova. As configurações, recados e hábitos continuam salvos.

---

## 6. Primeira configuração

Na primeira vez que liga, o Hub não conhece sua rede. Ele cria uma rede Wi-Fi própria para a configuração, e a tela mostra os dados dela.

1. No celular, conecte no Wi-Fi **`GvoxxHub-Setup`** usando a **senha que aparece na tela** do Hub.
2. A página do **Assistente de Instalação** abre sozinha. Se não abrir, acesse `http://192.168.4.1`.
3. Escolha a sua rede de casa na lista (ou digite o nome) e a senha dela.
4. Crie o **usuário e a senha do Hub**. A senha precisa ter 6 ou mais caracteres e é ela que protege a página.
5. Clique em **Concluir**. O Hub reinicia e conecta na sua rede.
6. Durante o boot, a tela de BIOS mostra o **IP** que o Hub recebeu. Ele também aparece na janela **REDE**.
7. Volte o celular para o seu Wi-Fi normal e abra `http://<IP-DO-HUB>`, ou `http://gvoxxhub.local` (nem todo celular entende endereços `.local`).

> **Dica:** reserve um IP fixo para o Hub nas configurações do seu roteador (DHCP estático / reserva de endereço). Assim o endereço nunca muda.

A senha da rede de instalação é **sorteada pelo próprio Hub** (10 caracteres aleatórios) toda vez que ele entra nesse modo, e só aparece na tela dele. Não existe senha fixa no código. Essa rede só existe enquanto o Hub não está configurado. Seu login de verdade é o que você cria no passo 4.

---

## 7. Acesso de fora de casa (Tailscale)

O Tailscale não roda no ESP32: o chip não tem memória suficiente para ele. A solução é ter **um aparelho sempre ligado em casa** com Tailscale instalado (um PC, um Raspberry Pi ou um roteador compatível) fazendo a ponte:

```
Celular (Tailscale) ──► Aparelho em casa (Tailscale) ──► Gvoxx Hub (Wi-Fi de casa)
```

Há duas formas de fazer a ponte. Escolha uma.

### Opção A: `tailscale serve` (recomendada, com HTTPS)

No aparelho que fica ligado:

```bash
sudo tailscale serve --bg http://<IP-DO-HUB>:80
tailscale serve status
```

O segundo comando mostra um endereço como `https://<nome-da-maquina>.<sua-tailnet>.ts.net`. Abra esse endereço no celular com o Tailscale ligado. A conexão fica criptografada até a ponte.

### Opção B: subnet router (acesso à rede de casa inteira)

```bash
sudo tailscale up --advertise-routes=<faixa-da-sua-rede>/24
```

Aprove a rota no painel de administração do Tailscale. Depois disso, o celular abre `http://<IP-DO-HUB>` direto, de qualquer lugar.

> Se o aparelho da ponte desligar, o acesso de fora para de funcionar. Dentro de casa, a página continua acessível normalmente.

---

## 8. Ligar o PC à distância (Wake-on-LAN)

O Hub manda o "pacote mágico" na rede local, e o PC liga. Para isso funcionar:

1. **BIOS/UEFI do PC:** ative **Wake on LAN** (às vezes o nome é "Power On by PCI-E" ou "Resume by LAN").
2. **Sistema operacional:**
   - Linux: `sudo ethtool -s <interface> wol g`, ou ative "Wake on LAN" na conexão do NetworkManager.
   - Windows: Gerenciador de Dispositivos → placa de rede → **Gerenciamento de energia** → permitir que o dispositivo ligue o computador. Desative também a "Inicialização rápida".
3. O PC precisa estar ligado na rede **por cabo**. Por Wi-Fi quase nenhum PC liga.
4. Na página do Hub, abra o **Painel de Controle → Meu PC** e preencha:
   - **MAC** da placa de rede (formato `AA:BB:CC:DD:EE:FF`), obrigatório para ligar;
   - **IP** do PC, opcional, usado para mostrar se ele está ligado (o Hub faz *ping*).

---

## 9. Segurança

- **Senha:** nunca é guardada em texto. O Hub guarda um hash **PBKDF2-HMAC-SHA256** com *salt* aleatório na memória flash.
- **Sessão:** depois do login, o navegador recebe um *token* aleatório num cookie `HttpOnly` e `SameSite=Strict`, válido por 7 dias. Reiniciar o Hub derruba todas as sessões, e trocar a senha também.
- **Força bruta:** depois de 5 senhas erradas seguidas, o login fica bloqueado por 5 minutos.
- **Atualização de firmware:** só é aceita de quem está logado.
- **Sem senha fixa:** a rede de instalação usa uma senha aleatória, gerada pela placa e mostrada só na tela.
- **Sem dados no código:** nome da rede, senha do Wi-Fi, usuário e senha do Hub são digitados na instalação e ficam só na memória da placa.
- **HTTPS:** o Hub fala HTTP dentro da rede de casa. Para acesso externo, use o Tailscale, que criptografa todo o caminho.

> ⚠️ **Não abra portas no roteador** para o Hub. Ele não foi feito para ficar exposto direto na internet.

---

## 10. Como o código funciona

```
gvoxx_hub/
├── gvoxx_hub.ino   firmware: tela, botões, servidor web, login, rede
└── web.h           páginas HTML/CSS/JS (login, instalação e hub), gravadas na flash
docs/               imagens deste README
```

### Partes principais

| Parte | O que faz |
|---|---|
| `setup()` | Mostra a tela de BIOS, carrega a configuração e decide entre o **modo instalação** (ponto de acesso + portal cativo) e o **modo normal** (conecta no Wi-Fi) |
| `loop()` | Atende a página web, lê os botões, cuida do Pomodoro e desenha a tela a cada 40 ms |
| `tarefaRede()` | Tarefa separada (núcleo 0) que a cada 30 s faz *ping* na internet (1.1.1.1 / 8.8.8.8) e no PC, conta quedas e guarda uma amostra por minuto para o gráfico |
| `moldura()` | Desenha a janela estilo Win9x no OLED: barra de título, botões `_ □ ×` e barra de rolagem |
| `trataBotoes()` | Detecta toque curto e longo, com *debounce*, e faz a ação conforme a janela |
| `Preferences` (namespace `hub`) | Guarda Wi-Fi, login, configurações, recados, hábitos e contador de visitas. Tudo sobrevive a reinícios e atualizações |

### API da página

Todas as rotas `/api/*` exigem login. Sem login, a resposta é `401`.

| Método | Rota | Uso |
|---|---|---|
| `GET` | `/` | Página de login ou o hub, conforme a sessão |
| `POST` | `/login` · `GET /sair` | Entrar e sair |
| `GET` | `/api/estado` | JSON com tudo: hora, rede, PC, Pomodoro, hábitos, recados |
| `POST` | `/api/recado` · `/api/recado/apagar` | Criar e apagar recado |
| `POST` | `/api/pc/ligar` | Envia o Wake-on-LAN |
| `POST` | `/api/pomo` | `acao=alternar`, `pausa` ou `zerar` |
| `POST` | `/api/habito` | `i=0..2`, `d=1` ou `-1` |
| `POST` | `/api/config` · `/api/senha` | Salvar configurações e trocar a senha |
| `POST` | `/api/reiniciar` · `/api/wifi` | Reiniciar e voltar para a instalação |
| `POST` | `/update` | Envio do firmware (`.bin`) |

A página consulta `/api/estado` a cada 3 segundos. O Pomodoro conta direto no navegador entre uma consulta e outra.

### Uso de recursos

- Programa: cerca de 1,2 MB (61% da partição de 1,9 MB). Sobra espaço para a atualização pela web.
- RAM: cerca de 57 KB em variáveis globais. Sobram mais de 180 KB livres em uso.

---

## 11. Problemas comuns

| Problema | Causa provável | Solução |
|---|---|---|
| Não aparece a rede `GvoxxHub-Setup` | O Hub já está configurado | Ligue segurando ▲ e ▼ |
| Tela de BIOS mostra "Sem WiFi!" | Senha errada ou rede de 5 GHz | Refaça a instalação (▲ + ▼ ao ligar) e escolha uma rede de 2,4 GHz |
| Relógio mostra `--:--` | Ainda não sincronizou a hora pela internet | Espere alguns segundos depois de conectar |
| "Usuário ou senha incorretos" | Senha errada | Depois de 5 erros, espere 5 minutos. Se esqueceu, refaça a instalação |
| `gvoxxhub.local` não abre | O celular não resolve endereços `.local` | Use o IP mostrado na janela REDE |
| "Ligar PC" não liga | Wake-on-LAN desativado ou PC no Wi-Fi | Veja a [seção 8](#8-ligar-o-pc-à-distância-wake-on-lan) |
| Sem som no aviso de chamado | O navegador bloqueia som antes do primeiro toque | Toque uma vez em qualquer lugar da página |
| Upload pelo USB dá "port busy" | Monitor Serial aberto | Feche o Monitor Serial da IDE |
| A tela mostra a imagem antiga depois de gravar | O OLED guarda a última imagem | Tire o USB e ligue de novo |
