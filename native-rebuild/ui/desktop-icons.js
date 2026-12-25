import {toggle} from './dom.js';
import {settingsFrame,settingsReset} from './settings-frame.js';
import {t} from './localization.js';

const description=()=>t('Двойной щелчок по пустому месту рабочего стола прячет и показывает значки. Ещё их можно прятать автоматически.','Double-click an empty desktop area to hide or show icons. Optionally hide them when idle and restore them on input.');
export function desktopIconsStatus(state) {
  if(state.iconsStatus==='saving')return '';
  if(state.iconsStatus==='loading')return t('Загружаем настройки...','Loading settings...');
  if(state.iconsStatus==='unavailable')return t('Нет связи с программой. Настройки не сохранены.','Desktop host disconnected. Settings were not saved.');
  if(state.iconsError)return {
    runtime:t('Не удалось запустить скрытие значков. Включите функцию снова.','Could not start the desktop icons service. Enable it again.'),
    'input-busy':t('Отслеживание мыши и клавиатуры занято другой функцией. Попробуйте ещё раз.','Input monitoring is in use by another module. Please try again.'),
    visibility:t('Рабочий стол не отвечает. Ждём.','The desktop is not responding. Waiting for recovery.'),
    save:t('Не удалось сохранить. Оставили прежние настройки.','Could not save settings. Previous settings retained.'),
    rollback:t('Значки ещё не вернулись. Попробуйте выключить функцию ещё раз.','Desktop icons have not been restored. Try disabling this feature again.'),
  }[state.iconsError];
  if(state.iconsLoadStatus==='failed')return t('Не удалось загрузить настройки. Используются стандартные, они ещё не сохранены.','Could not load settings. Using defaults; not yet saved.');
  if(state.iconsLoadStatus==='recovered')return t('Настройки восстановлены из копии, но ещё не сохранены.','Settings restored from backup; not yet saved to the main configuration.');
  if(state.icons.enabled && state.icons.running && !state.icons.desktops)return t('Ждём рабочий стол...','Waiting for the desktop...');
  if(state.icons.enabled && !state.icons.running)return t('Скрытие значков не работает. Включите функцию снова.','The desktop icons service is not running. Enable it again.');
  return '';
}
export function desktopIconsNotice(state,{previousStatus,hasInlineStatus=false}={}) {
  if(hasInlineStatus)return null;
  if(['error','unavailable','recovered'].includes(state.iconsStatus))return desktopIconsStatus(state);
  if(state.iconsStatus==='saved'&&previousStatus==='saving')return t('Настройки значков сохранены','Desktop icon settings applied and saved');
  return null;
}
export function desktopIconsPage(state,tab='settings') {
  const p=state.icons,disabled=state.iconsStatus==='saving';
  const row=(label,control)=>`<div class="setting-row"><label>${label}</label>${control}</div>`;
  const body=tab==='settings'?
    row(t('Прятать значки автоматически','Auto-hide idle desktop icons'),toggle(p.enableAutoHide,t('Прятать значки автоматически','Auto-hide idle desktop icons'),'icons-autoHide',disabled))+
    `<div class="setting-row"><label for="icons-delay">${t('Через сколько секунд прятать','Auto-hide delay (seconds)')}</label><input class="setting-number" id="icons-delay" type="number" min="3" max="60" step="1" value="${p.autoHideDelay}" ${disabled?'disabled':''}></div>`+
    row(t('Показывать при движении мыши или нажатии клавиш','Restore icons on any input'),toggle(p.showIconsOnAnyInput,t('Показывать при движении мыши или нажатии клавиш','Restore icons on any input'),'icons-restoreOnInput',disabled))+
    `<p>${t('Чтобы вернуть значки, дважды щёлкните по пустому месту рабочего стола.','To bring the icons back, double-click an empty spot on the desktop.')}</p>${settingsReset('icons-reset',disabled)}`:
    `<p>${t('Двойной щелчок по пустому месту прячет значки, ещё один возвращает. Спрятанные так значки не появятся от движения мыши или клавиатуры.','Double-click an empty desktop area to hide or show icons. Manually hidden icons stay hidden during mouse or keyboard input.')}</p><p>${t('Если значки спрятались автоматически, их тоже вернёт двойной щелчок. Чтобы они возвращались от любого движения мыши, включите соответствующую настройку. При выключении функции значки вернутся.','Enable Restore icons on any input to restore icons hidden while idle. Disabling the feature restores the icons it hid.')}</p>`;
  return settingsFrame({title:t('Скрытие значков','Icon hiding'),description:description(),tab,body,scope:'icons',
    status:desktopIconsStatus(state),error:state.iconsStatus==='error',backLabel:t('Назад к оформлению','Back to desktop styles')});
}
export function syncDesktopIconsControls(root,state) {
  const disabled=state.iconsStatus==='saving',p=state.icons;
  for(const [action,value] of [['toggle',p.enabled],['autoHide',p.enableAutoHide],['restoreOnInput',p.showIconsOnAnyInput]]) {
    root.querySelectorAll(`[data-action="icons-${action}"]`).forEach(button=>{
      button.classList.toggle('checked',value);button.setAttribute('aria-checked',String(value));button.disabled=disabled;
    });
  }
  const input=root.querySelector('#icons-delay');
  if(input) {
    if(input.ownerDocument.activeElement!==input || state.iconsStatus==='saved' || state.iconsStatus==='error')input.value=String(p.autoHideDelay);
    input.disabled=disabled;
  }
  const reset=root.querySelector('[data-action="icons-reset"]');if(reset)reset.disabled=disabled;
  const status=root.querySelector('[data-settings-scope="icons"] .status');
  if(status) {
    status.textContent=desktopIconsStatus(state);status.hidden=!status.textContent;
    status.setAttribute('role',state.iconsStatus==='error'?'alert':'status');
    status.classList.toggle('error',state.iconsStatus==='error');
  }
}
