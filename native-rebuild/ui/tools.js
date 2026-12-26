import {escapeHTML as h,toggle} from './dom.js';
import {settingsFrame,settingsGroup,settingsSelect,syncSettingsSelect} from './settings-frame.js';
import {t} from './localization.js';

// The switches of the small tools. The program answers every command with the
// whole state; nothing here is shown as done before that.
export const toolKeys=['screenshots','codes','privacy','limits','search','switcher','mixer','colorPicker','powerMode','dockDrag','dockTint'];
export const toolEngines=['yandex','google','duckduckgo','bing'];
const engines=()=>[['yandex',t('Яндекс','Yandex')],['google','Google'],['duckduckgo','DuckDuckGo'],['bing','Bing']];
export const validGitHubName=name=>typeof name==='string'&&/^[A-Za-z0-9](?:[A-Za-z0-9-]{0,37}[A-Za-z0-9])?$/.test(name);
export const initialTools=()=>({enabled:false,running:false,on:Object.fromEntries(toolKeys.map(key=>[key,false])),engine:'yandex',
  claude:'missing',notifications:'unknown',screenTime:false,githubWidget:false,github:'',island:true});
const exact=(value,keys)=>!!value&&typeof value==='object'&&!Array.isArray(value)&&Object.keys(value).length===keys.length&&keys.every(key=>Object.hasOwn(value,key));
export function validToolsState(m) {
  return exact(m,['version','type','enabled','running','on','engine','claude','notifications','screenTime','githubWidget','github','island','error'])&&
    m.version===1&&m.type==='tools-state'&&exact(m.on,toolKeys)&&Object.values(m.on).every(value=>typeof value==='boolean')&&
    ['enabled','running','screenTime','githubWidget','island'].every(key=>typeof m[key]==='boolean')&&toolEngines.includes(m.engine)&&
    ['on','off','missing'].includes(m.claude)&&['unknown','allowed','denied'].includes(m.notifications)&&
    (m.github===''||validGitHubName(m.github))&&['','save','claude','github'].includes(m.error);
}
export function validToolsCommand(action,fields={}) {
  if(['search','shots','notifications'].includes(action))return exact(fields,[]);
  if(action==='claude')return exact(fields,['value'])&&typeof fields.value==='boolean';
  if(action!=='set'||!exact(fields,['key','value']))return false;
  if(fields.key==='engine')return toolEngines.includes(fields.value);
  if(fields.key==='github')return fields.value===''||validGitHubName(fields.value);
  return [...toolKeys,'screenTime','githubWidget'].includes(fields.key)&&typeof fields.value==='boolean';
}
export function toolsStatus(state) {
  if(state.toolsStatus==='saving')return '';
  if(state.toolsStatus==='loading')return t('Загружаем настройки...','Loading settings...');
  if(state.toolsStatus==='unavailable')return t('Нет связи с программой. Настройки не сохранены.','Desktop host disconnected. Settings were not saved.');
  return {save:t('Не удалось сохранить. Вернули прежние настройки. Попробуйте ещё раз.','Could not save. Previous settings restored. Please try again.'),
    claude:t('Не удалось изменить настройки Claude Code. Проверьте файл settings.json в папке .claude.','Could not change the settings of Claude Code. Check settings.json in the .claude folder.'),
    github:t('В имени на GitHub бывают только латинские буквы, цифры и дефис.','A GitHub name has only Latin letters, digits and hyphens.')}[state.toolsError]||'';
}
export function toolsNotice(state,{hasInlineStatus=false}={}) {
  return !hasInlineStatus&&['error','unavailable'].includes(state.toolsStatus)?toolsStatus(state):null;
}
const button=(action,label,disabled)=>`<button type="button" class="reset settings-reset-button" data-action="${action}" ${disabled?'disabled':''}>${h(label)}</button>`;
const rows=()=>({
  search:[t('Поиск по Win + S','Search with Win + S'),t('Программы, файлы, игры Steam, расчёты, таймер и события словами','Apps, files, Steam games, sums, timers and events in plain words')],
  switcher:[t('Окна по Alt + Tab с поиском','Alt + Tab with a search'),t('Держите Alt и набирайте название окна','Hold Alt and type the name of a window')],
  screenshots:[t('Снимок экрана на острове','Screenshots on the island'),t('Перетащите его с острова прямо в чат','Drag it from the island straight into a chat')],
  codes:[t('Код из уведомления','Codes from notifications'),t('Одно нажатие копирует код для входа','One click copies a sign-in code')],
  privacy:[t('Микрофон и камера','Microphone and camera'),t('Точка на острове, пока они включены','A dot on the island while they are on')],
  limits:[t('Лимиты Claude Code и Codex','Limits of Claude Code and Codex'),t('Сколько израсходовано, видно на раскрытом острове','How much is used, on the open island')],
  mixer:[t('Громкость каждой программы','Volume of each app'),''],
  powerMode:[t('Режим питания','Power mode'),''],
  colorPicker:[t('Цвет с экрана','Colour picker'),''],
  dockDrag:[t('Перетаскивать картинки окон','Drag the pictures of windows'),t('Окно встанет там, где вы отпустите картинку, хоть на другом мониторе','The window goes where you let its picture go, on another monitor too')],
  dockTint:[t('Цвет Dock под обои','Tint the Dock from the wallpaper'),''],
});
const switchRow=(key,on,disabled)=>{
  const [label,hint]=rows()[key];
  return `<div class="setting-row"><label>${h(label)}${hint?`<small class="tools-hint">${h(hint)}</small>`:''}</label>${toggle(on[key],label,`tools-set-${key}`,disabled)}</div>`;
};
const claudeLabel=p=>p.claude==='on'?t('Отключить Claude Code','Disconnect Claude Code'):t('Подключить Claude Code','Connect Claude Code');
export function toolsPage(state,tab='settings') {
  const p=state.tools,disabled=state.toolsStatus!=='idle'&&state.toolsStatus!=='error',off=disabled||!p.enabled;
  const group=(keys,label,extra='')=>settingsGroup(keys.map(key=>switchRow(key,p.on,off)).join('')+extra,label);
  const body=tab==='settings'?
    group(['search','switcher'],t('Клавиши','Keys'),
      `<div class="setting-row"><label for="tools-engine">${t('Искать в интернете через','Search the web with')}</label>${settingsSelect('tools-engine',t('Искать в интернете через','Search the web with'),p.engine,engines(),off)}</div>`)+
    group(['screenshots','codes','privacy','limits'],t('Остров','Island'),
      `<div class="setting-row" data-tools-claude${p.claude==='missing'?' hidden':''}><label>${t('Claude Code сообщает лимиты через свою строку состояния','Claude Code tells its limits through its status line')}</label>${button('tools-claude',claudeLabel(p),off||!p.on.limits)}</div>`+
      `<p data-tools-denied${p.notifications==='denied'&&p.on.codes?'':' hidden'}>${t('Windows не даёт читать уведомления, поэтому коды не видны.','Windows does not let us read notifications, so codes stay hidden.')} ${button('tools-notifications',t('Открыть настройку Windows','Open the Windows setting'),false)}</p>`+
      `<p data-tools-island${p.island?' hidden':''}>${t('Остров сейчас выключен. Включите его в разделе «Оформление».','The Island is off. Turn it on under “Desktop styles”.')}</p>`)+
    group(['mixer','powerMode','colorPicker'],t('Центр управления','Control center'))+
    group(['dockDrag','dockTint'],'Dock')+
    settingsGroup(
      `<div class="setting-row"><label>${t('Экранное время','Screen time')}<small class="tools-hint">${t('Сколько вы сидите в каждой программе. Данные остаются на компьютере','Time in each app. The data stays on this computer')}</small></label>${toggle(p.screenTime,t('Экранное время','Screen time'),'tools-set-screenTime',disabled)}</div>`+
      `<div class="setting-row"><label>${t('Активность на GitHub','GitHub activity')}</label>${toggle(p.githubWidget,t('Активность на GitHub','GitHub activity'),'tools-set-githubWidget',disabled)}</div>`+
      `<div class="setting-row"><label for="tools-github">${t('Имя на GitHub','GitHub name')}</label><input id="tools-github" class="settings-date" type="text" maxlength="39" spellcheck="false" autocomplete="off" data-tools-github value="${h(p.github)}" ${disabled?'disabled':''}></div>`,
      t('Виджеты на рабочий стол','Desktop widgets')):
    `<div class="settings-details"><h3>${t('Что можно набрать в поиске','What to type in the search')}</h3>
     <p>${t('«15% от 8400», «таймер 10 чай», «стоматолог завтра в 15:00», «ютуб музыка для работы», «вики Дербент», «спящий режим». Раскладку можно не переключать: «ntktuhfv» найдёт Телеграм.','“15% of 8400”, “timer 10 tea”, “dentist tomorrow 3 pm”, “yt music for work”, “wiki Derbent”, “sleep”. The other keyboard layout works too.')}</p>
     <h3>${t('События словами','Events in plain words')}</h3>
     <p>${t('В новой задаче тоже можно написать «созвон в пятницу в 11:00»: день и время встанут сами.','A new task understands “call on Friday at 11:00” as well: the day and the time are set for you.')}</p>
     <h3>${t('Снимки экрана','Screenshots')}</h3>
     <p>${t('Последние 30 снимков лежат в папке программы.','The last 30 screenshots are kept in the folder of the program.')} ${button('tools-shots',t('Открыть папку','Open the folder'),false)}</p>
     <h3>${t('Что читает программа','What the program reads')}</h3>
     <p>${t('Уведомления и лимиты читаются на этом компьютере и никуда не отправляются. Из уведомлений берётся только код.','Notifications and limits are read on this computer and never sent anywhere. Only the code is taken from a notification.')}</p>
     <p>${t('Часть логики взята из открытой программы Smooth.','Part of the logic comes from the open program Smooth.')}</p></div>`;
  return settingsFrame({title:t('Инструменты','Tools'),tab,body,scope:'tools',status:toolsStatus(state),error:state.toolsStatus==='error',backLabel:t('Назад к оформлению','Back to desktop styles')});
}
export function syncToolsControls(root,state) {
  const p=state.tools,busy=state.toolsStatus!=='idle'&&state.toolsStatus!=='error',off=busy||!p.enabled;
  const set=(action,value,disabled)=>root.querySelectorAll(`[data-action="${action}"]`).forEach(control=>{
    control.classList.toggle('checked',value);control.setAttribute('aria-checked',String(value));control.disabled=disabled;
  });
  set('tools-toggle',p.enabled,busy);
  for(const key of toolKeys)set(`tools-set-${key}`,p.on[key],off);
  set('tools-set-screenTime',p.screenTime,busy);set('tools-set-githubWidget',p.githubWidget,busy);
  if(!root.querySelector('[data-settings-scope="tools"]'))return;
  syncSettingsSelect(root,'tools-engine',p.engine,engines(),off);
  const claude=root.querySelector('[data-action="tools-claude"]');
  if(claude){claude.textContent=claudeLabel(p);claude.disabled=off||!p.on.limits;}
  const hide=(name,hidden)=>{const element=root.querySelector(`[data-tools-${name}]`);if(element)element.hidden=hidden;};
  hide('claude',p.claude==='missing');hide('denied',!(p.notifications==='denied'&&p.on.codes));hide('island',p.island);
  const name=root.querySelector('[data-tools-github]');
  if(name){name.disabled=busy;if(name!==root.ownerDocument?.activeElement&&state.toolsError!=='github')name.value=p.github;}
  const status=root.querySelector('[data-settings-scope="tools"] .status');
  if(status) {
    status.textContent=toolsStatus(state);status.hidden=!status.textContent;
    status.setAttribute('role',state.toolsStatus==='error'?'alert':'status');status.classList.toggle('error',state.toolsStatus==='error');
  }
}
// Commands of this page. True when the action was one of ours.
export function toolsAction(action,state,send) {
  if(typeof action!=='string'||!action.startsWith('tools-')||action==='tools-toggle')return false;
  const p=state.tools;
  if(action.startsWith('tools-set-')) {
    const key=action.slice('tools-set-'.length);
    if(toolKeys.includes(key))send('set',{key,value:!p.on[key]});
    else if(key==='screenTime'||key==='githubWidget')send('set',{key,value:!p[key]});
  } else if(action==='tools-claude')send('claude',{value:p.claude!=='on'});
  else if(['tools-shots','tools-notifications','tools-search'].includes(action))send(action.slice('tools-'.length));
  return true;
}
