import {escapeHTML as h} from './dom.js';
import {settingsFrame,settingsSelect,syncSettingsControlBusy,syncSettingsSelect,settingsReset,settingsColor,syncSettingsColor} from './settings-frame.js';
import {settingsRange,syncSettingsRange} from './settings-range.js';
import {t} from './localization.js';

// Each style keeps its own bar settings; the sliders edit the style in use.
const styles=()=>[['pulse',t('Стиль 1','Style 1')],['blocks',t('Стиль 2','Style 2')],['waves',t('Стиль 3','Style 3')]];
const px=t(' пикс.',' px');
const ranges=s=>[
  ['spectrum-size',t('Размер виджета','Widget size'),s.scale,50,300,'%','size'],
  ['spectrum-bar-width',t('Ширина полос','Bar width'),s[s.style].barWidth,2,24,px,`${s.style}.barWidth`],
  ['spectrum-bar-gap',t('Расстояние между полосами','Bar spacing'),s[s.style].barGap,0,12,px,`${s.style}.barGap`],
];

export function spectrumStatus(state) {
  if(state.spectrumStatus==='saving')return '';
  if(state.spectrumStatus==='loading')return t('Загружаем настройки...','Loading settings...');
  if(state.spectrumStatus==='unavailable')return t('Нет связи с программой. Настройки не сохранены.','Desktop host disconnected. Spectrum settings were not saved.');
  if(state.spectrumStatus==='error')return {
    runtime:t('Не удалось запустить спектр. Проверьте устройство вывода звука.','Could not start the audio spectrum. Check your sound output device.'),
    layer:t('Не удалось поместить виджет на рабочий стол. Возможно, мешает программа с правами администратора. Закройте её и попробуйте снова.','Could not place the audio spectrum on the desktop layer. A higher-privilege overlay may block it; close it and try again.'),
    save:t('Не удалось сохранить. Вернули прежние настройки. Попробуйте ещё раз.','Could not save spectrum settings. Previous settings restored. Please try again.'),
    rollback:t('Не удалось восстановить. Включите ещё раз.','Could not restore the audio spectrum. Enable it again.'),
  }[state.spectrumError] || t('Не удалось загрузить настройки. Используются стандартные, они ещё не сохранены.','Could not load spectrum settings. Using defaults; not yet saved.');
  if(state.spectrumLoadStatus==='recovered')return t('Настройки восстановлены из копии, но ещё не сохранены.','Spectrum settings restored from backup; not yet saved to the main configuration.');
  return '';
}
export function spectrumNotice(state,{previousStatus,hasInlineStatus=false}={}) {
  if(hasInlineStatus)return null;
  if(['error','unavailable','recovered'].includes(state.spectrumStatus))return spectrumStatus(state);
  if(state.spectrumStatus==='saved'&&previousStatus==='saving')return t('Настройки сохранены','Spectrum settings applied and saved');
  return null;
}
export function spectrumPage(state,tab='settings') {
  const description=t('Цветной спектр звука, который играет на компьютере.','Show a colourful audio spectrum of whatever your computer is playing.');
  const disabled=state.spectrumStatus==='saving',s=state.spectrum;
  const body=tab==='settings'?
    `<div class="setting-row"><label for="spectrum-style">${t('Стиль спектра','Spectrum style')}</label>${settingsSelect('spectrum-style',t('Стиль спектра','Spectrum style'),s.style,styles(),disabled)}</div>`+
    ranges(s).map(([id,label,value,min,max,unit,key])=>`<div class="setting-row">${settingsRange(id,label,value,min,max,unit,disabled,'spectrum',key)}</div>`).join('')+
    // Only style 2 is drawn in one colour.
    `<div data-spectrum-color${s.style==='blocks'?'':' hidden'}>${settingsColor('spectrum-color',t('Цвет виджета','Component color'),s.color,disabled)}</div>`+
    settingsReset('spectrum-reset',disabled,{currentStyle:true}):
    `<div class="settings-details"><h3>${t('О виджете','About this widget')}</h3><p>${h(description)}</p><p>${t('Спектр слушает общий звук системы, поэтому подходит любой плеер. Виджет можно двигать и растягивать за края. Если он закреплён, нажмите на полосы правой кнопкой, чтобы открыть меню.','The spectrum listens to the system sound output, so any player drives it. When unlocked, drag from anywhere inside the spectrum, including blank space. Drag an edge or use Widget size to resize. When locked, right-click the line of bars to open the menu. Each style keeps its own bar width and spacing.')}</p></div>`;
  return settingsFrame({title:t('Спектр звука','Audio spectrum'),description,tab,body,status:spectrumStatus(state),
    error:state.spectrumStatus==='error',scope:'spectrum'});
}
export function syncSpectrumControls(root,state) {
  const disabled=state.spectrumStatus==='saving';
  root.querySelectorAll('[data-action="spectrum-toggle"]').forEach(button=>{
    button.classList.toggle('checked',state.spectrum.enabled);
    button.setAttribute('aria-checked',String(state.spectrum.enabled));button.disabled=disabled;
  });
  syncSettingsSelect(root,'spectrum-style',state.spectrum.style,styles(),disabled);
  const color=root.querySelector('[data-spectrum-color]');if(color)color.hidden=state.spectrum.style!=='blocks';
  syncSettingsColor(root,'spectrum-color',state.spectrum.color,disabled);
  for(const [id,,value,min,max,unit,key] of ranges(state.spectrum)) {
    // The width and spacing sliders follow the style in use.
    const slider=root.querySelector(`#${id}`);if(slider)slider.dataset.numericKey=key;
    syncSettingsRange(root,id,value,min,max,unit,disabled);
  }
  const reset=root.querySelector('[data-action="spectrum-reset"]');if(reset)syncSettingsControlBusy(reset,disabled);
  const status=root.querySelector('[data-settings-scope="spectrum"] .status');
  if(status) {
    status.textContent=spectrumStatus(state);status.hidden=!status.textContent;
    status.setAttribute('role',state.spectrumStatus==='error'?'alert':'status');
    status.classList.toggle('error',state.spectrumStatus==='error');
  }
}
