import {t} from './localization.js';
import {compactWidgetThumbnail,compactTimeReadings} from './compact-widget-thumbnails.js';
import {syncSettingsControlBusy} from './settings-frame.js';

// Numeric IDs match core/dynamic_island/compact_widgets.h and the native wire.
export const compactWidgets=[
  ['none','无','Нет','time','CircleOff'],
  ['lunar','农历','Лунная дата','time','Moon'],
  ['calendar','日历','Календарь','time','CalendarDays'],
  ['date','日期','Дата','time','CalendarRange'],
  ['weekday','星期','День недели','time','CalendarCheck'],
  ['clock','时钟','Часы','time','Clock3'],
  ['dayProgress','日进度','Прошло от дня','time','Gauge'],
  ['weekProgress','周进度','Прошло от недели','time','ChartNoAxesCombined'],
  ['monthProgress','月进度','Прошло от месяца','time','ChartNoAxesCombined'],
  ['quarterProgress','季进度','Прошло от квартала','time','ChartNoAxesCombined'],
  ['yearProgress','年进度','Прошло от года','time','ChartNoAxesCombined'],
  ['network','网速','Скорость сети','system','Network'],
  ['power','电源','Питание','system','Power'],
  ['battery','电量','Батарея','system','Battery'],
  ['cpu','处理器','Процессор','system','Cpu'],
  ['memory','内存','Память','system','MemoryStick'],
  ['disk','磁盘','Диск','system','HardDrive'],
  ['cpuMemory','处理器与内存','Процессор и память','system','Activity'],
  null, // Retired file tray: reserve wire ID 18 so later choices keep their IDs.
  ['weather','天气情况','Погода','weather','CloudSun'],
  ['temperatureRange','温度范围','Мин. и макс.','weather','Thermometer'],
  ['humidity','湿度','Влажность','weather','Droplets'],
  ['windSpeed','风速','Скорость ветра','weather','Wind'],
  ['windDirection','风向','Направление ветра','weather','Compass'],
  ['uv','紫外线','Ультрафиолет','weather','Sun'],
  ['sunriseSunset','日出日落','Восход и закат','weather','Sunrise'],
  ['pressure','气压','Давление','weather','Gauge'],
  ['temperature','实时温度','Температура','weather','Thermometer'],
  ['visibility','能见度','Видимость','weather','Eye'],
  ['feelsLike','体感温度','Ощущается как','weather','Thermometer'],
  ['precipitation','降水概率','Вероятность осадков','weather','CloudRain'],
];
const selectedWidget=(state,side)=>{
  const id=state.dynamicIsland[side+'Widget']??0;
  return compactWidgets[id]?id:0;
};
export function compactSelectionLabel(state){
  const side=state.islandCompactSide==='right'?'right':'left';
  const item=compactWidgets[selectedWidget(state,side)];
  return `${side==='left'?t('左侧','Слева'):t('右侧','Справа')} · ${t(item[1],item[2])}`;
}
function selectionHint(side){return side==='left'?t('点上方预览的右半边可切到右侧','Нажмите на правую половину, чтобы выбрать правую сторону'):
  t('点上方预览的左半边可切到左侧','Нажмите на левую половину, чтобы выбрать левую сторону');}
const snapshotReadings=state=>new Map([
  ...compactTimeReadings(state.islandCompactCapturedAt||Date.now()),...(state.islandCompactReadings||[]),
].map(row=>[row.id,row]));
export function compactWidgetPicker(state){
  const side=state.islandCompactSide==='right'?'right':'left';
  const selected=selectedWidget(state,side);
  const item=compactWidgets[selected]||compactWidgets[0];
  const readings=snapshotReadings(state);
  const groups=[['time',t('时间日期','Время и дата')],['system',t('系统','Система')],['weather',t('天气','Погода')]];
  return `<section class="island-compact-picker" aria-label="${t('收缩小组件','Мини-виджеты')}">
    <div class="island-compact-selection">
      <span data-island-selection-side>${side==='left'?t('左侧图标','Левый виджет'):t('右侧图标','Правый виджет')}</span>
      <div class="island-compact-selection__value">
        <span class="island-compact-selection__sample" data-island-selection-sample data-widget="${selected}" aria-hidden="true">${compactWidgetThumbnail(selected,readings.get(selected))}</span>
        <strong data-island-selection-name>${t(item[1],item[2])}</strong>
      </div>
      <span class="island-compact-selection__hint" data-island-selection-hint>${selectionHint(side)}</span>
    </div>
    ${groups.map(([group,label])=>`<div class="island-compact-picker__group"><h3>${label}</h3><div class="island-compact-picker__grid">${compactWidgets.map((item,id)=>{
      if(!item||item[3]!==group)return '';
      return `<button type="button" data-island-compact-widget="${id}" aria-pressed="${selected===id}" aria-label="${t(item[1],item[2])}">
        <span class="island-compact-picker__chip"><span class="island-compact-picker__sample" data-island-compact-sample="${id}">${compactWidgetThumbnail(id,readings.get(id))}</span><span class="island-widget-enable" data-island-compact-enable aria-hidden="true"><span></span></span></span>
        <span class="island-compact-picker__name">${t(item[1],item[2])}</span></button>`;
    }).join('')}</div></div>`).join('')}
  </section>`;
}
export function syncCompactWidgetPicker(root,state){
  const picker=root.querySelector('.island-compact-picker');if(!picker)return;
  const side=state.islandCompactSide==='right'?'right':'left',selected=selectedWidget(state,side);
  const readings=snapshotReadings(state);
  const updateSample=(sample,id)=>{
    const row=readings.get(id),key=JSON.stringify([id,row]);
    if(sample.dataset.reading===key)return;
    sample.innerHTML=compactWidgetThumbnail(id,row);sample.dataset.reading=key;
  };
  root.querySelectorAll('[data-island-compact-side]').forEach(button=>button.setAttribute('aria-pressed',String(button.dataset.islandCompactSide===side)));
  picker.querySelectorAll('[data-island-compact-widget]').forEach(button=>{
    const id=Number(button.dataset.islandCompactWidget);
    button.setAttribute('aria-pressed',String(selected===id));
    syncSettingsControlBusy(button,['loading','saving','unavailable'].includes(state.dynamicIslandStatus));
    button.toggleAttribute('data-island-pending',state.dynamicIslandStatus==='saving');
    updateSample(button.querySelector('[data-island-compact-sample]'),id);
  });
  const id=selected,item=compactWidgets[id];
  picker.querySelector('[data-island-selection-side]').textContent=side==='left'?t('左侧图标','Левый виджет'):t('右侧图标','Правый виджет');
  picker.querySelector('[data-island-selection-name]').textContent=t(item[1],item[2]);
  picker.querySelector('[data-island-selection-hint]').textContent=selectionHint(side);
  const sample=picker.querySelector('[data-island-selection-sample]');
  updateSample(sample,id);sample.dataset.widget=String(id);
}
