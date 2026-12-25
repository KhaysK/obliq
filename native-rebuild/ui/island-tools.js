import {escapeHTML as h,toggle} from './dom.js';
import {t} from './localization.js';
import {settingsGroup,syncSettingsPending,syncSettingsControlBusy} from './settings-frame.js';
import {defaults,validCommand,validState,validPreview} from './island-tools-protocol.js';

const initial=()=>({version:1,type:'island-tools-state',preferences:defaults(),revision:0,items:[],stashCount:0,result:'snapshot',saved:false,error:''});
const model=state=>({data:state?.islandTools||((state?.type==='island-tools-state')?state:initial()),status:state?.islandToolsStatus||(state?.type==='island-tools-state'?'ready':'loading'),feedback:state?.islandToolsFeedback||''});
const locked=status=>['loading','saving','unavailable'].includes(status);
const pageOf=root=>root.matches?.('[data-island-tools]')?root:root.querySelector('[data-island-tools]');
const svg=body=>'<svg viewBox="0 0 24 24" fill="none" aria-hidden="true">'+body+'</svg>';
const icons={text:svg('<path d="M7 4h7l4 4v12H7zM14 4v5h4M10 12h5m-5 4h5"/>'),files:svg('<path d="M3 7V5h7l2 3h9v11H3z"/>'),image:svg('<rect x="3" y="4" width="18" height="16" rx="3"/><circle cx="8" cy="9" r="1.5"/><path d="m4 17 5-5 4 4 3-3 5 5"/>'),copy:svg('<rect x="8" y="8" width="12" height="13" rx="2"/><path d="M15 8V5a2 2 0 0 0-2-2H5a2 2 0 0 0-2 2v8a2 2 0 0 0 2 2h3"/>'),remove:svg('<path d="M4 7h16M9 7V4h6v3M6 7l1 14h10l1-14M10 11v6m4-6v6"/>')};
const toolSwitch=(key,label,p,disabled)=>toggle(p[key],label,key,disabled,true).replace('data-action=','data-island-tool-key=');
const typeLabel=kind=>kind==='files'?t('Файлы','Files'):kind==='image'?t('Картинка','Image'):t('Текст','Text');
function itemMarkup(item,disabled) {
  const preview=validPreview(item.previewDataUrl)?'<img src="'+h(item.previewDataUrl)+'" alt="" loading="lazy">':icons[item.kind]||icons.text;
  const title=item.label||typeLabel(item.kind),detail=item.kind==='text'?(item.text||item.detail):item.detail;
  return '<li class="island-tools__item" data-island-tool-item="'+h(item.id)+'"><span class="island-tools__preview" data-kind="'+h(item.kind)+'">'+preview+'</span><div class="island-tools__item-text"><strong>'+h(title)+'</strong><p>'+h(detail)+'</p><span>'+h(typeLabel(item.kind))+'</span></div><div class="island-tools__item-actions">'+
    ['copy','remove'].map(action=>'<button type="button" class="island-tools__action" data-island-tool-action="'+action+'" data-island-tool-id="'+h(item.id)+'" aria-label="'+h((action==='copy'?t('Скопировать: ','Copy '):t('Удалить: ','Delete '))+title)+'" title="'+(action==='copy'?t('Скопировать','Copy'):t('Удалить','Delete'))+'"'+(disabled?' disabled':'')+'>'+icons[action]+'</button>').join('')+'</div></li>';
}
function statusText(state) {
  const {data,status,feedback}=model(state);
  if(feedback)return feedback;
  if(status==='loading')return t('Загружаем настройки…','Loading tool settings…');
  if(status==='unavailable')return t('Нет связи с программой. Попробуйте ещё раз.','The desktop host is unavailable. Please retry.');
  const errors={load:t('Не удалось загрузить настройки. Попробуйте ещё раз.','Could not load tool settings. Please retry.'),save:t('Настройки не сохранены. Оставили прежние.','Settings were not saved. Your previous preferences were kept.'),invalid:t('Введите целое число от 1 до 1000.','Enter a whole number from 1 to 1000.'),missing:t('Этой записи уже нет.','This history item is no longer available.'),clipboard:t('Не удалось скопировать. Попробуйте ещё раз.','Could not copy this item. Please retry.')};
  return errors[data.error]||'';
}
export function islandToolsPage(state) {
  const {data,status}=model(state),p=data.preferences,disabled=locked(status),message=statusText(state);
  const clipboard='<div class="setting-row"><label>'+t('Включить историю буфера обмена','Enable clipboard history')+'</label>'+toolSwitch('clipboardEnabled',t('Включить историю буфера обмена','Enable clipboard history'),p,disabled)+'</div>'+'<div class="island-tools__advanced" data-island-tool-clipboard-settings'+(p.clipboardEnabled?'':' hidden')+'>'+
    '<div class="setting-row"><label for="island-tools-limit">'+t('Сколько хранить','History capacity')+'</label><div class="island-tools__capacity"><input class="setting-number" id="island-tools-limit" data-island-tool-key="clipboardLimit" type="number" min="1" max="1000" step="1" inputmode="numeric" value="'+p.clipboardLimit+'"'+(disabled?' disabled':'')+'><span>'+t('записей','items')+'</span></div></div>'+
    '<div class="island-tools__history-head"><h3>'+t('История','History')+'</h3><span data-island-tool-count>'+data.items.length+'</span></div><ul class="island-tools__history" data-island-tool-history>'+data.items.map(item=>itemMarkup(item,disabled)).join('')+'</ul><p class="island-tools__empty" data-island-tool-empty'+(data.items.length?' hidden':'')+'>'+t('История пока пуста','No clipboard history yet')+'</p></div>';
  const stash='<div class="setting-row"><label>'+t('Включить временное хранение файлов','Enable file stash')+'</label>'+toolSwitch('stashEnabled',t('Включить временное хранение файлов','Enable file stash'),p,disabled)+'</div>'+'<div class="island-tools__advanced" data-island-tool-stash-settings'+(p.stashEnabled?'':' hidden')+'><div class="setting-row"><span>'+t('Временные файлы','Stashed files')+'</span><span class="island-tools__count" data-island-tool-stash-count>'+data.stashCount+'</span></div></div>';
  return '<section class="island-tools" data-island-tools><h1 class="settings-component-title">'+t('Инструменты','Tools')+'</h1><div class="island-tools__layout"><div>'+settingsGroup(clipboard,t('Буфер обмена','Clipboard'))+'</div><div>'+settingsGroup(stash,t('Временные файлы','File stash'))+'</div></div><div class="island-tools__status"><p data-island-tool-status role="status" aria-live="polite"'+(message?'':' hidden')+'>'+h(message)+'</p><button type="button" class="island-tools__retry" data-island-tool-action="snapshot"'+(['error','unavailable'].includes(status)||data.error?'':' hidden')+'>'+t('Повторить','Retry')+'</button></div></section>';
}
export function syncIslandTools(root,state) {
  const page=pageOf(root);if(!page)return;
  const {data,status}=model(state),p=data.preferences,disabled=locked(status);
  syncSettingsPending(page,status==='saving');
  page.setAttribute('aria-busy',String(['loading','saving'].includes(status)));
  page.querySelector('[data-island-tool-clipboard-settings]')?.toggleAttribute('hidden',!p.clipboardEnabled);
  page.querySelector('[data-island-tool-stash-settings]')?.toggleAttribute('hidden',!p.stashEnabled);
  page.querySelectorAll('[data-island-tool-key]').forEach(control=>{
    const key=control.dataset.islandToolKey;
    if(control.getAttribute('role')==='switch') {control.setAttribute('aria-checked',String(p[key]));control.classList.toggle('checked',p[key]);}
    else if(!control.hasAttribute('data-island-tool-editing')||status==='saving')control.value=String(p[key]);
    syncSettingsControlBusy(control,disabled);
  });
  const list=page.querySelector('[data-island-tool-history]'),signature=JSON.stringify(data.items);
  if(list._islandToolsItems!==signature) {
    const scroll=list.scrollTop,focused=page.ownerDocument.activeElement,id=focused?.dataset?.islandToolId,action=focused?.dataset?.islandToolAction;
    list.innerHTML=data.items.map(item=>itemMarkup(item,disabled)).join('');list._islandToolsItems=signature;list.scrollTop=scroll;
    if(id&&action)list.querySelector('[data-island-tool-id="'+id+'"][data-island-tool-action="'+action+'"]')?.focus({preventScroll:true});
  }
  page.querySelectorAll('[data-island-tool-id]').forEach(control=>syncSettingsControlBusy(control,disabled));
  page.querySelector('[data-island-tool-count]').textContent=String(data.items.length);
  page.querySelector('[data-island-tool-empty]').hidden=data.items.length>0;
  page.querySelector('[data-island-tool-stash-count]').textContent=String(data.stashCount);
  const text=statusText(state),statusNode=page.querySelector('[data-island-tool-status]');
  statusNode.textContent=text;statusNode.hidden=!text;statusNode.classList.toggle('is-error',status==='error'||status==='unavailable'||!!data.error);
  page.querySelector('[data-island-tool-action="snapshot"]').hidden=!['error','unavailable'].includes(status)&&!data.error;
}
export function mountIslandTools(root,{send}) {
  let data=initial(),status='loading',feedback='',pending=null,visible=false,disposed=false,timer;
  const view=()=>({islandTools:pending?.action==='set'?{...data,preferences:{...data.preferences,[pending.key]:pending.value}}:data,islandToolsStatus:status,islandToolsFeedback:feedback});
  const sync=()=>syncIslandTools(root,view());
  const stopTimer=()=>{if(timer!==undefined){clearTimeout(timer);timer=undefined;}};
  function request(action,fields={}) {
    if(disposed||!visible||pending||!validCommand(action,fields))return false;
    pending={action,...fields,revision:data.revision};status=['snapshot','watch'].includes(action)?'loading':'saving';feedback='';sync();
    let sent=false;try {sent=send({version:1,scope:'island-tools',action,...fields})!==false;}catch{}
    if(!sent) {pending=null;status='unavailable';sync();return false;}
    if(pending)timer=setTimeout(()=>{pending=null;status='error';feedback=t('Не получилось. Попробуйте ещё раз.','The operation did not complete. Please retry.');sync();},10000);
    return true;
  }
  const enabled=control=>control&&root.contains(control)&&!control.disabled&&control.getAttribute('aria-disabled')!=='true'&&!pending&&visible&&status!=='loading';
  const click=event=>{
    const control=event.target.closest('[data-island-tool-key][role="switch"],[data-island-tool-action]');
    if(!enabled(control))return;
    const key=control.dataset.islandToolKey;
    if(key)request('set',{key,value:!data.preferences[key]});
    else request(control.dataset.islandToolAction,control.dataset.islandToolId?{id:control.dataset.islandToolId}:{});
  };
  const input=event=>{const control=event.target.closest('input[data-island-tool-key]');if(enabled(control))control.setAttribute('data-island-tool-editing','');};
  const change=event=>{
    const control=event.target.closest('input[data-island-tool-key]');if(!enabled(control))return;
    control.removeAttribute('data-island-tool-editing');const value=Number(control.value),key=control.dataset.islandToolKey;
    if(!control.value.trim()||!validCommand('set',{key,value})) {status='error';feedback=t('Введите целое число от 1 до 1000.','Enter a whole number from 1 to 1000.');sync();return;}
    if(value!==data.preferences[key])request('set',{key,value});else sync();
  };
  const keydown=event=>{if(event.key==='Escape'&&event.target.matches('input[data-island-tool-key]')){event.target.removeAttribute('data-island-tool-editing');event.target.value=String(data.preferences[event.target.dataset.islandToolKey]);event.preventDefault();}};
  root.addEventListener('click',click);root.addEventListener('input',input);root.addEventListener('change',change);root.addEventListener('keydown',keydown);
  return {
    receive(message) {
      if(disposed||!validState(message)||message.revision<data.revision)return false;
      data=message;
      const expected={snapshot:'snapshot',watch:'snapshot',set:'applied',copy:'copied',remove:'removed'}[pending?.action];
      if(!pending||message.result===expected) {
        pending=null;stopTimer();status=message.error?'error':'ready';feedback=message.error?'':message.result==='copied'?t('Скопировано','Copied'):message.result==='removed'?t('Удалено','Deleted'):'';
      }
      sync();return true;
    },
    setVisible(value) {
      const changed=!!value!==visible;visible=!!value;
      if(!changed) {if(visible)sync();return;}
      if(visible&&!pending)request('watch',{value:true});
      else {
        try {send({version:1,scope:'island-tools',action:'watch',value:visible});}catch{}
        if(!visible&&['watch','snapshot'].includes(pending?.action)) {pending=null;stopTimer();}
        if(visible)sync();
      }
    },
    getState:view,
    dispose() {if(visible)try {send({version:1,scope:'island-tools',action:'watch',value:false});}catch{}disposed=true;stopTimer();root.removeEventListener('click',click);root.removeEventListener('input',input);root.removeEventListener('change',change);root.removeEventListener('keydown',keydown);},
  };
}
