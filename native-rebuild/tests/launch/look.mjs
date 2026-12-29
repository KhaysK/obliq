// Looks at the running program from outside: reads its pages through the
// WebView2 debugging port and switches things on, as a user would.
// Usage: node look.mjs <step> [picture folder]
import {readFileSync, writeFileSync} from 'node:fs';
import {join} from 'node:path';

const [step, folder = '.'] = process.argv.slice(2);
const pause = ms => new Promise(done => setTimeout(done, ms));
const foreign = /[\u3000-\u303f\u3400-\u9fff\uff00-\uffef]/;

async function page() {
  for (let attempt = 0; attempt < 60; ++attempt) {
    try {
      const pages = await (await fetch('http://127.0.0.1:9222/json')).json();
      const found = pages.find(item => item.type === 'page' && /index\.html/.test(item.url));
      if (found) return found;
    } catch { /* not started yet */ }
    await pause(1000);
  }
  throw new Error('The main page did not open');
}
// A page that stands still must not hold the whole check.
setTimeout(() => { console.error(`${step}: no answer`); process.exit(1); }, 480000).unref();
const socket = new WebSocket((await page()).webSocketDebuggerUrl);
await new Promise((done, fail) => { socket.onopen = done; socket.onerror = fail; });
socket.onclose = () => { console.error('The page was closed'); process.exit(1); };
let next = 0;
const waiting = new Map();
socket.onmessage = event => { const m = JSON.parse(event.data); waiting.get(m.id)?.(m); waiting.delete(m.id); };
const call = (method, params = {}) => new Promise((done, fail) => {
  const id = ++next;
  waiting.set(id, m => m.error ? fail(new Error(m.error.message)) : done(m.result));
  socket.send(JSON.stringify({id, method, params}));
});
async function run(code) {
  const result = await call('Runtime.evaluate', {expression: `(async()=>{${code}})()`, awaitPromise: true, returnByValue: true});
  if (result.exceptionDetails) throw new Error(result.exceptionDetails.exception?.description || result.exceptionDetails.text);
  return result.result.value;
}
async function picture(name) {
  const {data} = await call('Page.captureScreenshot', {format: 'png'});
  writeFileSync(join(folder, name), Buffer.from(data, 'base64'));
}
const send = (...parts) => run(`const {createBridge}=await import('./bridge.js');return createBridge().send(...${JSON.stringify(parts)})`);
const text = () => run('return document.body.innerText');
const check = async where => { const t = await text(); if (foreign.test(t)) throw new Error(`Foreign text on ${where}: ${t.match(/[^\n]*[\u3400-\u9fff][^\n]*/)}`); };

if (step.startsWith('theme-')) {
  const value = step.slice('theme-'.length);
  // As a person does it: the settings, Themes, a click on the picture.
  await run(`document.querySelector('[data-titlebar-settings]').click()`); await pause(1200);
  await run(`document.querySelector('button[data-settings-section="themes"]').click()`); await pause(800);
  await run(`document.querySelector('[data-theme-choice="${value}"]').click()`); await pause(3000);
  const put = await run('return document.documentElement.dataset.wholeTheme||"dark-violet"');
  if (put !== value) throw new Error(`Asked for ${value}, got ${put}`);
}
if (step === 'library') {
  await run(`document.querySelector('[data-view="wallpaperLocal"]').click()`);
  let titles = [];
  for (let i = 0; i < 30 && titles.length < 11; ++i) {
    await pause(1000);
    titles = await run(`return [...document.querySelectorAll('[data-wallpaper-source="local"] .CardTitle')].map(e=>e.innerText)`);
  }
  await pause(1500); await picture('moi-oboi.png'); await check('my wallpapers');
  console.log('Wallpapers:', titles.join(', '));
  if (titles.length < 11) throw new Error(`Only ${titles.length} wallpapers in the library`);
}
if (step === 'russian' || step === 'english') {
  const value = step === 'russian' ? 'ru' : 'en';
  await run(`document.querySelector('[data-titlebar-settings]').click()`); await pause(1500);
  await run(`const s=document.querySelector('[data-setting="language"]');s.value=${JSON.stringify(value)};s.dispatchEvent(new Event('change',{bubbles:true}))`);
  await pause(2500); await picture(`nastroiki-${value}.png`); await check('settings');
  console.log('Settings page:', (await text()).split('\n').slice(0, 8).join(' | '));
}
if (step === 'play') {
  console.log('sent', await run(`const {createBridge}=await import('./bridge.js');return createBridge().wallpaper('applyAll',{id:'included-aurora'})`));
  await pause(12000);
  const state = await run(`return new Promise(done=>{const w=window.chrome.webview;const f=e=>{const m=typeof e.data==='string'?JSON.parse(e.data):e.data;if(m.type==='wallpaper-state'){w.removeEventListener('message',f);done(m.displays.map(d=>d.state+' '+d.error+' '+d.wallpaperId).join('; ')+' player='+m.playerAvailable+' error='+m.error)}};w.addEventListener('message',f);import('./bridge.js').then(({createBridge})=>createBridge().wallpaper('snapshot'));setTimeout(()=>done('no answer'),8000)})`);
  console.log('Playback:', state);
}
if (step === 'steam-empty') {
  // The step before may have left a settings page open: go back to the tabs.
  for (let i = 0; i < 8 && !await run(`return !!document.querySelector('[data-view="wallpaperSteam"]')`); ++i) {
    await run(`document.querySelector('.settings-side-nav__back,[data-action="back"],[data-back]')?.click()`); await pause(700);
  }
  await run(`document.querySelector('[data-view="wallpaperSteam"]').click()`);
  await pause(1500); await picture('steam-pusto.png');
  if (!/Подпишитесь/.test(await text())) throw new Error('No hint on the empty Steam page');
}
// The Steam page is open and the first wallpapers have just been downloaded.
if (step === 'steam') {
  const cards = () => run(`return [...document.querySelectorAll('[data-wallpaper-id^="steam-"]')].map(card=>[card.dataset.wallpaperId,card.querySelector('.CardTitle').innerText,card.querySelector('img')?.naturalWidth||0].join(' / '))`);
  let found = [];
  for (let i = 0; i < 20 && (found.length < 4 || found.some(card => card.endsWith('/ 0'))); ++i) { await pause(1000); found = await cards(); }
  await picture('steam.png');
  console.log('Steam:', found.join('; '));
  await run(`document.querySelector('[data-wallpaper-id="steam-111"]').click()`); // The film starts by itself.
  await pause(6000);
  const film = await run(`const v=document.querySelector('.wallpaper-preview-video');return v.videoWidth+'x'+v.videoHeight+' at '+v.currentTime.toFixed(1)+' s'`);
  await picture('steam-prosmotr.png');
  console.log('Preview:', film);
  // Every state is kept: the next command clears the error of the one before.
  await run(`window.__seen=[];const started=Date.now();
    window.chrome.webview.addEventListener('message',e=>{const m=typeof e.data==='string'?JSON.parse(e.data):e.data;if(m.type!=='wallpaper-state')return;
      const line=m.displays.map(d=>d.state+' '+d.wallpaperId+' '+d.error).join('; ')+' error='+m.error;
      if(window.__seen.at(-1)?.line!==line)window.__seen.push({line,at:((Date.now()-started)/1000).toFixed(1)})});
    const {createBridge}=await import('./bridge.js');return createBridge().wallpaper('applyAll',{id:'steam-111'})`);
  let state = '';
  for (let i = 0; i < 45 && !/playing steam-111/.test(state); ++i) {
    await pause(1000);
    state = await run(`return window.__seen.map(x=>x.at+' s: '+x.line).join(' | ')`);
  }
  console.log('Playback from Steam:', state);
  // One change of wallpaper after another, as when choosing.
  const changes = [];
  for (let i = 0; i < 12; ++i) {
    const id = ['included-silk', 'steam-222', 'included-snow', 'steam-111'][i % 4];
    await run(`window.__seen.length=0;const {createBridge}=await import('./bridge.js');return createBridge().wallpaper('applyAll',{id:'${id}'})`);
    const from = Date.now();
    let now = '';
    while (Date.now() - from < 30000 && !now.includes('playing ' + id) && !/error=\w/.test(now)) {
      await pause(250);
      now = await run(`return window.__seen.map(x=>x.line).join(' | ')`);
    }
    changes.push(now.includes('playing ' + id) ? ((Date.now() - from) / 1000).toFixed(1) : `FAILED ${id}: ${now}`);
  }
  console.log('Changes:', changes.join(', '));
  if (changes.some(change => change.startsWith('FAILED'))) throw new Error('The wallpaper does not always change');
  if (found.length !== 4) throw new Error('Steam wallpapers are not listed');
  if (found.some(card => card.endsWith('/ 0'))) throw new Error('No pictures on the Steam cards');
  if (film.startsWith('0x')) throw new Error('The preview does not play');
  if (!/playing steam-111/.test(state)) throw new Error('The Steam wallpaper does not play');
}
// Scenes, web pages and the wallpaper for music: another program draws them.
const apply = async (id, action = 'applyAll', values = {id}, wanted = 'playing') => {
  await run(`window.__seen=[];window.__watch??=window.chrome.webview.addEventListener('message',e=>{const m=typeof e.data==='string'?JSON.parse(e.data):e.data;if(m.type==='wallpaper-state')window.__seen.push(m.displays.map(d=>d.state+' '+d.wallpaperId+' '+d.error).join('; ')+' error='+m.error)})||1;
    const {createBridge}=await import('./bridge.js');return createBridge().wallpaper(${JSON.stringify(action)},${JSON.stringify(values)})`);
  const from = Date.now();
  let now = '';
  while (Date.now() - from < 45000 && !now.includes(`${wanted} ${id}`)) { await pause(250); now = await run(`return window.__seen.join(' | ')`); }
  console.log(`${action} ${id}: ${((Date.now() - from) / 1000).toFixed(1)} s: ${now}`);
  if (!now.includes(`${wanted} ${id}`)) throw new Error(`${id} is not ${wanted}`);
};
if (['steam-701', 'steam-702', 'now-playing'].includes(step)) await apply(step);
if (step === 'scene-pause') {
  const display = await run(`return new Promise(done=>{const w=window.chrome.webview;const f=e=>{const m=typeof e.data==='string'?JSON.parse(e.data):e.data;if(m.type==='wallpaper-state'){w.removeEventListener('message',f);done(m.displays[0].id)}};w.addEventListener('message',f);import('./bridge.js').then(({createBridge})=>createBridge().wallpaper('snapshot'))})`);
  await apply('now-playing', 'pause', {display}, 'paused');
  await apply('now-playing', 'resume', {display});
  await apply('now-playing', 'volume', {display, value: 40}); await pause(5000);
  await apply('included-aurora'); await apply('steam-702'); await apply('included-dunes'); await apply('now-playing');
}
// A real site in a window of the program: one wallpaper is downloaded with the
// site's own button and has to appear in "My wallpapers".
if (step === 'site') {
  for (let i = 0; i < 8 && !await run(`return !!document.querySelector('[data-view="wallpaperOfficial"]')`); ++i) {
    await run(`document.querySelector('.settings-side-nav__back,[data-action="back"],[data-back]')?.click()`); await pause(700);
  }
  const count = async () => {
    await run(`document.querySelector('[data-view="wallpaperLocal"]').click()`); await pause(1500);
    return run(`return [...document.querySelectorAll('[data-wallpaper-source="local"] .CardTitle')].map(e=>e.innerText)`);
  };
  const before = await count();
  await run(`document.querySelector('[data-view="wallpaperOfficial"]').click()`); await pause(2500);
  await picture('katalog.png'); await check('the catalog');
  await run(`document.querySelector('[data-wallpaper-action="openMotionBgs"]').click()`);
  let target = null;
  for (let i = 0; i < 40 && !target; ++i) {
    await pause(1000);
    target = (await (await fetch('http://127.0.0.1:9222/json')).json()).find(item => item.type === 'page' && item.url.startsWith('https://motionbgs.com'));
  }
  if (!target) throw new Error('The window with the site did not open');
  const site = new WebSocket(target.webSocketDebuggerUrl);
  await new Promise((done, fail) => { site.onopen = done; site.onerror = fail; });
  const replies = new Map(); let number = 0;
  site.onmessage = event => { const m = JSON.parse(event.data); replies.get(m.id)?.(m); replies.delete(m.id); };
  const there = (method, params) => new Promise(done => { const id = ++number; replies.set(id, done); site.send(JSON.stringify({id, method, params})); });
  const ask = async expression => (await there('Runtime.evaluate', {expression, returnByValue: true, userGesture: true})).result?.result?.value;
  const shot = async name => writeFileSync(join(folder, name), Buffer.from((await there('Page.captureScreenshot', {format: 'png'})).result.data, 'base64'));
  await pause(8000);
  console.log('Site:', await ask('location.href+" | "+document.title'));
  await shot('sait.png');
  // A download the page itself makes: the file lands in the library with a picture, whatever the site thinks of us.
  const film = readFileSync(new URL('./small.mp4', import.meta.url)).toString('base64');
  await ask(`(()=>{const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([Uint8Array.from(atob('${film}'),c=>c.charCodeAt(0))],{type:'video/mp4'}));a.download='My own film.mp4';document.documentElement.append(a);a.click()})()`);
  let own = '';
  for (let i = 0; i < 30 && !own; ++i) {
    await pause(1000); await count();
    own = await run(`const c=[...document.querySelectorAll('[data-wallpaper-source="local"]')].find(e=>/My own film/.test(e.innerText));c?.scrollIntoView();await new Promise(r=>setTimeout(r,700));const i=c?.querySelector('img');if(${i}===29)return c?(i?'img '+i.src+' '+i.complete+' '+i.naturalWidth:'no img'):'no card';return i?.complete&&i.naturalWidth?i.naturalWidth+'x'+i.naturalHeight:''`);
  }
  console.log('Own video, picture:', own); await picture('svoe-video.png');
  if (!/^\d+x\d+$/.test(own)) throw new Error('A downloaded video has no picture in the library');
  // The site sometimes asks this rented computer to prove that it is a person. That says nothing about the program.
  if (/just a moment/i.test(await ask('document.title'))) { console.log('The site did not let the check in'); site.close(); socket.onclose = null; process.exit(0); }
  // Leaving the site is refused, a wallpaper of the site opens.
  await ask(`location.href='https://example.com/'`); await pause(3000);
  const stayed = await ask('location.host');
  await ask(`[...document.querySelectorAll('a[href]')].find(a=>/^\\/[a-z0-9-]+$/.test(a.getAttribute('href'))&&a.querySelector('img')).click()`); await pause(6000);
  console.log('Wallpaper:', await ask('location.href+" | "+document.title'), '| stayed on', stayed);
  await shot('sait-oboi.png');
  console.log('Button:', await ask(`(()=>{const a=document.querySelector('a[href*="/dl/hd"]');a.click();return a.innerText})()`));
  let after = before;
  for (let i = 0; i < 40 && after.length <= before.length; ++i) { await pause(2000); after = await count(); }
  site.close();
  await picture('posle-saita.png');
  console.log('Added:', after.filter(title => !before.includes(title)).join(', '));
  if (stayed !== 'motionbgs.com') throw new Error('The window left the site');
  if (after.length <= before.length) throw new Error('The downloaded wallpaper is not in the library');
}
if (step === 'my-wallpapers') {
  const view = await run(`return document.querySelector('.module-tab.active')?.dataset.view||''`);
  if (view !== 'wallpaperLocal') throw new Error(`The button opened ${view || 'nothing'}`);
}
if (step === 'widgets') {
  for (const scope of ['dynamicIsland', 'dock', 'clock', 'calendar', 'weather', 'todayTodo', 'performance', 'countdown', 'pomodoro'])
    { console.log(scope, await send(scope, 'enabled', true)); await pause(1200); }
  console.log('city', await send('weather', 'city', 'geo-532096'));
  for (const scope of ['todayTodo', 'performance', 'countdown', 'pomodoro']) { await send(scope, 'enabled', false); await pause(500); }
  await pause(20000);
  console.log('Weather:', await run(`return new Promise(done=>{const w=window.chrome.webview;const f=e=>{const m=typeof e.data==='string'?JSON.parse(e.data):e.data;if(m.type==='weather-state'){w.removeEventListener('message',f);done(JSON.stringify(m).slice(0,600))}};w.addEventListener('message',f);import('./bridge.js').then(({createBridge})=>createBridge().send('weather','refresh'));setTimeout(()=>done('no answer'),8000)})`));
}
if (step === 'pages') {
  const names = ['icons','tools','taskbar','dock','dynamicIsland','widgets','clock','calendar','weather','todayTodo','performance','music','pomodoro','moments','countdown','spectrum','organizer'];
  for (const name of names) {
    await run(`document.querySelector('[data-view="desktopBeauty"]')?.click()`); await pause(500);
    if (!await run(`return !!document.querySelector('[data-open="${name}"]')`)) { await run(`document.querySelector('[data-open="widgets"]')?.click()`); await pause(500); }
    await run(`document.querySelector('[data-open="${name}"]')?.click()`); await pause(900);
    await check(name);
    if (['weather', 'dynamicIsland', 'dock', 'tools'].includes(name)) await picture(`ekran-${name}.png`);
    await run(`(document.querySelector('.settings-side-nav__back,[data-action="back"],[data-back]'))?.click()`); await pause(500);
  }
  console.log('Pages have no foreign text');
}
// What the program says about the tools after a command.
const tools = (...parts) => run(`return new Promise(done=>{const w=window.chrome.webview;let last='no answer';w.addEventListener('message',e=>{const m=typeof e.data==='string'?JSON.parse(e.data):e.data;if(m.type==='tools-state')last=m});
  import('./bridge.js').then(({createBridge})=>{const b=createBridge();if(!b.tools(...${JSON.stringify(parts)}))last='refused'});setTimeout(()=>done(last),2500)})`);
if (step === 'tools-on') {
  const claude = await tools('claude', {value: true}); console.log('Tools:', JSON.stringify(claude));
  if (claude.claude !== 'on' || claude.error) throw new Error('Claude Code was not connected');
  for (const [key, value] of [['github', 'KhaysK'], ['screenTime', true], ['githubWidget', true], ['dockTint', true]]) {
    const state = await tools('set', {key, value}); if (state.error || (state.on?.[key] ?? state[key]) !== value) throw new Error(`${key}: ${JSON.stringify(state)}`);
  }
  await run(`document.querySelector('[data-view="desktopBeauty"]')?.click()`); await pause(500);
  await run(`document.querySelector('[data-open="tools"]')?.click()`); await pause(900);
  await picture('ekran-tools.png'); await run(`document.querySelector('.settings-body')?.lastElementChild?.scrollIntoView()`); await pause(400); await picture('ekran-tools-2.png');
  await run(`document.querySelector('[data-tab="details"]')?.click()`); await pause(400); await picture('ekran-tools-3.png'); await check('tools');
}
const want = (state, what, ok) => { if (state.error || !ok) throw new Error(`${what}: ${JSON.stringify(state)}`); };
if (step === 'tools-more') {
  let state = await tools('codex', {value: true}); want(state, 'codex', state.codex === 'on');
  state = await tools('phrase', {key: ';zz', text: 'Hello {date}\nsecond line', old: ''}); want(state, 'phrase', state.phrases.length === 1);
  state = await tools('set', {key: 'clockDay', value: 'included-dunes'}); state = await tools('set', {key: 'clockNight', value: 'included-dunes'});
  state = await tools('set', {key: 'wallpaperClock', value: true}); want(state, 'clock', state.on.wallpaperClock); await pause(4000);
  state = await tools('set', {key: 'wallpaperClock', value: false});
  state = await tools('set', {key: 'formulaWidget', value: true}); want(state, 'formula', state.formulaWidget);
  await run(`document.querySelector('[data-view="desktopBeauty"]')?.click()`); await pause(500); await run(`document.querySelector('[data-open="tools"]')?.click()`); await pause(900);
  for (const tab of ['phrases', 'workspaces']) { await run(`document.querySelector('[data-tab="${tab}"]')?.click()`); await pause(500); await picture(`ekran-tools-${tab}.png`); }
}
if (step === 'set-save') { const state = await tools('workspaceSave', {name: 'Desk'}); want(state, 'workspace', state.workspaces.length === 1); console.log('Workspace:', JSON.stringify(state.workspaces)); }
if (step === 'set-open') { const {workspaces} = await tools('phraseRemove', {key: 'none'}); want({}, 'nothing remembered', workspaces?.length === 1); await tools('workspaceOpen', {id: workspaces[0].id}); }
if (step === 'tools-island') { console.log(await send('dynamicIsland', 'expand')); await pause(3000); }
if (step === 'tools-off') {
  const state = await tools('claude', {value: false}); console.log('Tools:', JSON.stringify(state));
  if (state.claude !== 'off' || state.error) throw new Error('Claude Code was not disconnected');
}
socket.onclose = null;
socket.close();
