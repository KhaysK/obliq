import {escapeHTML as h} from './dom.js';
import {settingsFrame,settingsGroup,settingsSelect,syncSettingsControlBusy,syncSettingsSelect,settingsReset} from './settings-frame.js';
import {settingsWidgetSize,syncWidgetSize} from './settings-range.js';
import {glassSettingsSection} from './glass-settings.js';
import {t} from './localization.js';

const themes=()=>[['spacious',t('样式一','Стиль 1')],['split',t('样式二','Стиль 2')],['todo',t('样式三','Стиль 3')],['island',t('样式四','Стиль 4')],['tile',t('样式五','Стиль 5')],['grid',t('样式六','Стиль 6')],['countdown',t('样式七','Стиль 7')],['remaining',t('样式八','Стиль 8')]];
const calendarDefaultWidth=theme=>theme==='todo'?820:['tile','grid','countdown','remaining'].includes(theme)?190:400;
const materials=()=>[['solid',t('普通','Обычный')],['liquid-glass',t('液态玻璃','Жидкое стекло')],['frosted-glass',t('磨砂玻璃','Матовое стекло')],['acrylic',t('亚克力材质','Акрил')],['none',t('无材质','Без эффекта')]];
const stageNote=state=>t('日程仅保存在本机。Lume 运行时会按设置弹出提醒，关闭日历仍可提醒；从托盘退出 Lume 后不再提醒。日程编辑表单和提醒窗当前使用纯色显示。','События хранятся только на этом компьютере. Напоминания работают, пока программа запущена, даже если календарь закрыт. ')+({
  'native-ready':t('日历原生玻璃材质已启用。','Эффект стекла включён.'),'native-starting':t('正在准备日历材质。','Готовим эффект фона.'),
  'transparent-fallback':t('日历当前使用兼容材质。','Используется совместимый эффект.'),inactive:t('启用日历后加载材质。','Эффект загрузится, когда вы включите календарь.'),
}[['solid','acrylic'].includes(state.calendar?.material)?'':state.calendarMaterialStatus]||'');
export function calendarStatus(state) {
  if(state.calendarStatus === 'error') return {
    invalid:t('日历设置无效，未更改此前设置','Неверные настройки календаря. Прежние не изменены.'),runtime:t('桌面日历启动失败，请检查安装文件','Не удалось запустить календарь. Проверьте файлы программы.'),
    save:t('日历保存失败，已恢复此前设置，请重试','Не удалось сохранить. Вернули прежние настройки. Попробуйте ещё раз.'),rollback:t('日历恢复失败，请重新启用组件','Не удалось вернуть календарь. Включите его снова.'),
    load:t('日历配置读取失败，当前使用默认设置；尚未保存','Не удалось загрузить настройки. Используются стандартные, они ещё не сохранены.'),
  }[state.calendarError] || t('日历配置读取失败，当前使用默认设置；尚未保存','Не удалось загрузить настройки. Используются стандартные, они ещё не сохранены.');
  if(state.calendarStatus === 'saving') return '';
  if(state.calendarStatus === 'loading') return t('正在读取设置...','Загружаем настройки...');
  if(state.calendarStatus === 'unavailable') return t('桌面宿主未连接，日历设置未保存','Нет связи с программой. Настройки не сохранены.');
  if(state.calendarLoadStatus === 'recovered-backup') return t('已从备份恢复日历配置，尚未保存到主配置','Настройки восстановлены из копии, но ещё не сохранены.');
  if(state.reminderAvailable === false) return t('提醒暂不可用，请检查本地数据目录；待处理提醒会保留并重试','Напоминания недоступны. Проверьте папку с данными. Напоминания сохранятся и сработают позже.');
  return '';
}
export function calendarNotice(state,{previousStatus,hasInlineStatus=false}={}) {
  if(hasInlineStatus) return null;
  if(['error','unavailable','recovered'].includes(state.calendarStatus)) return calendarStatus(state);
  if(state.calendarStatus === 'saved' && previousStatus === 'saving') return t('日历已应用并保存','Настройки календаря сохранены');
  return null;
}
function colorControl(key,label,color,disabled) {
  return `<div class="setting-row"><label for="calendar-${key}">${label}</label><button type="button" id="calendar-${key}" class="calendar-color-control" data-action="calendar-${key}" aria-label="${label}" ${disabled?'disabled':''}><span class="calendar-color-value">${h(color.toUpperCase())}</span><span class="calendar-color-swatch" aria-hidden="true" style="background-color:${h(color)}"></span></button></div>`;
}
export function calendarPage(state,tab='settings') {
  const description=t('在桌面显示月视图日历，并高亮今日日期。','Календарь на месяц с выделенным сегодняшним днём.');
  const p=state.calendar,disabled=state.calendarStatus==='saving';
  const defaultWidth=calendarDefaultWidth(p.theme||'spacious');
  const note=`<p class="calendar-stage-note">${h(stageNote(state))}</p>`;
  const body=tab==='settings' ?
    settingsGroup(`<div class="setting-row"><label for="calendar-theme">${t('日历样式','Стиль календаря')}</label>${settingsSelect('calendar-theme',t('日历样式','Стиль календаря'),p.theme,themes(),disabled)}</div>`+
      `<div class="setting-row">${settingsWidgetSize('calendar-size',p.width??defaultWidth,defaultWidth,disabled,'calendar')}</div>`+
      `<div class="setting-row"><label for="calendar-material">${t('材质设置','Эффект фона')}</label>${settingsSelect('calendar-material',t('材质设置','Эффект фона'),p.material,materials(),disabled)}</div>`,t('外观','Внешний вид'))+
    glassSettingsSection('calendar')+
    settingsGroup(colorControl('panelColor',t('组件颜色','Цвет виджета'),p.panelColor??'#2c2c2e',disabled)+
    colorControl('textColor',t('文字颜色','Цвет текста'),p.textColor,disabled)+colorControl('highlightColor',t('强调颜色','Цвет акцента'),p.highlightColor,disabled),t('颜色','Цвета'))+
    settingsReset('calendar-reset',disabled,{currentStyle:true}) :
    `<div class="settings-details"><h3>${t('功能说明','О виджете')}</h3><p>${description}</p><p>${t('组件可独立启用，桌面位置随拖拽保存。退出 Lume 时，组件会一同关闭。','Виджет включается отдельно. Место запоминается после перетаскивания. При выходе из программы виджет закроется.')}</p>${note}</div>`;
  return settingsFrame({title:t('日历','Календарь'),description,tab,body,status:calendarStatus(state),error:state.calendarStatus==='error',scope:'calendar'});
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
