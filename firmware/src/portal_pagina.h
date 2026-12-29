#pragma once
// portal_pagina.h — a página do portal. Sem fonte nem script de fora: aqui não há internet.
#include <pgmspace.h>

static const char PORTAL_PAGINA[] PROGMEM = R"HTML(<!doctype html><html lang="pt-BR"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"><meta name="color-scheme" content="dark">
<title>Wi-Fi da GLaDOS</title><style>
*{box-sizing:border-box}html{background:#141415;color:#ededed;font:16px/24px system-ui,sans-serif;-webkit-tap-highlight-color:transparent}
body{margin:0 auto;max-width:440px;padding:max(32px,env(safe-area-inset-top)) 20px 40px}
h1{font-size:28px;line-height:32px;font-weight:500;margin:0 0 8px}p{color:#a1a1a6;margin:0 0 24px}
ul{list-style:none;margin:0 0 24px;padding:0;background:#19191b;border-radius:12px;overflow:hidden}
li+li{border-top:1px solid #ededed14}button{font:inherit;color:inherit;touch-action:manipulation}
li button{width:100%;min-height:52px;padding:0 16px;display:flex;justify-content:space-between;align-items:center;background:none;border:0;text-align:left}
li button:active{background:#232325}li span{color:#85858b;font-size:13px}
label{display:block;font-size:14px;color:#a1a1a6;margin:0 0 8px}
input{width:100%;height:48px;padding:0 16px;font:inherit;color:inherit;background:#232325;border:1px solid #ededed14;border-radius:10px;margin:0 0 16px}
input:focus-visible,button:focus-visible{outline:2px solid #f5b544;outline-offset:2px}
.p{width:100%;height:48px;border:0;border-radius:10px;background:#f5b544;color:#1c1504;font-weight:500}.p:active{opacity:.85}
.s{width:100%;height:48px;border:0;background:none;color:#a1a1a6}[hidden]{display:none!important}.e{color:#ff8a8d}
</style></head><body>
<section id="a"><h1>Escolha o Wi-Fi do robô</h1><p id="d">Só aparecem redes de 2,4 GHz, as únicas que o robô usa</p><ul id="l"></ul>
<button class="s" id="r">Procurar de novo</button><button class="s" id="o">Digitar o nome da rede</button></section>
<form id="b" hidden><h1 id="n"></h1><p class="e" id="e"></p><div id="m"><label for="s">Nome da rede</label><input id="s" maxlength="32" autocapitalize="none" autocorrect="off"></div>
<label for="w">Senha</label><input id="w" type="password" maxlength="63" autocomplete="off" enterkeyhint="done">
<button class="p">Conectar</button><button class="s" type="button" id="v">Voltar</button></form>
<section id="c" hidden><h1 id="t"></h1><p id="u"></p></section>
<script>
const $=i=>document.getElementById(i),ver=i=>['a','b','c'].forEach(x=>$(x).hidden=x!==i);
const pedir=(u,o)=>fetch(u,o).then(r=>r.status===204?null:r.json());
async function redes(){try{const d=await pedir('/redes');if(d.procurando){$('l').textContent='';$('d').textContent='Procurando redes';return setTimeout(redes,1200)}
$('d').textContent=d.redes.length?'Só aparecem redes de 2,4 GHz, as únicas que o robô usa':'Nenhuma rede encontrada';$('l').textContent='';
for(const r of d.redes){const i=document.createElement('li'),b=document.createElement('button'),n=document.createElement('div'),f=document.createElement('span');
n.textContent=r.ssid;f.textContent=r.rssi>-60?'forte':r.rssi>-75?'médio':'fraco';b.append(n,f);b.onclick=()=>abrir(r.ssid);i.append(b);$('l').append(i)}}catch{setTimeout(redes,2000)}}
function abrir(s,e=''){$('s').value=s;$('m').hidden=!!s;$('n').textContent=s||'Outra rede';$('e').textContent=e;$('w').value='';ver('b');$(s?'w':'s').focus()}
const E={senha:'A senha não foi aceita',nao_achada:'O robô não achou essa rede. Ela é de 2,4 GHz?',falhou:'Não deu para conectar. Tente de novo'};
$('b').onsubmit=async ev=>{ev.preventDefault();const s=$('s').value;if(!s)return;const f=new URLSearchParams({ssid:s,senha:$('w').value});
$('t').textContent='Conectando a '+s;$('u').textContent='Leva até 20 segundos. Se o celular sair da rede do robô, veja o resultado na tela dele';ver('c');
try{await pedir('/conectar',{method:'POST',body:f})}catch{}const olha=async()=>{try{const d=await pedir('/estado');
if(d.testando)return setTimeout(olha,1000);if(d.erro)return abrir(s,E[d.erro]||E.falhou);
if(d.conectada){$('t').textContent='Robô conectado';$('u').textContent='Pode voltar o celular para a rede '+d.ssid;return}}catch{}setTimeout(olha,1500)};setTimeout(olha,1500)};
$('r').onclick=async()=>{await pedir('/procurar',{method:'POST'});redes()};$('o').onclick=()=>abrir('');$('v').onclick=()=>ver('a');redes();
</script></body></html>)HTML";
