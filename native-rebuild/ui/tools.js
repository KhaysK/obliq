import {escapeHTML as h,toggle} from './dom.js';
import {settingsFrame,settingsGroup,settingsSelect,syncSettingsSelect} from './settings-frame.js';
import {t} from './localization.js';

// The switches of the small tools. The program answers every command with the
// whole state; nothing here is shown as done before that.
export const toolKeys=['screenshots','codes','privacy','limits','search','switcher','mixer','colorPicker','powerMode','dockDrag','dockTint',
  'agents','micKey','screenText','workspaces','wallpaperClock','phrases'];
export const micKeys=['ctrlAltM','pause','scrollLock'];
export const toolEngines=['yandex','google','duckduckgo','bing'];
const engines=()=>[['yandex',t('Яндекс','Yandex')],['google','Google'],['duckduckgo','DuckDuckGo'],['bing','Bing']];
export const validGitHubName=name=>typeof name==='string'&&/^[A-Za-z0-9](?:[A-Za-z0-9-]{0,37}[A-Za-z0-9])?$/.test(name);
export const initialTools=()=>({enabled:false,running:false,on:Object.fromEntries(toolKeys.map(key=>[key,false])),engine:'yandex',
  claude:'missing',codex:'missing',notifications:'unknown',screenTime:false,githubWidget:false,formulaWidget:false,github:'',island:true,
  micKeyChoice:'ctrlAltM',micKeyTaken:false,textKeyTaken:false,clock:{day:'',night:'',dayStart:480,nightStart:1200},phrases:[],workspaces:[]});
const exact=(value,keys)=>!!value&&typeof value==='object'&&!Array.isArray(value)&&Object.keys(value).length===keys.length&&keys.every(key=>Object.hasOwn(value,key));
const line=(value,most)=>typeof value==='string'&&value.length<=most;
const minute=value=>Number.isInteger(value)&&value>=0&&value<1440;
// At least two signs without spaces, and not letters alone, so that an ordinary word never turns into something else.
export const validPhraseKey=key=>line(key,24)&&key.length>1&&!/\s/.test(key)&&!/^\p{L}+$/u.test(key);
export const validWorkspaceName=name=>line(name,40)&&name.length>0&&name.trim()===name&&!/[\x00-\x1f]/.test(name);
const stateKeys=['version','type',...Object.keys(initialTools()),'error'];
const errors=['','save','claude','codex','github','phrase','workspace'];
export function validToolsState(m) {
  return exact(m,stateKeys)&&
    ['on','off','missing'].includes(m.codex)&&micKeys.includes(m.micKeyChoice)&&['micKeyTaken','textKeyTaken','formulaWidget'].every(key=>typeof m[key]==='boolean')&&
    exact(m.clock,['day','night','dayStart','nightStart'])&&line(m.clock.day,160)&&line(m.clock.night,160)&&minute(m.clock.dayStart)&&minute(m.clock.nightStart)&&
    Array.isArray(m.phrases)&&m.phrases.length<=100&&m.phrases.every(row=>exact(row,['key','text'])&&line(row.key,24)&&line(row.text,2000))&&
    Array.isArray(m.workspaces)&&m.workspaces.length<=12&&m.workspaces.every(row=>exact(row,['id','name','closeOthers','wallpaper','programs'])&&line(row.id,32)&&line(row.name,40)&&
      typeof row.closeOthers==='boolean'&&line(row.wallpaper,160)&&Array.isArray(row.programs)&&row.programs.every(name=>line(name,400)))&&
    m.version===1&&m.type==='tools-state'&&exact(m.on,toolKeys)&&Object.values(m.on).every(value=>typeof value==='boolean')&&
    ['enabled','running','screenTime','githubWidget','island'].every(key=>typeof m[key]==='boolean')&&toolEngines.includes(m.engine)&&
    ['on','off','missing'].includes(m.claude)&&['unknown','allowed','denied'].includes(m.notifications)&&
    (m.github===''||validGitHubName(m.github))&&errors.includes(m.error);
}
export function validToolsCommand(action,fields={}) {
  if(['search','shots','notifications','microphone','screenText'].includes(action))return exact(fields,[]);
  if(action==='phrase')return exact(fields,['key','text','old'])&&validPhraseKey(fields.key)&&line(fields.text,2000)&&fields.text!==''&&line(fields.old,24);
  if(action==='phraseRemove')return exact(fields,['key'])&&line(fields.key,24);
  if(action==='workspaceSave')return exact(fields,['name'])&&validWorkspaceName(fields.name);
  if(['workspaceOpen','workspaceRemove'].includes(action))return exact(fields,['id'])&&line(fields.id,32);
  if(action==='workspaceSet')return exact(fields,['id','key','value'])&&line(fields.id,32)&&(fields.key==='closeOthers'?typeof fields.value==='boolean':fields.key==='wallpaper'&&line(fields.value,160));
  if(action==='claude'||action==='codex')return exact(fields,['value'])&&typeof fields.value==='boolean';
  if(action!=='set'||!exact(fields,['key','value']))return false;
  if(fields.key==='engine')return toolEngines.includes(fields.value);
  if(fields.key==='github')return fields.value===''||validGitHubName(fields.value);
  if(fields.key==='micKeyChoice')return micKeys.includes(fields.value);
  if(['clockDay','clockNight'].includes(fields.key))return line(fields.value,160);
  if(['clockDayStart','clockNightStart'].includes(fields.key))return minute(fields.value);
  return [...toolKeys,'screenTime','githubWidget','formulaWidget'].includes(fields.key)&&typeof fields.value==='boolean';
}
export function toolsStatus(state) {
  if(state.toolsStatus==='saving')return '';
  if(state.toolsStatus==='loading')return t('Загружаем настройки...','Loading settings...');
  if(state.toolsStatus==='unavailable')return t('Нет связи с программой. Настройки не сохранены.','Desktop host disconnected. Settings were not saved.');
  return {save:t('Не удалось сохранить. Вернули прежние настройки. Попробуйте ещё раз.','Could not save. Previous settings restored. Please try again.'),
    claude:t('Не удалось изменить настройки Claude Code. Проверьте файл settings.json в папке .claude.','Could not change the settings of Claude Code. Check settings.json in the .claude folder.'),
    codex:t('Не удалось изменить настройки Codex. Проверьте файл hooks.json в папке .codex.','Could not change the settings of Codex. Check hooks.json in the .codex folder.'),
    phrase:t('Сокращение: от 2 до 24 знаков без пробелов и хотя бы один знак кроме букв, например «;адрес». Повторяться оно не должно.','A shortcut has 2 to 24 signs, no spaces, and at least one that is not a letter, like “;address”. Each one only once.'),
    workspace:t('Не удалось запомнить набор. Дайте ему название и оставьте открытыми нужные окна. Всего наборов может быть 12.','Could not remember the workspace. Give it a name and keep its windows open. There can be 12 of them.'),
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
  agents:[t('Работа Claude Code и Codex','Work of Claude Code and Codex'),t('Остров скажет, когда они закончили или ждут ответа','The island tells when they finish or have a question')],
  micKey:[t('Выключать микрофон клавишей','A key that mutes the microphone'),t('Сразу во всех программах','In every app at once')],
  screenText:[t('Текст с экрана','Text from the screen'),t('Ctrl + Alt + T, выделите область, и текст скопирован','Ctrl + Alt + T, drag over an area, and its text is copied')],
  workspaces:[t('Рабочие наборы','Workspaces'),t('Нужные программы открываются и встают по местам','Your apps open and take their places')],
  wallpaperClock:[t('Обои по времени суток','Wallpapers by the time of day'),t('На всех экранах','On every screen')],
  phrases:[t('Готовые фразы','Phrases'),t('Короткое сокращение превращается в полный текст','A short shortcut turns into the full text')],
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
const codexLabel=p=>p.codex==='on'?t('Отключить Codex','Disconnect Codex'):t('Подключить Codex','Connect Codex');
const micOptions=()=>[['ctrlAltM','Ctrl + Alt + M'],['pause','Pause'],['scrollLock','Scroll Lock']];
// What is in the library; one that is gone keeps its place until another is picked.
const wallpaperOptions=(state,none,chosen)=>{
  const list=(state.wallpaper?.library||[]).filter(item=>!item.missing).map(item=>[item.id,item.title]);
  if(chosen&&!list.some(([id])=>id===chosen))list.unshift([chosen,t('Нет в «Моих обоях»','Not in My wallpapers')]);
  return [['',none],...list];
};
const time=value=>`${String(Math.floor(value/60)).padStart(2,'0')}:${String(value%60).padStart(2,'0')}`;
const clockRow=(state,night,off)=>{
  const c=state.tools.clock,id=night?'clockNight':'clockDay',label=night?t('Вечером с','Evening from'):t('Утром с','Morning from');
  return `<div class="setting-row"><label>${h(label)}</label><span class="tools-pair"><input class="tools-time" type="time" data-tools-time="${id}Start" value="${time(night?c.nightStart:c.dayStart)}" aria-label="${h(label)}" ${off?'disabled':''}>${settingsSelect(`tools-${id}`,label,night?c.night:c.day,wallpaperOptions(state,t('Не менять','Leave as it is'),night?c.night:c.day),off)}</span></div>`;
};
const phraseList=(p,off)=>p.phrases.length?p.phrases.map((row,index)=>`<div class="setting-row"><label><b class="tools-key">${h(row.key)}</b><small class="tools-hint tools-cut">${h(row.text)}</small></label><span class="tools-pair">${button(`tools-phrase-edit-${index}`,t('Изменить','Edit'),off)}${button(`tools-phrase-remove-${index}`,t('Удалить','Remove'),off)}</span></div>`).join(''):
  `<p>${t('Пока ни одной. Добавьте первую выше.','None yet. Add the first one above.')}</p>`;
const workspaceList=(state,off)=>{
  const p=state.tools;
  return p.workspaces.map((row,index)=>settingsGroup(
    `<div class="setting-row"><label>${h([...new Set(row.programs)].join(', '))}</label><span class="tools-pair">${button(`tools-work-open-${index}`,t('Открыть','Open'),off)}${button(`tools-work-save-${index}`,t('Запомнить заново','Remember again'),off)}${button(`tools-work-remove-${index}`,t('Удалить','Remove'),off)}</span></div>`+
    `<div class="setting-row"><label>${t('Закрывать остальные программы','Close the other apps')}<small class="tools-hint">${t('Где есть несохранённое, программа спросит','An app with unsaved work will ask')}</small></label>${toggle(row.closeOthers,t('Закрывать остальные программы','Close the other apps'),`tools-work-close-${index}`,off)}</div>`+
    `<div class="setting-row"><label>${t('Обои','Wallpaper')}</label>${settingsSelect(`tools-work-wallpaper-${index}`,t('Обои','Wallpaper'),row.wallpaper,wallpaperOptions(state,t('Не менять','Leave as it is'),row.wallpaper),off)}</div>`,row.name)).join('');
};
const taken=p=>t('Эту клавишу уже занимает другая программа: ','Another app already uses this key: ')+[p.micKeyTaken?micOptions().find(([key])=>key===p.micKeyChoice)[1]:'',p.textKeyTaken?'Ctrl + Alt + T':''].filter(Boolean).join(', ');
const codexHint=p=>p.codex==='on'?t('Подключён. Если вопросы не приходят, наберите в Codex /hooks и разрешите команды Облика','Connected. If questions do not arrive, type /hooks in Codex and trust the commands of Obliq'):
  t('Лимиты и конец работы видны и так. Подключите, чтобы приходили и его вопросы','Its limits and finished work show anyway. Connect it to get its questions too');
const signature=(state,off)=>JSON.stringify([state.tools.phrases,state.tools.workspaces,(state.wallpaper?.library||[]).map(item=>[item.id,item.title,item.missing]),off]);
export function toolsPage(state,tab='settings') {
  const p=state.tools,disabled=state.toolsStatus!=='idle'&&state.toolsStatus!=='error',off=disabled||!p.enabled;
  const lists=signature(state,off);
  const group=(keys,label,extra='')=>settingsGroup(keys.map(key=>switchRow(key,p.on,off)).join('')+extra,label);
  const phrasesBody=()=>group(['phrases'],'',
      `<div class="setting-row"><label for="tools-phrase-key">${t('Сокращение','Shortcut')}<small class="tools-hint">${t('Например ;адрес или !!привет','Like ;address or !!hello')}</small></label><input id="tools-phrase-key" class="tools-text" type="text" maxlength="24" spellcheck="false" autocomplete="off" ${off?'disabled':''}></div>`+
      `<div class="setting-row tools-tall"><label for="tools-phrase-text">${t('Полный текст','Full text')}<small class="tools-hint">${t('{дата} и {время} подставятся сами','{date} and {time} are filled in')}</small></label><textarea id="tools-phrase-text" class="tools-text tools-area" maxlength="2000" rows="4" spellcheck="false" ${off?'disabled':''}></textarea></div>`+
      `<div class="setting-row"><label></label>${button('tools-phrase-save',t('Сохранить фразу','Save the phrase'),off)}</div>`)+
    settingsGroup(`<div data-tools-phrases data-lists="${h(lists)}">${phraseList(p,off)}</div>`,t('Мои фразы','My phrases'));
  const workspacesBody=()=>group(['workspaces'],'',
      `<div class="setting-row"><label for="tools-work-name">${t('Новый набор','New workspace')}<small class="tools-hint">${t('Расставьте окна как удобно, дайте название и нажмите «Запомнить»','Put your windows where you like them, give a name and press “Remember”')}</small></label><span class="tools-pair"><input id="tools-work-name" class="tools-text" type="text" maxlength="40" spellcheck="false" autocomplete="off" placeholder="${t('Работа','Work')}" ${off?'disabled':''}>${button('tools-work-save',t('Запомнить','Remember'),off)}</span></div>`)+
    `<div data-tools-workspaces data-lists="${h(lists)}">${workspaceList(state,off)}</div>`;
  // The island itself has to be on for any of this to be seen.
  const islandOff=`<p data-tools-island${p.island?' hidden':''}>${t('Остров сейчас выключен. Включите его в разделе «Оформление».','The Island is off. Turn it on under “Desktop styles”.')}</p>`;
  const missing=p.claude==='missing'&&p.codex==='missing';
  const agentsBody=()=>`<div class="settings-details tools-intro"><p>${t('Остров сверху экрана показывает, кто из них сейчас работает, а кто закончил или задал вопрос. Нажмите на сообщение, и откроется нужное окно.','The island at the top of the screen shows which of them is working, and which has finished or asked something. Click the message to open its window.')}</p></div>`+
    group(['agents','limits'],t('Что показывать','What to show'),islandOff)+
    `<div data-tools-connect${missing?' hidden':''}>${settingsGroup(
      `<div class="setting-row" data-tools-claude${p.claude==='missing'?' hidden':''}><label>${t('Claude Code','Claude Code')}<small class="tools-hint">${t('Подключение нужно, чтобы он сообщал лимиты и свою работу','Connect it to show its limits and work')}</small></label>${button('tools-claude',claudeLabel(p),off||!(p.on.limits||p.on.agents))}</div>`+
      `<div class="setting-row" data-tools-codex${p.codex==='missing'?' hidden':''}><label>Codex<small class="tools-hint" data-tools-codex-hint>${h(codexHint(p))}</small></label>${button('tools-codex',codexLabel(p),off||!p.on.agents)}</div>`,t('Подключение','Connection'))}</div>`+
    `<p data-tools-noagents${missing?'':' hidden'}>${t('На этом компьютере не найдены ни Claude Code, ни Codex. Установите одну из программ, запустите её один раз, и здесь появится кнопка подключения.','Neither Claude Code nor Codex was found on this computer. Install one of them, start it once, and a button to connect it appears here.')}</p>`;
  const body=tab==='settings'?
    group(['search','switcher','screenText','micKey'],t('Клавиши','Keys'),
      `<div class="setting-row"><label for="tools-micKey">${t('Клавиша микрофона','Microphone key')}</label>${settingsSelect('tools-micKey',t('Клавиша микрофона','Microphone key'),p.micKeyChoice,micOptions(),off||!p.on.micKey)}</div>`+
      `<p data-tools-taken${p.micKeyTaken||p.textKeyTaken?'':' hidden'}>${h(taken(p))}</p>`+
      `<div class="setting-row"><label for="tools-engine">${t('Искать в интернете через','Search the web with')}</label>${settingsSelect('tools-engine',t('Искать в интернете через','Search the web with'),p.engine,engines(),off)}</div>`)+
    group(['screenshots','codes','privacy'],t('Остров','Island'),
      `<p data-tools-denied${p.notifications==='denied'&&p.on.codes?'':' hidden'}>${t('Windows не даёт читать уведомления, поэтому коды не видны.','Windows does not let us read notifications, so codes stay hidden.')} ${button('tools-notifications',t('Открыть настройку Windows','Open the Windows setting'),false)}</p>`+
      islandOff)+
    group(['mixer','powerMode','colorPicker'],t('Центр управления','Control center'))+
    group(['dockDrag','dockTint'],'Dock')+
    group(['wallpaperClock'],t('Обои','Wallpaper'),`<div data-tools-clock>${clockRow(state,false,off||!p.on.wallpaperClock)}${clockRow(state,true,off||!p.on.wallpaperClock)}</div>`)+
    settingsGroup(
      `<div class="setting-row"><label>${t('Экранное время','Screen time')}<small class="tools-hint">${t('Сколько вы сидите в каждой программе. Данные остаются на компьютере','Time in each app. The data stays on this computer')}</small></label>${toggle(p.screenTime,t('Экранное время','Screen time'),'tools-set-screenTime',disabled)}</div>`+
      `<div class="setting-row"><label>${t('Активность на GitHub','GitHub activity')}</label>${toggle(p.githubWidget,t('Активность на GitHub','GitHub activity'),'tools-set-githubWidget',disabled)}</div>`+
      `<div class="setting-row"><label>${t('Формула 1','Formula 1')}<small class="tools-hint">${t('Ближайшая гонка и таблица очков','The next race and the standings')}</small></label>${toggle(p.formulaWidget,t('Формула 1','Formula 1'),'tools-set-formulaWidget',disabled)}</div>`+
      `<div class="setting-row"><label for="tools-github">${t('Имя на GitHub','GitHub name')}</label><input id="tools-github" class="tools-text" type="text" maxlength="39" spellcheck="false" autocomplete="off" data-tools-github value="${h(p.github)}" ${disabled?'disabled':''}></div>`,
      t('Виджеты на рабочий стол','Desktop widgets')):
    `<div class="settings-details"><h3>${t('Что можно набрать в поиске','What to type in the search')}</h3>
     <p>${t('«15% от 8400», «таймер 10 чай», «стоматолог завтра в 15:00», «ютуб музыка для работы», «вики Дербент», «спящий режим». Раскладку можно не переключать: «ntktuhfv» найдёт Телеграм.','“15% of 8400”, “timer 10 tea”, “dentist tomorrow 3 pm”, “yt music for work”, “wiki Derbent”, “sleep”. The other keyboard layout works too.')}</p>
     <h3>${t('События словами','Events in plain words')}</h3>
     <p>${t('В новой задаче тоже можно написать «созвон в пятницу в 11:00»: день и время встанут сами.','A new task understands “call on Friday at 11:00” as well: the day and the time are set for you.')}</p>
     <h3>${t('Снимки экрана','Screenshots')}</h3>
     <p>${t('Последние 30 снимков лежат в папке программы.','The last 30 screenshots are kept in the folder of the program.')} ${button('tools-shots',t('Открыть папку','Open the folder'),false)}</p>
     <h3>${t('Микрофон и текст с экрана','Microphone and text from the screen')}</h3>
     <p>${t('Клавиша выключает сам микрофон в Windows, поэтому вас не слышит ни одна программа. Значок в окне созвона при этом не меняется. Текст с экрана Windows распознаёт без интернета, на тех языках, которые в ней установлены.','The key mutes the microphone in Windows itself, so no app hears you. The icon in your call does not change. Windows reads text from the screen without the internet, in the languages it has installed.')}</p>
     <h3>Claude Code ${t('и','and')} Codex</h3>
     <p>${t('Остров показывает, кто занят, кто закончил, а кто ждёт ответа. Нажмите на сообщение, и откроется нужное окно.','The island shows who is busy, who has finished and who is waiting for you. Click the message to open its window.')}</p>
     <h3>${t('Что читает программа','What the program reads')}</h3>
     <p>${t('Уведомления и лимиты читаются на этом компьютере и никуда не отправляются. Из уведомлений берётся только код. Для готовых фраз программа следит за нажатиями и помнит только начало сокращения, а в файл попадают лишь сами фразы. Из сессий Claude Code и Codex берутся папка проекта и первая строка ответа.','Notifications and limits are read on this computer and never sent anywhere. Only the code is taken from a notification. For phrases the program watches the keys and remembers only the beginning of a shortcut; only the phrases themselves are saved. From the sessions of Claude Code and Codex it takes the project folder and the first line of an answer.')}</p>
     <p>${t('Данные Формулы 1: открытый проект jolpica-f1, лицензия CC BY-NC-SA 4.0. Это неофициальный виджет.','Formula 1 data: the open project jolpica-f1, licence CC BY-NC-SA 4.0. This widget is not official.')}</p>
     <p>${t('Часть логики взята из открытой программы Smooth.','Part of the logic comes from the open program Smooth.')}</p></div>`;
  return settingsFrame({title:t('Инструменты','Tools'),...(tab==='agents'?{pageTitle:t('Claude Code и Codex','Claude Code and Codex')}:{}),tab,body:tab==='agents'?agentsBody():tab==='phrases'?phrasesBody():tab==='workspaces'?workspacesBody():body,
    navigationPages:[['settings',t('Настройки','Settings')],['agents',t('Claude и Codex','Claude and Codex'),'notifications'],['phrases',t('Фразы','Phrases'),'todo'],['workspaces',t('Наборы','Workspaces'),'tools'],['details',t('Подробнее','Details')]],scope:'tools',status:toolsStatus(state),error:state.toolsStatus==='error',backLabel:t('Назад к оформлению','Back to desktop styles')});
}
export function syncToolsControls(root,state) {
  const p=state.tools,busy=state.toolsStatus!=='idle'&&state.toolsStatus!=='error',off=busy||!p.enabled;
  const set=(action,value,disabled)=>root.querySelectorAll(`[data-action="${action}"]`).forEach(control=>{
    control.classList.toggle('checked',value);control.setAttribute('aria-checked',String(value));control.disabled=disabled;
  });
  set('tools-toggle',p.enabled,busy);
  for(const key of toolKeys)set(`tools-set-${key}`,p.on[key],off);
  set('tools-set-screenTime',p.screenTime,busy);set('tools-set-githubWidget',p.githubWidget,busy);set('tools-set-formulaWidget',p.formulaWidget,busy);
  if(!root.querySelector('[data-settings-scope="tools"]'))return;
  syncSettingsSelect(root,'tools-engine',p.engine,engines(),off);
  const claude=root.querySelector('[data-action="tools-claude"]');
  if(claude){claude.textContent=claudeLabel(p);claude.disabled=off||!(p.on.limits||p.on.agents);}
  const codex=root.querySelector('[data-action="tools-codex"]');
  if(codex){codex.textContent=codexLabel(p);codex.disabled=off||!p.on.agents;root.querySelector('[data-tools-codex-hint]').textContent=codexHint(p);}
  syncSettingsSelect(root,'tools-micKey',p.micKeyChoice,micOptions(),off||!p.on.micKey);
  const warning=root.querySelector('[data-tools-taken]');
  if(warning){warning.hidden=!(p.micKeyTaken||p.textKeyTaken);if(!warning.hidden)warning.textContent=taken(p);}
  for(const [id,chosen,start] of [['clockDay',p.clock.day,p.clock.dayStart],['clockNight',p.clock.night,p.clock.nightStart]]) {
    const clockOff=off||!p.on.wallpaperClock,input=root.querySelector(`[data-tools-time="${id}Start"]`);
    syncSettingsSelect(root,`tools-${id}`,chosen,wallpaperOptions(state,t('Не менять','Leave as it is'),chosen),clockOff);
    if(input){input.disabled=clockOff;if(input.value!==time(start))input.value=time(start);}
  }
  // The lists are drawn anew only when they changed, so that an open menu stays open.
  const lists=signature(state,off);
  for(const [name,draw] of [['phrases',()=>phraseList(p,off)],['workspaces',()=>workspaceList(state,off)]]) {
    const host=root.querySelector(`[data-tools-${name}]`);if(!host||host.dataset.lists===lists)continue;
    host.dataset.lists=lists;host.innerHTML=draw();
  }
  for(const id of ['tools-phrase-key','tools-phrase-text','tools-work-name']) {
    const field=root.querySelector(`#${id}`);if(!field)continue;
    field.disabled=!p.enabled;
    // Written down: the form is free for the next one.
    if(state.toolsStatus==='idle'&&field.dataset.sent!==undefined){field.value='';delete field.dataset.sent;delete field.dataset.old;}
    if(state.toolsStatus==='error')delete field.dataset.sent;
  }
  for(const action of ['tools-phrase-save','tools-work-save']){const control=root.querySelector(`[data-action="${action}"]`);if(control)control.disabled=off;}
  const hide=(name,hidden)=>{const element=root.querySelector(`[data-tools-${name}]`);if(element)element.hidden=hidden;};
  hide('claude',p.claude==='missing');hide('codex',p.codex==='missing');hide('connect',p.claude==='missing'&&p.codex==='missing');hide('noagents',!(p.claude==='missing'&&p.codex==='missing'));hide('denied',!(p.notifications==='denied'&&p.on.codes));hide('island',p.island);
  const name=root.querySelector('[data-tools-github]');
  if(name){name.disabled=busy;if(name!==root.ownerDocument?.activeElement&&state.toolsError!=='github')name.value=p.github;}
  const status=root.querySelector('[data-settings-scope="tools"] .status');
  if(status) {
    status.textContent=toolsStatus(state);status.hidden=!status.textContent;
    status.setAttribute('role',state.toolsStatus==='error'?'alert':'status');status.classList.toggle('error',state.toolsStatus==='error');
  }
}
function listAction(action,p,send) {
  const doc=globalThis.document,field=id=>doc?.getElementById(id),index=Number(action.slice(action.lastIndexOf('-')+1));
  const key=field('tools-phrase-key'),text=field('tools-phrase-text'),name=field('tools-work-name'),sent=(...fields)=>fields.forEach(item=>{item.dataset.sent='';});
  if(action==='tools-phrase-save'&&key&&text) {
    if(send('phrase',{key:key.value.trim(),text:text.value,old:key.dataset.old||''})!==false)sent(key,text);
  } else if(action.startsWith('tools-phrase-edit-')&&p.phrases[index]&&key&&text) {
    key.value=key.dataset.old=p.phrases[index].key;text.value=p.phrases[index].text;text.focus();text.scrollIntoView?.({block:'nearest'});
  } else if(action.startsWith('tools-phrase-remove-')&&p.phrases[index])send('phraseRemove',{key:p.phrases[index].key});
  else if(action==='tools-work-save'&&name){if(send('workspaceSave',{name:name.value.trim()})!==false)sent(name);}
  else if(p.workspaces[index]) {
    const row=p.workspaces[index];
    if(action.startsWith('tools-work-open-'))send('workspaceOpen',{id:row.id});
    else if(action.startsWith('tools-work-save-'))send('workspaceSave',{name:row.name});
    else if(action.startsWith('tools-work-remove-'))send('workspaceRemove',{id:row.id});
    else if(action.startsWith('tools-work-close-'))send('workspaceSet',{id:row.id,key:'closeOthers',value:!row.closeOthers});
  }
}
// The lists to choose from on this page. True when it was one of ours.
export function toolsSelect(id,value,state,send) {
  if(id==='tools-engine')send('set',{key:'engine',value});
  else if(id==='tools-micKey')send('set',{key:'micKeyChoice',value});
  else if(id==='tools-clockDay'||id==='tools-clockNight')send('set',{key:id.slice('tools-'.length),value});
  else if(id.startsWith('tools-work-wallpaper-')) {
    const row=state.tools.workspaces[Number(id.slice('tools-work-wallpaper-'.length))];if(row)send('workspaceSet',{id:row.id,key:'wallpaper',value});
  } else return false;
  return true;
}
export function toolsTime(input,send) {
  const at=/^(\d\d):(\d\d)$/.exec(input.value);if(at)send('set',{key:input.dataset.toolsTime,value:Number(at[1])*60+Number(at[2])});
}
// Commands of this page. True when the action was one of ours.
export function toolsAction(action,state,send) {
  if(typeof action!=='string'||!action.startsWith('tools-')||action==='tools-toggle')return false;
  const p=state.tools;
  if(action.startsWith('tools-set-')) {
    const key=action.slice('tools-set-'.length);
    if(toolKeys.includes(key))send('set',{key,value:!p.on[key]});
    else if(['screenTime','githubWidget','formulaWidget'].includes(key))send('set',{key,value:!p[key]});
  } else if(action.startsWith('tools-phrase-')||action.startsWith('tools-work-'))listAction(action,p,send);
  else if(action==='tools-codex')send('codex',{value:p.codex!=='on'});
  else if(action==='tools-claude')send('claude',{value:p.claude!=='on'});
  else if(['tools-shots','tools-notifications','tools-search','tools-microphone','tools-screenText'].includes(action))send(action.slice('tools-'.length));
  return true;
}
