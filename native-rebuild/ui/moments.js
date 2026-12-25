import {escapeHTML as h,toggle} from './dom.js';
import {settingsFrame,settingsSelect,syncSettingsSelect,settingsReset,settingsGroup} from './settings-frame.js';
import {settingsRange,syncSettingsRange,settingsWidgetSize,syncWidgetSize} from './settings-range.js';
import {glassSettingsSection} from './glass-settings.js';
import {t} from './localization.js';

const materials=()=>[['liquid-glass',t('Жидкое стекло','Liquid glass')],['frosted-glass',t('Матовое стекло','Frosted glass')],['acrylic',t('Акрил','Acrylic')],['none',t('Без эффекта','No material')]];
// style 1 is a 400×190 strip by default, style 2 a 190×190 square by default; either can be resized.
export const momentsStyles=()=>[['1',t('Стиль 1','Style 1')],['2',t('Стиль 2','Style 2')]];
const momentsDefaultWidth=style=>style==='2'?190:400;
export const momentsLimit=60;
export function momentsSummary(p){
  const count=p.items.length;
  if(!count)return t('Пока нет фото и видео','No photos or videos yet');
  const videos=p.items.filter(item=>item.video).length,photos=count-videos;
  return [photos?t(`Фото: ${photos}`,`${photos} photo${photos===1?'':'s'}`):'',videos?t(`Видео: ${videos}`,`${videos} video${videos===1?'':'s'}`):'']
    .filter(Boolean).join(t(', ',', '));
}
export function momentsStatus(state){
  if(state.momentsStatus==='saving')return '';
  if(state.momentsStatus==='loading')return t('Загружаем настройки...','Loading settings...');
  if(state.momentsStatus==='unavailable')return t('Нет связи с программой. Настройки не сохранены.','Desktop host disconnected. Moments settings were not saved.');
  if(state.momentsStatus==='error')return {
    runtime:t('Не удалось запустить виджет. Проверьте файлы программы.','Could not start the Moments widget. Check the installation files.'),
    layer:t('Не удалось поместить виджет на рабочий стол. Возможно, мешает программа с правами администратора. Закройте её и попробуйте снова.','Could not place the Moments widget on the desktop layer. A higher-privilege overlay may block it; close it and try again.'),
    save:t('Не удалось сохранить. Вернули прежние настройки. Попробуйте ещё раз.','Could not save Moments settings. Previous settings restored. Please try again.'),
    rollback:t('Не удалось восстановить. Включите ещё раз.','Could not restore the Moments widget. Enable it again.'),
  }[state.momentsError]||t('Не удалось загрузить настройки. Используются стандартные, они ещё не сохранены.','Could not load Moments settings. Using defaults; not yet saved.');
  if(state.momentsLoadStatus==='recovered')return t('Настройки восстановлены из копии, но ещё не сохранены.','Moments settings restored from backup; not yet saved to the main configuration.');
  if(state.momentsMaterialStatus==='transparent-fallback')return t('Используется совместимый эффект.','Using a compatible material.');
  return '';
}
export function momentsNotice(state,{previousStatus,hasInlineStatus=false}={}){
  if(hasInlineStatus)return null;
  if(['error','unavailable','recovered'].includes(state.momentsStatus))return momentsStatus(state);
  if(state.momentsStatus==='saved'&&previousStatus==='saving')return t('Настройки сохранены','Moments settings applied and saved');
  return null;
}
const button=(action,label,disabled)=>`<button type="button" class="settings-reset-button clock-position-button" data-action="${action}" ${disabled?'disabled':''}><span class="settings-reset-button__label">${h(label)}</span></button>`;
// One row per file: its kind, its name and a button that takes it out.
const list=(p,disabled)=>p.items.map((item,index)=>
  `<div class="setting-row"><label>${h(item.video?t('Видео','Video'):t('Фото','Photo'))} · ${h(item.name)}</label><div class="clock-position">${button(`moments-remove-${index+1}`,t('Убрать','Remove'),disabled)}</div></div>`).join('');
const listKey=p=>p.items.map(item=>(item.video?'v:':'p:')+item.name).join('\n');
export function momentsPage(state,tab='settings'){
  const description=t('Ваши фото и видео на рабочем столе.','Put your own photos and videos on the desktop.');
  const disabled=state.momentsStatus==='saving',p=state.moments,full=p.items.length>=momentsLimit;
  const defaultWidth=momentsDefaultWidth(p.style||'1');
  const body=tab==='settings'?
    settingsGroup(
      `<div class="setting-row"><label data-moments-summary>${h(momentsSummary(p))}</label><div class="clock-position">${button('moments-add',t('Добавить фото или видео','Add photos or videos'),disabled||full)}${button('moments-clear',t('Убрать все','Remove all'),disabled||!p.items.length)}</div></div>`+
      `<div data-moments-list data-key="${h(listKey(p))}">${list(p,disabled)}</div>`,
      t('Содержимое','Content'))+
    settingsGroup(
      `<div class="setting-row">${settingsRange('moments-interval',t('Сколько показывать фото','Time per photo'),p.interval,3,600,t(' с',' s'),disabled,'moments','interval')}</div>`+
      `<div class="setting-row"><label>${t('Вперемешку','Shuffle')}</label>${toggle(p.shuffle,t('Вперемешку','Shuffle'),'moments-shuffle',disabled)}</div>`,
      t('Слайд-шоу','Slideshow'))+
    settingsGroup(
      `<div class="setting-row"><label for="moments-style">${t('Стиль','Style')}</label>${settingsSelect('moments-style',t('Стиль','Style'),p.style||'1',momentsStyles(),disabled)}</div>`+
      `<div class="setting-row">${settingsWidgetSize('moments-size',p.width??defaultWidth,defaultWidth,disabled,'moments')}</div>`+
      `<div class="setting-row"><label for="moments-material">${t('Эффект фона','Material')}</label>${settingsSelect('moments-material',t('Эффект фона','Material'),p.material,materials(),disabled)}</div>`,
      t('Внешний вид','Appearance'))+
    glassSettingsSection('moments')+
    settingsReset('moments-reset',disabled):
    `<div class="settings-details"><h3>${t('О виджете','About this widget')}</h3><p>${h(description)}</p>
      <p>${t('Добавьте фото и видео здесь или перетащите файлы на виджет. Помещается до 60 файлов. Они остаются на своём месте: если файл переместить или удалить, он перестанет показываться.','Choose Add photos or videos on this page, or drop files on the widget; until then the widget shows a cover picture of its own, and an add button appears in its middle under the pointer. A widget holds up to 60 files. The files stay where they are and only their location is remembered: once the original is moved or deleted it can no longer be shown.')}</p>
      <p>${t('Картинка заполняет весь виджет, лишнее обрезается. Видео идёт без звука по кругу. Если файлов несколько, они сменяют друг друга. У анимированных картинок виден только первый кадр.','The picture fills the whole widget and the overflow is cut off. Videos play without sound, over and over. With several files they take turns: a photo stays for the set number of seconds, a video plays through once. Animated images show their first frame only.')}</p>
      <p>${t('Стиль 1 — полоска, стиль 2 — квадрат, размер меняется за края. Чтобы сделать несколько наборов, нажмите на виджет правой кнопкой и выберите «Новые моменты».','Style 1 is a strip and style 2 a square; either can be resized by its edges. Nothing is decoded while the widget is closed or fully covered. For several sets at once, right-click the widget and choose New Moments.')}</p>
    </div>`;
  return settingsFrame({title:t('Моменты','Moments'),description,tab,body,status:momentsStatus(state),error:state.momentsStatus==='error',scope:'moments'});
}
export function syncMomentsControls(root,state){
  const disabled=state.momentsStatus==='saving',p=state.moments;
  root.querySelectorAll('[data-action="moments-toggle"]').forEach(control=>{
    control.classList.toggle('checked',p.enabled);control.setAttribute('aria-checked',String(p.enabled));control.disabled=disabled;
  });
  root.querySelectorAll('[data-action="moments-shuffle"]').forEach(control=>{
    control.classList.toggle('checked',p.shuffle);control.setAttribute('aria-checked',String(p.shuffle));control.disabled=disabled;
  });
  const summary=root.querySelector('[data-moments-summary]');if(summary)summary.textContent=momentsSummary(p);
  const add=root.querySelector('[data-action="moments-add"]');if(add)add.disabled=disabled||p.items.length>=momentsLimit;
  const clear=root.querySelector('[data-action="moments-clear"]');if(clear)clear.disabled=disabled||!p.items.length;
  const rows=root.querySelector('[data-moments-list]');
  if(rows){
    // The rows are rebuilt only when the files changed, so a pointer over a button stays over it.
    const key=listKey(p);
    if(rows.dataset.key!==key){rows.innerHTML=list(p,disabled);rows.dataset.key=key;}
    else rows.querySelectorAll('button').forEach(control=>{control.disabled=disabled;});
  }
  syncSettingsRange(root,'moments-interval',p.interval,3,600,t(' с',' s'),disabled);
  syncSettingsSelect(root,'moments-style',p.style||'1',momentsStyles(),disabled);
  const defaultWidth=momentsDefaultWidth(p.style||'1');
  syncWidgetSize(root,'moments-size',p.width??defaultWidth,defaultWidth,disabled);
  syncSettingsSelect(root,'moments-material',p.material,materials(),disabled);
  const reset=root.querySelector('[data-action="moments-reset"]');if(reset)reset.disabled=disabled;
  const status=root.querySelector('[data-settings-scope="moments"] .status');
  if(status){status.textContent=momentsStatus(state);status.hidden=!status.textContent;
    status.setAttribute('role',state.momentsStatus==='error'?'alert':'status');status.classList.toggle('error',state.momentsStatus==='error');}
}
