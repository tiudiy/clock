// panel_html.h — o painel que o relógio serve pelo Wi-Fi (http://relogio.local ou o IP mostrado em Ajustes).
#pragma once
#include <Arduino.h>

static const char PANEL_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="pt-BR"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Relógio Construtor</title>
<style>
:root{--bg:#0b0f24;--card:#161c3a;--pri:#ffc61e;--acc:#c878ff;--txt:#fff;--sub:#96a5cd;--dim:#3c466e}
*{box-sizing:border-box}body{margin:0;background:linear-gradient(#060a1e,#16062c) fixed;color:var(--txt);font:15px/1.45 system-ui,sans-serif}
main{max-width:720px;margin:auto;padding:18px}h1{font-size:22px;margin:6px 0 2px}h2{font-size:16px;margin:0 0 10px}
.sub{color:var(--sub);font-size:13px}.card{background:var(--card);border-radius:16px;padding:16px;margin:14px 0}
label{display:grid;gap:6px;font-size:13px;color:var(--sub);margin:10px 0;min-width:0}input,select{width:100%;min-width:0;padding:12px;border-radius:10px;border:1px solid var(--dim);background:#0b1030;color:var(--txt);font:inherit;font-size:16px}
.row{display:grid;grid-template-columns:repeat(auto-fit,minmax(170px,1fr));gap:12px;align-items:end}.row>*{min-width:0}
.net{display:flex;align-items:center;gap:12px;width:100%;text-align:left;border-radius:12px;margin:6px 0;padding:14px;background:#0b1030}.net.sel{border-color:var(--pri);background:#13204a}.net b{flex:1;font-weight:600;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}.bars{display:inline-flex;gap:2px;align-items:flex-end;height:14px}.bars i{width:4px;background:var(--dim);border-radius:1px}.bars i.on{background:var(--pri)}
#more{display:none}body.ap #more.show{display:block}body:not(.ap) #more{display:block}body.ap .hideap{display:none}
button{padding:11px 16px;border-radius:999px;border:1px solid var(--dim);background:#222a52;color:var(--txt);font:inherit;cursor:pointer}
button.p{background:var(--pri);border-color:var(--pri);color:#000;font-weight:700}.btns{display:flex;flex-wrap:wrap;gap:8px;margin-top:8px}
ul{list-style:none;padding:0;margin:8px 0}li{display:flex;gap:10px;align-items:center;padding:9px 10px;border-radius:10px;background:#0b1030;margin:5px 0}
li em{font-style:normal;color:var(--pri);font-family:monospace;min-width:44px}li small{color:var(--sub);margin-left:auto}li button{padding:4px 10px}
code{background:#0006;padding:2px 6px;border-radius:6px;font-size:12px;word-break:break-all}.ok{color:#7dff8a}.bad{color:#ff8a8a}
.toast{position:fixed;left:50%;bottom:20px;transform:translateX(-50%);background:var(--pri);color:#000;padding:10px 18px;border-radius:999px;opacity:0;transition:.3s}.toast.on{opacity:1}
</style></head><body><main>
<h1>Relógio Construtor</h1><div class="sub" id="st">carregando…</div>

<div class="card" id="wifiCard"><h2>Wi-Fi</h2>
<div class="sub" id="wifiNow"></div>
<div id="nets"><div class="sub">procurando redes…</div></div>
<div id="pw" style="display:none"><label>Senha de <span id="pwName"></span><input id="pass" type="password" autocomplete="current-password" placeholder="senha do Wi-Fi"></label>
<label style="display:flex;gap:8px;align-items:center;font-size:14px"><input type="checkbox" style="width:auto" onchange="$('pass').type=this.checked?'text':'password'"> mostrar senha</label></div>
<div id="other" style="display:none"><label>Nome da rede<input id="ssid" autocapitalize="off" placeholder="nome exato da rede"></label></div>
<div class="btns"><button class="p" id="go" onclick="saveWifi()" style="display:none">Conectar</button><button onclick="scan(1)">Procurar de novo</button><button onclick="pick(null)">Outra rede</button></div>
<div class="sub">O relógio só enxerga redes de 2,4 GHz.</div></div>
<button class="hideap" style="display:none" id="moreBtn" onclick="$('more').classList.toggle('show')">Mais ajustes</button>
<div id="more">
<div class="card"><h2>Agenda do relógio</h2><div class="sub">Lembretes aparecem na tela antes da hora. Alarmes tocam com o nome do evento.</div>
<div class="row"><label>O quê<input id="evT" placeholder="Reunião de pauta"></label><label>Hora<input id="evH" type="time" value="15:00"></label>
<label>Avisar antes<select id="evL"><option value=0>na hora</option><option value=5>5 min</option><option value=10 selected>10 min</option><option value=15>15 min</option><option value=30>30 min</option></select></label>
<label>Repetir<select id="evR"><option value=0>só hoje</option><option value=62>dias úteis</option><option value=127>todo dia</option></select></label>
<label>Tipo<select id="evA"><option value=0>lembrete</option><option value=1>alarme</option></select></label></div>
<div class="btns"><button class="p" onclick="addEv()">Adicionar</button></div><ul id="evs"></ul><ul id="cal"></ul></div>

<div class="card"><h2>Jogos</h2><div class="sub">Jogos de NES (.nes), na memória do relógio ou no cartão SD. Os do botão abaixo vão para a memória. No cartão (FAT32), ponha os arquivos soltos ou numa pasta chamada jogos e abra a tela Jogos do relógio. Se vierem em .zip, abra o .zip antes. <span id="gmSt"></span></div>
<ul id="gms"></ul><input id="gmF" type="file" accept=".nes" multiple style="display:none" onchange="gmUp(this.files)">
<div class="btns"><button class="p" id="gmB" onclick="$('gmF').click()">Enviar jogo</button></div>
<h2 style="margin-top:22px">Controle</h2><div class="sub"><span id="pdSt"></span> Escolha qual botão do controle faz o papel de cada um; se ele já estiver em uso, os dois trocam. No relógio, em Jogos &gt; Controle, é só tocar no botão da tela e apertar o do controle. Nos jogos de NES, X e Y repetem A e B, L e R são B e A em turbo, e L com R pausa.</div>
<div class="row" id="pdM"></div>
<div class="btns"><button class="p" onclick="pdSave()">Salvar botões</button><button onclick="pdPut([0,1,2,3,4,5,6,7,8,9,10,11]);pdSave()">Voltar ao padrão</button><button onclick="gmCmd({find:true});toast('procurando o controle')">Procurar controle</button></div></div>

<div class="card"><h2>Integrações</h2>
<label>Calendário (endereço secreto iCal do Google Agenda, Outlook ou iCloud)<input id="ics" placeholder="https://calendar.google.com/calendar/ical/.../basic.ics"></label>
<div class="sub" id="icsSt"></div>
<label>Tópico do ntfy.sh (avisos de qualquer lugar)<input id="ntfy" placeholder="relogio-tiudiy-8k2f9"></label>
<div class="sub" id="ntfySt"></div>
<div class="sub">Mandar um aviso: <code id="curl"></code><br>Por e-mail: <code id="mail"></code><br>Pela rede local: <code id="local"></code></div>
<div class="btns"><button class="p" onclick="saveInteg()">Salvar</button><button onclick="post('/api/ics',{}).then(()=>toast('buscando agenda'))">Atualizar agenda</button></div></div>

<div class="card"><h2>Spotify</h2>
<div class="sub" id="spSt"></div>
<div id="spNow" class="sub"></div>
<div class="sub">1. Em <a href="https://developer.spotify.com/dashboard" target="_blank">developer.spotify.com/dashboard</a> crie um app com o Redirect URI <code id="spRedir"></code> e marque Web API. A conta precisa ser Premium.<br>2. Cole o Client ID e o Client Secret e salve.<br>3. Toque em Autorizar, aceite e copie o endereço da página que não abre (começa com http://127.0.0.1). Cole abaixo.</div>
<div class="row"><label>Client ID<input id="spId" autocomplete="off"></label><label>Client Secret<input id="spSec" type="password" autocomplete="off" placeholder="(guardado)"></label></div>
<label>Avisar na tela quando a música mudar<select id="spBan"><option value=0>não</option><option value=1>sim</option></select></label>
<div class="btns"><button class="p" onclick="saveSp()">Salvar</button><button onclick="authSp()">Autorizar no Spotify</button></div>
<label>Endereço depois de autorizar<input id="spCode" placeholder="http://127.0.0.1:8888/callback?code=..."></label>
<div class="btns"><button class="p" onclick="codeSp()">Conectar</button><button onclick="post('/api/spotify',{forget:true}).then(()=>{toast('desconectado');load()})">Desconectar</button></div>
<div class="btns"><button onclick="post('/api/spotify',{cmd:3})">⏮</button><button onclick="post('/api/spotify',{cmd:1})">⏯</button><button onclick="post('/api/spotify',{cmd:2})">⏭</button></div></div>

<div class="card"><h2>Testar avisos</h2><div class="btns">
<button onclick="tn('email','Orçamento aprovado','Pode seguir com a compra')">E-mail</button><button onclick="tn('whatsapp','Já almoçou?','Mensagem de teste')">WhatsApp</button>
<button onclick="tn('teams','Ana Souza','Pode entrar na call?')">Teams</button><button onclick="tn('chat','Deploy no ar','Versão publicada')">Mensagem</button><button onclick="tn('agenda','Reunião com cliente','em 10 min')">Lembrete</button>
<button onclick="tn('aviso','Servidor fora do ar','toque para confirmar',5)">Urgente</button><button onclick="tn('alarme','Alarme de teste','')">Alarme</button></div>
<ul id="hist"></ul></div>

<div class="card"><h2>Aparência</h2><div class="row">
<label>Mostrador<select id="face"><option value=0>Construtor</option><option value=1>Grande</option><option value=2>Neon</option><option value=3>Analógico</option><option value=4>Retrô</option><option value=5>Palavras</option></select></label>
<label>Tema dos outros mostradores<select id="theme"><option value=0>Aurora</option><option value=1>Brasa</option><option value=2>Menta</option><option value=3>Sakura</option><option value=4>Mono</option><option value=5>Solar</option><option value=6>Oceano</option></select></label>
<label>Roupa do bonequinho<select id="outfit"><option value=-1>automática (pelo tempo e horário)</option><option value=0>Construtor</option><option value=1>Capa de chuva</option><option value=2>Pijama</option><option value=3>Inverno</option><option value=4>Verão</option><option value=5>Papai Noel</option></select></label>
<label>Cor das telas internas<select id="uiTheme"><option value=0>Automática (segue o relógio)</option><option value=1>Marinho</option><option value=2>Grafite</option><option value=3>Floresta</option><option value=4>Vinho</option><option value=5>Neon</option><option value=6>Céu</option></select></label>
<label>Formato<select id="h24"><option value=1>24 horas</option><option value=0>12 horas</option></select></label>
<label>Brilho<input id="bright" type="range" min=10 max=100></label><label>Volume<input id="vol" type="range" min=0 max=100></label></div>
<div class="sub" style="margin-top:12px">Cor dos segmentos apagados do relógio (a parte do número que não está acesa). Muda na hora, enquanto você escolhe.</div>
<div class="row"><label>De dia <span id="offDayL"></span><input id="offDay" type="color" style="height:48px;padding:4px" oninput="offSet('offDay')"></label>
<label>De noite <span id="offNightL"></span><input id="offNight" type="color" style="height:48px;padding:4px" oninput="offSet('offNight')"></label></div>
<div class="btns"><button onclick="offSet('offDay',1)">Dia: voltar ao padrão</button><button onclick="offSet('offNight',1)">Noite: voltar ao padrão</button></div>
<label>Recado na tela<input id="msg" maxlength=60 placeholder="Bom dia! Hoje tem live às 20h"></label>
<div class="row"><label>Buscar cidade<input id="cq" placeholder="ex.: Uberlândia" onkeydown="if(event.key=='Enter')findCity()"></label><button class="btn" onclick="findCity()">Buscar</button></div>
<div id="cres" class="row"></div>
<div class="row"><label>Cidade<input id="city"></label><label>Latitude<input id="lat"></label><label>Longitude<input id="lon"></label></div>
<div class="btns"><button class="p" onclick="saveLook()">Salvar</button><button onclick="geo()">Usar minha localização</button></div></div>

<div class="card"><h2>Não perturbe</h2><div class="row"><label>Ligado<select id="dnd"><option value=0>não</option><option value=1>sim</option></select></label>
<label>Das<select id="dndFrom"></select></label><label>Às<select id="dndTo"></select></label></div>
<div class="btns"><button class="p" onclick="saveDnd()">Salvar</button></div></div>

<div class="card"><h2>Avançado</h2><div class="sub">Se o toque estiver espelhado ou as cores invertidas, ajuste aqui.</div><div class="row">
<button class="btn" onclick="calib()">Calibrar o toque na tela</button>
<label>Trocar eixos do toque<select id="tpSwap"><option value=1>sim</option><option value=0>não</option></select></label>
<label>Inverter X<select id="tpInvX"><option value=0>não</option><option value=1>sim</option></select></label>
<label>Inverter Y<select id="tpInvY"><option value=1>sim</option><option value=0>não</option></select></label>
<label>Inverter cores<select id="lcdInv"><option value=0>não</option><option value=1>sim</option></select></label>
<label>Trocar vermelho e azul<select id="lcdBgr"><option value=0>não</option><option value=1>sim</option></select></label>
<label>Testar clima<select id="wx"><option value="">clima real</option><option value="rain">chuva</option><option value="snow">neve</option><option value="storm">tempestade</option><option value="cloud">nublado</option><option value="clear">céu limpo</option></select></label></div>
<div class="row"><button type="button" class="btn" onclick="play(0)">Pipa</button><button type="button" class="btn" onclick="play(1)">Pedrinha</button><button type="button" class="btn" onclick="play(2)">Bola</button><button type="button" class="btn" onclick="play(3)">Estrelas</button><button type="button" class="btn" onclick="play(4)">Pedra na tela</button><button type="button" class="btn" onclick="play(5)">Subir no relógio</button><button type="button" class="btn" onclick="play(6)">Rajada de vento</button></div>
<div class="btns"><button class="p" onclick="saveAdv()">Salvar</button><button onclick="post('/api/restart',{})">Reiniciar</button></div></div>
</div>
<div class="sub">Relógio Construtor · projeto Tiudiy · licença MIT</div>
</main><div class="toast" id="toast"></div>
<script>
const $=id=>document.getElementById(id);let ST=null,EV=[];
const p2=n=>String(n).padStart(2,'0');
function toast(t){$('toast').textContent=t;$('toast').classList.add('on');setTimeout(()=>$('toast').classList.remove('on'),1600)}
function post(u,b){return fetch(u,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(b)}).then(r=>r.json())}
function hrs(id){$(id).innerHTML=[...Array(24)].map((_,h)=>`<option value=${h}>${p2(h)}:00</option>`).join('')}
hrs('dndFrom');hrs('dndTo');
const rep=d=>!d?'só hoje':d==127?'todo dia':d==62?'dias úteis':['dom','seg','ter','qua','qui','sex','sáb'].filter((_,i)=>d>>i&1).join(', ');
function render(){
 const s=ST.s,t=ST.status;
 $('st').innerHTML=`${t.ap?'<span class=bad>modo configuração</span>':'<span class=ok>conectado</span>'} · IP ${t.ip} · ${t.time} · ${t.temp}° ${({clear:'sol',cloud:'nublado',rain:'chuva',storm:'tempestade',snow:'neve',fog:'neblina'})[t.wx]||t.wx}${t.forceWx?' (teste: '+t.forceWx+')':''} · firmware ${t.fw} <button onclick="post('/api/wx',{}).then(()=>{toast('buscando o tempo');setTimeout(load,4000)})">Atualizar tempo</button>`;
 document.body.classList.toggle('ap',!!t.ap);$('moreBtn').style.display=t.ap?'inline-block':'none';
 $('wifiNow').textContent=t.ap?'Escolha a sua rede na lista e digite a senha.':('Conectado em '+(s.ssid||'?')+'. Para trocar, escolha outra rede.');
 for(const k of['city','lat','lon','ntfy','ics','msg'])if(document.activeElement!==$(k))$(k).value=s[k]??'';
 for(const k of['face','theme','outfit','uiTheme','dndFrom','dndTo','bright','vol'])$(k).value=s[k];
 if(Date.now()-OFFT>4000)for(const k of['offDay','offNight']){$(k).value=s[k]||s[k+'Def'];$(k+'L').textContent=s[k]?'(personalizada)':'(padrão)'}
 for(const k of['h24','dnd','tpSwap','tpInvX','tpInvY','lcdInv','lcdBgr'])$(k).value=s[k]?1:0;
 $('icsSt').textContent=t.ics;$('ntfySt').textContent=t.ntfy;
 const sp=ST.spotify||{};if(document.activeElement!==$('spId'))$('spId').value=s.spId||'';$('spBan').value=s.spBan?1:0;$('spRedir').textContent=sp.redirect||'';
 $('spSt').innerHTML=(s.spOk?'<span class=ok>conectado</span> · ':(s.spId&&s.spSec?'falta autorizar · ':'não configurado · '))+esc(sp.status||'');
 $('spNow').textContent=sp.title?((sp.playing?'▶ ':'❚❚ ')+sp.title+' — '+sp.artist):'';
 const tp=s.ntfy||'SEU-TOPICO';$('curl').textContent=`curl -d "Reunião em 10 min" -H "Tags: agenda" ntfy.sh/${tp}`;$('mail').textContent=`ntfy-${tp}@ntfy.sh`;$('local').textContent=`http://${t.ip}/notify?title=Oi&src=chat`;
 EV=ST.events;
 $('evs').innerHTML=EV.map((e,i)=>`<li><em>${p2(e.m/60|0)}:${p2(e.m%60)}</em><span>${e.a?'⏰ ':''}${e.t}</span><small>${rep(e.d)}${e.l?' · '+e.l+' min antes':''}</small><button onclick="delEv(${i})">✕</button></li>`).join('');
 $('cal').innerHTML=ST.cal.slice(0,10).map(e=>`<li><em>${p2(e.m/60|0)}:${p2(e.m%60)}</em><span>📅 ${e.t}</span><small>${String(e.dt).slice(6)}/${String(e.dt).slice(4,6)} · calendário</small></li>`).join('');
 $('hist').innerHTML=ST.history.slice(0,6).map(n=>`<li><span>${n.t}</span><small>${n.src}</small></li>`).join('');
}
function load(){fetch('/api/state').then(r=>r.json()).then(j=>{ST=j;render()}).catch(()=>{})}
load();setInterval(load,5000);
let GM=[],PD=0;const PB=['Cima','Baixo','Esquerda','Direita','A','B','X','Y','L','R','Select','Start'];
$('pdM').innerHTML=PB.map((b,i)=>`<label>${b}<select id="pd${i}" onchange="pdSwap(${i})">${PB.map((f,j)=>`<option value=${j}>botão ${f}</option>`).join('')}</select></label>`).join('');
function pdPut(m){PD=[];m.forEach((v,i)=>PD[v]=i);PD.forEach((p,v)=>$('pd'+v).value=p)}
function pdSwap(v){const n=+$('pd'+v).value,o=PD.indexOf(n);PD[o]=PD[v];PD[v]=n;$('pd'+o).value=PD[o]}
function pdSave(){const m=[];PD.forEach((p,v)=>m[p]=v);post('/api/games/cmd',{map:m}).then(()=>toast('botões salvos')).catch(()=>toast('o relógio não respondeu'))}
function games(){return fetch('/api/games').then(r=>r.json()).then(g=>{GM=g.files;$('gmSt').textContent=(g.free/1048576).toFixed(1).replace('.',',')+' MB livres.'+(g.card?' Cartão SD lido.':' Sem cartão SD.')+(g.running?' Jogando agora: '+g.curT+'.':'');
 $('pdSt').textContent=g.pad?'Controle ligado.':g.seeking?'Procurando o controle…':'Controle desligado. Ligue e abra a tela Jogos.';if(!PD)pdPut(g.map);
 $('gms').innerHTML=GM.map((f,i)=>`<li><span>${esc(f.t)}</span><small>${f.sd?'cartão SD':Math.ceil(f.s/1024)+' KB'}${f.sav?' · salvo':''}</small><button onclick="gmCmd({play:GM[${i}].n})">Jogar</button>${f.sd?'':`<button onclick="if(confirm('Apagar '+GM[${i}].t+' e o que foi salvo nele?'))gmCmd({del:GM[${i}].n})">✕</button>`}</li>`).join('')}).catch(()=>{})}
function gmCmd(b){post('/api/games/cmd',b).then(()=>setTimeout(games,600)).catch(()=>toast('o relógio não respondeu'))}
async function gmUp(fs){$('gmB').disabled=true;for(const f of fs){$('gmB').textContent='Enviando '+f.name+'…';const d=new FormData();d.append('f',f,f.name);
 try{const r=await(await fetch('/api/games',{method:'POST',body:d})).json();if(r.ok)toast('jogo recebido');else alert(f.name+': '+r.err)}catch(e){alert(f.name+': o envio falhou')}}
 $('gmB').disabled=false;$('gmB').textContent='Enviar jogo';$('gmF').value='';games()}
games();setInterval(games,15000);
let SEL=null;
function bars(r){const n=r>-55?4:r>-65?3:r>-75?2:1;return '<span class=bars>'+[1,2,3,4].map(i=>`<i class="${i<=n?'on':''}" style="height:${i*3+2}px"></i>`).join('')+'</span>'}
function esc(t){return String(t).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]))}
function scan(fresh){$('nets').innerHTML='<div class=sub>procurando redes…</div>';fetch('/api/scan'+(fresh?'?fresh=1':'')).then(r=>r.json()).then(a=>{window.NETS=a;$('nets').innerHTML=a.length?a.map((n,i)=>`<button class="net" id="n${i}" onclick="pick(${i})">${bars(n.r)}<b>${esc(n.s)}</b><span>${n.l?'🔒':''}</span></button>`).join(''):'<div class=sub>nenhuma rede encontrada. Toque em Procurar de novo.</div>'}).catch(()=>{$('nets').innerHTML='<div class=sub>não deu para procurar agora</div>'})}
function pick(i){document.querySelectorAll('.net').forEach(b=>b.classList.remove('sel'));$('go').style.display='inline-block';$('pw').style.display='block';
 if(i===null){SEL=null;$('other').style.display='block';$('pwName').textContent='a rede';$('ssid').focus();return}
 $('other').style.display='none';SEL=NETS[i].s;$('n'+i).classList.add('sel');$('pwName').textContent=SEL;$('pw').style.display=NETS[i].l?'block':'none';if(NETS[i].l)$('pass').focus()}
function saveWifi(){const ssid=SEL||$('ssid').value.trim();if(!ssid){toast('escolha uma rede');return}
 post('/api/settings',{ssid,pass:$('pass').value}).catch(()=>{});document.body.innerHTML='<main><h1>Conectando…</h1><p class=sub>O relógio vai reiniciar e entrar em <b>'+esc(ssid)+'</b>. Volte o celular para o seu Wi-Fi e abra <b>http://relogio.local</b> em uns 20 segundos.</p><p class=sub>Se a senha estiver errada, a rede Relogio-Construtor volta a aparecer.</p></main>'}
scan(0);
function saveInteg(){post('/api/settings',{ntfy:$('ntfy').value.trim(),ics:$('ics').value.trim()}).then(()=>{toast('salvo');setTimeout(load,1500)})}
function saveLook(){post('/api/settings',{face:+$('face').value,theme:+$('theme').value,outfit:+$('outfit').value,uiTheme:+$('uiTheme').value,h24:$('h24').value=='1',bright:+$('bright').value,vol:+$('vol').value,msg:$('msg').value,city:$('city').value,lat:parseFloat($('lat').value),lon:parseFloat($('lon').value)}).then(()=>toast('salvo'))}
let OFFT=0,OFFQ=null;
function offSet(k,def){OFFT=Date.now();const v=def?'':$(k).value;if(def){$(k).value=ST.s[k+'Def'];toast('padrão')}$(k+'L').textContent=def?'(padrão)':'(personalizada)';
 clearTimeout(OFFQ);OFFQ=setTimeout(()=>post('/api/settings',{[k]:v}).then(()=>{OFFT=Date.now()}),def?0:150)}
function saveDnd(){post('/api/settings',{dnd:$('dnd').value=='1',dndFrom:+$('dndFrom').value,dndTo:+$('dndTo').value}).then(()=>toast('salvo'))}
function play(n){post('/api/settings',{play:n}).then(()=>toast('ok'))}
function saveAdv(){post('/api/settings',{tpSwap:$('tpSwap').value=='1',tpInvX:$('tpInvX').value=='1',tpInvY:$('tpInvY').value=='1',lcdInv:$('lcdInv').value=='1',lcdBgr:$('lcdBgr').value=='1',wx:$('wx').value}).then(()=>toast('salvo'))}
function findCity(){const q=$('cq').value.trim();if(q.length<2)return;$('cres').innerHTML='buscando...';fetch('/api/geocode?q='+encodeURIComponent(q)).then(r=>r.json()).then(a=>{$('cres').innerHTML='';if(!a.length){$('cres').textContent='nada encontrado (o relógio precisa estar na internet)';return}a.forEach(c=>{const b=document.createElement('button');b.className='btn';b.textContent=c.name+(c.admin1?' · '+c.admin1:'')+(c.country?' · '+c.country:'');b.onclick=()=>{$('city').value=c.name;$('lat').value=(+c.lat).toFixed(3);$('lon').value=(+c.lon).toFixed(3);$('cres').innerHTML='';saveLook()};$('cres').appendChild(b)})}).catch(()=>{$('cres').textContent='erro na busca'})}
function calib(){post('/api/calib',{}).then(()=>toast('toque nos alvos que aparecem na tela'))}
post('/api/time',{t:Math.floor(Date.now()/1000)});
function geo(){navigator.geolocation&&navigator.geolocation.getCurrentPosition(p=>{$('lat').value=p.coords.latitude.toFixed(3);$('lon').value=p.coords.longitude.toFixed(3);$('city').value='minha cidade'})}
function saveEv(){return post('/api/events',EV).then(load)}
function addEv(){const [h,m]=($('evH').value||'15:00').split(':').map(Number),d=+$('evR').value,n=new Date();
 EV.push({t:$('evT').value||'Compromisso',m:h*60+m,d,dt:d?0:n.getFullYear()*10000+(n.getMonth()+1)*100+n.getDate(),l:+$('evL').value,a:$('evA').value=='1'});$('evT').value='';saveEv().then(()=>toast('salvo na agenda'))}
function delEv(i){EV.splice(i,1);saveEv()}
function saveSp(){const o={spId:$('spId').value.trim(),spBan:$('spBan').value=='1'};if($('spSec').value.trim())o.spSec=$('spSec').value.trim();post('/api/settings',o).then(()=>{$('spSec').value='';toast('salvo');setTimeout(load,800)})}
function authSp(){const sp=ST.spotify||{},id=$('spId').value.trim()||ST.s.spId;if(!id){toast('cole o Client ID e salve antes');return}
 window.open('https://accounts.spotify.com/authorize?response_type=code&client_id='+encodeURIComponent(id)+'&scope='+encodeURIComponent(sp.scopes)+'&redirect_uri='+encodeURIComponent(sp.redirect)+'&show_dialog=true','_blank')}
function codeSp(){const c=$('spCode').value.trim();if(!c){toast('cole o endereço');return}toast('conectando…');post('/api/spotify',{code:c}).then(j=>{if(j.ok){toast('Spotify conectado');$('spCode').value=''}else toast(j.err||'não deu');load()}).catch(()=>toast('erro'))}
function tn(src,title,msg,prio=3){post('/api/notify',{src,title,msg,prio}).then(()=>toast('enviado'))}
</script></body></html>)HTML";
