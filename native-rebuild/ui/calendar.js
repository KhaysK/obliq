import {escapeHTML as h} from './dom.js';
import {settingsFrame,settingsGroup,settingsSelect,syncSettingsControlBusy,syncSettingsSelect,settingsReset} from './settings-frame.js';
import {settingsWidgetSize,syncWidgetSize} from './settings-range.js';
import {glassSettingsSection} from './glass-settings.js';
import {t} from './localization.js';

const themes=()=>[['spacious',t('Стиль 1','Style 1')],['split',t('Стиль 2','Style 2')],['todo',t('Стиль 3','Style 3')],['island',t('Стиль 4','Style 4')],['tile',t('Стиль 5','Style 5')],['grid',t('Стиль 6','Style 6')],['countdown',t('Стиль 7','Style 7')],['remaining',t('Стиль 8','Style 8')]];
const calendarDefaultWidth=theme=>theme==='todo'?820:['tile','grid','countdown','remaining'].includes(theme)?190:400;
const materials=()=>[['solid',t('Обычный','Standard')],['liquid-glass',t('Жидкое стекло','Liquid glass')],['frosted-glass',t('Матовое стекло','Frosted glass')],['acrylic',t('Акрил','Acrylic')],['none',t('Без эффекта','No material')]];
const stageNote=state=>t('События хранятся только на этом компьютере. Напоминания работают, пока программа запущена, даже если календарь закрыт. ','Events are stored only on this device. Reminders work while Obliq is running, even with the calendar closed. Exiting Obliq from the tray stops reminders. Event forms and reminder windows currently use solid colors. ')+({
  'native-ready':t('Эффект стекла включён.','Native calendar glass is enabled.'),'native-starting':t('Готовим эффект фона.','Preparing the calendar material.'),
  'transparent-fallback':t('Используется совместимый эффект.','Calendar is using a compatible material.'),inactive:t('Эффект загрузится, когда вы включите календарь.','The material loads when the calendar is enabled.'),
}[['solid','acrylic'].includes(state.calendar?.material)?'':state.calendarMaterialStatus]||'');
export function calendarStatus(state) {
  if(state.calendarStatus === 'error') return {
    invalid:t('Неверные настройки календаря. Прежние не изменены.','Invalid calendar settings. Previous settings were not changed.'),runtime:t('Не удалось запустить календарь. Проверьте файлы программы.','Could not start the desktop calendar. Check the installation files.'),
    save:t('Не удалось сохранить. Вернули прежние настройки. Попробуйте ещё раз.','Could not save the calendar. Previous settings restored. Please try again.'),rollback:t('Не удалось вернуть календарь. Включите его снова.','Could not restore the calendar. Enable the widget again.'),
    load:t('Не удалось загрузить настройки. Используются стандартные, они ещё не сохранены.','Could not load calendar settings. Using defaults; not yet saved.'),
  }[state.calendarError] || t('Не удалось загрузить настройки. Используются стандартные, они ещё не сохранены.','Could not load calendar settings. Using defaults; not yet saved.');
  if(state.calendarStatus === 'saving') return '';
  if(state.calendarStatus === 'loading') return t('Загружаем настройки...','Loading settings...');
  if(state.calendarStatus === 'unavailable') return t('Нет связи с программой. Настройки не сохранены.','Desktop host disconnected. Calendar settings were not saved.');
  if(state.calendarLoadStatus === 'recovered-backup') return t('Настройки восстановлены из копии, но ещё не сохранены.','Calendar settings restored from backup; not yet saved to the main configuration.');
  if(state.reminderAvailable === false) return t('Напоминания недоступны. Проверьте папку с данными. Напоминания сохранятся и сработают позже.','Reminders are unavailable. Check the local data folder. Pending reminders will be retained and retried.');
  return '';
}
export function calendarNotice(state,{previousStatus,hasInlineStatus=false}={}) {
  if(hasInlineStatus) return null;
  if(['error','unavailable','recovered'].includes(state.calendarStatus)) return calendarStatus(state);
  if(state.calendarStatus === 'saved' && previousStatus === 'saving') return t('Настройки календаря сохранены','Calendar applied and saved');
  return null;
}
function colorControl(key,label,color,disabled) {
  return `<div class="setting-row"><label for="calendar-${key}">${label}</label><button type="button" id="calendar-${key}" class="calendar-color-control" data-action="calendar-${key}" aria-label="${label}" ${disabled?'disabled':''}><span class="calendar-color-value">${h(color.toUpperCase())}</span><span class="calendar-color-swatch" aria-hidden="true" style="background-color:${h(color)}"></span></button></div>`;
}
export function calendarPage(state,tab='settings') {
  const description=t('Календарь на месяц с выделенным сегодняшним днём.','Display a monthly calendar on your desktop with today highlighted.');
  const p=state.calendar,disabled=state.calendarStatus==='saving';
  const defaultWidth=calendarDefaultWidth(p.theme||'spacious');
  const note=`<p class="calendar-stage-note">${h(stageNote(state))}</p>`;
  const body=tab==='settings' ?
    settingsGroup(`<div class="setting-row"><label for="calendar-theme">${t('Стиль календаря','Calendar style')}</label>${settingsSelect('calendar-theme',t('Стиль календаря','Calendar style'),p.theme,themes(),disabled)}</div>`+
      `<div class="setting-row">${settingsWidgetSize('calendar-size',p.width??defaultWidth,defaultWidth,disabled,'calendar')}</div>`+
      `<div class="setting-row"><label for="calendar-material">${t('Эффект фона','Material')}</label>${settingsSelect('calendar-material',t('Эффект фона','Material'),p.material,materials(),disabled)}</div>`,t('Внешний вид','Appearance'))+
    glassSettingsSection('calendar')+
    settingsGroup(colorControl('panelColor',t('Цвет виджета','Component color'),p.panelColor??'#2c2c2e',disabled)+
    colorControl('textColor',t('Цвет текста','Text color'),p.textColor,disabled)+colorControl('highlightColor',t('Цвет акцента','Accent color'),p.highlightColor,disabled),t('Цвета','Colors'))+
    settingsReset('calendar-reset',disabled,{currentStyle:true}) :
    `<div class="settings-details"><h3>${t('О виджете','About this widget')}</h3><p>${description}</p><p>${t('Виджет включается отдельно. Место запоминается после перетаскивания. При выходе из программы виджет закроется.','Enable the widget independently. Its position is saved when dragged. The widget closes when you exit Obliq.')}</p>${note}</div>`;
  return settingsFrame({title:t('Календарь','Calendar'),description,tab,body,status:calendarStatus(state),error:state.calendarStatus==='error',scope:'calendar'});
}
export function syncCalendarControls(root,state) {
  root.querySelectorAll('.calendar-stage-note').forEach(note=>{note.textContent=stageNote(state);});
  const disabled=state.calendarStatus==='saving';
  root.querySelectorAll('[data-action="calendar-toggle"]').forEach(button=>{
    button.classList.toggle('checked',state.calendar.enabled);
    button.setAttribute('aria-checked',String(state.calendar.enabled));button.disabled=disabled;
  });
  syncSettingsSelect(root,'calendar-theme',state.calendar.theme,themes(),disabled);
  syncSettingsSelect(root,'calendar-material',state.calendar.material,materials(),disabled);
  const defaultWidth=calendarDefaultWidth(state.calendar.theme||'spacious');
  syncWidgetSize(root,'calendar-size',state.calendar.width??defaultWidth,defaultWidth,disabled);
  for(const key of ['panelColor','textColor','highlightColor']) {
    const button=root.querySelector(`[data-action="calendar-${key}"]`);
    if(!button) continue;
    button.disabled=disabled;
    const color=state.calendar[key]??'#2c2c2e';
    button.querySelector('.calendar-color-value').textContent=color.toUpperCase();
    button.querySelector('.calendar-color-swatch').style.backgroundColor=color;
  }
  const reset=root.querySelector('[data-action="calendar-reset"]');if(reset)syncSettingsControlBusy(reset,disabled);
  const status=root.querySelector('[data-settings-scope="calendar"] .status');
  if(status) {
    status.textContent=calendarStatus(state);status.hidden=!status.textContent;
    status.setAttribute('role',state.calendarStatus==='error'?'alert':'status');
    status.classList.toggle('error',state.calendarStatus==='error');
  }
}
