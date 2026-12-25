import {settingsFrame,settingsSelect,settingsGroup,syncSettingsSelect,settingsReset,syncSettingsControlBusy} from './settings-frame.js';
import {glassSettingsSection} from './glass-settings.js';
import {escapeHTML,toggle} from './dom.js';
import {t} from './localization.js';
import {organizerDisplayedEnabled} from './state.js';
import {settingsRange,syncSettingsRange} from './settings-range.js';
const materials=()=>[['liquid-glass',t('液态玻璃','Жидкое стекло')],['frosted-glass',t('磨砂玻璃','Матовое стекло')],['acrylic',t('亚克力材质','Акрил')],['none',t('无材质','Без эффекта')]];
export function organizerStatus(state){
  if(state.organizerStatus==='saving')return typeof state.organizerPending==='boolean'
    ? state.organizerPending?t('正在开启...','Запускаем...'):t('正在关闭...','Останавливаем...')
    : '';
  if(state.organizerStatus==='loading')return t('正在读取设置...','Загружаем настройки...');
  if(state.organizerStatus==='unavailable')return t('桌面宿主未连接，图标收纳设置未保存','Нет связи с программой. Настройки не сохранены.');
  if(state.organizerStatus==='error')return {
    runtime:t('图标收纳启动失败，请检查安装文件','Не удалось запустить. Проверьте файлы программы.'),save:t('图标收纳设置保存失败，已恢复此前设置，请重试','Не удалось сохранить. Вернули прежние настройки. Попробуйте ещё раз.'),
    rollback:t('图标收纳恢复失败，请重新启用组件','Не удалось восстановить. Включите ещё раз.'),editor:t('收纳标题编辑器启动失败，请重试','Не удалось изменить название. Попробуйте ещё раз.'),
    open:t('无法打开收纳项目，请检查默认应用和访问权限','Не удалось открыть. Проверьте программу по умолчанию и права доступа.'),invalid:t('收纳项目无效，请选择有效的本地文件或文件夹','Выберите файл или папку на этом компьютере.'),
    recycle:t('部分图标未移入回收站，已保留在收纳中','Некоторые значки не удалось удалить в корзину, они остались в группе.'),
    target:t('收纳项目不存在或无法访问，请检查原文件','Файл не найден или недоступен.'),limit:t('收纳框数量已达上限，请合并或关闭空收纳框后重试','Слишком много групп. Объедините их или закройте пустые.'),
  }[state.organizerError]||t('图标收纳配置读取失败，当前使用默认设置；尚未保存','Не удалось загрузить настройки. Используются стандартные, они ещё не сохранены.');
  if(state.organizerLoadStatus==='recovered')return t('已从备份恢复图标收纳配置，尚未保存到主配置','Настройки восстановлены из копии, но ещё не сохранены.');
  if(state.organizerMaterialStatus==='transparent-fallback')return t('当前使用兼容材质','Используется совместимый эффект.');
  return '';
}
export function organizerNotice(state,{previousStatus,hasInlineStatus=false}={}){
  if(hasInlineStatus)return null;
  if(['error','unavailable','recovered'].includes(state.organizerStatus))return organizerStatus(state);
  if(state.organizerStatus==='saved'&&previousStatus==='saving')return !state.organizer.enabled&&!state.organizer.running
    ?t('图标收纳已关闭','Группы значков выключены')
    :t('图标收纳设置已应用并保存','Настройки сохранены');
  return null;
}
export function organizerPage(state,tab='settings'){
  const description=t('在桌面集中收纳快捷方式、文件与文件夹。','Собирает ярлыки, файлы и папки рабочего стола в группы.');
  const disabled=state.organizerStatus==='saving',p=state.organizer;
  const body=tab==='settings'?
    settingsGroup(`<div class="setting-row organizer-title-row">
      <button type="button" id="organizer-title" class="organizer-collection-name" data-organizer-title
        title="${escapeHTML(t('双击或按 F2 编辑名称','Двойной щелчок или F2 — изменить название'))}"
        ${!canEditTitle(state)?'disabled':''}>${escapeHTML(p.title)}</button>
      <input type="text" class="organizer-title-input" data-organizer-title-input
        aria-label="${escapeHTML(t('收纳名称','Название группы'))}" maxlength="160" hidden>
    </div>`,t('名称','Название'))+
    settingsGroup(`<div class="setting-row"><label for="organizer-material">${t('材质设置','Эффект фона')}</label>${settingsSelect('organizer-material',t('材质设置','Эффект фона'),p.material,materials(),disabled)}</div>`,t('材质','Эффект фона'))+
    glassSettingsSection('organizer')+
    settingsGroup(
    `<div class="setting-row">${settingsRange('organizer-icon-scale',t('图标大小','Размер значков'),p.iconScale??70,50,120,'%',disabled,'organizer','iconScale')}</div>`+
    `<div class="setting-row">${settingsRange('organizer-icon-spacing',t('图标间距','Расстояние между значками'),p.iconSpacing??8,0,24,' px',disabled,'organizer','iconSpacing')}</div>`+
    `<div class="setting-row"><label>${t('图标名称','Подписи значков')}</label>${toggle(p.showNames??true,t('图标名称','Подписи значков'),'organizer-show-names',disabled)}</div>`,t('图标','Значки'))+
    settingsGroup(
    `<div class="setting-row"><label>${t('自动收纳新图标','Собирать новые значки')}</label>${toggle(p.collectNew??true,t('自动收纳新图标','Собирать новые значки'),'organizer-collect-new',disabled)}</div>`,t('自动收纳','Автоматический сбор'))+
    settingsReset('organizer-reset',disabled,{currentStyle:true}):
    `<div class="settings-details"><h3>${t('功能说明','О виджете')}</h3>
      <p>${t('默认有「桌面」「文件」和「新增」三个标签，图标大小为 70%。个人桌面和公共桌面上的应用及其快捷方式会自动同步到「桌面」，其他项目会同步到「文件」。开启「自动收纳新图标」后，桌面上新出现的项目会自动收集到「新增」；关闭后不再自动收集到「新增」。','Сначала есть вкладки «Рабочий стол», «Файлы» и «Новое». Программы и ярлыки попадают в «Рабочий стол», остальное — в «Файлы». Если включить сбор новых значков, они будут попадать в «Новое».')}</p>
      <p>${t('可将文件或文件夹拖入收纳，拖动图标排序，双击打开。右键收纳空白处，选择「显示方式」可切换折叠或展开，也可选择列表或图标布局。两项选择分别保存。','Перетаскивайте файлы в группу, меняйте порядок, открывайте двойным щелчком. Нажмите правой кнопкой на пустое место, чтобы свернуть группу или переключить список и значки.')}</p>
      <p>${t('右键图标打开 Windows 文件菜单。选中图标后按 Delete 键可将它移出收纳，保留原文件。','Правая кнопка на значке открывает меню файла Windows. Delete убирает значок из группы, сам файл остаётся.')}</p>
      <p>${t('整理好之后桌面上新出现的文件、文件夹和快捷方式，会放进一个名为「新增」的收纳。把图标移到别的收纳或移除后，不会再次出现。','Новые файлы и ярлыки с рабочего стола попадают в отдельную группу для новых. Если переместить или убрать значок, он туда не вернётся.')}</p>
    </div>`;
  return settingsFrame({title:t('图标收纳','Группы значков'),description,tab,body,status:organizerStatus(state),error:state.organizerStatus==='error',scope:'organizer'});
}
const titleEdits=new WeakMap();
const canEditTitle=state=>!['loading','saving','unavailable'].includes(state.organizerStatus) && !!state.organizer.selectedCollectionId;

function closeTitleEditor(input,restoreFocus=false) {
  titleEdits.delete(input);
  const label=input.previousElementSibling;
  label.hidden=false;
  input.hidden=true;
  if(restoreFocus)label.focus();
}

export function mountOrganizerTitleEditor(root,{getState,save}) {
  const begin=label=>{
    const state=getState();
    if(!canEditTitle(state)||label.hidden)return;
    const input=label.nextElementSibling;
    const {selectedCollectionId,title}=state.organizer;
    titleEdits.set(input,{selectedCollectionId,title});
    input.value=title;
    input.setCustomValidity('');
    input.hidden=false;
    label.hidden=true;
    input.focus();
    input.select();
  };
  const end=(input,{commit,restoreFocus})=>{
    const edit=titleEdits.get(input);
    if(!edit)return;
    const state=getState(),name=input.value.trim();
    if(commit && [...name].length>80 && restoreFocus) {
      input.setCustomValidity(t('名称不能超过 80 个字符','Название — не длиннее 80 символов'));
      input.reportValidity();
      return;
    }
    closeTitleEditor(input,restoreFocus);
    if(commit && name && [...name].length<=80 && name!==edit.title && canEditTitle(state) &&
      state.organizer.selectedCollectionId===edit.selectedCollectionId && state.organizer.title===edit.title)
      save(edit.selectedCollectionId,name);
  };
  const dblclick=event=>{
    const label=event.target.closest?.('[data-organizer-title]');
    if(label && event.button===0)begin(label);
  };
  const click=event=>{
    const label=event.target.closest?.('[data-organizer-title]');
    if(label && event.detail===0)begin(label);
  };
  const keydown=event=>{
    if(event.isComposing||event.keyCode===229)return;
    if(event.target.matches?.('[data-organizer-title-input]') && ['Enter','Escape'].includes(event.key)) {
      event.preventDefault();
      end(event.target,{commit:event.key==='Enter',restoreFocus:true});
    } else if(event.target.matches?.('[data-organizer-title]') && event.key==='F2') {
      event.preventDefault();
      begin(event.target);
    }
  };
  const focusout=event=>{
    if(titleEdits.has(event.target))end(event.target,{commit:true,restoreFocus:false});
  };
  const input=event=>{
    if(titleEdits.has(event.target))event.target.setCustomValidity('');
  };
  const handlers={dblclick,click,keydown,focusout,input};
  for(const [event,handler] of Object.entries(handlers))root.addEventListener(event,handler);
  return ()=>{for(const [event,handler] of Object.entries(handlers))root.removeEventListener(event,handler);};
}

export function syncOrganizerControls(root,state){
  const disabled=state.organizerStatus==='saving';
  root.querySelectorAll('[data-action="organizer-toggle"]').forEach(button=>{
    const enabled=organizerDisplayedEnabled(state);
    button.classList.toggle('checked',enabled);button.setAttribute('aria-checked',String(enabled));button.disabled=disabled;
    button.setAttribute('aria-busy',String(disabled));
    button.title=disabled?organizerStatus(state):'';
  });
  root.querySelectorAll('[data-organizer-pending]').forEach(label=>{
    label.textContent=disabled?organizerStatus(state):'';label.hidden=!disabled;
  });
  syncSettingsSelect(root,'organizer-material',state.organizer.material,materials(),disabled);
  const title=root.querySelector('[data-organizer-title]');
  if(title) {
    if(title.textContent!==state.organizer.title)title.textContent=state.organizer.title;
    const input=title.nextElementSibling,editing=input&&titleEdits.get(input);
    const editable=canEditTitle(state);
    if(editing && (!editable || editing.selectedCollectionId!==state.organizer.selectedCollectionId ||
      editing.title!==state.organizer.title))closeTitleEditor(input);
    syncSettingsControlBusy(title,!editable);
  }
  syncSettingsRange(root,'organizer-icon-scale',state.organizer.iconScale??70,50,120,'%',disabled);
  syncSettingsRange(root,'organizer-icon-spacing',state.organizer.iconSpacing??8,0,24,' px',disabled);
  root.querySelectorAll('[data-action="organizer-show-names"]').forEach(button=>{
    const enabled=state.organizer.showNames??true;
    button.classList.toggle('checked',enabled);button.setAttribute('aria-checked',String(enabled));button.disabled=disabled;
  });
  root.querySelectorAll('[data-action="organizer-collect-new"]').forEach(button=>{
    const enabled=state.organizer.collectNew??true;
    button.classList.toggle('checked',enabled);button.setAttribute('aria-checked',String(enabled));button.disabled=disabled;
  });
  const reset=root.querySelector('[data-action="organizer-reset"]');if(reset)reset.disabled=disabled;
  const status=root.querySelector('[data-settings-scope="organizer"] .status');
  if(status){status.textContent=organizerStatus(state);status.hidden=!status.textContent;status.setAttribute('role',state.organizerStatus==='error'?'alert':'status');status.classList.toggle('error',state.organizerStatus==='error');}
}
