// Commands for the film about the program, one line of JSON each on the input:
// ["send","dock","enabled",true] ["wall","included-aurora"] ["tools","set",{...}]
// ["run","code"] ["wait",500]. The commands go through the settings page.
import {createInterface} from 'node:readline';
const pause = ms => new Promise(done => setTimeout(done, ms));
let page;
for (let i = 0; i < 60 && !page; ++i) {
  try { page = (await (await fetch('http://127.0.0.1:9222/json')).json()).find(x => x.type === 'page' && /index\.html/.test(x.url)); } catch { /* not yet */ }
  if (!page) await pause(500);
}
if (!page) throw new Error('The settings page did not open');
const socket = new WebSocket(page.webSocketDebuggerUrl);
await new Promise((done, fail) => { socket.onopen = done; socket.onerror = fail; });
let next = 0; const waiting = new Map();
socket.onmessage = e => { const m = JSON.parse(e.data); waiting.get(m.id)?.(m); waiting.delete(m.id); };
const run = async code => {
  const id = ++next;
  const m = await new Promise(done => { waiting.set(id, done); socket.send(JSON.stringify({id, method: 'Runtime.evaluate', params: {expression: `(async()=>{const {createBridge}=await import('./bridge.js');const b=createBridge();${code}})()`, awaitPromise: true, returnByValue: true}})); });
  return m.result?.exceptionDetails ? 'ERROR ' + (m.result.exceptionDetails.exception?.description ?? '') : m.result?.result?.value;
};
for await (const line of createInterface({input: process.stdin})) {
  if (!line.trim()) continue;
  const [what, ...rest] = JSON.parse(line.replace(/^\uFEFF/, ''));
  const said = what === 'wait' ? await pause(rest[0]) : what === 'run' ? await run(rest[0])
    : what === 'wall' ? await run(`return b.wallpaper('applyAll',{id:${JSON.stringify(rest[0])}})`)
    : what === 'tools' ? await run(`return b.tools(...${JSON.stringify(rest)})`)
    : await run(`return b.send(...${JSON.stringify(rest)})`);
  console.log(line.slice(0, 120), '->', said);
}
socket.close();
