import {toggle} from './dom.js';
import {settingsFrame,settingsSelect,syncSettingsSelect,syncSettingsControlBusy,settingsReset} from './settings-frame.js';
import {t} from './localization.js';

const engines=()=>[['modern',t('Современный','Modern')],['classic',t('Классический','Classic')]];
const errors=()=>({
  save:t('Не удалось сохранить настройки анимации. Оставили прежние.','Could not save animation settings. Previous settings retained.'),
  rollback:t('Не удалось восстановить анимацию. Выключите и включите функцию.','Could not restore animation settings. Disable and re-enable the feature.'),
  'invalid-settings':t('Неверные настройки анимации, они не применены.','Invalid animation settings. Settings have not been applied.'),
  'missing-host':t('Не хватает файлов анимации. Переустановите программу.','Animation components are incomplete. Check the 32-bit and 64-bit animation hosts and hook files.'),
  'already-running':t('Анимацию использует другая копия программы. Закройте её и попробуйте снова.','The animation service is in use by another instance. Close it and try again.'),
  ipc:t('Нет связи со службой анимации. Включите функцию снова.','Could not communicate with the animation service. Enable the feature again.'),
  'host-start':t('Не удалось запустить анимацию. Проверьте файлы программы.','Could not start the animation host. Check the installation files.'),
  'hook-install':t('Не удалось подключиться к окнам. Анимация не запущена.','Could not install the window animation hooks. Animation did not start.'),
  'stop-timeout':t('Анимация не остановилась вовремя. Попробуйте выключить ещё раз.','Timed out stopping the animation service. Try disabling it again.'),
  'host-exited':t('Служба анимации неожиданно закрылась. Анимация остановлена.','The animation host exited unexpectedly. Animation has stopped.'),
  'unsupported-architecture':t('Анимация не работает на этом процессоре.','The animation service does not support this processor architecture.'),
  runtime:t('Не удалось запустить анимацию. Включите функцию снова.','Could not start the animation service. Enable the feature again.'),
});
export function minimizeStatus(state) {
  if(state.minimizeStatus==='loading')return t('Загружаем настройки анимации...','Loading animation settings...');
  if(state.minimizeStatus==='unavailable')return t('Нет связи с программой. Настройки не сохранены.','Desktop host disconnected. Animation settings were not saved.');
  if(state.minimizeStatus==='saving')return '';
  if(state.minimizeError) {
    const message=errors()[state.minimizeError] || t('Ошибка службы анимации. Неясно, применились ли настройки.','The animation service encountered an error. Application is not confirmed.');
    return state.minimize.systemError ? `${message}${t(` (ошибка системы: ${state.minimize.systemError})`,` (system error: ${state.minimize.systemError})`)}` : message;
  }
  if(state.minimizeLoadStatus==='failed')return t('Не удалось загрузить настройки. Используются стандартные, они ещё не сохранены.','Could not load animation settings. Using defaults; not yet saved.');
  if(state.minimizeLoadStatus==='recovered')return t('Настройки восстановлены из копии, но ещё не сохранены.','Animation settings restored from backup; not yet saved to the main configuration.');
  if(state.minimize.enabled && !state.minimize.running)return t('Анимация не работает. Включите функцию снова.','The animation service is not running. Enable the feature again.');
  if(!state.minimize.enabled && state.minimize.running)return t('Анимация ещё не остановилась. Попробуйте выключить ещё раз.','The animation service has not stopped. Try disabling it again.');
  if(state.minimizeStatus==='saved')return state.minimize.enabled?t('Настройки сохранены','Animation settings applied and saved'):t('Настройки анимации сохранены. Функция выключена.','Animation settings saved. Feature disabled.');
  return '';
}
export function minimizeNotice(state,{previousStatus,hasInlineStatus=false}={}) {
  if(hasInlineStatus)return null;
  if(['error','unavailable','recovered'].includes(state.minimizeStatus))return minimizeStatus(state);
  if(state.minimizeStatus==='saved' && previousStatus==='saving')return minimizeStatus(state);
  return null;
}
export function minimizePage(state,tab='settings') {
  const p=state.minimize,busy=['saving','loading'].includes(state.minimizeStatus);
  const row=(label,control)=>`<div class="setting-row"><label>${label}</label>${control}</div>`;
  const toggleRow=(label,_help,key)=>row(label,toggle(p[key],label,`minimize-${key}`,busy));
  const numberRow=(label,_help,key,min,max)=>`<div class="setting-row"><label for="minimize-${key}">${label}</label><input class="setting-number" id="minimize-${key}" type="number" min="${min}" max="${max}" step="1" value="${p[key]}" ${busy?'disabled':''}></div>`;
  const body=tab==='settings'?
    numberRow(t('Длительность анимации (мс)','Animation duration (ms)'),t('От 50 до 2000 мс','Genie effect duration, from 50 to 2000 ms'),'durationMs',50,2000)+
    toggleRow(t('Анимация при восстановлении окна','Animate window restoration'),t('Обратная анимация, когда окно открывают с панели задач','Reverse the Genie effect when restoring windows from the taskbar'),'restore')+
    toggleRow(t('Анимация открытия','Open animation'),t('Новые окна вылетают из значка в Dock или на панели задач. Иногда это касается заставок и диалогов','New windows open out of their Dock icon (or the taskbar); some splash screens and dialogs may animate too'),'launch')+
    toggleRow(t('Несколько экранов (пробная функция)','Multiple displays (experimental)'),t('Анимация на том экране, где окно','Animate on the window display, toward its taskbar edge'),'multiMonitor')+
    toggleRow(t('Показывать скрытую панель задач','Show auto-hidden taskbar'),t('Ненадолго показывает панель задач при сворачивании окна','Briefly reveal the taskbar while minimizing; allow it to hide after the animation'),'unhideTaskbar')+
    numberRow(t('Сколько показывать панель задач (мс)','Taskbar reveal duration (ms)'),t('Перед сворачиванием, от 0 до 5000 мс','Show the auto-hidden taskbar before minimizing, from 0 to 5000 ms'),'unhideDurationMs',0,5000)+
    row(t('Стиль анимации','Animation style'),settingsSelect('minimize-engine',t('Стиль анимации','Animation style'),p.engine,engines(),busy))+
    settingsReset('minimize-reset',busy,{currentStyle:true}):
    `<p>${t('Анимация «Джинн» из macOS при сворачивании, восстановлении и открытии окон. Очень маленькие и скрытые окна пропускаются.','Use macOS Genie effects to minimize, restore and open top-level windows. Child, very small and hidden windows are skipped.')}</p><p>${t('Анимация открытия включена по умолчанию. У программ без рамки возможно мерцание. Поддержка нескольких экранов пробная и выключена.','The open animation is on by default; it may briefly flicker or fail to capture frameless apps. Multiple-display support is experimental and off by default.')}</p><p>${t('На время анимации обычные переходы Windows для окна отключаются. Полупрозрачные окна в анимации могут выглядеть непрозрачными.','System transitions for the target window are temporarily disabled during animation and restored afterward. Acrylic or translucent windows may appear opaque in animation snapshots.')}</p><p>${t('Сброс вернёт настройки анимации, но не выключит её. Анимация остановится при выключении функции или выходе из программы.','Restoring defaults resets animation parameters while keeping the current feature enable state. Disabling the feature or exiting Obliq stops the animation service.')}</p>`;
  return settingsFrame({title:t('Анимация окон как в macOS','macOS minimize animation'),description:t('Плавное сворачивание, восстановление и открытие окон.','Smooth macOS Genie effects for minimizing, restoring and opening windows.'),
    tab,body,scope:'minimize',status:minimizeStatus(state),error:state.minimizeStatus==='error',backLabel:t('Назад к оформлению','Back to desktop styles')});
}
export function syncMinimizeControls(root,state) {
  const busy=['saving','loading'].includes(state.minimizeStatus),p=state.minimize;
  for(const key of ['enabled','restore','launch','multiMonitor','unhideTaskbar']) {
    root.querySelectorAll(`[data-action="minimize-${key==='enabled'?'toggle':key}"]`).forEach(button=>{
      button.classList.toggle('checked',p[key]);button.setAttribute('aria-checked',String(p[key]));
      syncSettingsControlBusy(button,busy);
    });
  }
  for(const key of ['durationMs','unhideDurationMs']) {
    const input=root.querySelector(`#minimize-${key}`);if(!input)continue;
    if(input.ownerDocument.activeElement!==input || ['saved','error','unavailable'].includes(state.minimizeStatus))input.value=String(p[key]);
    syncSettingsControlBusy(input,busy);
  }
  syncSettingsSelect(root,'minimize-engine',p.engine,engines(),busy,true);
  const reset=root.querySelector('[data-action="minimize-reset"]');if(reset)syncSettingsControlBusy(reset,busy);
  const status=root.querySelector('[data-settings-scope="minimize"] .status');
  if(status) {
    status.textContent=minimizeStatus(state);status.hidden=!status.textContent;
    status.setAttribute('role',state.minimizeStatus==='error'?'alert':'status');
    status.classList.toggle('error',state.minimizeStatus==='error');
  }
}
