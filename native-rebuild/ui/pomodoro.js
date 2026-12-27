import {escapeHTML as h,toggle} from './dom.js';
import {settingsFrame,settingsSelect,syncSettingsSelect,settingsReset,settingsColor,syncSettingsColor,settingsGroup} from './settings-frame.js';
import {settingsRange,syncSettingsRange,settingsWidgetSize,syncWidgetSize} from './settings-range.js';
import {glassSettingsSection} from './glass-settings.js';
import {t} from './localization.js';

const materials=()=>[['liquid-glass',t('Жидкое стекло','Liquid glass')],['frosted-glass',t('Матовое стекло','Frosted glass')],['acrylic',t('Акрил','Acrylic')],['none',t('Без эффекта','No material')]];
// style 1 is a 400×190 strip by default, style 2 a 190×190 square by default.
export const pomodoroStyles=()=>[['1',t('Стиль 1','Style 1')],['2',t('Стиль 2','Style 2')]];
const pomodoroDefaultWidth=style=>style==='2'?190:400;
const ranges=[['focus',()=>t('Работа','Focus'),1,120,()=>t(' мин',' min')],['shortBreak',()=>t('Короткий перерыв','Short break'),1,60,()=>t(' мин',' min')],
  ['longBreak',()=>t('Длинный перерыв','Long break'),1,60,()=>t(' мин',' min')],['rounds',()=>t('Рабочих отрезков до длинного перерыва','Focus sessions before a long break'),2,8,()=>t('',' rounds')]];
const phaseName=phase=>phase==='focus'?t('Работа','Focus'):phase==='shortBreak'?t('Короткий перерыв','Short break'):t('Длинный перерыв','Long break');
// What the timer is doing now, for the page's status line.
export function pomodoroSummary(p){
  if(!p.enabled||!p.running)return t('Включите виджет, чтобы запустить таймер','Turn the widget on to start the timer');
  const minutes=Math.max(1,Math.ceil((p.remaining??0)/60));
  const state=p.timing?t(`осталось около ${minutes} мин`,`about ${minutes} min left`):t('на паузе','paused');
  return `${phaseName(p.phase)} · ${state} · ${t(`${p.round} из ${p.rounds}`,`round ${p.round} of ${p.rounds}`)} · ${t(`сегодня: ${p.completed}`,`${p.completed} today`)}`;
}
export function pomodoroStatus(state){
  if(state.pomodoroStatus==='saving')return '';
  if(state.pomodoroStatus==='loading')return t('Загружаем настройки...','Loading settings...');
  if(state.pomodoroStatus==='unavailable')return t('Нет связи с программой. Настройки не сохранены.','Desktop host disconnected. Timer settings were not saved.');
  if(state.pomodoroStatus==='error')return {
    runtime:t('Не удалось запустить. Проверьте файлы программы.','Could not start the tomato timer. Check the installation files.'),
    layer:t('Не удалось поместить виджет на рабочий стол. Возможно, мешает программа с правами администратора. Закройте её и попробуйте снова.','Could not place the tomato timer on the desktop layer. A higher-privilege overlay may block it; close it and try again.'),
    save:t('Не удалось сохранить. Вернули прежние настройки. Попробуйте ещё раз.','Could not save timer settings. Previous settings restored. Please try again.'),
    rollback:t('Не удалось восстановить. Включите ещё раз.','Could not restore the tomato timer. Enable it again.'),
  }[state.pomodoroError]||t('Не удалось загрузить настройки. Используются стандартные, они ещё не сохранены.','Could not load timer settings. Using defaults; not yet saved.');
  if(state.pomodoroLoadStatus==='recovered')return t('Настройки восстановлены из копии, но ещё не сохранены.','Timer settings restored from backup; not yet saved to the main configuration.');
  if(state.pomodoroMaterialStatus==='transparent-fallback')return t('Используется совместимый эффект.','Using a compatible material.');
  return '';
}
export function pomodoroNotice(state,{previousStatus,hasInlineStatus=false}={}){
  if(hasInlineStatus)return null;
  if(['error','unavailable','recovered'].includes(state.pomodoroStatus))return pomodoroStatus(state);
  if(state.pomodoroStatus==='saved'&&previousStatus==='saving')return t('Настройки сохранены','Timer settings applied and saved');
  return null;
}
const timerButton=(action,label,disabled)=>`<button type="button" class="settings-reset-button clock-position-button" data-action="${action}" ${disabled?'disabled':''}><span class="settings-reset-button__label">${h(label)}</span></button>`;
const toggleLabel=p=>p.timing?t('Пауза','Pause'):t('Старт','Start');
export function pomodoroPage(state,tab='settings'){
  const description=t('Таймер «Помодоро»: работа, короткий перерыв и длинный перерыв после нескольких отрезков.','A tomato timer on your desktop: focus, take a short break, and a long break after a few rounds.');
  const disabled=state.pomodoroStatus==='saving',p=state.pomodoro,idle=disabled||!p.running;
  const defaultWidth=pomodoroDefaultWidth(p.style||'1');
  const body=tab==='settings'?
    settingsGroup(
      `<div class="setting-row"><label data-pomodoro-summary>${h(pomodoroSummary(p))}</label><div class="clock-position">${timerButton('pomodoro-timer-toggle',toggleLabel(p),idle)}${timerButton('pomodoro-timer-skip',t('Пропустить','Skip'),idle)}${timerButton('pomodoro-timer-restart',t('Сбросить всё','Reset all'),idle)}</div></div>`,
      t('Таймер','Timer'))+
    settingsGroup(ranges.map(([key,label,min,max,unit])=>
      `<div class="setting-row">${settingsRange(`pomodoro-${key}`,label(),p[key],min,max,unit(),disabled,'pomodoro',key)}</div>`).join(''),t('Длительность','Lengths'))+
    settingsGroup(
      `<div class="setting-row"><label>${t('Начинать следующий отрезок сразу','Start the next phase automatically')}</label>${toggle(p.autoStart,t('Начинать следующий отрезок сразу','Start the next phase automatically'),'pomodoro-autoStart',disabled)}</div>`+
      `<div class="setting-row"><label>${t('Звук в конце отрезка','Play a sound when a phase ends')}</label>${toggle(p.sound,t('Звук в конце отрезка','Play a sound when a phase ends'),'pomodoro-sound',disabled)}</div>`,
      t('Поведение','Behaviour'))+
    settingsGroup(
      `<div class="setting-row"><label for="pomodoro-style">${t('Стиль','Style')}</label>${settingsSelect('pomodoro-style',t('Стиль','Style'),p.style||'1',pomodoroStyles(),disabled)}</div>`+
      `<div class="setting-row">${settingsWidgetSize('pomodoro-size',p.width??defaultWidth,defaultWidth,disabled,'pomodoro')}</div>`+
      settingsColor('pomodoro-color',t('Цвет виджета','Component color'),p.color,disabled)+
      `<div class="setting-row"><label for="pomodoro-material">${t('Эффект фона','Material')}</label>${settingsSelect('pomodoro-material',t('Эффект фона','Material'),p.material,materials(),disabled)}</div>`,
      t('Внешний вид','Appearance'))+
    glassSettingsSection('pomodoro')+
    settingsReset('pomodoro-reset',disabled):
    `<div class="settings-details"><h3>${t('О виджете','About this widget')}</h3><p>${h(description)}</p>
      <p>${t('На виджете есть кнопки «Старт», «Пауза» и «Сначала». «Пропустить» и «Сбросить всё» находятся на этой странице. Пропущенный отрезок не засчитывается.','The widget has buttons to start or pause and to start the phase again. Skip and Reset all (back to the first round, today’s count cleared) are under Timer on this page. A finished focus session counts as one tomato; a skipped one does not.')}</p>
      <p>${t('Стиль 1 — полоска, стиль 2 — квадрат. Цвет текста задаётся в «Цвет виджета».','Style 1 is a strip, style 2 a square; the window takes the matching size when the shape changes. Text is white by default and set with Component color.')}</p>
      <p>${t('Таймер идёт, только пока виджет на экране. После перезапуска программы отрезок начнётся заново на паузе, счётчик за день сохранится.','The timer runs only while the widget is shown: closing it pauses. After Obliq restarts, a phase under way goes back to its start, paused; today’s count is kept until the day ends.')}</p>
    </div>`;
  return settingsFrame({title:t('Помодоро','Tomato timer'),description,tab,body,status:pomodoroStatus(state),error:state.pomodoroStatus==='error',scope:'pomodoro'});
}
export function syncPomodoroControls(root,state){
  const disabled=state.pomodoroStatus==='saving',p=state.pomodoro,idle=disabled||!p.running;
  root.querySelectorAll('[data-action="pomodoro-toggle"]').forEach(button=>{
    button.classList.toggle('checked',p.enabled);button.setAttribute('aria-checked',String(p.enabled));button.disabled=disabled;
  });
  for(const [action,value] of [['pomodoro-autoStart',p.autoStart],['pomodoro-sound',p.sound]])
    root.querySelectorAll(`[data-action="${action}"]`).forEach(button=>{
      button.classList.toggle('checked',value);button.setAttribute('aria-checked',String(value));button.disabled=disabled;
    });
  const summary=root.querySelector('[data-pomodoro-summary]');if(summary)summary.textContent=pomodoroSummary(p);
  for(const action of ['pomodoro-timer-toggle','pomodoro-timer-skip','pomodoro-timer-restart']){
    const button=root.querySelector(`[data-action="${action}"]`);if(!button)continue;
    button.disabled=idle;
    if(action==='pomodoro-timer-toggle'){const label=button.querySelector('span');if(label)label.textContent=toggleLabel(p);}
  }
  for(const [key,,min,max,unit] of ranges)syncSettingsRange(root,`pomodoro-${key}`,p[key],min,max,unit(),disabled);
  syncSettingsSelect(root,'pomodoro-style',p.style||'1',pomodoroStyles(),disabled);
  const defaultWidth=pomodoroDefaultWidth(p.style||'1');
  syncWidgetSize(root,'pomodoro-size',p.width??defaultWidth,defaultWidth,disabled);
  syncSettingsSelect(root,'pomodoro-material',p.material,materials(),disabled);
  syncSettingsColor(root,'pomodoro-color',p.color,disabled);
  const reset=root.querySelector('[data-action="pomodoro-reset"]');if(reset)reset.disabled=disabled;
  const status=root.querySelector('[data-settings-scope="pomodoro"] .status');
  if(status){status.textContent=pomodoroStatus(state);status.hidden=!status.textContent;
    status.setAttribute('role',state.pomodoroStatus==='error'?'alert':'status');status.classList.toggle('error',state.pomodoroStatus==='error');}
}
