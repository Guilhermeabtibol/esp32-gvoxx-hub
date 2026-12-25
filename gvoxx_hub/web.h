// Paginas web do Gvoxx Hub (visual anos 90). Ficam na flash (PROGMEM).
#pragma once
#include <pgmspace.h>

// ---------- CSS compartilhado: janelas Win9x + toques de Geocities ----------
#define CSS_RETRO R"=====(
*{box-sizing:border-box}
html{-webkit-text-size-adjust:100%}
body{margin:0;padding:8px 8px 56px;color:#000;font:15px Tahoma,"MS Sans Serif",Verdana,Geneva,sans-serif;
 background:#008080;background-image:radial-gradient(#0a9a9a 1px,transparent 1px);background-size:6px 6px}
.win{background:#c0c0c0;border:2px solid;border-color:#dfdfdf #000 #000 #dfdfdf;box-shadow:inset 1px 1px #fff,inset -1px -1px #808080;
 margin:12px auto;max-width:560px;padding:2px}
.tb{background:linear-gradient(90deg,#000080,#1084d0);color:#fff;font-weight:bold;padding:3px 3px 3px 6px;display:flex;align-items:center;gap:3px;user-select:none}
.tb span{flex:1;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.tb b{width:20px;height:18px;background:#c0c0c0;color:#000;font:bold 12px/1 "Courier New",monospace;display:inline-flex;align-items:center;justify-content:center;
 border:1px solid;border-color:#fff #000 #000 #fff;box-shadow:inset -1px -1px #808080;cursor:pointer}
.tb b:active{border-color:#000 #fff #fff #000}
.bd{padding:10px}
.min .bd{display:none}
.oculta{display:none}
button{font:inherit;color:#000;background:#c0c0c0;border:2px solid;border-color:#fff #000 #000 #fff;box-shadow:inset -1px -1px #808080,inset 1px 1px #dfdfdf;
 padding:6px 14px;min-height:36px;cursor:pointer;margin:2px}
button:active{border-color:#000 #fff #fff #000;box-shadow:inset 1px 1px #808080;padding:7px 13px 5px 15px}
button:disabled{color:#808080;text-shadow:1px 1px #fff}
button:focus-visible{outline:1px dotted #000;outline-offset:-5px}
input,textarea,select{font:inherit;background:#fff;color:#000;border:2px solid;border-color:#808080 #fff #fff #808080;box-shadow:inset 1px 1px #000;
 padding:6px;width:100%;border-radius:0;margin:3px 0 8px}
textarea{resize:vertical}
label{display:block;margin-top:4px}
.sunken{border:2px solid;border-color:#808080 #fff #fff #808080;box-shadow:inset 1px 1px #000;background:#fff;padding:6px}
fieldset{border:2px groove #f0f0f0;margin:10px 0;padding:8px 10px}
legend{padding:0 4px}
.lin{display:flex;align-items:center;gap:6px;flex-wrap:wrap}
.lin .esp{flex:1}
small{color:#333}
.blink{animation:bl 1s steps(1) infinite}
@keyframes bl{50%{visibility:hidden}}
.wordart{font:bold 40px/1.1 Impact,"Arial Black",sans-serif;text-align:center;letter-spacing:2px;margin:8px 0 2px;
 background:linear-gradient(180deg,#ff0 0%,#f80 35%,#f0f 65%,#0ff 100%);-webkit-background-clip:text;background-clip:text;color:transparent;
 -webkit-text-stroke:1.5px #000;filter:drop-shadow(3px 3px 0 #000);transform:skew(-10deg) rotate(-2deg)}
marquee{background:#000;color:#ff0;font:bold 14px "Courier New",monospace;padding:4px 0;border:2px inset #808080;max-width:560px;display:block;margin:0 auto}
.obras{height:12px;max-width:560px;margin:12px auto 4px;background:repeating-linear-gradient(45deg,#000 0 10px,#fc0 10px 20px)}
.rodape{text-align:center;color:#fff;font:13px "Times New Roman",serif;text-shadow:1px 1px #000;max-width:560px;margin:0 auto}
.rodape a{color:#ff0}
.cont span{display:inline-block;background:#000;color:#3f3;font:bold 18px "Courier New",monospace;padding:2px 5px;margin:0 1px;border:1px solid #555;text-shadow:0 0 4px #3f3}
.barra{height:22px;padding:2px;display:flex;gap:2px;overflow:hidden}
.barra i{width:12px;flex:none;background:#000080}
.erro{color:#a00;font-weight:bold}
.icone{font-size:34px;line-height:1}
)====="

// ---------- Login ----------
const char PAGINA_LOGIN[] PROGMEM = R"=====(<!DOCTYPE html>
<html lang="pt-BR"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Gvoxx Hub - Entrar</title><style>)=====" CSS_RETRO R"=====(
.cx{display:flex;gap:14px;align-items:flex-start}
.cx .icone{font-size:44px}
.dir{text-align:right}
</style></head><body>
<div class="wordart">GVOXX HUB</div>
<marquee scrollamount="5">*** BEM-VINDO À CENTRAL GVOXX *** ÁREA RESTRITA *** DIGITE SUA SENHA PARA ENTRAR ***</marquee>
<div class="win" style="max-width:420px;margin-top:28px">
 <div class="tb"><span>Bem-vindo ao Gvoxx Hub</span><b>?</b><b>×</b></div>
 <div class="bd">
  <form method="POST" action="/login">
  <div class="cx">
   <div class="icone">🔑</div>
   <div style="flex:1">
    <p style="margin-top:0">Digite um nome de usuário e uma senha para entrar no Gvoxx Hub.</p>
    <p id="msg" class="erro"></p>
    <label for="u"><u>U</u>suário:</label>
    <input id="u" name="u" autocomplete="username" autocapitalize="none" required>
    <label for="p"><u>S</u>enha:</label>
    <input id="p" name="p" type="password" autocomplete="current-password" required>
   </div>
  </div>
  <div class="dir"><button type="submit" style="min-width:90px">OK</button><button type="reset" style="min-width:90px">Cancelar</button></div>
  </form>
 </div>
</div>
<div class="obras"></div>
<div class="rodape">Melhor visualizado em 800x600 com Netscape Navigator 4.0<br>Feito à mão no Bloco de Notas · © 1999 Gvoxx</div>
<script>
const e=new URLSearchParams(location.search).get('e');
if(e=='1')document.getElementById('msg').textContent='⚠ Usuário ou senha incorretos.';
if(e=='2')document.getElementById('msg').textContent='⛔ Muitas tentativas. Aguarde 5 minutos.';
if(e)history.replaceState(null,'','/');
document.getElementById('u').focus();
</script>
</body></html>)=====";

// ---------- Instalacao (modo ponto de acesso) ----------
const char PAGINA_SETUP[] PROGMEM = R"=====(<!DOCTYPE html>
<html lang="pt-BR"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Instalação do Gvoxx Hub</title><style>)=====" CSS_RETRO R"=====(
.wiz{display:flex;gap:10px}
.lado{width:90px;flex:none;background:linear-gradient(#000080,#1084d0 60%,#008080);color:#fff;font:bold 16px Arial;padding:8px;
 writing-mode:vertical-rl;transform:rotate(180deg);text-align:right}
</style></head><body>
<div class="win" style="margin-top:20px">
 <div class="tb"><span>Assistente de Instalação do Gvoxx Hub</span><b>?</b><b>×</b></div>
 <div class="bd"><div class="wiz">
  <div class="lado">GVOXX HUB 1.990</div>
  <form method="POST" action="/salvar" style="flex:1" onsubmit="return confere()">
   <p style="margin-top:0"><b>Bem-vindo!</b> Este assistente vai conectar o Gvoxx Hub à sua rede e criar seu login.</p>
   <fieldset><legend>1. Rede Wi-Fi (2,4 GHz)</legend>
    <label for="lista">Redes encontradas: <button type="button" onclick="busca()" style="min-height:28px;padding:2px 8px">Procurar</button></label>
    <select id="lista" onchange="if(this.value)ssid.value=this.value"><option value="">procurando...</option></select>
    <label for="ssid">Nome da rede:</label><input id="ssid" name="ssid" required autocapitalize="none">
    <label for="wpass">Senha do Wi-Fi:</label><input id="wpass" name="wpass" type="password" autocomplete="off">
   </fieldset>
   <fieldset><legend>2. Seu login do Hub</legend>
    <label for="u">Usuário:</label><input id="u" name="u" required autocapitalize="none" autocomplete="username">
    <label for="p">Senha (6+ caracteres):</label><input id="p" name="p" type="password" minlength="6" required autocomplete="new-password">
    <label for="p2">Confirme a senha:</label><input id="p2" type="password" minlength="6" required autocomplete="new-password">
   </fieldset>
   <p id="msg" class="erro"></p>
   <div style="text-align:right"><button type="submit">Concluir &gt;</button></div>
  </form>
 </div></div>
</div>
<script>
const $=i=>document.getElementById(i);
function confere(){if($('p').value!=$('p2').value){$('msg').textContent='As senhas não conferem.';return false}return true}
async function busca(){
 $('lista').innerHTML='<option value="">procurando...</option>';
 try{const r=await(await fetch('/scan')).json();
  r.sort((a,b)=>b.r-a.r);
  $('lista').innerHTML='<option value="">- escolha ('+r.length+' redes) -</option>'+r.map(n=>{const s=n.s.replace(/[&<>"]/g,c=>'&#'+c.charCodeAt(0)+';');
   return '<option value="'+s+'">'+s+' ('+n.r+' dBm)'+(n.a?' 🔒':'')+'</option>'}).join('');
 }catch(e){$('lista').innerHTML='<option value="">falhou, tente de novo</option>'}
}
busca();
</script>
</body></html>)=====";

const char PAGINA_SETUP_OK[] PROGMEM = R"=====(<!DOCTYPE html>
<html lang="pt-BR"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Pronto!</title><style>)=====" CSS_RETRO R"=====(</style></head><body>
<div class="win" style="margin-top:30px;max-width:420px">
 <div class="tb"><span>Instalação concluída</span><b>×</b></div>
 <div class="bd" style="display:flex;gap:12px">
  <div class="icone">💾</div>
  <div><p style="margin-top:0"><b>Configurações salvas!</b></p>
  <p>O Gvoxx Hub vai reiniciar e entrar na sua rede. O endereço (IP) aparece na tela do aparelho.</p>
  <p>Volte o celular para o seu Wi-Fi normal e abra o endereço mostrado.</p></div>
 </div>
</div></body></html>)=====";

// ---------- Hub (pagina principal, depois do login) ----------
const char PAGINA_HUB[] PROGMEM = R"=====(<!DOCTYPE html>
<html lang="pt-BR"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#000080"><title>Gvoxx Hub</title><style>)=====" CSS_RETRO R"=====(
.item{border-bottom:1px dotted #808080;padding:6px 2px;display:flex;gap:6px;align-items:flex-start}
.item:last-child{border:0}
.item .t{flex:1;word-break:break-word}
.item button{min-height:30px;padding:2px 8px}
.st{font-size:13px;color:#000080}
.novo{background:#ff0;color:#f00;font:bold 11px Arial;padding:1px 4px;margin-left:4px}
.lcd{background:#000;color:#3f3;font:bold 52px/1 "Courier New",monospace;text-align:center;padding:12px 4px;text-shadow:0 0 8px #3f3;letter-spacing:4px}
.pc{display:flex;gap:14px;align-items:center;margin-bottom:10px}
.crt{width:78px;height:60px;background:#d4d0c8;border:3px solid;border-color:#fff #555 #555 #fff;padding:6px;position:relative}
.crt div{width:100%;height:100%;background:#111;border:2px inset #888}
.crt.on div{background:linear-gradient(#0000a8,#0040ff);box-shadow:0 0 10px #48f inset}
.crt:after{content:"";position:absolute;bottom:-10px;left:25px;width:22px;height:7px;background:#aaa;border:1px solid #555}
.led{display:inline-block;width:10px;height:10px;border-radius:50%;background:#400;border:1px solid #000;vertical-align:middle;margin-right:4px}
.led.on{background:#3f3;box-shadow:0 0 6px #3f3}
.led.wait{background:#fc0;animation:bl .6s steps(1) infinite}
table{width:100%;border-collapse:collapse}
td,th{padding:4px 3px;text-align:left}
th{font-weight:normal;color:#333;font-size:13px}
.mini{display:flex;gap:2px;align-items:flex-end;height:28px}
.mini i{width:7px;background:#000080;display:block}
.mini i.h{background:#008000}
.num{font:bold 22px "Courier New",monospace;text-align:center;min-width:44px}
canvas{width:100%;height:130px;display:block;background:#000;border:2px inset #808080}
.stats{display:grid;grid-template-columns:1fr 1fr;gap:4px 12px;margin-top:8px;font-size:14px}
.taskbar{position:fixed;left:0;right:0;bottom:0;height:44px;background:#c0c0c0;border-top:2px solid #fff;box-shadow:0 -1px #dfdfdf;
 display:flex;align-items:center;gap:4px;padding:3px 4px;z-index:20}
.taskbar .ini{font-weight:bold;display:flex;align-items:center;gap:6px}
.logo{display:inline-grid;grid-template-columns:7px 7px;gap:1px;transform:skew(-8deg)}
.logo i{width:7px;height:6px;display:block}
.tray{margin-left:auto;border:1px solid;border-color:#808080 #fff #fff #808080;padding:5px 8px;font-size:14px;white-space:nowrap}
.menu{position:fixed;left:2px;bottom:44px;background:#c0c0c0;border:2px solid;border-color:#fff #000 #000 #fff;box-shadow:inset -1px -1px #808080;
 z-index:21;display:none;min-width:240px}
.menu.ab{display:flex}
.menu .faixa{background:linear-gradient(0deg,#000080,#1084d0);color:#c0c0c0;writing-mode:vertical-rl;transform:rotate(180deg);
 font:bold 20px Arial;padding:8px 5px}
.menu .faixa b{color:#fff}
.menu .itens{flex:1;padding:2px}
.menu a{display:flex;gap:10px;align-items:center;padding:9px 12px;color:#000;text-decoration:none;cursor:pointer}
.menu a:hover,.menu a:active{background:#000080;color:#fff}
.menu hr{border:0;border-top:1px solid #808080;border-bottom:1px solid #fff;margin:3px 2px}
.fundo{position:fixed;inset:0;background:rgba(0,0,0,.25);z-index:30;display:none;align-items:center;justify-content:center;padding:12px}
.fundo.ab{display:flex}
.fundo .win{width:100%;max-width:380px;margin:0}
</style></head><body>

<div class="wordart">GVOXX HUB</div>
<marquee scrollamount="4" id="mq">*** BEM-VINDO À CENTRAL GVOXX *** carregando... ***</marquee>

<div class="win" id="w-rec">
 <div class="tb"><span>📝 Recados.txt - Bloco de Recados</span><b data-a="min">_</b><b data-a="max">□</b><b data-a="fecha">×</b></div>
 <div class="bd">
  <textarea id="txt" rows="3" maxlength="140" placeholder="Escreva um recado para aparecer na tela do Hub..."></textarea>
  <div class="lin"><small id="cont">0/140</small><span class="esp"></span><button onclick="enviaRecado()">📨 Enviar</button></div>
  <div class="sunken" id="lista" style="margin-top:6px"></div>
 </div>
</div>

<div class="win" id="w-pc">
 <div class="tb"><span>🖥️ Meu Computador</span><b data-a="min">_</b><b data-a="max">□</b><b data-a="fecha">×</b></div>
 <div class="bd">
  <div class="pc"><div class="crt" id="crt"><div></div></div>
   <div><b id="pcnome" style="font-size:18px">-</b><br><span class="led" id="pcled"></span><span id="pcst">-</span><br><small id="pcinfo"></small></div></div>
  <button id="btliga" onclick="ligaPC()" style="width:100%">⚡ Ligar PC (Wake-on-LAN)</button>
 </div>
</div>

<div class="win" id="w-pomo">
 <div class="tb"><span>⏰ Pomodoro.exe</span><b data-a="min">_</b><b data-a="max">□</b><b data-a="fecha">×</b></div>
 <div class="bd">
  <div class="lcd" id="lcd">25:00</div>
  <div class="sunken barra" id="pbar" style="margin:8px 0"></div>
  <div class="lin"><span id="pfase">Parado</span><span class="esp"></span><small id="pciclos"></small></div>
  <div class="lin" style="margin-top:6px"><button id="btpomo" onclick="pomo('alternar')" style="flex:1">▶ Iniciar</button>
   <button onclick="pomo('pausa')">☕ Pausa</button><button onclick="pomo('zerar')">⏹ Zerar</button></div>
 </div>
</div>

<div class="win" id="w-hab">
 <div class="tb"><span>✅ Hábitos - Controle Diário</span><b data-a="min">_</b><b data-a="max">□</b><b data-a="fecha">×</b></div>
 <div class="bd"><div class="sunken" style="padding:2px"><table><thead><tr><th>Hábito</th><th>7 dias</th><th style="text-align:center">Hoje</th><th></th></tr></thead>
  <tbody id="habs"></tbody></table></div></div>
</div>

<div class="win" id="w-net">
 <div class="tb"><span>📡 Monitor de Rede</span><b data-a="min">_</b><b data-a="max">□</b><b data-a="fecha">×</b></div>
 <div class="bd">
  <canvas id="graf"></canvas>
  <small>Latência da internet nas últimas 2 horas (vermelho = sem internet)</small>
  <div class="stats" id="stats"></div>
 </div>
</div>

<div class="win min" id="w-cfg">
 <div class="tb"><span>⚙️ Painel de Controle</span><b data-a="min">_</b><b data-a="max">□</b><b data-a="fecha">×</b></div>
 <div class="bd">
  <fieldset><legend>🖥️ Meu PC</legend>
   <label for="c-pcnome">Nome:</label><input id="c-pcnome" maxlength="20">
   <label for="c-pcip">IP na rede (para saber se está ligado):</label><input id="c-pcip" placeholder="192.168.x.x" inputmode="decimal">
   <label for="c-pcmac">MAC da placa de rede (Wake-on-LAN):</label><input id="c-pcmac" placeholder="AA:BB:CC:DD:EE:FF" autocapitalize="characters">
  </fieldset>
  <fieldset><legend>✅ Hábitos</legend>
   <input id="c-h0" maxlength="12"><input id="c-h1" maxlength="12"><input id="c-h2" maxlength="12">
  </fieldset>
  <fieldset><legend>⏰ Pomodoro (minutos)</legend>
   <div class="lin"><label style="flex:1">Foco<input id="c-foco" type="number" min="1" max="120"></label>
   <label style="flex:1">Pausa<input id="c-pausa" type="number" min="1" max="60"></label></div>
  </fieldset>
  <div style="text-align:right"><button onclick="salvaCfg()">💾 Salvar</button></div>
  <fieldset><legend>🔑 Trocar senha</legend>
   <input id="s-atual" type="password" placeholder="Senha atual" autocomplete="current-password">
   <input id="s-nova" type="password" placeholder="Nova senha (6+)" autocomplete="new-password">
   <input id="s-nova2" type="password" placeholder="Repita a nova senha" autocomplete="new-password">
   <div style="text-align:right"><button onclick="trocaSenha()">Trocar senha</button></div>
  </fieldset>
  <fieldset><legend>💿 Atualizar firmware (.bin)</legend>
   <input id="fw" type="file" accept=".bin">
   <div class="sunken barra" id="fwbar"></div>
   <div style="text-align:right"><button onclick="enviaFw()">Enviar firmware</button></div>
  </fieldset>
  <fieldset><legend>🔧 Sistema</legend>
   <div id="sis" style="font-size:14px"></div>
   <div class="lin" style="margin-top:6px"><button onclick="reinicia()">🔄 Reiniciar</button><button onclick="trocaWifi()">📶 Trocar Wi-Fi</button>
   <span class="esp"></span><button onclick="location.href='/sair'">🚪 Sair</button></div>
  </fieldset>
 </div>
</div>

<div class="obras"></div>
<div class="rodape">
 <p class="cont">Visitantes: <span id="cont-vis">000000</span></p>
 <p>[ <a href="#" onclick="return false">&lt;&lt; Anterior</a> | <b>WebRing Gvoxx</b> | <a href="#" onclick="return false">Próximo &gt;&gt;</a> ]</p>
 <p><span class="blink">🚧 Em construção 🚧</span><br>Melhor visualizado em 800x600 com Netscape Navigator 4.0<br>Feito à mão no Bloco de Notas · © 1999 Gvoxx</p>
</div>

<div class="menu" id="menu">
 <div class="faixa"><b>Gvoxx</b>Hub 1.990</div>
 <div class="itens">
  <a data-j="w-rec">📝 Recados</a><a data-j="w-pc">🖥️ Meu Computador</a><a data-j="w-pomo">⏰ Pomodoro</a>
  <a data-j="w-hab">✅ Hábitos</a><a data-j="w-net">📡 Monitor de Rede</a><hr>
  <a data-j="w-cfg">⚙️ Painel de Controle</a><hr><a href="/sair">🚪 Sair...</a>
 </div>
</div>

<div class="taskbar">
 <button class="ini" id="btini"><span class="logo"><i style="background:#f00"></i><i style="background:#0a0"></i><i style="background:#00f"></i><i style="background:#fc0"></i></span>Iniciar</button>
 <div class="tray" id="tray">--:--</div>
</div>

<div class="fundo" id="dlg"><div class="win">
 <div class="tb"><span id="dlg-t">Aviso</span><b id="dlg-x">×</b></div>
 <div class="bd"><div style="display:flex;gap:12px;align-items:flex-start"><div class="icone" id="dlg-i">ℹ️</div><div id="dlg-m" style="flex:1;padding-top:6px"></div></div>
  <div style="text-align:center;margin-top:12px"><button id="dlg-ok" style="min-width:90px">OK</button><button id="dlg-no" style="min-width:90px">Cancelar</button></div></div>
</div></div>

<script>
const $=i=>document.getElementById(i);
const esc=s=>String(s).replace(/[&<>"']/g,c=>'&#'+c.charCodeAt(0)+';');
const hm=t=>t?new Date(t*1000).toLocaleTimeString('pt-BR',{hour:'2-digit',minute:'2-digit'}):'--:--';
let E=null,primeira=true,respVistas={},pomoBase=null,chamadoVisto=0,ultFase=-1;

// ---- som de "ding" (WebAudio) e vibracao ----
let ac=null;
document.addEventListener('pointerdown',()=>{if(!ac){try{ac=new(window.AudioContext||window.webkitAudioContext)()}catch(e){}}},{once:true});
function ding(){navigator.vibrate&&navigator.vibrate([120,60,120]);if(!ac)return;
 [880,1320].forEach((f,i)=>{const o=ac.createOscillator(),g=ac.createGain();o.type='square';o.frequency.value=f;
  g.gain.setValueAtTime(.08,ac.currentTime+i*.12);g.gain.exponentialRampToValueAtTime(.001,ac.currentTime+i*.12+.25);
  o.connect(g).connect(ac.destination);o.start(ac.currentTime+i*.12);o.stop(ac.currentTime+i*.12+.3)})}

// ---- caixa de dialogo estilo 95 ----
let fila=Promise.resolve();
function dlg(t,m,i='ℹ️',cancel=false){
 fila=fila.then(()=>new Promise(res=>{
  $('dlg-t').textContent=t;$('dlg-m').innerHTML=m;$('dlg-i').textContent=i;$('dlg-no').style.display=cancel?'':'none';
  $('dlg').classList.add('ab');
  const fim=v=>{$('dlg').classList.remove('ab');$('dlg-ok').onclick=$('dlg-no').onclick=$('dlg-x').onclick=null;res(v)};
  $('dlg-ok').onclick=()=>fim(true);$('dlg-no').onclick=$('dlg-x').onclick=()=>fim(false);
 }));
 return fila;
}

async function api(url,dados){
 const op=dados?{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams(dados)}:{};
 let r;
 try{r=await fetch(url,op)}catch(e){offline(true);throw e}
 offline(false);
 if(r.status==401){location.href='/';throw 0}
 let j={};try{j=await r.json()}catch(e){}
 if(!r.ok){dlg('Erro',esc(j.erro||('HTTP '+r.status)),'❌');throw 0}
 return j;
}
let foraDoAr=false;
function offline(v){if(v==foraDoAr)return;foraDoAr=v;$('mq').textContent=v?'*** CONEXÃO PERDIDA COM O HUB *** tentando de novo... ***':'*** reconectado! ***'}

// ---- janelas: minimizar, maximizar, fechar (fica salvo no navegador) ----
const est=JSON.parse(localStorage.getItem('gh-jan')||'{}');
function salvaJan(){const o={};document.querySelectorAll('.win[id^=w-]').forEach(w=>o[w.id]=w.classList.contains('oculta')?'x':w.classList.contains('min')?'m':'');localStorage.setItem('gh-jan',JSON.stringify(o))}
document.querySelectorAll('.win[id^=w-]').forEach(w=>{
 if(w.id in est){w.classList.toggle('min',est[w.id]=='m');w.classList.toggle('oculta',est[w.id]=='x')}
 w.querySelector('.tb').addEventListener('click',ev=>{const a=ev.target.dataset.a;
  if(a=='min')w.classList.toggle('min');else if(a=='max')w.classList.remove('min');else if(a=='fecha')w.classList.add('oculta');
  else if(ev.target.closest('.tb')&&!a)w.classList.toggle('min');
  salvaJan()});
});
$('btini').onclick=ev=>{ev.stopPropagation();$('menu').classList.toggle('ab')};
document.addEventListener('click',ev=>{if(!ev.target.closest('#menu'))$('menu').classList.remove('ab')});
document.querySelectorAll('#menu a[data-j]').forEach(a=>a.onclick=()=>{const w=$(a.dataset.j);w.classList.remove('oculta','min');salvaJan();
 $('menu').classList.remove('ab');w.scrollIntoView({behavior:'smooth',block:'start'})});

// ---- recados ----
$('txt').oninput=()=>$('cont').textContent=[...$('txt').value].length+'/140';
async function enviaRecado(){const t=$('txt').value.trim();if(!t)return;
 await api('/api/recado',{texto:t});$('txt').value='';$('cont').textContent='0/140';atualiza()}
async function apaga(id){if(await dlg('Apagar recado','Tem certeza que deseja apagar este recado?','🗑️',true)){await api('/api/recado/apagar',{id});atualiza()}}

// ---- PC ----
async function ligaPC(){if(!(await dlg('Ligar PC','Enviar o sinal Wake-on-LAN para <b>'+esc(E.pc.nome)+'</b>?','⚡',true)))return;
 await api('/api/pc/ligar',{});dlg('Wake-on-LAN','Sinal enviado! O PC deve ligar em alguns segundos.','⚡');atualiza()}

// ---- pomodoro ----
async function pomo(a){if(a=='zerar'&&E.pomo.fase&&!(await dlg('Pomodoro','Zerar o ciclo atual?','⏰',true)))return;await api('/api/pomo',{acao:a});atualiza()}
function desenhaPomo(){if(!E)return;const p=E.pomo;let s=p.fase?pomoBase.resta:p.foco*60;
 if(p.fase&&!p.pausado)s=Math.max(0,Math.round(pomoBase.resta-(Date.now()-pomoBase.em)/1000));
 $('lcd').textContent=String(Math.floor(s/60)).padStart(2,'0')+':'+String(s%60).padStart(2,'0');
 $('lcd').style.visibility=p.pausado&&(Date.now()/500|0)%2?'hidden':'';
 const tot=(p.fase==2?p.pausa:p.foco)*60,n=p.fase?Math.round((tot-s)/tot*30):0;
 if($('pbar').childElementCount!=n)$('pbar').innerHTML='<i></i>'.repeat(n);
 if(p.fase)document.title=$('lcd').textContent+' · Gvoxx Hub';else document.title='Gvoxx Hub'}
setInterval(desenhaPomo,250);

// ---- habitos ----
async function hab(i,d){await api('/api/habito',{i,d});atualiza()}

// ---- painel de controle ----
async function salvaCfg(){const d={};['pcnome','pcip','pcmac','h0','h1','h2','foco','pausa'].forEach(k=>d[k]=$('c-'+k).value);
 await api('/api/config',d);dlg('Painel de Controle','Configurações salvas com sucesso.','💾');atualiza()}
async function trocaSenha(){if($('s-nova').value!=$('s-nova2').value){dlg('Senha','As novas senhas não conferem.','⚠️');return}
 await api('/api/senha',{atual:$('s-atual').value,nova:$('s-nova').value});
 await dlg('Senha','Senha trocada! Entre de novo com a senha nova.','🔑');location.href='/'}
async function reinicia(){if(await dlg('Reiniciar','Reiniciar o Gvoxx Hub agora?','🔄',true)){await api('/api/reiniciar',{}).catch(()=>{});dlg('Reiniciando','Aguarde uns 15 segundos...','⏳')}}
async function trocaWifi(){if(!(await dlg('Trocar Wi-Fi','O Hub vai reiniciar no modo instalação (rede <b>GvoxxHub-Setup</b>; a senha aparece na tela do aparelho). Você perde o acesso remoto até configurar de novo. Continuar?','📶',true)))return;
 await api('/api/wifi',{}).catch(()=>{})}
function enviaFw(){const f=$('fw').files[0];if(!f){dlg('Firmware','Escolha o arquivo .bin primeiro.','💿');return}
 const fd=new FormData();fd.append('fw',f,f.name);const x=new XMLHttpRequest();x.open('POST','/update');
 x.upload.onprogress=e=>{$('fwbar').innerHTML='<i></i>'.repeat(Math.round(e.loaded/e.total*30))};
 x.onload=()=>dlg('Firmware',x.responseText=='OK'?'Atualizado! O Hub está reiniciando...':'Falhou: '+esc(x.responseText),x.responseText=='OK'?'✅':'❌');
 x.onerror=()=>dlg('Firmware','Erro de conexão.','❌');x.send(fd)}

// ---- desenho da pagina ----
function grafico(h){const c=$('graf'),r=devicePixelRatio||1,W=c.clientWidth*r,H=c.clientHeight*r;c.width=W;c.height=H;
 const g=c.getContext('2d');g.fillStyle='#000';g.fillRect(0,0,W,H);g.strokeStyle='#004000';g.lineWidth=1;
 for(let x=0;x<W;x+=W/12){g.beginPath();g.moveTo(x,0);g.lineTo(x,H);g.stroke()}
 for(let y=0;y<H;y+=H/5){g.beginPath();g.moveTo(0,y);g.lineTo(W,y);g.stroke()}
 const dx=W/(h.length-1);g.fillStyle='#a00';h.forEach((v,i)=>{if(v==255)g.fillRect(i*dx-dx/2,0,dx,H)});
 g.strokeStyle='#3f3';g.lineWidth=2*r;g.beginPath();let on=false;
 h.forEach((v,i)=>{if(v>=254){on=false;return}const y=H-4-Math.min(v,250)/250*(H-8);on?g.lineTo(i*dx,y):g.moveTo(i*dx,y);on=true});g.stroke();
 g.fillStyle='#3f3';g.font=(11*r)+'px Courier New';g.fillText('250ms',4,12*r);g.fillText('0',4,H-4)}

function render(){const e=E;
 $('mq').textContent='*** BEM-VINDO À CENTRAL GVOXX *** Você é o visitante nº '+e.visitas+' *** '+
  (e.rec.filter(r=>!r.lido).length?'Há recados não lidos na tela *** ':'')+(e.net.ok?'Internet no ar ('+e.net.ms+' ms)':'SEM INTERNET')+' *** Hub ligado há '+dur(e.uptime)+' ***';
 $('cont-vis').textContent=String(e.visitas).padStart(6,'0');
 const nl=e.rec.filter(r=>!r.lido).length;
 $('tray').innerHTML=(e.net.ok?'🌐':'⚠️')+(nl?' ✉'+nl:'')+(e.pc.on?' 🖥️':'')+' '+e.hora;
 // recados
 $('lista').innerHTML=e.rec.length?e.rec.map(r=>'<div class="item"><div class="t"><small>['+hm(r.t)+']</small> '+esc(r.txt)+
  '<br><span class="st">'+(r.resp?'💬 Resposta: <b>'+esc(r.resp)+'</b>':r.lido?'👁 Lido':'⏳ Ainda não lido')+'</span></div>'+
  '<button onclick="apaga('+r.id+')" title="Apagar">🗑</button></div>').join(''):'<i>Nenhum recado. Escreva o primeiro!</i>';
 // pc
 $('pcnome').textContent=e.pc.nome;$('crt').classList.toggle('on',e.pc.on);
 $('pcled').className='led'+(e.pc.on?' on':e.pc.ligando?' wait':'');
 $('pcst').textContent=!e.pc.ip?'IP não configurado':e.pc.on?'Ligado':e.pc.ligando?'Ligando...':'Desligado';
 $('pcinfo').textContent=e.pc.ip?(e.pc.ip+(e.pc.on?' · ping '+e.pc.ms+' ms':'')):'Configure no Painel de Controle';
 $('btliga').disabled=!e.pc.mac||e.pc.on;
 // pomodoro
 pomoBase={resta:e.pomo.resta,em:Date.now()};
 $('pfase').innerHTML=['⏹ Parado','🔥 <b>Foco</b>','☕ <b>Pausa</b>'][e.pomo.fase]+(e.pomo.pausado?' <span class="blink">(pausado)</span>':'');
 $('pciclos').textContent='Ciclos hoje: '+e.pomo.ciclos+' 🍅';
 $('btpomo').textContent=!e.pomo.fase?'▶ Iniciar':e.pomo.pausado?'▶ Continuar':'⏸ Pausar';
 desenhaPomo();
 // habitos
 $('habs').innerHTML=e.hab.map((h,i)=>{const d=[...h.h].reverse().concat([h.c]),mx=Math.max(1,...d);
  return '<tr><td>'+esc(h.n)+'</td><td><div class="mini">'+d.map((v,k)=>'<i class="'+(k==7?'h':'')+'" style="height:'+(2+v/mx*26)+'px" title="'+v+'"></i>').join('')+'</div></td>'+
  '<td class="num">'+h.c+'</td><td style="white-space:nowrap;text-align:right"><button onclick="hab('+i+',-1)">-</button><button onclick="hab('+i+',1)">+</button></td></tr>'}).join('');
 // rede
 grafico(e.net.hist);
 const rs=e.wifi.rssi,bars=rs>-55?'▂▄▆█':rs>-65?'▂▄▆_':rs>-75?'▂▄__':'▂___';
 $('stats').innerHTML='<div>Internet: <b>'+(!e.net.conhecida?'testando...':e.net.ok?'<span style="color:#060">NO AR</span> '+e.net.ms+' ms':'<span class="blink" style="color:#a00">FORA DO AR</span>')+'</b></div>'+
  '<div>Quedas: <b>'+e.net.quedas+'</b>'+(e.net.ultimaQueda?' (última '+hm(e.net.ultimaQueda)+')':'')+'</div>'+
  '<div>Wi-Fi: <b>'+esc(e.wifi.ssid)+'</b></div><div>Sinal: <b>'+bars+'</b> '+rs+' dBm</div>'+
  '<div>IP: <b>'+e.wifi.ip+'</b></div><div>Ligado há: <b>'+dur(e.uptime)+'</b></div>';
 $('sis').innerHTML='IP '+e.wifi.ip+' · memória livre '+(e.heap/1024|0)+' KB · ligado há '+dur(e.uptime)+' · '+e.visitas+' logins';
 // painel: preenche so na primeira vez
 if(primeira){$('c-pcnome').value=e.pc.nome;$('c-pcip').value=e.pc.ip;$('c-pcmac').value=e.pc.mac;
  e.hab.forEach((h,i)=>$('c-h'+i).value=h.n);$('c-foco').value=e.pomo.foco;$('c-pausa').value=e.pomo.pausa}
}
const dur=s=>s>=86400?(s/86400|0)+'d '+(s%86400/3600|0)+'h':(s/3600|0)+'h'+String(s%3600/60|0).padStart(2,'0')+'m';

function avisos(){const e=E;
 // respostas novas
 e.rec.forEach(r=>{if(!primeira&&r.resp&&respVistas[r.id]!==r.resp){ding();dlg('Resposta recebida!','Recado: <i>"'+esc(r.txt)+'"</i><br><br>Resposta: <b>'+esc(r.resp)+'</b>','💬')}respVistas[r.id]=r.resp});
 // botao "chamar" apertado no Hub
 if(e.chamado&&e.chamado!=chamadoVisto){chamadoVisto=e.chamado;ding();
  dlg('Chamado!','Alguém apertou o botão do Gvoxx Hub às <b>'+hm(e.chamado)+'</b>.','🔔').then(()=>api('/api/chamado/visto',{}).catch(()=>{}))}
 // fim de foco ou de pausa
 if(!primeira&&ultFase!=e.pomo.fase){if(ultFase==1&&e.pomo.fase==2){ding();dlg('Pomodoro','Foco concluído! Hora da pausa. ☕','🍅')}
  else if(ultFase==2&&e.pomo.fase==0){ding();dlg('Pomodoro','A pausa acabou. Bora focar!','🔥')}}
 ultFase=e.pomo.fase}

async function atualiza(){try{E=await api('/api/estado');render();avisos();primeira=false}catch(e){}}
atualiza();setInterval(atualiza,3000);
</script>
</body></html>)=====";
