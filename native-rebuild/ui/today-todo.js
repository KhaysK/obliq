import {escapeHTML as h} from './dom.js';
import {settingsFrame,settingsGroup,settingsSelect,syncSettingsSelect,settingsReset,settingsColor,syncSettingsColor} from './settings-frame.js';
import {settingsWidgetSize,syncWidgetSize} from './settings-range.js';
import {glassSettingsSection} from './glass-settings.js';
import {t} from './localization.js';
import {todoBoardMarkup} from './todo-board.js';

const materials=()=>[['solid',t('Обычный','Standard')],['liquid-glass',t('Жидкое стекло','Liquid glass')],['frosted-glass',t('Матовое стекло','Frosted glass')],['acrylic',t('Акрил','Acrylic')],['none',t('Без эффекта','No material')]];
export function todayTodoStatus(state) {
  if(state.todayTodoStatus==='saving')return '';
  if(state.todayTodoStatus==='loading')return t('Загружаем настройки...','Loading settings...');
  if(state.todayTodoStatus==='unavailable')return t('Нет связи с программой. Настройки не сохранены.','Desktop host disconnected. To-do list settings were not saved.');
  if(state.todayTodoStatus==='error')return {
    runtime:t('Не удалось запустить. Проверьте файлы программы.','Could not start the to-do list widget. Check the installation files.'),
    layer:t('Не удалось поместить виджет на рабочий стол. Возможно, мешает программа с правами администратора. Закройте её и попробуйте снова.','Could not place the to-do list on the desktop layer. A higher-privilege overlay may block it; close it and try again.'),
    save:t('Не удалось сохранить. Вернули прежние настройки. Попробуйте ещё раз.','Could not save to-do list settings. Previous settings restored. Please try again.'),
    rollback:t('Не удалось восстановить. Включите ещё раз.','Could not restore the to-do list widget. Enable it again.'),
  }[state.todayTodoError] || t('Не удалось загрузить настройки. Используются стандартные, они ещё не сохранены.','Could not load to-do list settings. Using defaults; not yet saved.');
  if(state.todayTodoLoadStatus==='recovered')return t('Настройки восстановлены из копии, но ещё не сохранены.','To-do list settings restored from backup; not yet saved to the main configuration.');
  if(state.todayTodoMaterialStatus==='transparent-fallback')return t('Используется совместимый эффект.','Using a compatible material.');
  return '';
}
export function todayTodoNotice(state,{previousStatus,hasInlineStatus=false}={}) {
  if(hasInlineStatus)return null;
  if(['error','unavailable','recovered'].includes(state.todayTodoStatus))return todayTodoStatus(state);
  if(state.todayTodoStatus==='saved'&&previousStatus==='saving')return t('Настройки сохранены','To-do list settings applied and saved');
  return null;
}
export function todayTodoPage(state,tab='settings') {
  const description=t('Задачи на сегодня: отмечайте, меняйте и удаляйте прямо на рабочем столе.','Manage today’s tasks on your desktop: complete, edit or delete them.');
  const disabled=state.todayTodoStatus==='saving',p=state.todayTodo;
  const body=tab==='todo'?todoBoardMarkup('widget'):tab==='settings'?
    settingsGroup(
      `<div class="setting-row">${settingsWidgetSize('todayTodo-size',p.width??400,400,disabled,'todayTodo')}</div>`+
      `<div class="setting-row"><label for="todayTodo-material">${t('Эффект фона','Material')}</label>${settingsSelect('todayTodo-material',t('Эффект фона','Material'),p.material,materials(),disabled)}</div>`+
      settingsColor('todayTodo-color',t('Цвет виджета','Component color'),p.color??'#2c2c2e',disabled),t('Внешний вид','Appearance'))+
    glassSettingsSection('todayTodo')+
    `${settingsReset('todayTodo-reset',disabled)}`:
    `<div class="settings-details"><h3>${t('О виджете','About this widget')}</h3><p>${h(description)}</p><p>${t('Здесь только задачи на сегодня, они общие с календарём. Нажмите на кружок, чтобы завершить задачу, или правой кнопкой, чтобы изменить или удалить. «Новый список» добавит ещё один виджет со своим местом и видом.','Only today’s tasks are shown and changes sync with the calendar. Check a circle to complete or right-click a task to edit or delete. New task adds an item for today. New checklist adds an independent desktop widget. Each checklist keeps its own position, size and material; closing one leaves the others open. Use the mouse wheel to scroll directly without paging arrows or a scrollbar. Drag the borders to enlarge, or lock the position. Projected repeating tasks use calendar series actions.')}</p></div>`;
  return settingsFrame({title:t('Список задач','To-do list'),description,tab,body,status:todayTodoStatus(state),error:state.todayTodoStatus==='error',scope:'todayTodo',
    extraPages:[['todo',t('Задачи','To-dos')]]});
}
export function syncTodayTodoControls(root,state) {
  const disabled=state.todayTodoStatus==='saving';
  root.querySelectorAll('[data-action="todayTodo-toggle"]').forEach(button=>{
    button.classList.toggle('checked',state.todayTodo.enabled);
    button.setAttribute('aria-checked',String(state.todayTodo.enabled));button.disabled=disabled;
  });
  syncSettingsSelect(root,'todayTodo-material',state.todayTodo.material,materials(),disabled);
  syncWidgetSize(root,'todayTodo-size',state.todayTodo.width??400,400,disabled);
  syncSettingsColor(root,'todayTodo-color',state.todayTodo.color??'#2c2c2e',disabled);
  const reset=root.querySelector('[data-action="todayTodo-reset"]');if(reset)reset.disabled=disabled;
  const status=root.querySelector('[data-settings-scope="todayTodo"] .status');
  if(status) {
    status.textContent=todayTodoStatus(state);status.hidden=!status.textContent;
    status.setAttribute('role',state.todayTodoStatus==='error'?'alert':'status');
    status.classList.toggle('error',state.todayTodoStatus==='error');
  }
}
