import {toggle} from './dom.js';
import {settingsFrame,settingsGroup,settingsSelect,syncSettingsSelect,syncSettingsControlBusy,settingsReset} from './settings-frame.js';
import {taskbarDisplayedPreferences} from './state.js';
import {t} from './localization.js';

const errors=()=>({
  load:t('任务栏配置读取失败，尚未应用设置','Не удалось загрузить настройки панели задач. Они не применены.'),
  save:t('任务栏设置保存失败，尚未确认应用结果','Не удалось сохранить настройки панели задач. Неясно, применились ли они.'),
  busy:t('任务栏服务正在处理其他请求，请稍后重试','Панель задач занята. Попробуйте позже.'),
  unsupported:t('当前系统不支持此任务栏透明效果','Прозрачность панели задач здесь не поддерживается.'),
  'missing-payload':t('任务栏透明组件缺失，请检查安装文件','Не хватает файла для прозрачности. Проверьте файлы программы.'),
  'payload-integrity':t('任务栏透明组件校验失败，请修复安装文件','Файл для панели задач не прошёл проверку. Переустановите программу.'),
  conflict:t('其他任务栏工具正在占用任务栏，请关闭冲突工具后重试','Панелью задач управляет другая программа. Закройте её и попробуйте снова.'),
  discover:t('尚未找到 Windows 任务栏，正在等待桌面就绪','Панель задач не найдена. Ждём рабочий стол.'),
  'read-appearance':t('无法读取任务栏原始外观，尚未应用透明效果','Не удалось прочитать исходный вид панели задач. Прозрачность не применена.'),
  'apply-appearance':t('任务栏透明效果应用失败，请重试','Не удалось сделать панель задач прозрачной. Попробуйте ещё раз.'),
  'read-auto-hide':t('无法读取任务栏自动隐藏状态，请重试','Не удалось узнать, скрывается ли панель задач. Попробуйте ещё раз.'),
  'apply-auto-hide':t('任务栏自动隐藏设置应用失败，请重试','Не удалось включить автоскрытие. Попробуйте ещё раз.'),
  'read-visibility':t('无法读取任务栏原始显示状态，尚未完全隐藏','Не удалось прочитать исходное состояние панели задач. Полное скрытие не применено.'),
  'apply-visibility':t('任务栏完全隐藏失败，请重试','Не удалось полностью скрыть панель задач. Попробуйте ещё раз.'),
  'core-start':t('任务栏透明服务启动失败，请检查安装文件','Не удалось запустить прозрачность. Проверьте файлы программы.'),
  'framework-install':t('任务栏所需的 Windows 框架安装失败，请重新启用功能；若仍失败，请导出问题反馈报告','Не удалось установить нужные компоненты Windows. Включите функцию снова. Если не поможет, создайте отчёт.'),
  'core-exited':t('任务栏透明服务意外退出，效果尚未恢复','Служба прозрачности неожиданно закрылась. Исходный вид не восстановлен.'),
  'core-access-denied':t('任务栏透明服务接入系统任务栏时被拒绝访问（0x80070005），已停止自动重试，请导出问题反馈报告','Windows не дала доступ к панели задач (0x80070005). Больше не пробуем. Создайте отчёт.'),
  'core-restart-required':t('任务栏接入模块需要重新加载，已停止自动重试。请保存工作后重启 Windows，再启动当前版本的 Lume','Нужно перезагрузить модуль панели задач. Сохраните работу, перезагрузите Windows и снова откройте программу.'),
  'core-attach-timeout':t('任务栏接入系统 XAML 超时（0x80070102），已停止自动重试，请导出问题反馈报告','Панель задач Windows не ответила вовремя (0x80070102). Больше не пробуем. Создайте отчёт.'),
  'core-failure':t('任务栏透明服务运行失败，已停止自动重试；请重新启用功能后再试','Прозрачность не работает, больше не пробуем. Чтобы повторить, включите функцию снова.'),
  'core-effect-unconfirmed':t('任务栏服务正在运行，但尚未确认背景透明效果，请导出问题反馈报告','Служба работает, но прозрачность не подтверждена. Создайте отчёт.'),
  'core-stop':t('任务栏透明服务尚未停止，请再次关闭功能重试','Служба прозрачности ещё не остановилась. Попробуйте выключить ещё раз.'),
  cancelled:t('任务栏操作已取消，尚未确认应用结果','Действие отменено. Неясно, применились ли настройки.'),
  recovery:t('原任务栏设置尚未完全恢复，请再次关闭功能重试','Исходный вид панели задач восстановлен не полностью. Попробуйте выключить функцию ещё раз.'),
  watch:t('任务栏状态监听失败，请重新启用功能','Не удалось следить за панелью задач. Включите функцию снова.'),
  'system-effects-disabled':t('当前运行模式未允许修改系统任务栏','В этом режиме менять панель задач нельзя.'),
  runtime:t('任务栏服务启动失败，请重新启用功能','Не удалось запустить службу панели задач. Включите функцию снова.'),
});
export function taskbarStatus(state) {
  if(state.taskbarStatus==='loading')return t('正在读取任务栏设置...','Загружаем настройки панели задач...');
  if(state.taskbarStatus==='unavailable')return t('桌面宿主未连接，任务栏设置未应用','Нет связи с программой. Настройки панели задач не применены.');
  if(state.taskbarStatus==='saving')return '';
  const messages=errors();
  let message=messages[state.taskbarError] || '';
  const hiding=(state.taskbar.enabled && state.taskbar.autoHideTaskbar) || state.taskbar.autoHideDemand;
  const hideApplied=hiding && state.taskbar.hideApplied && state.taskbar.effectiveAutoHide;
  const hideMessage=state.taskbar.fullyHidden?t('任务栏完全隐藏已应用','Панель задач полностью скрыта'):
    state.taskbar.autoHideDemand && !state.taskbar.autoHideTaskbar?t('Dock 请求的任务栏自动隐藏已应用','Включено автоскрытие для Dock'):
      t('任务栏自动隐藏已应用','Автоскрытие включено');
  if(!message && state.taskbarLoadStatus==='failed')message=messages.load;
  // "Not fully restored" only applies when the feature is off. While it is on,
  // show the actual apply failure, including failures awaiting explicit retry.
  if(state.taskbar.pendingRecovery && !state.taskbar.enabled) {
    const recovery=messages.recovery;
    return message && message!==recovery ? `${message}${t('；','; ')}${recovery}` : recovery;
  }
  if(message)return hideApplied?`${message}${t('；','; ')}${hideMessage}`:message;
  if(state.taskbar.enabled && !state.taskbar.running)return t('任务栏服务未运行，尚未应用设置，请重新启用','Служба не работает, настройки не применены. Включите функцию снова.');
  if(!state.taskbar.enabled && state.taskbar.running && !state.taskbar.autoHideDemand)return t('任务栏服务尚未停止，请再次关闭功能重试','Служба ещё не остановилась. Попробуйте выключить ещё раз.');
  if(state.taskbar.enabled && state.taskbar.transparentTaskbar && state.taskbar.effectStatus!=='applied') {
    const transparent=state.taskbar.effectStatus==='failed'?t('任务栏背景透明效果应用失败，请导出问题反馈报告','Не удалось сделать панель задач прозрачной. Создайте отчёт.'):
      t('任务栏服务正在运行，正在等待背景透明效果确认','Служба работает, ждём прозрачность.');
    return hideApplied?`${transparent}${t('；','; ')}${hideMessage}`:transparent;
  }
  if(hiding && !hideApplied)return t('正在等待任务栏隐藏效果确认','Ждём, пока панель задач скроется.');
  if(hideApplied && !state.taskbar.enabled)return hideMessage;
  if(state.taskbarStatus==='applied')return state.taskbar.enabled?t('任务栏设置已应用','Настройки панели задач применены'):t('已关闭功能，原任务栏设置已恢复','Функция выключена. Исходный вид возвращён.');
  return '';
}
export function taskbarNotice(state,{previousStatus,hasInlineStatus=false}={}) {
  if(hasInlineStatus)return null;
  if(['error','unavailable'].includes(state.taskbarStatus))return taskbarStatus(state);
  if(state.taskbarStatus==='applied' && previousStatus==='saving')return taskbarStatus(state);
  return null;
}
export function taskbarPage(state,tab='settings') {
  const p=taskbarDisplayedPreferences(state),busy=['saving','loading'].includes(state.taskbarStatus);
  const row=(label,action,value)=>`<div class="setting-row"><label>${label}</label>${toggle(value,label,`taskbar-${action}`,busy)}</div>`;
  const body=tab==='settings'?
    settingsGroup(row(t('任务栏透明化','Прозрачность панели задач'),'transparent',p.transparentTaskbar))+
    settingsGroup(row(t('自动隐藏任务栏','Скрывать панель задач автоматически'),'autoHide',p.autoHideTaskbar)+
      `<div class="setting-row" data-taskbar-hide-behavior ${p.autoHideTaskbar?'':'hidden'}><label>${t('隐藏行为','Как скрывать')}</label>${settingsSelect('taskbar-hide-behavior',t('隐藏行为','Как скрывать'),p.hideBehavior,hideBehaviorOptions(),busy || !p.autoHideTaskbar)}</div>`)+
    `${settingsReset('taskbar-reset',busy)}`:
    `<p>${t('自动隐藏：鼠标移到任务栏所在的屏幕边缘时显示。完全隐藏：鼠标移到边缘也不显示任务栏。','Автоскрытие показывает панель, когда мышь у края экрана. При полном скрытии она не появится и у края.')}</p><p>${t('关闭此功能或退出 Lume 时，会恢复此功能修改前的任务栏设置；若恢复未完成，页面会显示实际错误。','При выключении функции или выходе из программы вид панели задач вернётся.')}</p><p>${t('恢复默认会开启任务栏透明化、关闭自动隐藏，隐藏行为恢复为自动隐藏，并保留当前功能启用状态。','Сброс включает прозрачность, выключает скрытие и не меняет, включена ли сама функция.')}</p>`;
  return settingsFrame({title:t('任务栏美化','Вид панели задач'),description:t('让 Windows 10 和 Windows 11 的任务栏保持透明。','Прозрачная панель задач в Windows 10 и 11.'),
    tab,body,scope:'taskbar',status:taskbarStatus(state),error:state.taskbarStatus==='error',backLabel:t('返回桌面美化','Назад к оформлению')});
}
const hideBehaviorOptions=()=>[['fully-hidden',t('完全隐藏','Полностью скрыть')],['auto-hide',t('自动隐藏','Автоскрытие')]];
export function syncTaskbarControls(root,state) {
  const busy=['saving','loading'].includes(state.taskbarStatus),p=taskbarDisplayedPreferences(state);
  for(const [action,value] of [['toggle',p.enabled],['transparent',p.transparentTaskbar],['autoHide',p.autoHideTaskbar]]) {
    root.querySelectorAll(`[data-action="taskbar-${action}"]`).forEach(button=>{
      button.classList.toggle('checked',value);button.setAttribute('aria-checked',String(value));
      button.setAttribute('aria-busy',String(state.taskbarStatus==='saving'));
      syncSettingsControlBusy(button,busy);
    });
  }
  const behaviorRow=root.querySelector('[data-taskbar-hide-behavior]');
  if(behaviorRow) {
    behaviorRow.hidden=!p.autoHideTaskbar;
    syncSettingsSelect(root,'taskbar-hide-behavior',p.hideBehavior,hideBehaviorOptions(),busy || !p.autoHideTaskbar,true);
  }
  const reset=root.querySelector('[data-action="taskbar-reset"]');if(reset)syncSettingsControlBusy(reset,busy);
  const status=root.querySelector('[data-settings-scope="taskbar"] .status');
  if(status) {
    status.textContent=taskbarStatus(state);status.hidden=!status.textContent;
    status.setAttribute('role',state.taskbarStatus==='error'?'alert':'status');
    status.classList.toggle('error',state.taskbarStatus==='error');
  }
}
