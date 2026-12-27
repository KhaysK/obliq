import test from 'node:test';
import assert from 'node:assert/strict';
import {existsSync,readFileSync} from 'node:fs';
import {toneColour,toneText,validTheme,wholeThemes} from '../themes.js';
const read=path=>readFileSync(new URL(`../../${path}`,import.meta.url),'utf8');
test('the program and this window know the same themes',()=>{
  const names=read('core/theme/names.h').match(/kWhole\[\]\{([^}]+)\}/)[1].match(/"[^"]+"/g).map(name=>name.slice(1,-1));
  assert.deepEqual([...names].sort(),wholeThemes.map(theme=>theme.id).sort());
  const native=read('platform/windows/widget_ui/themes.cpp');
  for(const theme of wholeThemes) {
    assert.ok(native.includes(`"${theme.id}"`),theme.id);
    assert.ok(existsSync(new URL(`../assets/themes/${theme.id}.webp`,import.meta.url)),theme.id);
    assert.ok(validTheme(theme.id));
  }
  assert.ok(validTheme('dark-violet')&&!validTheme('no-such-theme'));
});
test('words stay readable on every panel, card and filled button',()=>{
  const part=v=>{v/=255;return v<=.04045?v/12.92:((v+.055)/1.055)**2.4;};
  const light=hex=>{const [r,g,b]=[1,3,5].map(i=>part(parseInt(hex.slice(i,i+2),16)));return .2126*r+.7152*g+.0722*b;};
  const contrast=(a,b)=>{const [x,y]=[light(a),light(b)].sort((p,q)=>q-p);return (x+.05)/(y+.05);};
  for(const theme of wholeThemes) {
    assert.ok(contrast(theme.ink,theme.panel)>=4.5,`${theme.id} panel`);
    assert.ok(contrast(theme.ink,theme.card)>=4.5,`${theme.id} card`);
    assert.ok(contrast(theme.onAccent,theme.accent)>=2.5,`${theme.id} accent ${contrast(theme.onAccent,theme.accent)}`);
  }
});
test('meaningful colours and shadows keep their colour',()=>{
  const race=wholeThemes.find(theme=>theme.id==='race');
  assert.deepEqual(toneColour([255,69,58],1,race),[255,69,58]);
  assert.deepEqual(toneColour([0,0,0],.4,race),[0,0,0]);
  assert.equal(toneText('color: #ffffff; margin: 1px;',race),'color: rgba(232, 237, 247, 1); margin: 1px;');
});
