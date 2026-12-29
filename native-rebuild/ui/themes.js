// Whole themes of the interface. The program draws its own windows from the same
// values (platform/windows/widget_ui/themes.cpp); here they colour this window.
export const usualThemes=['dark-violet','light-blue'];
const faces={material:'"Obliq Material"',race:'"Obliq Race Text"',mono:'"Obliq Mono"'};
// id, Russian name, English name, Russian and English note, panel, card, text, accent, text on the accent, corner, face
const rows=[
  ['material','Material','Material','Цвета берутся из ваших обоев','Takes its colours from your wallpaper','#141313','#201f20','#e6e1e1','#cbc4cb','#322f34',17,'material'],
  ['caelestia','Caelestia','Caelestia','Мягкие большие формы, цвета из обоев','Large soft shapes, colours from the wallpaper','#101217','#1c1f27','#dfe2ec','#aec6ff','#0f2f61',20,'material'],
  ['race','Гонка','Race','Командный мостик на гонках','A pit wall on race day','#050a1e','#0e1634','#e8edf7','#db0a40','#ffffff',0,'race'],
  ['tokyo-night','Tokyo Night','Tokyo Night','Ночной город','A city at night','#24283b','#343a52','#c0caf5','#7aa2f7','#24283b',12,'mono'],
  ['edge-runner','Edge Runner','Edge Runner','Чёрный с жёлтым, киберпанк','Black and yellow, cyberpunk','#000000','#1a1a1a','#ffffff','#fada16','#000000',4,'mono'],
  ['gruvbox','Gruvbox','Gruvbox','Тёплый и спокойный','Warm and calm','#282828','#3c3a36','#ebdbb2','#b5cc97','#282828',6,'mono'],
  ['mocha','Catppuccin Mocha','Catppuccin Mocha','Мягкие тона на тёмном','Soft tones on dark','#11111b','#242531','#cdd6f4','#b4befe','#11111b',12,'mono'],
  ['decay-green','Decay Green','Decay Green','Приглушённый зелёный','Muted green','#151720','#272932','#cbced3','#90ceaa','#151720',12,'mono'],
  ['synth-wave','Synth Wave','Synth Wave','Неон восьмидесятых','Neon of the eighties','#262335','#3c2c46','#ff7edb','#03edf9','#262335',4,'mono'],
  ['graphite','Graphite','Graphite','Только оттенки серого','Shades of grey only','#262626','#383838','#d9d9d9','#a6a6a6','#262626',2,'mono'],
  ['sakura','Sakura','Sakura','Светлая, розовая','Light and pink','#faf4ed','#eae4e1','#575279','#d7827e','#fffaf3',14,'mono'],
  ['andrea','Andrea','Andrea','Светлая, с чёткой чёрной тенью','Light, with a hard black shadow','#f5eee6','#e5ded6','#151515','#67d4f1','#151515',8,'mono'],
  ['z0mbi3','Z0mbi3','Z0mbi3','Тёмные карточки, сиреневый','Dark cards, lilac','#0d0f18','#131621','#a5b6cf','#c296eb','#0d0f18',6,'mono'],
  ['jan','Jan','Jan','Яркий неон','Bright neon','#070219','#140a33','#27fbfe','#fb007a','#ffffff',0,'mono'],
  ['h4ck3r','H4ck3r','H4ck3r','Зелёный терминал','A green terminal','#0c1018','#1b2333','#00fa5c','#76ea00','#0c1018',0,'mono'],
];
export const wholeThemes=rows.map(([id,ru,en,noteRu,noteEn,panel,card,ink,accent,onAccent,corner,face])=>({id,ru,en,noteRu,noteEn,panel,card,ink,accent,onAccent,corner,face}));
export const validTheme=id=>usualThemes.includes(id)||wholeThemes.some(theme=>theme.id===id);

const parse=hex=>{const v=hex.length<6?[...hex].map(c=>c+c).join(''):hex;return [0,2,4].map(i=>parseInt(v.slice(i,i+2),16));};
const mix=(a,b,part)=>a.map((v,i)=>Math.round(v*(1-part)+b[i]*part));
const light=([r,g,b])=>(r*.2126+g*.7152+b*.0722)/255;
// One colour written for the usual dark look, as the theme shows it.
export function toneColour(rgb,alpha,theme) {
  const panel=parse(theme.panel.slice(1)),card=parse(theme.card.slice(1)),ink=parse(theme.ink.slice(1)),accent=parse(theme.accent.slice(1));
  const max=Math.max(...rgb),min=Math.min(...rgb),spread=max-min,level=light(rgb);
  if(spread>=48) {
    const hue=max===rgb[0]?((rgb[1]-rgb[2])/spread*60+360)%360:max===rgb[1]?(rgb[2]-rgb[0])/spread*60+120:(rgb[0]-rgb[1])/spread*60+240;
    // Blue and violet are the accent of the usual look; other colours carry a meaning and stay.
    if(hue<195||hue>300)return rgb;
    return level<.12?mix(card,accent,.3):level>.75?mix(accent,ink,.35):accent;
  }
  if(alpha<1&&max===0)return rgb;
  const deep=mix(panel,light(panel)>.5?ink:[0,0,0],light(panel)>.5?.05:.25);
  if(level<=.07)return mix(deep,panel,level/.07);
  if(level<=.25)return mix(panel,card,(level-.07)/.18);
  return mix(card,ink,Math.min(1,(level-.25)/.6));
}
const colours=/#([0-9a-f]{8}|[0-9a-f]{6}|[0-9a-f]{3,4})\b|rgba?\(\s*(\d+)[\s,]+(\d+)[\s,]+(\d+)(?:\s*[,/]\s*([\d.]+)(%?))?\s*\)/gi;
export function toneText(css,theme) {
  return css.replace(colours,(whole,hex,r,g,b,a,percent)=>{
    let rgb,alpha=1;
    if(hex) {
      const full=hex.length<=4?[...hex].map(c=>c+c).join(''):hex;
      rgb=parse(full.slice(0,6));if(full.length===8)alpha=parseInt(full.slice(6),16)/255;
    } else {rgb=[r,g,b].map(Number);if(a!==undefined)alpha=Number(a)/(percent?100:1);}
    const out=toneColour(rgb,alpha,theme);
    return `rgba(${out.join(', ')}, ${Math.round(alpha*1000)/1000})`;
  });
}
// The sheets of this window are rewritten in place, so that every rule keeps its
// order and weight. The written text is kept, and the usual look gets it back.
const written=new Map();
const walk=(rules,visit)=>{for(const rule of rules){if(rule.style)visit(rule);if(rule.cssRules?.length)walk(rule.cssRules,visit);}};
export function applyTheme(id,doc=document) {
  const theme=wholeThemes.find(item=>item.id===id),root=doc.documentElement;
  if((root.dataset.wholeTheme||'')===(theme?.id||''))return;
  if(theme)root.dataset.wholeTheme=theme.id;else delete root.dataset.wholeTheme;
  const accentText=theme&&toneText('#7c5cff',theme);
  for(const sheet of doc.styleSheets) {
    if(sheet.ownerNode?.hasAttribute?.('data-theme-own'))continue;
    let rules;try{rules=sheet.cssRules;}catch{continue;}
    walk(rules,rule=>{
      if(!written.has(rule))written.set(rule,rule.style.cssText);
      const text=written.get(rule);
      if(!theme){if(rule.style.cssText!==text)rule.style.cssText=text;return;}
      let next=toneText(text,theme);
      // Dark shadows only smear dark words.
      if(light(parse(theme.panel.slice(1)))>.5)next=next.replace(/(^|[ ;])text-shadow:[^;]+;/,'$1');
      // White words on a filled button.
      const filled=/(?:^|[ ;])background(?:-color)?: ?([^;]+);/.exec(next)?.[1]||'';
      if(filled===accentText||/^var\(--[\w-]*(?:accent|selected)[\w-]*[,)]/.test(filled))
        next=/(^|[ ;])color:/.test(next)?next.replace(/(^|[ ;])color: ?[^;]+;/,`$1color: ${theme.onAccent};`):`${next} color: ${theme.onAccent};`;
      if(next!==rule.style.cssText)rule.style.cssText=next;
    });
  }
  root.style.setProperty('--theme-face',theme?faces[theme.face]:'');
  root.style.setProperty('--theme-corner',theme?`${theme.corner}px`:'');
}
