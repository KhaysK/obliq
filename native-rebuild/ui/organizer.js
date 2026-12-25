import {settingsFrame,settingsSelect,settingsGroup,syncSettingsSelect,settingsReset,syncSettingsControlBusy} from './settings-frame.js';
import {glassSettingsSection} from './glass-settings.js';
import {escapeHTML,toggle} from './dom.js';
import {t} from './localization.js';
import {organizerDisplayedEnabled} from './state.js';
import {settingsRange,syncSettingsRange} from './settings-range.js';
const materials=()=>[['liquid-glass',t('Жидкое стекло','Liquid glass')],['frosted-glass',t('Матовое стекло','Frosted glass')],['acrylic',t('Акрил','Acrylic')],['none',t('Без эффекта','No material')]];
export function organizerStatus(state){
  if(state.organizerStatus==='saving')return typeof state.organizerPending==='boolean'
    ? state.organizerPending?t('Запускаем...','Starting...'):t('Останавливаем...','Stopping...')
    : '';
  if(state.organizerStatus==='loading')return t('Загружаем настройки...','Loading settings...');
  if(state.organizerStatus==='unavailable')return t('Нет связи с программой. Настройки не сохранены.','Desktop host disconnected. Icon organizer settings were not saved.');
  if(state.organizerStatus==='error')return {
    runtime:t('Не удалось запустить. Проверьте файлы программы.','Could not start the icon organizer. Check the installation files.'),save:t('Не удалось сохранить. Вернули прежние настройки. Попробуйте ещё раз.','Could not save icon organizer settings. Previous settings restored. Please try again.'),
    rollback:t('Не удалось восстановить. Включите ещё раз.','Could not restore the icon organizer. Enable the widget again.'),editor:t('Не удалось изменить название. Попробуйте ещё раз.','Could not open the organizer title editor. Please try again.'),
    open:t('Не удалось открыть. Проверьте программу по умолчанию и права доступа.','Could not open the item. Check the default app and access permissions.'),invalid:t('Выберите файл или папку на этом компьютере.','Invalid item. Select a valid local file or folder.'),
    recycle:t('Некоторые значки не удалось удалить в корзину, они остались в группе.','Some icons could not be recycled and remain in the collection.'),
    target:t('Файл не найден или недоступен.','The item is missing or inaccessible. Check the original file.'),limit:t('Слишком много групп. Объедините их или закройте пустые.','The collection limit has been reached. Merge collections or close empty collections and try again.'),
  }[state.organizerError]||t('Не удалось загрузить настройки. Используются стандартные, они ещё не сохранены.','Could not load icon organizer settings. Using defaults; not yet saved.');
  if(state.organizerLoadStatus==='recovered')return t('Настройки восстановлены из копии, но ещё не сохранены.','Icon organizer settings restored from backup; not yet saved to the main configuration.');
  if(state.organizerMaterialStatus==='transparent-fallback')return t('Используется совместимый эффект.','Using a compatible material.');
  return '';
}
export function organizerNotice(state,{previousStatus,hasInlineStatus=false}={}){
  if(hasInlineStatus)return null;
  if(['error','unavailable','recovered'].includes(state.organizerStatus))return organizerStatus(state);
  if(state.organizerStatus==='saved'&&previousStatus==='saving')return !state.organizer.enabled&&!state.organizer.running
    ?t('Группы значков выключены','Icon organizer closed')
    :t('Настройки сохранены','Icon organizer settings applied and saved');
  return null;
}
export function organizerPage(state,tab='settings'){
  const description=t('Собирает ярлыки, файлы и папки рабочего стола в группы.','Organize shortcuts, files and folders on your desktop.');
  const disabled=state.organizerStatus==='saving',p=state.organizer;
  const body=tab==='settings'?
    settingsGroup(`<div class="setting-row organizer-title-row">
      <button type="button" id="organizer-title" class="organizer-collection-name" data-organizer-title
        title="${escapeHTML(t('Двойной щелчок или F2 — изменить название','Double-click or press F2 to edit the name'))}"
        ${!canEditTitle(state)?'disabled':''}>${escapeHTML(p.title)}</button>
      <input type="text" class="organizer-title-input" data-organizer-title-input
        aria-label="${escapeHTML(t('Название группы','Collection name'))}" maxlength="160" hidden>
    </div>`,t('Название','Name'))+
    settingsGroup(`<div class="setting-row"><label for="organizer-material">${t('Эффект фона','Material')}</label>${settingsSelect('organizer-material',t('Эффект фона','Material'),p.material,materials(),disabled)}</div>`,t('Эффект фона','Material'))+
    glassSettingsSection('organizer')+
    settingsGroup(
    `<div class="setting-row">${settingsRange('organizer-icon-scale',t('Размер значков','Icon size'),p.iconScale??70,50,120,'%',disabled,'organizer','iconScale')}</div>`+
    `<div class="setting-row">${settingsRange('organizer-icon-spacing',t('Расстояние между значками','Icon spacing'),p.iconSpacing??8,0,24,' px',disabled,'organizer','iconSpacing')}</div>`+
    `<div class="setting-row"><label>${t('Подписи значков','Icon names')}</label>${toggle(p.showNames??true,t('Подписи значков','Icon names'),'organizer-show-names',disabled)}</div>`,t('Значки','Icons'))+
    settingsGroup(
    `<div class="setting-row"><label>${t('Собирать новые значки','Collect new icons')}</label>${toggle(p.collectNew??true,t('Собирать новые значки','Collect new icons'),'organizer-collect-new',disabled)}</div>`,t('Автоматический сбор','Automatic collection'))+
    settingsReset('organizer-reset',disabled,{currentStyle:true}):
    `<div class="settings-details"><h3>${t('О виджете','About this widget')}</h3>
      <p>${t('Сначала есть вкладки «Рабочий стол», «Файлы» и «Новое». Программы и ярлыки попадают в «Рабочий стол», остальное — в «Файлы». Если включить сбор новых значков, они будут попадать в «Новое».','The organizer starts with Desktop, Files and New tabs and 70% icon size. Apps and app shortcuts from your personal and public desktops sync to Desktop. Other items sync to Files. When Collect new icons is enabled, new desktop items are collected in New. When it is disabled, new items are no longer collected there.')}</p>
      <p>${t('Перетаскивайте файлы в группу, меняйте порядок, открывайте двойным щелчком. Нажмите правой кнопкой на пустое место, чтобы свернуть группу или переключить список и значки.','Drag files or folders into the organizer, drag icons to reorder them, and double-click to open. Right-click an empty area and choose Display to collapse or expand the organizer or switch between list and icon layouts. Each choice is saved separately.')}</p>
      <p>${t('Правая кнопка на значке открывает меню файла Windows. Delete убирает значок из группы, сам файл остаётся.','Right-click an icon to open the Windows file menu. Select an icon and press Delete to remove it from the organizer while keeping the original file.')}</p>
      <p>${t('Новые файлы и ярлыки с рабочего стола попадают в отдельную группу для новых. Если переместить или убрать значок, он туда не вернётся.','Files, folders and shortcuts that appear on the desktop after it was organized go into a collection named New. An icon you move to another collection or remove does not come back.')}</p>
    </div>`;
  return settingsFrame({title:t('Группы значков','Icon organizer'),description,tab,body,status:organizerStatus(state),error:state.organizerStatus==='error',scope:'organizer'});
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
      input.setCustomValidity(t('Название — не длиннее 80 символов','The name must be 80 characters or fewer'));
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
