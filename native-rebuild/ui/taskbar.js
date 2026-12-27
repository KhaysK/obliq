import {toggle} from './dom.js';
import {settingsFrame,settingsGroup,settingsSelect,syncSettingsSelect,syncSettingsControlBusy,settingsReset} from './settings-frame.js';
import {taskbarDisplayedPreferences} from './state.js';
import {t} from './localization.js';

const errors=()=>({
  load:t('Не удалось загрузить настройки панели задач. Они не применены.','Could not load taskbar settings. Settings have not been applied.'),
  save:t('Не удалось сохранить настройки панели задач. Неясно, применились ли они.','Could not save taskbar settings. Application is not confirmed.'),
  busy:t('Панель задач занята. Попробуйте позже.','The taskbar service is busy. Please try again later.'),
  unsupported:t('Прозрачность панели задач здесь не поддерживается.','Taskbar transparency is not supported on this system.'),
  'missing-payload':t('Не хватает файла для прозрачности. Проверьте файлы программы.','The taskbar transparency component is missing. Check the installation files.'),
  'payload-integrity':t('Файл для панели задач не прошёл проверку. Переустановите программу.','Taskbar component verification failed. Repair the installation files.'),
  conflict:t('Панелью задач управляет другая программа. Закройте её и попробуйте снова.','Another tool is controlling the taskbar. Close it and try again.'),
  discover:t('Панель задач не найдена. Ждём рабочий стол.','Windows taskbar not found. Waiting for the desktop.'),
  'read-appearance':t('Не удалось прочитать исходный вид панели задач. Прозрачность не применена.','Could not read the original taskbar appearance. Transparency has not been applied.'),
  'apply-appearance':t('Не удалось сделать панель задач прозрачной. Попробуйте ещё раз.','Could not apply taskbar transparency. Please try again.'),
  'read-auto-hide':t('Не удалось узнать, скрывается ли панель задач. Попробуйте ещё раз.','Could not read the taskbar auto-hide state. Please try again.'),
  'apply-auto-hide':t('Не удалось включить автоскрытие. Попробуйте ещё раз.','Could not apply taskbar auto-hide. Please try again.'),
  'read-visibility':t('Не удалось прочитать исходное состояние панели задач. Полное скрытие не применено.','Could not read the original taskbar visibility. Complete hiding has not been applied.'),
  'apply-visibility':t('Не удалось полностью скрыть панель задач. Попробуйте ещё раз.','Could not completely hide the taskbar. Please try again.'),
  'core-start':t('Не удалось запустить прозрачность. Проверьте файлы программы.','Could not start the taskbar transparency service. Check the installation files.'),
  'framework-install':t('Не удалось установить нужные компоненты Windows. Включите функцию снова. Если не поможет, создайте отчёт.','Could not install the Windows frameworks required by the taskbar. Enable the feature again; if it still fails, export a diagnostic report.'),
  'core-exited':t('Служба прозрачности неожиданно закрылась. Исходный вид не восстановлен.','The taskbar transparency service exited unexpectedly. Appearance has not been restored.'),
  'core-access-denied':t('Windows не дала доступ к панели задач (0x80070005). Больше не пробуем. Создайте отчёт.','The taskbar transparency service was denied access to the Windows taskbar (0x80070005). Automatic retries have stopped. Export a diagnostic report.'),
  'core-restart-required':t('Нужно перезагрузить модуль панели задач. Сохраните работу, перезагрузите Windows и снова откройте программу.','The taskbar integration module must be reloaded. Automatic retries have stopped. Save your work and restart Windows, then start the current Obliq version.'),
  'core-attach-timeout':t('Панель задач Windows не ответила вовремя (0x80070102). Больше не пробуем. Создайте отчёт.','Connecting to the Windows taskbar XAML timed out (0x80070102). Automatic retries have stopped. Export a diagnostic report.'),
  'core-failure':t('Прозрачность не работает, больше не пробуем. Чтобы повторить, включите функцию снова.','The taskbar transparency service failed. Automatic retries have stopped; enable the feature again to retry.'),
  'core-effect-unconfirmed':t('Служба работает, но прозрачность не подтверждена. Создайте отчёт.','The taskbar service is running, but background transparency is not confirmed. Export a diagnostic report.'),
  'core-stop':t('Служба прозрачности ещё не остановилась. Попробуйте выключить ещё раз.','The taskbar transparency service has not stopped. Try disabling it again.'),
  cancelled:t('Действие отменено. Неясно, применились ли настройки.','Taskbar operation cancelled. Application is not confirmed.'),
  recovery:t('Исходный вид панели задач восстановлен не полностью. Попробуйте выключить функцию ещё раз.','Original taskbar settings are not fully restored. Try disabling the feature again.'),
  watch:t('Не удалось следить за панелью задач. Включите функцию снова.','Could not monitor taskbar state. Enable the feature again.'),
  'system-effects-disabled':t('В этом режиме менять панель задач нельзя.','The current mode does not allow changes to the system taskbar.'),
  runtime:t('Не удалось запустить службу панели задач. Включите функцию снова.','Could not start the taskbar service. Enable the feature again.'),
});
export function taskbarStatus(state) {
  if(state.taskbarStatus==='loading')return t('Загружаем настройки панели задач...','Loading taskbar settings...');
  if(state.taskbarStatus==='unavailable')return t('Нет связи с программой. Настройки панели задач не применены.','Desktop host disconnected. Taskbar settings have not been applied.');
  if(state.taskbarStatus==='saving')return '';
  const messages=errors();
  let message=messages[state.taskbarError] || '';
  const hiding=(state.taskbar.enabled && state.taskbar.autoHideTaskbar) || state.taskbar.autoHideDemand;
  const hideApplied=hiding && state.taskbar.hideApplied && state.taskbar.effectiveAutoHide;
  const hideMessage=state.taskbar.fullyHidden?t('Панель задач полностью скрыта','Complete taskbar hiding is applied'):
    state.taskbar.autoHideDemand && !state.taskbar.autoHideTaskbar?t('Включено автоскрытие для Dock','Taskbar auto-hide requested by Dock is applied'):
      t('Автоскрытие включено','Taskbar auto-hide is applied');
  if(!message && state.taskbarLoadStatus==='failed')message=messages.load;
  // "Not fully restored" only applies when the feature is off. While it is on,
  // show the actual apply failure, including failures awaiting explicit retry.
  if(state.taskbar.pendingRecovery && !state.taskbar.enabled) {
    const recovery=messages.recovery;
    return message && message!==recovery ? `${message}${t('; ','; ')}${recovery}` : recovery;
  }
  if(message)return hideApplied?`${message}${t('; ','; ')}${hideMessage}`:message;
  if(state.taskbar.enabled && !state.taskbar.running)return t('Служба не работает, настройки не применены. Включите функцию снова.','The taskbar service is not running. Settings have not been applied. Enable it again.');
  if(!state.taskbar.enabled && state.taskbar.running && !state.taskbar.autoHideDemand)return t('Служба ещё не остановилась. Попробуйте выключить ещё раз.','The taskbar service has not stopped. Try disabling it again.');
  if(state.taskbar.enabled && state.taskbar.transparentTaskbar && state.taskbar.effectStatus!=='applied') {
    const transparent=state.taskbar.effectStatus==='failed'?t('Не удалось сделать панель задач прозрачной. Создайте отчёт.','Taskbar background transparency failed. Export a diagnostic report.'):
      t('Служба работает, ждём прозрачность.','The taskbar service is running. Waiting for background transparency confirmation.');
    return hideApplied?`${transparent}${t('; ','; ')}${hideMessage}`:transparent;
  }
  if(hiding && !hideApplied)return t('Ждём, пока панель задач скроется.','Waiting for taskbar hiding confirmation.');
  if(hideApplied && !state.taskbar.enabled)return hideMessage;
  if(state.taskbarStatus==='applied')return state.taskbar.enabled?t('Настройки панели задач применены','Taskbar settings applied'):t('Функция выключена. Исходный вид возвращён.','Feature disabled. Original taskbar settings restored.');
  return '';
}
export function taskbarNotice(state,{previousStatus,hasInlineStatus=false}={}) {
  if(hasInlineStatus)return null;
  if(['error','unavailable'].includes(state.taskbarStatus))return taskbarStatus(state);
  if(state.taskbarStatus==='applied' && previousStatus==='saving')return taskbarStatus(state);
  return null;
}
export function taskbarPage(state,tab='settings') {
  const p=taskbarDisplayedPreferences(state),busy=['saving','loading'].includes(state.taskbarStatus);
  const row=(label,action,value)=>`<div class="setting-row"><label>${label}</label>${toggle(value,label,`taskbar-${action}`,busy)}</div>`;
  const body=tab==='settings'?
    settingsGroup(row(t('Прозрачность панели задач','Taskbar transparency'),'transparent',p.transparentTaskbar))+
    settingsGroup(row(t('Скрывать панель задач автоматически','Automatically hide taskbar'),'autoHide',p.autoHideTaskbar)+
      `<div class="setting-row" data-taskbar-hide-behavior ${p.autoHideTaskbar?'':'hidden'}><label>${t('Как скрывать','Hiding behavior')}</label>${settingsSelect('taskbar-hide-behavior',t('Как скрывать','Hiding behavior'),p.hideBehavior,hideBehaviorOptions(),busy || !p.autoHideTaskbar)}</div>`)+
    `${settingsReset('taskbar-reset',busy)}`:
    `<p>${t('Автоскрытие показывает панель, когда мышь у края экрана. При полном скрытии она не появится и у края.','Auto-hide reveals the taskbar when the pointer reaches its screen edge. Completely hidden keeps it hidden at the edge as well.')}</p><p>${t('При выключении функции или выходе из программы вид панели задач вернётся.','Disabling the feature or exiting Obliq restores the previous taskbar settings. Incomplete recovery is reported on this page.')}</p><p>${t('Сброс включает прозрачность, выключает скрытие и не меняет, включена ли сама функция.','Restoring defaults turns transparency on and auto-hide off, resets hiding behavior to auto-hide, and keeps the current feature enable state.')}</p>`;
  return settingsFrame({title:t('Вид панели задач','Taskbar appearance'),description:t('Прозрачная панель задач в Windows 10 и 11.','Keep the Windows 10 and Windows 11 taskbar transparent.'),
    tab,body,scope:'taskbar',status:taskbarStatus(state),error:state.taskbarStatus==='error',backLabel:t('Назад к оформлению','Back to desktop styles')});
}
const hideBehaviorOptions=()=>[['fully-hidden',t('Полностью скрыть','Completely hidden')],['auto-hide',t('Автоскрытие','Auto-hide')]];
export function syncTaskbarControls(root,state) {
  const busy=['saving','loading'].includes(state.taskbarStatus),p=taskbarDisplayedPreferences(state);
  for(const [action,value] of [['toggle',p.enabled],['transparent',p.transparentTaskbar],['autoHide',p.autoHideTaskbar]]) {
    root.querySelectorAll(`[data-action="taskbar-${action}"]`).forEach(button=>{
      button.classList.toggle('checked',value);button.setAttribute('aria-checked',String(value));
      button.setAttribute('aria-busy',String(state.taskbarStatus==='saving'));
      syncSettingsControlBusy(button,busy);
    });
  }
  const behaviorRow=root.querySelector('[data-taskbar-hide-behavior]');
  if(behaviorRow) {
    behaviorRow.hidden=!p.autoHideTaskbar;
    syncSettingsSelect(root,'taskbar-hide-behavior',p.hideBehavior,hideBehaviorOptions(),busy || !p.autoHideTaskbar,true);
  }
  const reset=root.querySelector('[data-action="taskbar-reset"]');if(reset)syncSettingsControlBusy(reset,busy);
  const status=root.querySelector('[data-settings-scope="taskbar"] .status');
  if(status) {
    status.textContent=taskbarStatus(state);status.hidden=!status.textContent;
    status.setAttribute('role',state.taskbarStatus==='error'?'alert':'status');
    status.classList.toggle('error',state.taskbarStatus==='error');
  }
}
