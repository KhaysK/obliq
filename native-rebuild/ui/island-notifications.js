import {escapeHTML as h} from './dom.js';
import {t} from './localization.js';
import {syncSettingsControlBusy,syncSettingsPending} from './settings-frame.js';
import {defaultIslandNotificationPreferences,validIslandNotificationValue} from './island-notifications-protocol.js';

const careEnabled=p=>p.waterEnabled||p.standEnabled||p.sleepEnabled||p.offWorkEnabled;
const weatherEnabled=p=>p.weatherSevere||p.weatherRain||p.weatherTemperatureDrop;
const limits={waterIntervalMinutes:[15,240],waterGoal:[1,20],standIntervalMinutes:[15,240],sleepLeadMinutes:[0,120],temperatureDropDegrees:[1,15]};
const preferenceOf=state=>({...defaultIslandNotificationPreferences(),...state.islandNotifications?.preferences});
const busy=state=>['loading','saving','unavailable'].includes(state.islandNotificationsStatus);
const svg=body=>'<svg viewBox="0 0 24 24" fill="none" aria-hidden="true">'+body+'</svg>';
const icons={
  lock:svg('<rect x="6" y="10" width="12" height="10" rx="2.5"/><path d="M8.5 10V7a3.5 3.5 0 0 1 7 0v3m-3.5 4v2"/>'),
  bell:svg('<path d="M5 17h14l-2-3V9a5 5 0 0 0-10 0v5l-2 3Zm5 3h4"/>'),
  update:svg('<path d="M19 8a8 8 0 0 0-13-2L3 9m0-5v5h5m-3 7a8 8 0 0 0 13 2l3-3m0 5v-5h-5" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"/>'),
};
const chevron='<svg viewBox="0 0 16 16" aria-hidden="true"><path d="m6 3 5 5-5 5"/></svg>';
const icon=name=>'<span class="in-icon in-icon--'+name+'" aria-hidden="true">'+(name==='update'?icons.update:'<img src="assets/notifications/'+name+'.png" alt="" width="40" height="40">')+'</span>';
const disabledAttr=value=>value?' disabled':'';
function switchControl(key,label,p,disabled=false,small=false){
  return '<button type="button" class="switch in-switch'+(small?' in-switch--small switch--compact':'')+(p[key]?' checked':'')+'" role="switch" aria-label="'+h(label)+'" aria-checked="'+!!p[key]+'" data-island-notification-key="'+key+'"'+disabledAttr(disabled)+'><span></span></button>';
}
function moduleHead(title,subtitle){
  return '<header class="in-module__head"><div><h2>'+title+'</h2><p>'+subtitle+'</p></div></header>';
}
function numberField(key,label,unit,p){
  const [min,max]=limits[key];
  return '<label class="in-field"><span>'+label+'</span><span class="in-field__input"><input type="number" min="'+min+'" max="'+max+'" step="1" value="'+h(p[key])+'" inputmode="numeric" data-island-notification-key="'+key+'" aria-label="'+h(label)+'"><span>'+unit+'</span></span></label>';
}
function timeField(key,label,p){
  return '<label class="in-field"><span>'+h(label)+'</span><input class="in-time" type="time" value="'+h(p[key])+'" data-island-notification-key="'+key+'" aria-label="'+h(label)+'"></label>';
}
const editPanel=(id,body)=>'<div class="in-editor" id="island-notification-editor-'+id+'" data-island-notification-panel="'+id+'" hidden>'+body+'</div>';
function summary(p,id){
  if(id==='water')return p.waterIntervalMinutes+' '+t('мин','min')+' · '+p.waterGoal+' '+t('стаканов','cups');
  if(id==='stand')return p.standIntervalMinutes+' '+t('мин','min');
  if(id==='sleep')return p.sleepTime+' · '+p.sleepLeadMinutes+' '+t('мин до','min before');
  if(id==='off-work')return p.offWorkTime;
  return p.temperatureDropDegrees+'°C';
}
function inactiveKey(key,p){
  if(['waterIntervalMinutes','waterGoal'].includes(key))return !p.waterEnabled;
  if(key==='standIntervalMinutes')return !p.standEnabled;
  if(['sleepTime','sleepLeadMinutes'].includes(key))return !p.sleepEnabled;
  if(key==='offWorkTime'||key==='offWorkStyle')return !p.offWorkEnabled;
  if(key==='temperatureDropDegrees')return !p.weatherTemperatureDrop;
  return false;
}
function row({id,key,label,hint,p,disabled,editor=''}){
  const inactive=disabled;
  const value=editor?'<button type="button" class="in-value" data-island-notification-editor="'+id+'" aria-label="'+h(t('Настроить','Configure')+' '+label)+'" aria-expanded="false" aria-controls="island-notification-editor-'+id+'"'+disabledAttr(inactive||!p[key])+'><span data-island-notification-summary="'+id+'">'+h(summary(p,id))+'</span>'+chevron+'</button>':
    id==='update'?'<span class="in-value">'+t('Каждые 6 часов','Every 6 hours')+'</span>':'';
  return '<div class="in-row-shell" data-island-notification-row="'+key+'"><div class="in-row">'+icon(id)+'<div class="in-row__text"><span class="in-row__label">'+label+'</span></div><div class="in-row__controls">'+value+switchControl(key,label,p,inactive,true)+'</div></div>'+editor+'</div>';
}
function noticeStatus(state){
  const status=state.islandNotificationsStatus;
  if(status==='loading')return t('Загружаем настройки уведомлений…','Loading notification settings…');
  if(status==='saving')return '';
  if(status==='unavailable')return t('Нет связи с программой. Настройки не сохранить.','Desktop host is disconnected. Settings cannot be saved.');
  if(state.islandNotifications?.error==='load'||state.islandNotifications?.loaded==='failed')return t('Не удалось загрузить настройки уведомлений. Напоминания сами не включатся.','Notification settings could not be loaded. Reminders will not be enabled automatically.');
  if(status==='error'||state.islandNotifications?.error)return t('Не удалось сохранить. Оставили прежние настройки.','Settings could not be saved. Your previous preferences were kept.');
  return '';
}
function syncConnection(page,state){
  const r=state.islandNotifications?.runtime,p=preferenceOf(state);
  const subtitles=page.querySelectorAll('.in-module__head p');
  if(r){
    subtitles[0].textContent=careEnabled(p)&&r.care==='island-off'?t('Включите остров, чтобы работали напоминания','Turn on the island to start reminders'):t('Небольшие перерывы в течение дня','Small pauses for a more comfortable day');
    subtitles[1].textContent=weatherEnabled(p)?(r.weather==='island-off'?t('Включите остров, чтобы работали напоминания','Turn on the island to start reminders'):r.weather==='waiting'?t('Ждём свежую погоду для вашего города','Waiting for fresh weather for your selected city'):t('Предупреждения о погоде в вашем городе','Alerts for weather changes in your selected city')):t('Узнавайте о смене погоды заранее','Stay a step ahead of changing weather');
  }
}
export function islandNotificationsPage(state){
  const p=preferenceOf(state),disabled=busy(state);
  const waterEditor=editPanel('water',numberField('waterIntervalMinutes',t('Как часто напоминать','Reminder interval'),t('мин','min'),p)+numberField('waterGoal',t('Цель на день','Daily goal'),t('стаканов','cups'),p));
  const standEditor=editPanel('stand',numberField('standIntervalMinutes',t('Как часто напоминать','Reminder interval'),t('мин','min'),p));
  const sleepEditor=editPanel('sleep',timeField('sleepTime',t('Время сна','Bedtime'),p)+numberField('sleepLeadMinutes',t('Напомнить за','Remind before'),t('мин','min'),p));
  const offWorkEditor=editPanel('off-work',timeField('offWorkTime',t('Конец работы','End-of-work time'),p));
  const temperatureEditor=editPanel('temperature',numberField('temperatureDropDegrees',t('Похолодание','Temperature drop'),t('°C','°C'),p));
  const status=noticeStatus(state);
  return [
    '<div class="island-notifications" data-island-notifications>',
    '<header class="in-page-head"><div><h1 class="settings-component-title">'+t('Уведомления','Notifications')+'</h1></div></header>',
    '<div class="in-layout"><div class="in-column">',
    '<section class="in-module" data-island-notification-group="care" aria-label="'+t('Забота о себе','Daily care')+'">',
    moduleHead(t('Забота о себе','Daily care'),''),
    '<div class="in-card">',
    row({id:'water',key:'waterEnabled',label:t('Попить воды','Drink water'),hint:t('Не забывайте пить воду','Make time to stay hydrated'),group:'care',p,disabled,editor:waterEditor}),
    row({id:'stand',key:'standEnabled',label:t('Сделать перерыв','Take a break'),hint:t('Встаньте и разомнитесь','Stand up and stretch for a moment'),group:'care',p,disabled,editor:standEditor}),
    row({id:'sleep',key:'sleepEnabled',label:t('Время сна','Bedtime'),hint:t('Напомнит, что пора готовиться ко сну','A gentle reminder to wind down'),group:'care',p,disabled,editor:sleepEditor}),
    row({id:'off-work',key:'offWorkEnabled',label:t('Конец рабочего дня','End of work'),hint:t('Завершайте дела и отдыхайте','Wrap up and enjoy your evening'),group:'care',p,disabled,editor:offWorkEditor}),
    '</div></section>',
    '<section class="in-module" data-island-notification-group="weather" aria-label="'+t('Погода','Weather')+'">',
    moduleHead(t('Погода','Weather'),''),
    '<div class="in-card">',
    row({id:'severe',key:'weatherSevere',label:t('Непогода','Severe weather'),hint:t('Сильный дождь, снег и гроза','Watch for heavy rain, snow and thunderstorms'),group:'weather',p,disabled}),
    row({id:'rain',key:'weatherRain',label:t('Дождь','Rain'),hint:t('Напомнит взять зонт','Remember an umbrella before it rains'),group:'weather',p,disabled}),
    row({id:'temperature',key:'weatherTemperatureDrop',label:t('Похолодание','Temperature drop'),hint:t('Предупредит о похолодании','A little notice when the weather cools'),group:'weather',p,disabled,editor:temperatureEditor}),
    '</div></section></div>',
    '<section class="in-module in-module--messages" data-island-notification-group="messages" aria-label="'+t('Программа','App')+'">',
    moduleHead(t('Программа','App'),''),
    '<div class="in-card">',
    row({id:'update',key:'updateEnabled',label:t('Напоминания об обновлениях','Update reminders'),p,disabled}),
    '</div>',
    '<div class="in-preview" aria-label="'+t('Пример уведомления','Notification appearance example')+'"><div class="in-preview__label"><span>'+t('На острове','On your island')+'</span><span>'+t('Как это выглядит','Appearance preview')+'</span></div><div class="in-preview__stage"><div class="in-preview__pill"><span class="in-preview__app">'+icons.bell+'</span><div><strong>'+t('Новое сообщение','You have a new message')+'</strong><span>'+t('Нажмите, чтобы открыть программу','Open the app with a click')+'</span></div><span class="in-preview__dot"></span></div></div></div></section>',
    '</div>',
    '<p class="in-status'+(state.islandNotificationsStatus==='error'?' is-error':'')+'" data-island-notification-status role="status" aria-live="polite"'+(status?'':' hidden')+'>'+h(status)+'</p></div>',
  ].join('');
}
export function syncIslandNotifications(root,state){
  const page=root.querySelector('[data-island-notifications]');if(!page)return;
  syncSettingsPending(page,state.islandNotificationsStatus==='saving');
  const p=preferenceOf(state),saving=busy(state);
  page.querySelectorAll('[data-island-notification-key]').forEach(control=>{
    const key=control.dataset.islandNotificationKey,inactive=saving||inactiveKey(key,p);
    if(control.getAttribute('role')==='switch'){control.setAttribute('aria-checked',String(!!p[key]));control.classList.toggle('checked',!!p[key]);}
    else {
      const pending=control.hasAttribute('data-notification-submitted');
      const editing=control.ownerDocument.activeElement===control&&control.hasAttribute('data-notification-editing');
      if(pending&&state.islandNotificationsStatus!=='saving'){
        control.removeAttribute('data-notification-submitted');control.removeAttribute('data-notification-editing');control.value=String(p[key]);
      } else if(!editing&&!pending)control.value=String(p[key]);
    }
    syncSettingsControlBusy(control,inactive);
  });
  page.querySelectorAll('[data-island-notification-summary]').forEach(label=>{label.textContent=summary(p,label.dataset.islandNotificationSummary);});
  page.querySelectorAll('[data-island-notification-editor]').forEach(button=>{
    const key={water:'waterIntervalMinutes',stand:'standIntervalMinutes',sleep:'sleepTime','off-work':'offWorkTime',temperature:'temperatureDropDegrees'}[button.dataset.islandNotificationEditor];
    syncSettingsControlBusy(button,saving||inactiveKey(key,p));
    if(inactiveKey(key,p)){button.setAttribute('aria-expanded','false');const panel=page.querySelector('[data-island-notification-panel="'+button.dataset.islandNotificationEditor+'"]');if(panel)panel.hidden=true;}
  });
  const status=page.querySelector('[data-island-notification-status]'),text=noticeStatus(state);
  status.textContent=text;status.hidden=!text;status.classList.toggle('is-error',state.islandNotificationsStatus==='error');
  syncConnection(page,state);
}
export function mountIslandNotifications(root,{getState,send}){
  const enabledControl=control=>control&&!control.disabled&&control.getAttribute('aria-disabled')!=='true'&&!busy(getState());
  const submit=(key,value)=>{
    const state=getState(),p=preferenceOf(state);
    if(busy(state)||!validIslandNotificationValue(key,value)||inactiveKey(key,p)||p[key]===value)return false;
    send({version:1,scope:'island-notifications',action:'set',key,value});
    return true;
  };
  const click=event=>{
    const editor=event.target.closest('[data-island-notification-editor]');
    if(editor&&root.contains(editor)&&enabledControl(editor)){
      const panel=root.querySelector('[data-island-notification-panel="'+editor.dataset.islandNotificationEditor+'"]');
      const opening=panel.hidden;panel.hidden=!opening;editor.setAttribute('aria-expanded',String(opening));if(opening)(panel.querySelector('[data-settings-choice-trigger]')||panel.querySelector('input'))?.focus();return;
    }
    const control=event.target.closest('[data-island-notification-key][role="switch"]');
    if(control&&root.contains(control)&&enabledControl(control)){const p=preferenceOf(getState());submit(control.dataset.islandNotificationKey,!p[control.dataset.islandNotificationKey]);}
  };
  const change=event=>{
    const control=event.target.closest('input[data-island-notification-key],select[data-island-notification-key]');
    if(!control||!root.contains(control)||!enabledControl(control))return;
    const key=control.dataset.islandNotificationKey,value=limits[key]?Number(control.value):control.value;
    control.removeAttribute('data-notification-editing');
    if(!control.value.trim()||!validIslandNotificationValue(key,value)){control.value=String(preferenceOf(getState())[key]);return;}
    control.setAttribute('data-notification-submitted','');
    if(!submit(key,value))control.removeAttribute('data-notification-submitted');
  };
  const input=event=>{
    const control=event.target.closest('input[data-island-notification-key]');
    if(control&&root.contains(control)&&enabledControl(control))control.setAttribute('data-notification-editing','');
  };
  const keydown=event=>{
    if(event.key!=='Escape')return;
    const panel=event.target.closest('[data-island-notification-panel]');if(!panel||!root.contains(panel))return;
    panel.hidden=true;const button=root.querySelector('[data-island-notification-editor="'+panel.dataset.islandNotificationPanel+'"]');button?.setAttribute('aria-expanded','false');button?.focus();event.preventDefault();
  };
  root.addEventListener('click',click);root.addEventListener('input',input);root.addEventListener('change',change);root.addEventListener('keydown',keydown);
  syncIslandNotifications(root,getState());
  return ()=>{root.removeEventListener('click',click);root.removeEventListener('input',input);root.removeEventListener('change',change);root.removeEventListener('keydown',keydown);};
}
