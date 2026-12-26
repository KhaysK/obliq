import {settingsFrame,settingsGroup} from './settings-frame.js';
import {t} from './localization.js';

export function panelStatus(state) {
  if(state.panelStatus==='loading')return t('Загружаем настройки...','Loading settings...');
  if(state.panelStatus==='unavailable')return t('Нет связи с программой. Настройки не сохранены.','Desktop host disconnected. Settings were not saved.');
  if(state.panelError)return {
    missing:t('Не хватает файла панели. Проверьте файлы программы.','The panel file is missing. Check the program files.'),
    runtime:t('Не хватает файла панели. Проверьте файлы программы.','The panel file is missing. Check the program files.'),
    start:t('Не удалось запустить панель. Попробуйте ещё раз.','Could not start the panel. Please try again.'),
    save:t('Не удалось сохранить. Оставили прежние настройки.','Could not save settings. Previous settings retained.'),
    closed:t('Панель закрылась из-за ошибки. Выключите её и включите снова.','The panel closed because of an error. Turn it off and on again.'),
  }[state.panelError]||'';
  if(state.panel.starting)return t('Запускаем панель...','Starting the panel...');
  return '';
}
export function panelNotice(state,{hasInlineStatus=false}={}) {
  return !hasInlineStatus&&['error','unavailable'].includes(state.panelStatus)?panelStatus(state):null;
}
const line=(keys,text)=>`<div class="setting-row"><label>${text}</label><span class="panel-keys">${keys}</span></div>`;
export function panelPage(state,tab='settings') {
  const off=!state.panel.running;
  const body=tab==='settings'?
    settingsGroup(`<div class="setting-row"><label>${t('Вид, блоки, клавиши, погода, лимиты ИИ','Look, islands, keys, weather, AI limits')}</label><button type="button" class="reset settings-reset-button" data-action="panel-settings" ${off?'disabled':''}>${t('Настроить панель','Panel settings')}</button></div>`+
      `<p>${t('Панель закрывает собой панель задач Windows. Пока она включена, Dock, наш Остров и прозрачность панели задач выключены. Выключите её, и всё вернётся.','The panel covers the Windows taskbar. While it is on, the Dock, our Island and taskbar transparency are off. Turn it off and everything comes back.')}</p>`)+
    settingsGroup(line('Win + S',t('Поиск программ, файлов и настроек','Search apps, files and settings'))+line('Alt + Tab',t('Окна с поиском','Windows with a search'))+
      line('Win + V',t('Что вы копировали','What you copied'))+line('Win + Shift + S',t('Снимок попадёт на остров панели','The screenshot goes to the island of the panel')),t('Клавиши','Keys')):
    `<p>${t('В поиске можно посчитать пример, написать «таймер 10» или найти игру из Steam.','The search also does sums, starts “timer 10” and finds Steam games.')}</p>
     <p>${t('Нажмите на часы: там музыка, задачи, уведомления и календарь. Напишите «стоматолог завтра в 15:00», и событие встанет на место.','Click the clock for music, to-dos, notifications and the calendar. Write “dentist at 3 pm tomorrow” to add an event.')}</p>
     <p>${t('Нажмите на громкость: там громкость каждой программы, яркость монитора, цвет с экрана и режим питания.','Click the volume for the volume of each app, monitor brightness, the colour picker and the power mode.')}</p>
     <p>${t('Лимиты Claude Code подключаются в настройках панели, раздел «Лимиты ИИ». Активность GitHub появится, если вписать имя в разделе «Погода и аккаунты».','Connect Claude Code limits in the panel settings under “AI limits”. GitHub activity appears once you enter a name under “Weather and accounts”.')}</p>
     <p>${t('Панель сделана из открытой программы Smooth. Если она закроется с ошибкой, панель задач Windows вернётся сама.','The panel is made from the open program Smooth. If it ever fails, the Windows taskbar comes back by itself.')}</p>`;
  return settingsFrame({title:t('Панель','Panel'),tab,body,scope:'panel',status:panelStatus(state),error:state.panelStatus==='error',backLabel:t('Назад к оформлению','Back to desktop styles')});
}
export function syncPanelControls(root,state) {
  const {enabled,running}=state.panel,busy=state.panelStatus==='saving'||state.panelStatus==='loading';
  root.querySelectorAll('[data-action="panel-toggle"]').forEach(button=>{
    button.classList.toggle('checked',enabled);button.setAttribute('aria-checked',String(enabled));button.disabled=busy;
  });
  const open=root.querySelector('[data-action="panel-settings"]');if(open)open.disabled=!running;
  const status=root.querySelector('[data-settings-scope="panel"] .status');
  if(status) {
    status.textContent=panelStatus(state);status.hidden=!status.textContent;
    status.setAttribute('role',state.panelStatus==='error'?'alert':'status');
    status.classList.toggle('error',state.panelStatus==='error');
  }
}
