import {toggle} from './dom.js';
import {settingsFrame,settingsSelect,syncSettingsSelect,syncSettingsControlBusy,settingsReset} from './settings-frame.js';
import {t} from './localization.js';

const engines=()=>[['modern',t('现代样式','Современный')],['classic',t('经典样式','Классический')]];
const errors=()=>({
  save:t('动画设置保存失败，已保留此前设置','Не удалось сохранить настройки анимации. Оставили прежние.'),
  rollback:t('动画设置恢复失败，请关闭功能后重新启用','Не удалось восстановить анимацию. Выключите и включите функцию.'),
  'invalid-settings':t('动画设置无效，尚未应用','Неверные настройки анимации, они не применены.'),
  'missing-host':t('动画组件不完整，请检查 32 位和 64 位动画宿主及钩子文件','Не хватает файлов анимации. Переустановите программу.'),
  'already-running':t('动画服务已被其他实例占用，请关闭冲突实例后重试','Анимацию использует другая копия программы. Закройте её и попробуйте снова.'),
  ipc:t('动画服务通信失败，请重新启用功能','Нет связи со службой анимации. Включите функцию снова.'),
  'host-start':t('动画宿主启动失败，请检查安装文件','Не удалось запустить анимацию. Проверьте файлы программы.'),
  'hook-install':t('窗口动画钩子安装失败，动画未能启动','Не удалось подключиться к окнам. Анимация не запущена.'),
  'stop-timeout':t('动画服务停止超时，请再次关闭功能重试','Анимация не остановилась вовремя. Попробуйте выключить ещё раз.'),
  'host-exited':t('动画宿主意外退出，动画已停止','Служба анимации неожиданно закрылась. Анимация остановлена.'),
  'unsupported-architecture':t('当前处理器架构不支持此动画服务','Анимация не работает на этом процессоре.'),
  runtime:t('动画服务启动失败，请重新启用功能','Не удалось запустить анимацию. Включите функцию снова.'),
});
export function minimizeStatus(state) {
  if(state.minimizeStatus==='loading')return t('正在读取动画设置...','Загружаем настройки анимации...');
  if(state.minimizeStatus==='unavailable')return t('桌面宿主未连接，动画设置未保存','Нет связи с программой. Настройки не сохранены.');
  if(state.minimizeStatus==='saving')return '';
  if(state.minimizeError) {
    const message=errors()[state.minimizeError] || t('动画服务出现错误，尚未确认应用结果','Ошибка службы анимации. Неясно, применились ли настройки.');
    return state.minimize.systemError ? `${message}${t(`（系统错误：${state.minimize.systemError}）`,` (ошибка системы: ${state.minimize.systemError})`)}` : message;
  }
  if(state.minimizeLoadStatus==='failed')return t('动画配置读取失败，当前使用默认设置；尚未保存','Не удалось загрузить настройки. Используются стандартные, они ещё не сохранены.');
  if(state.minimizeLoadStatus==='recovered')return t('已从备份恢复动画设置，尚未保存到主配置','Настройки восстановлены из копии, но ещё не сохранены.');
  if(state.minimize.enabled && !state.minimize.running)return t('动画服务未运行，请重新启用功能','Анимация не работает. Включите функцию снова.');
  if(!state.minimize.enabled && state.minimize.running)return t('动画服务尚未停止，请再次关闭功能重试','Анимация ещё не остановилась. Попробуйте выключить ещё раз.');
  if(state.minimizeStatus==='saved')return state.minimize.enabled?t('动画设置已应用并保存','Настройки сохранены'):t('动画设置已保存，功能已关闭','Настройки анимации сохранены. Функция выключена.');
  return '';
}
export function minimizeNotice(state,{previousStatus,hasInlineStatus=false}={}) {
  if(hasInlineStatus)return null;
  if(['error','unavailable','recovered'].includes(state.minimizeStatus))return minimizeStatus(state);
  if(state.minimizeStatus==='saved' && previousStatus==='saving')return minimizeStatus(state);
  return null;
}
export function minimizePage(state,tab='settings') {
  const p=state.minimize,busy=['saving','loading'].includes(state.minimizeStatus);
  const row=(label,control)=>`<div class="setting-row"><label>${label}</label>${control}</div>`;
  const toggleRow=(label,_help,key)=>row(label,toggle(p[key],label,`minimize-${key}`,busy));
  const numberRow=(label,_help,key,min,max)=>`<div class="setting-row"><label for="minimize-${key}">${label}</label><input class="setting-number" id="minimize-${key}" type="number" min="${min}" max="${max}" step="1" value="${p[key]}" ${busy?'disabled':''}></div>`;
  const body=tab==='settings'?
    numberRow(t('动画时长（毫秒）','Длительность анимации (мс)'),t('神奇效果动画的持续时间，范围为 50 至 2000 毫秒','От 50 до 2000 мс'),'durationMs',50,2000)+
    toggleRow(t('还原窗口时播放动画','Анимация при восстановлении окна'),t('从任务栏还原窗口时，反向播放神奇效果动画','Обратная анимация, когда окно открывают с панели задач'),'restore')+
    toggleRow(t('展开动画','Анимация открытия'),t('软件窗口打开时从 Dock 图标（或任务栏）展开；个别软件的启动画面、对话框也可能播放','Новые окна вылетают из значка в Dock или на панели задач. Иногда это касается заставок и диалогов'),'launch')+
    toggleRow(t('多显示器支持（实验性）','Несколько экранов (пробная функция)'),t('在窗口所在显示器上播放动画，并以该显示器的任务栏边缘为目标','Анимация на том экране, где окно'),'multiMonitor')+
    toggleRow(t('显示自动隐藏的任务栏','Показывать скрытую панель задач'),t('最小化时短暂显示自动隐藏的任务栏，动画结束后再允许任务栏收回','Ненадолго показывает панель задач при сворачивании окна'),'unhideTaskbar')+
    numberRow(t('任务栏显示时长（毫秒）','Сколько показывать панель задач (мс)'),t('自动隐藏模式下延迟最小化前的任务栏显示时间，范围为 0 至 5000 毫秒','Перед сворачиванием, от 0 до 5000 мс'),'unhideDurationMs',0,5000)+
    row(t('动画样式','Стиль анимации'),settingsSelect('minimize-engine',t('动画样式','Стиль анимации'),p.engine,engines(),busy))+
    settingsReset('minimize-reset',busy,{currentStyle:true}):
    `<p>${t('为顶层窗口提供 macOS 神奇效果的最小化、还原与打开动画；子窗口、尺寸过小的窗口和隐藏窗口会被跳过。','Анимация «Джинн» из macOS при сворачивании, восстановлении и открытии окон. Очень маленькие и скрытые окна пропускаются.')}</p><p>${t('展开动画默认开启，可能短暂闪烁，也可能无法捕获无边框应用；多显示器支持为实验性选项，默认关闭。','Анимация открытия включена по умолчанию. У программ без рамки возможно мерцание. Поддержка нескольких экранов пробная и выключена.')}</p><p>${t('动画期间临时关闭目标窗口的系统过渡效果，结束后恢复。使用亚克力或半透明效果的窗口，在动画快照中可能显示为不透明。','На время анимации обычные переходы Windows для окна отключаются. Полупрозрачные окна в анимации могут выглядеть непрозрачными.')}</p><p>${t('恢复默认会恢复原版动画参数，并保留当前功能启用状态。关闭功能或退出 Lume 会停止动画服务。','Сброс вернёт настройки анимации, но не выключит её. Анимация остановится при выключении функции или выходе из программы.')}</p>`;
  return settingsFrame({title:t('macOS 最小化动画','Анимация окон как в macOS'),description:t('为窗口提供流畅的 macOS 神奇效果最小化、还原与打开动画。','Плавное сворачивание, восстановление и открытие окон.'),
    tab,body,scope:'minimize',status:minimizeStatus(state),error:state.minimizeStatus==='error',backLabel:t('返回桌面美化','Назад к оформлению')});
}
export function syncMinimizeControls(root,state) {
  const busy=['saving','loading'].includes(state.minimizeStatus),p=state.minimize;
  for(const key of ['enabled','restore','launch','multiMonitor','unhideTaskbar']) {
    root.querySelectorAll(`[data-action="minimize-${key==='enabled'?'toggle':key}"]`).forEach(button=>{
      button.classList.toggle('checked',p[key]);button.setAttribute('aria-checked',String(p[key]));
      syncSettingsControlBusy(button,busy);
    });
  }
  for(const key of ['durationMs','unhideDurationMs']) {
    const input=root.querySelector(`#minimize-${key}`);if(!input)continue;
    if(input.ownerDocument.activeElement!==input || ['saved','error','unavailable'].includes(state.minimizeStatus))input.value=String(p[key]);
    syncSettingsControlBusy(input,busy);
  }
  syncSettingsSelect(root,'minimize-engine',p.engine,engines(),busy,true);
  const reset=root.querySelector('[data-action="minimize-reset"]');if(reset)syncSettingsControlBusy(reset,busy);
  const status=root.querySelector('[data-settings-scope="minimize"] .status');
  if(status) {
    status.textContent=minimizeStatus(state);status.hidden=!status.textContent;
    status.setAttribute('role',state.minimizeStatus==='error'?'alert':'status');
    status.classList.toggle('error',state.minimizeStatus==='error');
  }
}
