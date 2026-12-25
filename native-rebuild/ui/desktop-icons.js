import {toggle} from './dom.js';
import {settingsFrame,settingsReset} from './settings-frame.js';
import {t} from './localization.js';

const description=()=>t('双击桌面空白处隐藏或显示图标，并可在系统空闲后自动隐藏、输入时自动恢复。','Двойной щелчок по пустому месту рабочего стола прячет и показывает значки. Ещё их можно прятать автоматически.');
export function desktopIconsStatus(state) {
  if(state.iconsStatus==='saving')return '';
  if(state.iconsStatus==='loading')return t('正在读取设置...','Загружаем настройки...');
  if(state.iconsStatus==='unavailable')return t('桌面宿主未连接，设置未保存','Нет связи с программой. Настройки не сохранены.');
  if(state.iconsError)return {
    runtime:t('桌面图标服务启动失败，请重新启用','Не удалось запустить скрытие значков. Включите функцию снова.'),
    'input-busy':t('输入监听已被其他模块占用，请重试','Отслеживание мыши и клавиатуры занято другой функцией. Попробуйте ещё раз.'),
    visibility:t('桌面暂未响应，正在等待恢复','Рабочий стол не отвечает. Ждём.'),
    save:t('设置保存失败，已保留此前设置','Не удалось сохранить. Оставили прежние настройки.'),
    rollback:t('桌面图标尚未恢复，请再次关闭此功能重试','Значки ещё не вернулись. Попробуйте выключить функцию ещё раз.'),
  }[state.iconsError];
  if(state.iconsLoadStatus==='failed')return t('配置读取失败，当前使用默认设置；尚未保存','Не удалось загрузить настройки. Используются стандартные, они ещё не сохранены.');
  if(state.iconsLoadStatus==='recovered')return t('已从备份恢复设置，尚未保存到主配置','Настройки восстановлены из копии, но ещё не сохранены.');
  if(state.icons.enabled && state.icons.running && !state.icons.desktops)return t('正在等待桌面就绪...','Ждём рабочий стол...');
  if(state.icons.enabled && !state.icons.running)return t('桌面图标服务未运行，请重新启用','Скрытие значков не работает. Включите функцию снова.');
  return '';
}
export function desktopIconsNotice(state,{previousStatus,hasInlineStatus=false}={}) {
  if(hasInlineStatus)return null;
  if(['error','unavailable','recovered'].includes(state.iconsStatus))return desktopIconsStatus(state);
  if(state.iconsStatus==='saved'&&previousStatus==='saving')return t('桌面图标设置已应用并保存','Настройки значков сохранены');
  return null;
}
export function desktopIconsPage(state,tab='settings') {
  const p=state.icons,disabled=state.iconsStatus==='saving';
  const row=(label,control)=>`<div class="setting-row"><label>${label}</label>${control}</div>`;
  const body=tab==='settings'?
    row(t('自动隐藏空闲桌面图标','Прятать значки автоматически'),toggle(p.enableAutoHide,t('自动隐藏空闲桌面图标','Прятать значки автоматически'),'icons-autoHide',disabled))+
    `<div class="setting-row"><label for="icons-delay">${t('自动隐藏延迟秒数','Через сколько секунд прятать')}</label><input class="setting-number" id="icons-delay" type="number" min="3" max="60" step="1" value="${p.autoHideDelay}" ${disabled?'disabled':''}></div>`+
    row(t('任意输入时恢复图标','Показывать при движении мыши или нажатии клавиш'),toggle(p.showIconsOnAnyInput,t('任意输入时恢复图标','Показывать при движении мыши или нажатии клавиш'),'icons-restoreOnInput',disabled))+
    `<p>${t('双击桌面空白处可显示图标。','Чтобы вернуть значки, дважды щёлкните по пустому месту рабочего стола.')}</p>${settingsReset('icons-reset',disabled)}`:
    `<p>${t('双击桌面空白处隐藏或显示图标。手动隐藏的图标不会因鼠标移动或键盘输入自动恢复。','Двойной щелчок по пустому месту прячет значки, ещё один возвращает. Спрятанные так значки не появятся от движения мыши или клавиатуры.')}</p><p>${t('图标由空闲自动隐藏时，启用“任意输入时恢复图标”可在再次输入时恢复。关闭功能会恢复被此功能隐藏的图标。','Если значки спрятались автоматически, их тоже вернёт двойной щелчок. Чтобы они возвращались от любого движения мыши, включите соответствующую настройку. При выключении функции значки вернутся.')}</p>`;
  return settingsFrame({title:t('图标隐藏','Скрытие значков'),description:description(),tab,body,scope:'icons',
    status:desktopIconsStatus(state),error:state.iconsStatus==='error',backLabel:t('返回桌面美化','Назад к оформлению')});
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
