import {escapeHTML as h} from './dom.js';
import {settingsFrame,settingsSelect,syncSettingsControlBusy,syncSettingsSelect,settingsReset,settingsColor,syncSettingsColor} from './settings-frame.js';
import {settingsRange,syncSettingsRange} from './settings-range.js';
import {t} from './localization.js';

// Each style keeps its own bar settings; the sliders edit the style in use.
const styles=()=>[['pulse',t('样式一','Стиль 1')],['blocks',t('样式二','Стиль 2')],['waves',t('样式三','Стиль 3')]];
const px=t(' px',' пикс.');
const ranges=s=>[
  ['spectrum-size',t('组件大小','Размер виджета'),s.scale,50,300,'%','size'],
  ['spectrum-bar-width',t('线条宽度','Ширина полос'),s[s.style].barWidth,2,24,px,`${s.style}.barWidth`],
  ['spectrum-bar-gap',t('线条间隔','Расстояние между полосами'),s[s.style].barGap,0,12,px,`${s.style}.barGap`],
];

export function spectrumStatus(state) {
  if(state.spectrumStatus==='saving')return '';
  if(state.spectrumStatus==='loading')return t('正在读取设置...','Загружаем настройки...');
  if(state.spectrumStatus==='unavailable')return t('桌面宿主未连接，频谱设置未保存','Нет связи с программой. Настройки не сохранены.');
  if(state.spectrumStatus==='error')return {
    runtime:t('音频频谱启动失败，请检查声音输出设备','Не удалось запустить спектр. Проверьте устройство вывода звука.'),
    layer:t('无法把音频频谱放到桌面层，可能有更高权限的覆盖窗口；请关闭后重试','Не удалось поместить виджет на рабочий стол. Возможно, мешает программа с правами администратора. Закройте её и попробуйте снова.'),
    save:t('频谱设置保存失败，已恢复此前设置，请重试','Не удалось сохранить. Вернули прежние настройки. Попробуйте ещё раз.'),
    rollback:t('音频频谱恢复失败，请重新启用组件','Не удалось восстановить. Включите ещё раз.'),
  }[state.spectrumError] || t('频谱配置读取失败，当前使用默认设置；尚未保存','Не удалось загрузить настройки. Используются стандартные, они ещё не сохранены.');
  if(state.spectrumLoadStatus==='recovered')return t('已从备份恢复频谱配置，尚未保存到主配置','Настройки восстановлены из копии, но ещё не сохранены.');
  return '';
}
export function spectrumNotice(state,{previousStatus,hasInlineStatus=false}={}) {
  if(hasInlineStatus)return null;
  if(['error','unavailable','recovered'].includes(state.spectrumStatus))return spectrumStatus(state);
  if(state.spectrumStatus==='saved'&&previousStatus==='saving')return t('频谱设置已应用并保存','Настройки сохранены');
  return null;
}
export function spectrumPage(state,tab='settings') {
  const description=t('跟随电脑正在播放的声音，在桌面显示彩色音频频谱。','Цветной спектр звука, который играет на компьютере.');
  const disabled=state.spectrumStatus==='saving',s=state.spectrum;
  const body=tab==='settings'?
    `<div class="setting-row"><label for="spectrum-style">${t('音频样式','Стиль спектра')}</label>${settingsSelect('spectrum-style',t('音频样式','Стиль спектра'),s.style,styles(),disabled)}</div>`+
    ranges(s).map(([id,label,value,min,max,unit,key])=>`<div class="setting-row">${settingsRange(id,label,value,min,max,unit,disabled,'spectrum',key)}</div>`).join('')+
    // Only 样式二 is drawn in one colour.
    `<div data-spectrum-color${s.style==='blocks'?'':' hidden'}>${settingsColor('spectrum-color',t('组件颜色','Цвет виджета'),s.color,disabled)}</div>`+
    settingsReset('spectrum-reset',disabled,{currentStyle:true}):
    `<div class="settings-details"><h3>${t('功能说明','О виджете')}</h3><p>${h(description)}</p><p>${t('频谱读取系统正在输出的声音，任何播放器都能驱动；没有声音时样式一只剩一条线，样式二留一排短条，样式三留一排小圆点。解锁后可从频谱内部的空白处拖动，拖动边缘或用「组件大小」调整大小。锁定后，右键频谱横线即可打开菜单。每种样式的线条宽度和间隔分别保存。','Спектр слушает общий звук системы, поэтому подходит любой плеер. Виджет можно двигать и растягивать за края. Если он закреплён, нажмите на полосы правой кнопкой, чтобы открыть меню.')}</p></div>`;
  return settingsFrame({title:t('音频频谱','Спектр звука'),description,tab,body,status:spectrumStatus(state),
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
