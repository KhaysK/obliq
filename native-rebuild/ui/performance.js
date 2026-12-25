import {escapeHTML as h} from './dom.js';
import {settingsFrame,settingsGroup,settingsSelect,syncSettingsSelect,settingsReset,settingsColor,syncSettingsColor} from './settings-frame.js';
import {settingsWidgetSize,syncWidgetSize} from './settings-range.js';
import {glassSettingsSection} from './glass-settings.js';
import {t} from './localization.js';

const materials=()=>[['liquid-glass',t('Жидкое стекло','Liquid glass')],['frosted-glass',t('Матовое стекло','Frosted glass')],['acrylic',t('Акрил','Acrylic')],['none',t('Без эффекта','No material')]];
const styles=()=>[['1',t('Стиль 1','Style 1')],['2',t('Стиль 2','Style 2')],['3',t('Стиль 3','Style 3')]];
const performanceDefaultWidth=style=>style==='2'||style==='3'?190:400;
// style 2 and style 3 are drawn in one colour; style 1 keeps its own palette.
const colorRow=(p,disabled)=>`<div data-performance-color${p.style==='1'?' hidden':''}>${settingsColor('performance-color',t('Цвет виджета','Component color'),p.color,disabled)}</div>`;
export function performanceStatus(state) {
  if(state.performanceStatus==='saving')return '';
  if(state.performanceStatus==='loading')return t('Загружаем настройки...','Loading settings...');
  if(state.performanceStatus==='unavailable')return t('Нет связи с программой. Настройки не сохранены.','Desktop host disconnected. Performance settings were not saved.');
  if(state.performanceStatus==='error')return {
    runtime:t('Не удалось запустить. Проверьте файлы программы.','Could not start the performance widget. Check the installation files.'),
    layer:t('Не удалось поместить виджет на рабочий стол. Возможно, мешает программа с правами администратора. Закройте её и попробуйте снова.','Could not place the performance widget on the desktop layer. A higher-privilege overlay may block it; close it and try again.'),
    save:t('Не удалось сохранить. Вернули прежние настройки. Попробуйте ещё раз.','Could not save performance settings. Previous settings restored. Please try again.'),
    rollback:t('Не удалось восстановить. Включите ещё раз.','Could not restore the performance widget. Enable it again.'),
  }[state.performanceError] || t('Не удалось загрузить настройки. Используются стандартные, они ещё не сохранены.','Could not load performance settings. Using defaults; not yet saved.');
  if(state.performanceLoadStatus==='recovered')return t('Настройки восстановлены из копии, но ещё не сохранены.','Performance settings restored from backup; not yet saved to the main configuration.');
  if(state.performanceMaterialStatus==='transparent-fallback')return t('Используется совместимый эффект.','Using a compatible material.');
  return '';
}
export function performanceNotice(state,{previousStatus,hasInlineStatus=false}={}) {
  if(hasInlineStatus)return null;
  if(['error','unavailable','recovered'].includes(state.performanceStatus))return performanceStatus(state);
  if(state.performanceStatus==='saved'&&previousStatus==='saving')return t('Настройки сохранены','Performance settings applied and saved');
  return null;
}
export function performancePage(state,tab='settings') {
  const description=t('Процессор, видеокарта, память и сеть на рабочем столе.','View CPU, GPU, memory and network status on your desktop.');
  const disabled=state.performanceStatus==='saving',p=state.performance;
  const defaultWidth=performanceDefaultWidth(p.style||'1');
  const body=tab==='settings'?
    settingsGroup(
      `<div class="setting-row"><label for="performance-style">${t('Стиль','Style')}</label>${settingsSelect('performance-style',t('Стиль','Style'),p.style||'1',styles(),disabled)}</div>`+
      `<div class="setting-row">${settingsWidgetSize('performance-size',p.width??defaultWidth,defaultWidth,disabled,'performance')}</div>`+
      colorRow(p,disabled)+
      `<div class="setting-row"><label for="performance-material">${t('Эффект фона','Material')}</label>${settingsSelect('performance-material',t('Эффект фона','Material'),p.material,materials(),disabled)}</div>`,t('Внешний вид','Appearance'))+
    glassSettingsSection('performance')+
    `${settingsReset('performance-reset',disabled)}`:
    `<div class="settings-details"><h3>${t('О виджете','About this widget')}</h3><p>${h(description)}</p><p>${t('Обновляется раз в секунду. Виджет можно двигать, растягивать и закреплять. Недоступные данные показаны как --.','Updates once per second while enabled. Drag, resize or lock the widget. Sampling stops when disabled. Unavailable readings are shown as --.')}</p></div>`;
  return settingsFrame({title:t('Система','Performance'),description,tab,
    body,status:performanceStatus(state),
    error:state.performanceStatus==='error',scope:'performance'});
}
export function syncPerformanceControls(root,state) {
  const disabled=state.performanceStatus==='saving';
  root.querySelectorAll('[data-action="performance-toggle"]').forEach(button=>{
    button.classList.toggle('checked',state.performance.enabled);
    button.setAttribute('aria-checked',String(state.performance.enabled));button.disabled=disabled;
  });
  syncSettingsSelect(root,'performance-material',state.performance.material,materials(),disabled);
  syncSettingsSelect(root,'performance-style',state.performance.style||'1',styles(),disabled);
  const defaultWidth=performanceDefaultWidth(state.performance.style||'1');
  syncWidgetSize(root,'performance-size',state.performance.width??defaultWidth,defaultWidth,disabled);
  const color=root.querySelector('[data-performance-color]');if(color)color.hidden=state.performance.style==='1';
  syncSettingsColor(root,'performance-color',state.performance.color,disabled);
  const reset=root.querySelector('[data-action="performance-reset"]');if(reset)reset.disabled=disabled;
  const status=root.querySelector('[data-settings-scope="performance"] .status');
  if(status) {
    status.textContent=performanceStatus(state);status.hidden=!status.textContent;
    status.setAttribute('role',state.performanceStatus==='error'?'alert':'status');
    status.classList.toggle('error',state.performanceStatus==='error');
  }
}
