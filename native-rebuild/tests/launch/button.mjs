// Presses the buttons on the page "About", as a person does. Called by button.ps1.
import {writeFileSync} from 'node:fs';
const [step, folder, wanted] = process.argv.slice(2);
const pause = ms => new Promise(done => setTimeout(done, ms));
let page;
for (let i = 0; i < 60 && !page; ++i) {
  try { page = (await (await fetch('http://127.0.0.1:9222/json')).json()).find(x => x.type === 'page' && /index\.html/.test(x.url)); } catch { /* not yet */ }
  if (!page) await pause(1000);
}
if (!page) { console.error('No page'); process.exit(1); }
const socket = new WebSocket(page.webSocketDebuggerUrl);
await new Promise((done, fail) => { socket.onopen = done; socket.onerror = fail; });
let next = 0, installing = false; const waiting = new Map();
socket.onclose = () => { console.log('The program closed its window'); process.exit(installing ? 0 : 1); };
socket.onmessage = e => { const m = JSON.parse(e.data); waiting.get(m.id)?.(m); waiting.delete(m.id); };
const call = (method, params = {}) => new Promise(done => { const id = ++next; waiting.set(id, m => done(m.result)); socket.send(JSON.stringify({id, method, params})); });
const run = async code => (await call('Runtime.evaluate', {expression: `(async()=>{${code}})()`, awaitPromise: true, returnByValue: true}))?.result?.value;
const picture = async name => writeFileSync(`${folder}/${name}.png`, Buffer.from((await call('Page.captureScreenshot', {format: 'png'})).data, 'base64'));
const status = () => run(`return document.querySelector('[data-update-status]')?.innerText+' '+(document.querySelector('[data-update-progress]')?.value??'')`);
const button = action => `document.querySelector('[data-settings-action="${action}"]')`;
await run(`document.querySelector('[data-titlebar-settings]').click()`); await pause(1500);
await run(`document.querySelector('button[data-settings-section="about"]').click()`); await pause(1000);
const about = await run(`return document.body.innerText.match(/1\\.1\\.7\\.\\d+/)?.[0]`); console.log('Version on the page:', about);
if (step === 'version') { await picture('obnovlenie-posle'); process.exit(about === wanted ? 0 : 1); }
await run(`${button('checkUpdate')}.click()`);
const ready = () => run(`const b=${button('downloadUpdate')};return !b.hidden&&!b.disabled&&getComputedStyle(b).display!=='none'`);
for (let i = 0; i < 40 && !await ready(); ++i) await pause(500);
await pause(1500); console.log('After the check:', await status()); await picture('obnovlenie-est');
if (!await ready()) process.exit(1);
await run(`${button('downloadUpdate')}.click()`);
let last = '';
for (let i = 0; i < 600; ++i) {
  const now = await status();
  if (now !== last) { last = now; if (/Ставим|Installing/.test(now)) installing = true; if (i % 10 === 0 || installing) console.log(now); }
  if (i === 6) await picture('obnovlenie-idet');
  if (/Не удалось|Could not|failed/i.test(now)) { console.error('Failed:', now); process.exit(1); }
  await pause(500);
}
process.exit(1);
