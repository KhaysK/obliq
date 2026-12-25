import {escapeHTML as h,toggle} from './dom.js';
import {settingsFrame,settingsSelect,syncSettingsSelect,settingsReset,settingsColor,syncSettingsColor,settingsGroup} from './settings-frame.js';
import {settingsWidgetSize,syncWidgetSize} from './settings-range.js';
import {glassSettingsSection} from './glass-settings.js';
import {t} from './localization.js';

const materials=()=>[['liquid-glass',t('Жидкое стекло','Liquid glass')],['frosted-glass',t('Матовое стекло','Frosted glass')],['acrylic',t('Акрил','Acrylic')],['none',t('Без эффекта','No material')]];
// style 1 is a 400×190 strip by default; the other two are 190×190 squares by default.
export const countdownStyles=()=>[['1',t('Стиль 1','Style 1')],['2',t('Стиль 2','Style 2')],['3',t('Стиль 3','Style 3')]];
const countdownDefaultWidth=style=>style==='1'?400:190;
export const countdownPresets=()=>[['newYear',t('Новый год','New Year’s Day')],['valentine',t('День святого Валентина','Valentine’s Day')],['womensDay',t('8 Марта','Women’s Day (8 March)')],
  ['easter',t('Пасха (католическая)','Easter')],['labourDay',t('1 Мая','Labour Day (1 May)')],['halloween',t('Хеллоуин','Halloween')],
  ['christmas',t('Рождество (25 декабря)','Christmas Day')],['custom',t('Своя дата','Custom')]];
const modes=()=>[['down',t('Сколько осталось до даты','Count down (how long until the day)')],['up',t('Сколько прошло с даты','Count up (how long since the day)')]];
// Days since 1970-01-01 <-> the value of a date input, in UTC so no zone shifts it.
export const countdownDateValue=days=>Number.isInteger(days)&&days>0?new Date(days*86400000).toISOString().slice(0,10):'';
export function countdownDays(value){
  const match=/^(\d{4})-(\d{2})-(\d{2})$/.exec(value||'');if(!match)return null;
  const time=Date.UTC(Number(match[1]),Number(match[2])-1,Number(match[3]));
  const days=Math.round(time/86400000);
  return Number.isInteger(days)&&days>0&&days<=2932896&&new Date(time).getUTCDate()===Number(match[3])?days:null;
}
export function countdownSummary(p){
  if(!p.set)return t('Дата не выбрана','No date set yet');
  const date=countdownDateValue(p.date).split('-').reverse().join('.');
  const count=p.days>0?t(`Осталось дней: ${p.days}`,`${p.days} days to go`):p.days<0?t(`Прошло дней: ${-p.days}`,`${-p.days} days since`):p.mode==='up'?t('Первый день','Day one'):t('Сегодня','Today');
  return `${p.preset==='custom'?p.title:countdownPresets().find(([id])=>id===p.preset)?.[1]??p.title} · ${date} · ${count}`;
}
export function countdownStatus(state){
  if(state.countdownStatus==='saving')return '';
  if(state.countdownStatus==='loading')return t('Загружаем настройки...','Loading settings...');
  if(state.countdownStatus==='unavailable')return t('Нет связи с программой. Настройки не сохранены.','Desktop host disconnected. Countdown settings were not saved.');
  if(state.countdownStatus==='error')return {
    runtime:t('Не удалось запустить отсчёт. Проверьте файлы программы.','Could not start the countdown. Check the installation files.'),
    layer:t('Не удалось поместить виджет на рабочий стол. Возможно, мешает программа с правами администратора. Закройте её и попробуйте снова.','Could not place the countdown on the desktop layer. A higher-privilege overlay may block it; close it and try again.'),
    save:t('Не удалось сохранить. Вернули прежние настройки. Попробуйте ещё раз.','Could not save countdown settings. Previous settings restored. Please try again.'),
    rollback:t('Не удалось восстановить. Включите ещё раз.','Could not restore the countdown. Enable it again.'),
  }[state.countdownError]||t('Не удалось загрузить настройки. Используются стандартные, они ещё не сохранены.','Could not load countdown settings. Using defaults; not yet saved.');
  if(state.countdownLoadStatus==='recovered')return t('Настройки восстановлены из копии, но ещё не сохранены.','Countdown settings restored from backup; not yet saved to the main configuration.');
  if(state.countdownMaterialStatus==='transparent-fallback')return t('Используется совместимый эффект.','Using a compatible material.');
  return '';
}
export function countdownNotice(state,{previousStatus,hasInlineStatus=false}={}){
  if(hasInlineStatus)return null;
  if(['error','unavailable','recovered'].includes(state.countdownStatus))return countdownStatus(state);
  if(state.countdownStatus==='saved'&&previousStatus==='saving')return t('Настройки сохранены','Countdown settings applied and saved');
  return null;
}
const custom=p=>p.preset==='custom';
export function countdownPage(state,tab='settings'){
  const description=t('Сколько дней осталось до даты или прошло с неё: праздник, день рождения, годовщина, срок сдачи.','Count down to a day on your desktop, or up from one: a holiday, a birthday, an anniversary, a deadline.');
  const disabled=state.countdownStatus==='saving',p=state.countdown;
  const defaultWidth=countdownDefaultWidth(p.style||'1');
  const body=tab==='settings'?
    settingsGroup(
      `<div class="setting-row"><label data-countdown-summary>${h(countdownSummary(p))}</label><div class="clock-position"><button type="button" class="settings-reset-button clock-position-button" data-action="countdown-edit" ${disabled?'disabled':''}><span class="settings-reset-button__label">${t('Изменить название и дату','Edit title and date')}</span></button></div></div>`+
      `<div class="setting-row"><label for="countdown-preset">${t('День','Day')}</label>${settingsSelect('countdown-preset',t('День','Day'),p.preset,countdownPresets(),disabled)}</div>`+
      `<div class="setting-row"><label for="countdown-mode">${t('Отсчёт','Counting')}</label>${settingsSelect('countdown-mode',t('Отсчёт','Counting'),p.mode,modes(),disabled)}</div>`+
      `<div class="setting-row" data-countdown-custom${custom(p)?'':' hidden'}><label for="countdown-date">${t('Дата','Date')}</label><input id="countdown-date" class="settings-date" type="date" data-countdown-date min="1970-01-02" max="9999-12-31" value="${h(countdownDateValue(p.date))}" ${disabled?'disabled':''}></div>`+
      `<div class="setting-row" data-countdown-yearly${custom(p)&&p.mode==='down'?'':' hidden'}><label>${t('Повторять каждый год','Repeat every year')}</label>${toggle(p.yearly,t('Повторять каждый год','Repeat every year'),'countdown-yearly',disabled)}</div>`,
      t('Событие','Event'))+
    settingsGroup(
      `<div class="setting-row"><label for="countdown-style">${t('Стиль','Style')}</label>${settingsSelect('countdown-style',t('Стиль','Style'),p.style||'1',countdownStyles(),disabled)}</div>`+
      `<div class="setting-row">${settingsWidgetSize('countdown-size',p.width??defaultWidth,defaultWidth,disabled,'countdown')}</div>`+
      settingsColor('countdown-color',t('Цвет текста','Text color'),p.color,disabled)+
      settingsColor('countdown-accent',t('Цвет акцента','Accent color'),p.accent,disabled)+
      `<div class="setting-row"><label for="countdown-material">${t('Эффект фона','Material')}</label>${settingsSelect('countdown-material',t('Эффект фона','Material'),p.material,materials(),disabled)}</div>`,
      t('Внешний вид','Appearance'))+
    glassSettingsSection('countdown')+
    settingsReset('countdown-reset',disabled):
    `<div class="settings-details"><h3>${t('О виджете','About this widget')}</h3><p>${h(description)}</p>
      <p>${t('Праздники сами переходят на следующую дату. Чтобы задать своё название и день, выберите «Своя дата».','Holidays move on to their next date by themselves. To use your own title and day, choose Custom.')}</p>
      <p>${t('«Сколько прошло» подходит для годовщин. «Сколько осталось» с повтором каждый год — для дней рождения.','With Count up the days since the chosen date add up, which suits an anniversary; shown as the days since. With Count down, Repeat every year keeps a birthday or anniversary coming round.')}</p>
      <p>${t('Стиль 1 — полоска, стили 2 и 3 — квадраты. Цвет текста можно менять, в стиле 3 дни окрашены отдельно. Чтобы следить за несколькими датами, нажмите на виджет правой кнопкой и выберите «Новый отсчёт».','Style 1 is a strip, styles 2 and 3 squares. Text is white by default and can be changed; style 3 shows the days in the accent colour, also white by default, which can be set on its own. For several days at once, right-click the widget and choose New countdown; each has its own settings.')}</p>
    </div>`;
  return settingsFrame({title:t('Отсчёт дней','Countdown'),description,tab,body,status:countdownStatus(state),error:state.countdownStatus==='error',scope:'countdown'});
}
export function syncCountdownControls(root,state){
  const disabled=state.countdownStatus==='saving',p=state.countdown;
  root.querySelectorAll('[data-action="countdown-toggle"]').forEach(button=>{
    button.classList.toggle('checked',p.enabled);button.setAttribute('aria-checked',String(p.enabled));button.disabled=disabled;
  });
  root.querySelectorAll('[data-action="countdown-yearly"]').forEach(button=>{
    button.classList.toggle('checked',p.yearly);button.setAttribute('aria-checked',String(p.yearly));button.disabled=disabled;
  });
  const summary=root.querySelector('[data-countdown-summary]');if(summary)summary.textContent=countdownSummary(p);
  const edit=root.querySelector('[data-action="countdown-edit"]');if(edit)edit.disabled=disabled;
  const customRow=root.querySelector('[data-countdown-custom]');if(customRow)customRow.hidden=!custom(p);
  const yearlyRow=root.querySelector('[data-countdown-yearly]');if(yearlyRow)yearlyRow.hidden=!(custom(p)&&p.mode==='down');
  const date=root.querySelector('[data-countdown-date]');
  if(date){date.disabled=disabled;if(date.ownerDocument.activeElement!==date)date.value=countdownDateValue(p.date);}
  syncSettingsSelect(root,'countdown-preset',p.preset,countdownPresets(),disabled);
  syncSettingsSelect(root,'countdown-mode',p.mode,modes(),disabled);
  syncSettingsSelect(root,'countdown-style',p.style||'1',countdownStyles(),disabled);
  const defaultWidth=countdownDefaultWidth(p.style||'1');
  syncWidgetSize(root,'countdown-size',p.width??defaultWidth,defaultWidth,disabled);
  syncSettingsSelect(root,'countdown-material',p.material,materials(),disabled);
  syncSettingsColor(root,'countdown-color',p.color,disabled);
  syncSettingsColor(root,'countdown-accent',p.accent,disabled);
  const reset=root.querySelector('[data-action="countdown-reset"]');if(reset)reset.disabled=disabled;
  const status=root.querySelector('[data-settings-scope="countdown"] .status');
  if(status){status.textContent=countdownStatus(state);status.hidden=!status.textContent;
    status.setAttribute('role',state.countdownStatus==='error'?'alert':'status');status.classList.toggle('error',state.countdownStatus==='error');}
}
