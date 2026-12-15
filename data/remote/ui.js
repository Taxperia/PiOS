// SPDX-License-Identifier: GPL-3.0-or-later
const $=id=>document.getElementById(id);
const tr={starting:'PiOS başlatılıyor…',retry:'Tekrar dene',username:'Kullanıcı adı',password:'Parola',signin:'Devam et',logout:'Oturumu kapat',reconnect:'Yeniden bağlan',complete:'Kurulum tamamlandı',restart:'Cihaz yeniden başlayacak. Ağına yeniden bağlanıp bu adresi tekrar açın. Tarayıcı erişimini açtıysanız yeni yerel hesabınızla giriş yapın.'};
const originals=new Map([...document.querySelectorAll('[data-i18n]')].map(node=>[node,node.textContent]));
tr.connectionReport='Bağlantı raporunu indir';
Object.assign(tr,{desktopTools:'Oturum araçları',clipboard:'Pano metni',clipboardSend:'PiOS’a gönder',clipboardReceive:'PiOS panosunu göster',idleTimeout:'Boşta kalınca oturumu kapat',idleOff:'Kapalı',idle15:'15 dakika',idle30:'30 dakika',idle60:'60 dakika'});
Object.assign(tr,{renderMode:'Masaüstü görüntüsü',renderSharp:'Net · otomatik',renderFit:'Pencereye sığdır',renderEconomy:'Daha az veri kullan'});
let language=navigator.language.startsWith('tr')?'tr':'en';
let mode='setup',role='',csrf='',booting=true,connecting=false,signingIn=false,completed=false,rfb=null,connectionTimer=null,desktopConnected=false;
let reconnecting=false,retryAttempt=0,retryTimer=null,generation=0,connectedSince=0,lastActivity=Date.now(),renewalSupported=false;
let loginCooldownUntil=0;
let remoteClipboard='', pendingPaste=null, idleMinutes=0;
let renderMode='sharp', renderObserver=null;
const clipboardLimit=262144;
try{idleMinutes=Number(localStorage.getItem('pios-idle-minutes'))||0;}catch{}
try{renderMode=localStorage.getItem('pios-render-mode')||'sharp';}catch{}
if(![0,15,30,60].includes(idleMinutes))idleMinutes=0;
if(!['sharp','fit','economy'].includes(renderMode))renderMode='sharp';
$('idle-timeout').value=String(idleMinutes);
$('desktop-render').value=renderMode;
// Retained for explicit legacy previews; the normal flow returns to account sign-in.
const legacyCompletionScreen=document.documentElement.dataset.legacyCompletionScreen==='true';
const text=(en,turkish)=>language==='tr'?turkish:en;
function error(message=''){$('error').hidden=!message;$('error').textContent=message;}
function status(message=''){$('connection').textContent=message;$('desktop-status').textContent=message;}
function updateClock(){const now=new Date();for(const clock of document.querySelectorAll('.clock'))clock.textContent=now.toLocaleTimeString(language,{hour:'2-digit',minute:'2-digit'});$('calendar-date').textContent=now.toLocaleDateString(language,{weekday:'long',day:'numeric',month:'long'});}
function translate(){$('language').value=language;document.documentElement.lang=language;for(const [node,original]of originals)node.textContent=language==='tr'?(tr[node.dataset.i18n]||original):original;updateClock();render();}
function render(){
    document.body.dataset.phase=booting?'boot':completed?'done':connecting&&!reconnecting?'connecting':role?'desktop':'login';
    $('boot').hidden=!booting&&(!connecting||reconnecting);
    $('boot-status').textContent=connecting?text('Opening your desktop…','Masaüstünüz açılıyor…'):text('Starting PiOS…','PiOS başlatılıyor…');
    $('login').hidden=booting||!!role||completed;$('desktop').hidden=!role||completed;$('done').hidden=!completed;
    $('logout').hidden=!role||completed;
    $('connection-report').hidden=role!=='setup';
    $('login-title').textContent=mode==='setup'?text('Welcome to PiOS','PiOS’a hoş geldiniz'):text('Sign in to PiOS','PiOS’a giriş yap');
    $('login-help').textContent=mode==='setup'?text('Enter your one-time setup password to open the desktop and set up this device.','Masaüstünü açıp cihazı kurmak için tek kullanımlık kurulum parolanızı girin.'):text('Sign in with your local account.','Yerel kullanıcı hesabınızla giriş yapın.');
    $('username-label').hidden=mode==='setup';$('login-user').required=mode!=='setup';$('login-user').disabled=mode==='setup'||signingIn;
    const cooldown=Math.max(0,Math.ceil((loginCooldownUntil-Date.now())/1000));
    $('sign-in').disabled=signingIn||cooldown>0;$('sign-in').textContent=cooldown?text(`Try again in ${cooldown}s`,`${cooldown} sn sonra tekrar dene`):signingIn?text('Signing in…','Giriş yapılıyor…'):text('Continue','Devam et');
    $('connection-panel').hidden=!role||completed||desktopConnected||booting||(connecting&&!reconnecting);
    $('reconnect').hidden=reconnecting;
    $('desktop-tools').hidden=!desktopConnected||role!=='desktop';
    if(!role)status();
}
async function api(path,body){
    const response=await fetch(path,{method:body?'POST':'GET',headers:body?{'Content-Type':'application/json','X-CSRF-Token':csrf}:{},body:body?JSON.stringify(body):undefined,credentials:'same-origin',cache:'no-store',signal:AbortSignal.timeout(20000)});
    const result=await response.json();
    if(!response.ok){const message=response.status===429?text('Too many attempts. Wait for the countdown, then try again.','Çok fazla deneme yapıldı. Geri sayım bitince tekrar deneyin.'):result.error==='Sign-in failed'?text('Sign-in failed. Check your username and password.','Giriş başarısız. Kullanıcı adınızı ve parolanızı kontrol edin.'):result.error==='Sign in again'?text('Your session expired. Sign in again.','Oturumunuz sona erdi. Tekrar giriş yapın.'):result.error;const failure=new Error(message||text('Request failed. Retry shortly.','İşlem başarısız. Biraz sonra tekrar deneyin.'));failure.status=response.status;failure.retryAfter=Math.max(1,Math.min(60,Number(result.retryAfter)||60));throw failure;}
    return result;
}
async function refresh(){const result=await api('/api/state');role=result.role;csrf=result.csrf;mode=result.mode||mode;renewalSupported=!!result.sessionRenewal;render();}
function disconnect(){generation++;clearTimeout(connectionTimer);clearTimeout(retryTimer);const client=rfb;rfb=null;renderObserver?.disconnect();renderObserver=null;client?.disconnect();connecting=false;desktopConnected=false;pendingPaste=null;remoteClipboard='';$('clipboard-text').value='';$('desktop-tools').open=false;$('clipboard-status').hidden=true;}
function signedOut(){disconnect();role='';csrf='';reconnecting=false;retryAttempt=0;$('screen').replaceChildren();render();$(mode==='setup'?'login-password':'login-user').focus();}
function desktopFailure(message){disconnect();reconnecting=false;status(message);render();error();}
async function disconnected(client){
    if(rfb!==client)return;
    if(desktopConnected&&Date.now()-connectedSince>=30000)retryAttempt=0;
    rfb=null; // The transport already closed; do not disconnect it a second time.
    // The native installer owns completion/reboot. Never infer success just
    // from a broken stream; confirm a completed setup with the device first.
    disconnect();
    const current=generation;
    if(mode==='setup')try{const result=await api('/api/mode');if(current!==generation)return;if(result.mode==='desktop'){
        mode='desktop';
        if(legacyCompletionScreen){completed=true;role='';render();}
        else signedOut();
        error();
        return;
    }}catch{}
    if(current===generation)recover();
}
function recover(){
    if(!role)return;
    disconnect();
    if(++retryAttempt>5){desktopFailure(text('The desktop is unavailable. Reconnect or sign in again.','Masaüstüne ulaşılamıyor. Yeniden bağlanın veya tekrar giriş yapın.'));return;}
    reconnecting=true;error();status(text('Reconnecting to your desktop…','Masaüstüne yeniden bağlanılıyor…'));render();
    retryTimer=setTimeout(async()=>{
        const current=generation;
        try{await refresh();if(current===generation&&role)await connectDesktop(true);}
        catch(e){if(current!==generation||!role)return;if(e.status===401||e.status===403){signedOut();error(e.message);}else recover();}
    },[1000,2000,4000,8000,12000][retryAttempt-1]);
}
async function connectDesktop(recovery=false){
    disconnect();if(!recovery)retryAttempt=0;reconnecting=recovery;const current=generation;
    $('screen').replaceChildren();error();connecting=true;render();
    connectionTimer=setTimeout(()=>{if(current===generation)recover();},30000);
    try{
        const {default:RFB}=await import('/novnc/core/rfb.js');if(!connecting||current!==generation)return;
        const url=new URL('/desktop-socket',location.href);url.protocol=location.protocol==='https:'?'wss:':'ws:';
        const client=new RFB($('screen'),url.href);rfb=client;client.resizeSession=true;client.focusOnClick=true;applyRenderMode(client);
        renderObserver=new MutationObserver(()=>{if(rfb===client)updateViewport(client);});
        renderObserver.observe($('screen'),{subtree:true,childList:true,attributes:true,attributeFilter:['width','height']});
        client.addEventListener('connect',()=>{if(rfb!==client)return;clearTimeout(connectionTimer);connecting=false;reconnecting=false;desktopConnected=true;connectedSince=Date.now();lastActivity=connectedSince;status(text('Connected to your PiOS desktop','PiOS masaüstünüze bağlandı'));render();client.focus();});
        client.addEventListener('clipboard',event=>{if(rfb===client&&role==='desktop'&&typeof event.detail?.text==='string')remoteClipboard=event.detail.text.slice(0,clipboardLimit);});
        client.addEventListener('disconnect',()=>{void disconnected(client);});
        client.addEventListener('securityfailure',()=>{if(rfb===client){signedOut();error(text('Desktop authentication failed. Sign in again.','Masaüstü doğrulaması başarısız. Tekrar giriş yapın.'));}});
    }catch{if(current===generation)recover();}
}
function applyRenderMode(client){
    const mode=role==='desktop'?renderMode:'fit';
    client.clipViewport=false;
    client.qualityLevel=mode==='economy'?5:9;
    client.compressionLevel=mode==='economy'?5:2;
    updateViewport(client);
}
function updateViewport(client){
    const screen=$('screen'),canvas=screen.querySelector('canvas');
    const tooLarge=canvas&&(canvas.width>screen.clientWidth||canvas.height>screen.clientHeight);
    const scale=!!tooLarge||role!=='desktop'||renderMode!=='sharp';
    if(client.scaleViewport!==scale)client.scaleViewport=scale;
}
window.addEventListener('resize',()=>{if(rfb)updateViewport(rfb);});
function handle(operation){return async event=>{event?.preventDefault();error();try{await operation();}catch(e){if(role&&(e.status===401||e.status===403))signedOut();error(e.message||text('The connection changed. Reconnect to the device and retry.','Bağlantı değişti. Cihaza yeniden bağlanıp tekrar deneyin.'));}};}
async function signIn(){
    if(signingIn||loginCooldownUntil>Date.now())return;
    const username=$('login-user').value.trim().toLowerCase();
    if(mode!=='setup'&&!/^[a-z][a-z0-9_-]{1,30}$/.test(username))throw new Error(text('Use your account name, for example taxperia.','Hesap adını kullanın; örneğin taxperia.'));
    $('login-user').value=username;signingIn=true;render();
    try{const result=await api('/api/login',{username,password:$('login-password').value});$('login-password').value='';role=result.role;csrf=result.csrf;await refresh();await connectDesktop();}
    catch(e){if(e.status===429)loginCooldownUntil=Date.now()+e.retryAfter*1000;throw e;}
    finally{signingIn=false;render();}
}
const signOut=handle(async()=>{try{await api('/api/logout',{});}catch(e){if(e.status!==401&&e.status!==403)throw e;}signedOut();location.reload();});
$('login-form').addEventListener('submit',handle(signIn));
$('logout').addEventListener('click',signOut);$('desktop-logout').addEventListener('click',signOut);
$('desktop-tools-logout').addEventListener('click',signOut);
$('desktop-render').addEventListener('change',()=>{
    renderMode=$('desktop-render').value;
    if(rfb)applyRenderMode(rfb);
    try{localStorage.setItem('pios-render-mode',renderMode);}catch{}
});
$('idle-timeout').addEventListener('change',()=>{idleMinutes=Number($('idle-timeout').value);lastActivity=Date.now();try{localStorage.setItem('pios-idle-minutes',String(idleMinutes));}catch{}});
function clipboardStatus(message){$('clipboard-status').textContent=message;$('clipboard-status').hidden=!message;}
function pasteInDesktop(client,shift){
    client.sendKey(0xffe3,'ControlLeft',true);
    if(shift)client.sendKey(0xffe1,'ShiftLeft',true);
    client.sendKey(0x76,'KeyV');
    if(shift)client.sendKey(0xffe1,'ShiftLeft',false);
    client.sendKey(0xffe3,'ControlLeft',false);
}
function desktopHasFocus(){return desktopConnected&&role==='desktop'&&$('screen').contains(document.activeElement);}
window.addEventListener('keydown',event=>{
    if(!desktopHasFocus()||event.code!=='KeyV'||event.altKey||!(event.ctrlKey||event.metaKey))return;
    event.stopImmediatePropagation();
    if(event.repeat)return;
    const request={client:rfb,shift:event.shiftKey};pendingPaste=request;
    // Browsers dispatch paste after keydown. Forward the key after its text.
    setTimeout(()=>{if(pendingPaste===request){pendingPaste=null;if(rfb===request.client)pasteInDesktop(rfb,request.shift);}},100);
},true);
window.addEventListener('paste',event=>{
    if(!desktopHasFocus())return;
    const value=event.clipboardData?.getData('text/plain');
    if(!value)return;
    event.preventDefault();event.stopImmediatePropagation();
    const shift=pendingPaste?.shift??false;pendingPaste=null;
    rfb.clipboardPasteFrom(value.slice(0,clipboardLimit));
    pasteInDesktop(rfb,shift);
},true);
$('clipboard-send').addEventListener('click',()=>{if(!desktopConnected||role!=='desktop')return;rfb.clipboardPasteFrom($('clipboard-text').value.slice(0,clipboardLimit));clipboardStatus(text('Sent. Paste it in PiOS with Ctrl+V.','Gönderildi. PiOS’ta Ctrl+V ile yapıştırabilirsin.'));});
$('clipboard-receive').addEventListener('click',()=>{if(!desktopConnected||role!=='desktop')return;$('clipboard-text').value=remoteClipboard;$('clipboard-text').select();clipboardStatus(text('Use Ctrl+C to copy the selected text.','Seçili metni Ctrl+C ile kopyalayabilirsin.'));});
$('language').addEventListener('change',()=>{language=$('language').value;translate();});
$('connection-report').addEventListener('click',handle(async()=>{
    const report=await api('/api/diagnostics');
    const url=URL.createObjectURL(new Blob([JSON.stringify(report,null,2)],{type:'application/json'}));
    const link=document.createElement('a');link.href=url;link.download='pios-connection-report.json';link.click();
    setTimeout(()=>URL.revokeObjectURL(url),1000);
}));
$('reconnect').addEventListener('click',handle(async()=>{await refresh();await connectDesktop();}));
for(const event of ['pointerdown','pointermove','keydown','wheel'])window.addEventListener(event,()=>{lastActivity=Date.now();},{capture:true,passive:true});
setInterval(async()=>{
    if(!renewalSupported||!desktopConnected||document.hidden||Date.now()-lastActivity>90000)return;
    try{await api('/api/keepalive',{});}catch(e){if(e.status===401||e.status===403){signedOut();error(e.message);}}
},60000);
async function start(){
    booting=true;completed=false;$('retry-start').hidden=true;error();translate();
    try{mode=(await api('/api/mode')).mode;try{await refresh();}catch(e){if(e.status!==401)throw e;role='';}booting=false;render();if(role)await connectDesktop();else $(mode==='setup'?'login-password':'login-user').focus();}
    catch(e){error(e.message);$('retry-start').hidden=false;}
}
$('retry-start').addEventListener('click',start);setInterval(()=>{updateClock();if(idleMinutes&&desktopConnected&&role==='desktop'&&Date.now()-lastActivity>=idleMinutes*60000){lastActivity=Date.now();void signOut();}if(loginCooldownUntil){if(loginCooldownUntil<=Date.now()){loginCooldownUntil=0;error();}render();}},1000);start();
