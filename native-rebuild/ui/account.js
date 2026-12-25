import {USER_ICON_PATH} from './icons.js';
import {syncSettingsControlBusy} from './settings-frame.js';
import {validAccountState,validAccountName} from './settings-account-protocol.js';

export {validAccountState as isAccountSnapshot};

// A 48px copy of the badge; no remote resources.
export const VIP_BADGE_URL='data:image/webp;base64,UklGRqYFAABXRUJQVlA4WAoAAAAQAAAALwAALwAAQUxQSFMBAAABkEPbtqk9+7fNylZnu3Nsp3Iq27Zt27Ztm52Nd27wvXfPvVEbEROA/3insLTyhu279R8zbcHy9du2rF0yd9KwXp1aVecn+tkxeAy4+oVIEPebkx0cJfzOkPKtLpYcdpGG0y0NIC0bW8j/qseraBOf+6TpcSdbi0jbQTZqSV4IIXi+ZAAIfC4nTBnoiguwgKSFRQbqjwxDhWB4H7GKlAg5mvhUt5PnGUjNpk5CswrH0wykYg0Q84KB+G75Aaj8poBk36Ti1z4MxGTUhU27VQzEMwimHue5SHKdvRnCn8txnveE1ZyP6p6GwXoLQ9X7LMgOVWQ0hrT9KjUDwOh+QsVKew6EPuQ76Q7elBdc90PAXfKJ50UK+JsbHJ9KoLIPg9EMaqfLdYdih7UyE6Hcda+1xfbq4HXMynon6Oh7zGy1M/T0WGDjy3AHaJsz8+ihMYn4NwYAVlA4ICwEAADQFQCdASowADAAPjEYiUMiIaEVXVSsIAMEtgBOmWEhZkCVN+l/fzkTyrQmvE66UXmA86D0Z+gB/Veo59ADy0v2d+EX9yK6r9M3rH4XfHXtflEIzqzFqrpLdxf/qvTHvBjDebH6G9gX+Wf0//Sf2H90viq9fn7gex9+qK7QOtq1DK22h3Z95jKAIuvwPRFsPL/1oGGnonaIfpZjkUFs+LaE0nay81FeOe/t3/Dl9HF9yGITvpnymAAA7UJl/06VJD4r+72uQYafwMZewiS3+sQk5oLO6udPJLFt4HUwn/7u3WgxJf7hIRslSAYUIJtr6dNPhIPsG0SaMkG0QRFt56+1JXh/P/Vo65bqj7iRd7bE1F7pajVY0PxI4muH6jjDXBCOgqvGPLlR5l3UkHP/uB/8PdF4dLqJGvmU9qKGWCf8BNtfjtu00enHvM7PYYOW+UbqVPl+r6fCccisEGEJcnxIWe2tXE7Cvrs7XbHyve6fcqxycztP2DgP0mJ/Uqmev/5aBzKE9oHec2nfhCCFoBInduWbcQ8IvkYBiecR7Ob86Y+tISsT/rBN5MN3Su+9Svc6Jo7gyQEd9KBIU6Ip9usaGnrKb/N3fn9oPGI/zzUFQICjLCZWJIB8eqft9ynSU7qcISv+fFBizavVYVTRdseHP9QaaN/W27vCRKojSeHD8nbRLoy1VgkaPhbx/olW3XcvZ9Nwq7jeq2uWzE6pAcaSciYJxux2NI08KroFpiOo4RtYe31U0Te6MC6P3zDwWydnVCrSz49qSCv8dQ7cxwgqnSpza2442Xg31xuG7cIHCHdNJR+1bM+KfKvp7cgfZvvguklX6q2xQq3Mx0s7g7Gbwa/D7xrSU9X6eatpzNSvtkXCuaUd9ER/Q9FO4jzgR9bPTNaKnrfOj1V9hf/HJ33chqb0k4J0NN38BQfEB/QMC8IJlcgwbNoT6QKLzZCd4P/53sgHf39d+SobmWUM8zSm0PadvIhCDWbXn7iwG71YeD/7mJLlrpc9qzEUrsj4sn4Kne/c8gzXmMqo8jZgq0lO3hb8sDuJZ/0DlOWWk5CBbzRZ1m4Si+G67KgS9+MdEnHFTHj7sS5Mpj+EUeDdEkQ2ecAFsFMpMIE+GyVcpgybnYRIsHLPOjt//o2ab9DpKZPn/n8+W+cmLkjQBzOQN/dbNLraLq+IYtyXAYR/lqCuGoYcsc2jJ3mH/jsKLV4dQQF90Mad9ek5xClk7Q7N8rfLuZqvLnjdD/8o08u3+Pg54FWzJA0u80cyBODKiLPULMPPM+Z0lYS252RegtwMqbEfOheizLbfKz5J8pVijxAszBQCDXMnG8sNFN+JloeXFP5i4CNudZ/DXS5T+g5YgJzIfD7xTpdVF7aZ5c7D/0yO/T/9vO53Df09ULT/HlXX1JDuqwgyugh0CVMAAAA=';
export const LUME_LOGO='<svg viewBox="0 0 512 512" aria-hidden="true"><path fill="currentColor" fill-rule="evenodd" d="M100.5 166.545V346.545L143.338 371.259L143.339 284.45L234.561 337.078L234.56 423.887L256.5 436.545L278.439 423.887V261.16L234.561 235.776V286.45L143.339 233.822V190.776L100.5 166.545ZM256.5 76.5449L149.175 138.788L303.843 227.105V360.854L303.559 361.021L303.843 361.513L303.842 409.232L412.5 346.545V298.169L347.721 335.54V201.16L235.347 136.96L255.955 125.071L370.815 191.336V298.083L412.5 275.006V166.545L256.5 76.5449Z"/></svg>';

// Font Awesome paths, without a runtime icon dependency.
const actionPaths={
  chooseAvatar:'M149.1 64.8L138.7 96 64 96C28.7 96 0 124.7 0 160L0 416c0 35.3 28.7 64 64 64l384 0c35.3 0 64-28.7 64-64l0-256c0-35.3-28.7-64-64-64l-74.7 0-10.4-31.2C356.4 45.2 338.1 32 317.4 32L194.6 32c-20.7 0-39 13.2-45.5 32.8zM256 192a96 96 0 1 1 0 192 96 96 0 1 1 0-192z',
  refresh:'M480.1 192l7.9 0c13.3 0 24-10.7 24-24l0-144c0-9.7-5.8-18.5-14.8-22.2S477.9 .2 471 7L419.3 58.8C375 22.1 318 0 256 0 127 0 20.3 95.4 2.6 219.5 .1 237 12.2 253.2 29.7 255.7s33.7-9.7 36.2-27.1C79.2 135.5 159.3 64 256 64 300.4 64 341.2 79 373.7 104.3L327 151c-6.9 6.9-8.9 17.2-5.2 26.2S334.3 192 344 192l136.1 0zm29.4 100.5c2.5-17.5-9.7-33.7-27.1-36.2s-33.7 9.7-36.2 27.1c-13.3 93-93.4 164.5-190.1 164.5-44.4 0-85.2-15-117.7-40.3L185 361c6.9-6.9 8.9-17.2 5.2-26.2S177.7 320 168 320L24 320c-13.3 0-24 10.7-24 24L0 488c0 9.7 5.8 18.5 14.8 22.2S34.1 511.8 41 505l51.8-51.8C137 489.9 194 512 256 512 385 512 491.7 416.6 509.4 292.5z',
  logout:'M505 273c9.4-9.4 9.4-24.6 0-33.9L361 95c-6.9-6.9-17.2-8.9-26.2-5.2S320 102.3 320 112l0 80-112 0c-26.5 0-48 21.5-48 48l0 32c0 26.5 21.5 48 48 48l112 0 0 80c0 9.7 5.8 18.5 14.8 22.2s19.3 1.7 26.2-5.2L505 273zM160 96c17.7 0 32-14.3 32-32s-14.3-32-32-32L96 32C43 32 0 75 0 128L0 384c0 53 43 96 96 96l64 0c17.7 0 32-14.3 32-32s-14.3-32-32-32l-64 0c-17.7 0-32-14.3-32-32l0-256c0-17.7 14.3-32 32-32l64 0z',
};
const actionIcon=path=>`<svg viewBox="0 0 512 512" aria-hidden="true"><path fill="currentColor" d="${path}"/></svg>`;
export const REFRESH_ICON=actionIcon(actionPaths.refresh);

const text={
  ru:{
    login:'Вход в аккаунт',cancelLogin:'Отменить вход',logout:'Выйти',refresh:'Обновить профиль',updateName:'Сохранить',chooseAvatar:'Сменить аватар',snapshot:'Повторить',retryRestore:'Повторить сейчас',
    signedOut:'Вход нужен, только если вы хотите скачать больше 10 обоев из каталога. Аккаунт ведёт автор исходной программы Lume, его сайт на китайском.',restoring:'Восстанавливаем вход...',reconnecting:'Вход сохранён. Ждём соединения.',authorizing:'Завершите вход в браузере...',
    signedIn:'Вход выполнен',profileTitle:'Профиль',name:'Имя',avatar:'Аватар',sessionTitle:'Сеанс',
    sessionDescription:'При выходе сохранённый вход на этом устройстве удалится.',vip:'VIP',unknownExpiry:'Срок VIP неизвестен',
    expires:'Действует до',remaining:'Осталось',expired:'VIP закончился',saving:'Выполняем...',saved:'Профиль сохранён',fallbackName:'Пользователь',
  },
  en:{
    login:'Sign in',cancelLogin:'Cancel sign-in',logout:'Sign out',refresh:'Refresh profile',updateName:'Save changes',chooseAvatar:'Change avatar',snapshot:'Retry',retryRestore:'Retry now',
    signedOut:'You only need an account to download more than 10 wallpapers from the catalog. It belongs to the author of the original Lume program, and the site is in Chinese.',restoring:'Restoring your session...',reconnecting:'Your session was kept. Waiting to reconnect.',authorizing:'Complete sign-in in your browser...',
    signedIn:'Signed in',profileTitle:'Profile',name:'Nickname',avatar:'User avatar',sessionTitle:'Account session',
    sessionDescription:'Signing out removes the saved session on this device.',vip:'VIP member',unknownExpiry:'VIP expiry is unknown',
    expires:'Valid until',remaining:'Remaining',expired:'VIP expired',saving:'Working...',saved:'Profile saved',fallbackName:'User',
  },
};
// The native error field also carries the code of a successful local sign-out.
const statusMessages={
  'local-logout':['Вы вышли на этом устройстве.','Signed out on this device.'],
};
const errors={
  network:['Нет сети. Проверьте подключение.','Network connection failed. Please try again.'],
  storage:['Не удалось сохранить вход. Попробуйте ещё раз.','Could not save the session. Please try again.'],
  expired:['Срок входа истёк. Войдите снова.','Your session expired. Please sign in again.'],
  cancelled:['Вход отменён.','Sign-in cancelled.'],
  'invalid-name':['Имя: от 2 до 32 символов.','Use 2-32 Unicode characters without control characters.'],
  'avatar-type':['Подойдёт JPG, PNG или WebP.','Choose a JPG, PNG or WebP image.'],
  'avatar-too-large':['Картинка не больше 2 МБ.','The avatar must not exceed 2 MiB.'],
  'avatar-upload':['Не удалось загрузить аватар. Попробуйте ещё раз.','Avatar upload failed. Please try again.'],
  browser:['Не удалось открыть браузер.','Could not open the sign-in browser.'],
  'protocol-registration-failed':['Не удалось подготовить вход. Попробуйте ещё раз.','Sign-in callback registration failed. Please try again.'],
  timeout:['Вход занял слишком много времени. Попробуйте ещё раз.','Sign-in timed out. Please try again.'],
  unavailable:['Нет связи с программой. Аккаунт недоступен.','The host is disconnected. Account service is unavailable.'],
  busy:['Предыдущее действие ещё не закончено.','An account operation is still in progress.'],
  service:['Сервис аккаунтов недоступен. Попробуйте позже.','The account service is unavailable. Please try again.'],
  verification:['Не удалось проверить вход. Войдите снова.','Sign-in verification failed. Please sign in again.'],
  denied:['Вход отклонён. Попробуйте ещё раз.','Sign-in authorization was denied. Please try again.'],
  corrupt:['Сохранённый вход повреждён. Войдите снова.','The saved session is damaged. Please sign in again.'],
  logout:['Не удалось выйти до конца. Попробуйте ещё раз.','Sign-out did not finish completely. Please try again.'],
  unknown:['Не получилось. Попробуйте позже.','The account operation failed. Please try again.'],
};
const aliases={
  'auth-required':'expired','session-expired':'expired','invalid-session':'expired','token-expired':'expired',
  'invalid-display-name':'invalid-name','invalid-avatar-type':'avatar-type','avatar-upload-failed':'avatar-upload',
  'storage-failed':'storage','save':'storage','credential-save':'storage','credential-store':'storage','dpapi':'storage',
  'network-error':'network','network-failed':'network','login-cancelled':'cancelled','login-timeout':'timeout',
  'browser-open':'browser','browser-failed':'browser',
  'network-unavailable':'network','service-unavailable':'service','invalid-response':'service',
  'credential-corrupt':'corrupt','device-inactive':'expired','invalid-avatar':'avatar-type',
  'callback-expired':'timeout','callback-invalid':'verification','callback-inactive':'verification',
  'callback-state':'verification','invalid-token':'verification','authorization-denied':'denied',
};
export function accountErrorMessage(code,language='ru') {
  if(!code) return '';
  const key=String(code).toLowerCase().replaceAll('_','-');
  const message=(statusMessages[key] || errors[aliases[key] || key] || errors.unknown)[language==='en'?1:0];
  return message;
}
export function normalizeDisplayName(value) {
  // Check raw control characters first, so that trim cannot hide a line break.
  if(typeof value!=='string' || /[\p{Cc}\u061c\u200e\u200f\u2028-\u202e\u2066-\u2069]/u.test(value)) return null;
  const name=value.trim();
  return validAccountName(name)?name:null;
}
export function safeAvatarUrl(value) {
  if(typeof value!=='string' || value.length>2796240) return '';
  const match=/^data:image\/(?:png|jpeg|webp);base64,((?:[A-Za-z0-9+/]{4})*(?:[A-Za-z0-9+/]{2}==|[A-Za-z0-9+/]{3}=)?)$/.exec(value);
  if(!match || !match[1]) return '';
  const bytes=match[1].length/4*3-(match[1].endsWith('==')?2:match[1].endsWith('=')?1:0);
  return bytes<=2*1024*1024 ? value : '';
}
/**
 * Account controller. Takes public snapshots only through handleMessage; does not subscribe to the bridge.
 * bridge.account(action, fields) returns true when sent; false or an exception means not sent.
 * render() reuses nodes; setLanguage() changes texts only; requestSnapshot()/login()/cancelLogin()/logout()/refresh()
 * return whether the request was sent; dispose() clears data and events.
 * onBusyChange(boolean) is called only when the busy state changes.
 */
export function mountAccount(host,{bridge,language='ru',onBusyChange=()=>{}}={}) {
  const doc=host.ownerDocument,root=doc.createElement('div');
  root.className='application-account';
  root.innerHTML=`<div class="application-account__empty" data-account-empty>
    <svg viewBox="0 0 512 512" aria-hidden="true"><path fill="currentColor" d="${USER_ICON_PATH}"/></svg>
    <span data-account-status role="status"></span>
    <div class="application-account__actions"><button type="button" data-account-action="login" class="primary"></button>
    <button type="button" data-account-action="cancelLogin"></button><button type="button" data-account-action="snapshot" hidden></button>
    <button type="button" data-account-action="retryRestore" hidden></button></div></div>
    <div data-account-profile hidden><div class="application-account__header">
    <div class="application-account__avatar-frame"><span data-account-avatar-fallback>${LUME_LOGO}</span><img data-account-avatar hidden referrerpolicy="no-referrer" alt="">
    <span class="application-account__avatar-badge" data-account-avatar-badge hidden><img src="${VIP_BADGE_URL}" alt=""></span></div>
    <div class="application-account__summary"><div class="application-account__name" data-account-profile-name></div>
    <div class="application-account__vip" data-account-vip hidden><span class="application-account__vip-label" data-account-text="vip"></span>
    <span data-account-expiry></span><span data-account-remaining></span></div>
    <div class="application-account__signed-in" data-account-text="signedIn"></div></div></div>
    <section class="application-account__section"><h3 data-account-text="profileTitle"></h3>
    <div class="application-account__actions"><button type="button" data-account-action="chooseAvatar"></button></div>
    <label class="application-account__field"><span data-account-text="name"></span><input data-account-name-input type="text" maxlength="64" autocomplete="off" spellcheck="false"></label>
    <div class="application-account__actions"><button type="button" class="primary" data-account-action="updateName"></button>
    <button type="button" data-account-action="refresh"></button></div></section>
    <section class="application-account__section"><h3 data-account-text="sessionTitle"></h3><p data-account-text="sessionDescription"></p>
    <div class="application-account__actions"><button type="button" class="danger" data-account-action="logout"></button></div></section></div>
    <p class="application-account__message" data-account-message role="status" aria-live="polite"></p>`;
  root.querySelectorAll('[data-account-action]').forEach(button=>{
    const path=actionPaths[button.dataset.accountAction];
    button.innerHTML=(path?actionIcon(path):'')+'<span data-account-action-label></span>';
  });
  host.replaceChildren(root);
  const $=selector=>root.querySelector(selector),field=$('[data-account-name-input]'),avatar=$('[data-account-avatar]');
  let state={revision:-1,status:'restoring',busy:false,error:'',profile:null};
  let pending=null,draft='',dirty=false,localError='',saved=false,disposed=false,failedAvatar='';
  let lastBusy=null;
  language=language==='en'?'en':'ru';
  const busy=()=>state.busy || !!pending || state.status==='restoring';
  function render() {
    if(disposed) return null;
    const t=text[language],p=state.status==='signed-in'?state.profile:null;
    const authorizing=state.status==='authorizing' || pending?.action==='login' || pending?.action==='cancelLogin';
    const restoring=state.status==='restoring';
    const reconnecting=restoring && !!state.error;
    root.lang=language;
    $('[data-account-empty]').hidden=!!p;
    $('[data-account-profile]').hidden=!p;
    root.querySelectorAll('[data-account-text]').forEach(e=>{e.textContent=t[e.dataset.accountText];});
    root.querySelectorAll('[data-account-action]').forEach(e=>{
      const action=e.dataset.accountAction;
      e.querySelector('[data-account-action-label]').textContent=t[action];e.title=t[action];
      const blocked=action==='snapshot' || action==='retryRestore' ? state.busy || !!pending :
        action==='cancelLogin' ? pending?.action==='cancelLogin' : busy() || authorizing;
      syncSettingsControlBusy(e,!!blocked);
    });
    $('[data-account-action="login"]').hidden=authorizing || restoring;
    $('[data-account-action="cancelLogin"]').hidden=!authorizing;
    $('[data-account-action="snapshot"]').hidden=!(localError && restoring && !reconnecting);
    $('[data-account-action="retryRestore"]').hidden=!reconnecting;
    $('[data-account-status]').textContent=localError&&!reconnecting?'':authorizing?t.authorizing:
      reconnecting && !state.busy && pending?.action!=='retryRestore'?t.reconnecting:restoring?t.restoring:t.signedOut;
    $('[data-account-profile-name]').textContent=p?.displayName || (p?t.fallbackName:'');
    $('[data-account-profile-name]').title=p?.displayName || '';
    $('.application-account__avatar-frame').classList.toggle('vip',!!p?.vip);
    $('[data-account-vip]').hidden=!p?.vip;
    $('[data-account-avatar-badge]').hidden=!p?.vip;
    $('[data-account-avatar-badge] img').alt=t.vip;
    const url=safeAvatarUrl(p?.avatarUrl);
    if(url && url!==failedAvatar) {
      if(avatar.getAttribute('src')!==url) avatar.src=url;
      avatar.hidden=false;
    } else {avatar.removeAttribute('src');avatar.hidden=true;}
    avatar.alt=t.avatar;$('[data-account-avatar-fallback]').hidden=!avatar.hidden;
    const expiry=p?.vipExpiresAt?new Date(p.vipExpiresAt):null;
    const validExpiry=expiry && Number.isFinite(expiry.getTime());
    $('[data-account-expiry]').textContent=p?.vip?(validExpiry?
      `${t.expires}: ${expiry.toLocaleString(language,{year:'numeric',month:'2-digit',day:'2-digit',hour:'2-digit',minute:'2-digit',hour12:false})}`:t.unknownExpiry):'';
    const minutes=validExpiry?Math.floor((expiry.getTime()-Date.now())/60000):0;
    $('[data-account-remaining]').textContent=p?.vip && validExpiry?(minutes<=0?t.expired:
      `${t.remaining}: ${language==='en'?`${Math.floor(minutes/1440)} d ${Math.floor(minutes%1440/60)} h`:`${Math.floor(minutes/1440)} дн. ${Math.floor(minutes%1440/60)} ч`}`):'';
    if(field.value!==draft) field.value=draft;
    field.setAttribute('aria-label',t.name);
    syncSettingsControlBusy(field,busy() || !p);
    const error=localError || (reconnecting && (state.busy || pending?.action==='retryRestore')?'':state.error);
    const message=$('[data-account-message]');
    const isError=!!error && !Object.hasOwn(statusMessages,error);
    message.textContent=error?accountErrorMessage(error,language):pending?t.saving:saved?t.saved:'';
    message.setAttribute('role',isError?'alert':'status');
    message.classList.toggle('error',isError);message.hidden=!message.textContent;
    const nextBusy=busy() || authorizing;
    if(nextBusy!==lastBusy) {lastBusy=nextBusy;onBusyChange(nextBusy);}
    return root;
  }
  function request(action,fields={}) {
    if(disposed) return false;
    const cancelling=action==='cancelLogin',snapshot=action==='snapshot',retryRestore=action==='retryRestore';
    const authorizing=state.status==='authorizing' || pending?.action==='login';
    if(retryRestore ? state.status!=='restoring' || !state.error || state.busy || !!pending :
      !snapshot && (cancelling ? !authorizing || pending?.action==='cancelLogin' : busy() || authorizing)) return false;
    if(['updateName','chooseAvatar','refresh','logout'].includes(action) && !state.profile) return false;
    if(!snapshot) {pending={action,fields,revision:state.revision};localError='';saved=false;render();}
    let sent=false;
    try {sent=bridge?.account?.(action,fields)===true;} catch { /* reported as a short status */ }
    if(!sent) {
      if(!snapshot) pending=null;
      localError='unavailable';render();
    }
    return sent;
  }
  function handleMessage(message) {
    if(disposed || !validAccountState(message)) return false;
    if(message.revision<=state.revision) return true;
    const previous=state.profile,operation=pending;
    // An error snapshot still has confirmed data; an error or a busy state is not a sign-out.
    const nextProfile=message.status==='signed-in'?{...message.profile}:null;
    state={...message,profile:nextProfile};
    if(!message.busy && operation && message.revision>operation.revision) pending=null;
    if(!nextProfile) {
      draft='';dirty=false;saved=false;failedAvatar='';
    } else if(previous?.id!==nextProfile.id) {
      draft=nextProfile.displayName;dirty=false;saved=false;failedAvatar='';
    } else {
      if(previous.avatarUrl!==nextProfile.avatarUrl) failedAvatar='';
      const confirmed=operation?.action==='updateName' && !message.busy && !message.error &&
        nextProfile.displayName===operation.fields.value;
      if(confirmed) {
        if(draft.trim()===operation.fields.value) {draft=nextProfile.displayName;dirty=false;}
        saved=true;
      } else if(!dirty) draft=nextProfile.displayName;
    }
    localError='';render();return true;
  }
  const onInput=event=>{
    if(event.target!==field || busy()) return;
    draft=field.value;dirty=true;localError='';saved=false;
    const message=$('[data-account-message]');message.textContent='';message.hidden=true;
  };
  const onClick=event=>{
    const button=event.target.closest?.('[data-account-action]');
    if(!button || !root.contains(button) || button.closest('[hidden]') ||
      button.disabled || button.getAttribute('aria-disabled')==='true') return;
    const action=button.dataset.accountAction;
    if(action==='updateName') {
      const value=normalizeDisplayName(draft);
      if(value===null) {localError='invalid-name';saved=false;render();return;}
      request(action,{value});
    } else request(action);
  };
  const onAvatarError=()=>{failedAvatar=avatar.getAttribute('src') || '';render();};
  root.addEventListener('input',onInput);root.addEventListener('click',onClick);
  avatar.addEventListener('error',onAvatarError);
  render();
  return {
    render,handleMessage,
    setLanguage(value) {if(disposed)return;language=value==='en'?'en':'ru';render();},
    requestSnapshot:()=>request('snapshot'),
    login:()=>request('login'),cancelLogin:()=>request('cancelLogin'),
    logout:()=>request('logout'),refresh:()=>request('refresh'),
    dispose() {
      if(disposed) return;
      state={revision:state.revision,status:'signed-out',busy:false,error:'',profile:null};
      pending=null;draft='';dirty=false;localError='';saved=false;render();
      disposed=true;root.removeEventListener('input',onInput);root.removeEventListener('click',onClick);
      avatar.removeEventListener('error',onAvatarError);root.remove();
    },
  };
}
