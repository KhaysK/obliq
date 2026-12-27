import {settingsFrame, settingsSelect, syncSettingsControlBusy, syncSettingsSelect,settingsReset,settingsColor,syncSettingsColor,settingsGroup} from "./settings-frame.js";
import {settingsRange,syncSettingsRange} from "./settings-range.js";
import { t } from "./localization.js";
import {glassSettingsSection} from "./glass-settings.js";
const styles=()=>[["welfare",t('Стиль 1',"Style 1")],["mond",t('Стиль 2',"Style 2")],["insideDream",t('Стиль 3',"Style 3")],["simple",t('Стиль 4',"Style 4")],["largeDate",t('Стиль 5',"Style 5")],["analogClassic",t('Часы: классика',"Clock · Classic")],["digitalCard",t('Часы: цифровые',"Clock · Digital")],["analogMinimal",t('Часы: минимум',"Clock · Minimal")],["analogSquare",t('Часы: квадрат',"Clock · Square")],["cityCard",t('Часы: город',"Clock · City")]];
const cards=["analogClassic","digitalCard","analogMinimal","analogSquare","cityCard"];
const materials=()=>[["none",t('Без эффекта',"No material")],["liquid-glass",t('Жидкое стекло',"Liquid glass")],["frosted-glass",t('Матовое стекло',"Frosted glass")],["acrylic",t('Акрил',"Acrylic")]];
const materialRow=state=>`<div class="setting-row"><label for="clock-material">${t('Эффект фона',"Material")}</label>${settingsSelect("clock-material",t('Эффект фона',"Material"),state.clock.material??"none",materials(),state.status==="saving")}</div>`;
const clockColor=clock=>"#"+(clock.color??0xffffff).toString(16).padStart(6,"0");
const positionText=clock=>`X ${clock.x??0} · Y ${clock.y??0}`;
const cardSizeText=clock=>Number.isInteger(clock.width) && Number.isInteger(clock.height) ? `${clock.width} × ${clock.height}` : "";
// What the right-click menu used to hold: the size, the place and the colour.
function layoutRows(state) {
  const busy=state.status==="saving",clock=state.clock;
  const button=(action,label)=>`<button type="button" class="settings-reset-button clock-position-button" data-action="${action}" ${busy?"disabled":""}><span class="settings-reset-button__label">${label}</span></button>`;
  return settingsGroup(
    `<div class="setting-row">${settingsRange("clock-scale",t('Размер',"Size"),clock.scale??100,40,300,"%",busy,"clock","scale")}</div>`+
    `<div class="setting-row" data-clock-card-size${cards.includes(clock.style)?"":" hidden"}><div>${t('Размер карточки',"Card dimensions")}<p>${t('Тяните левый или правый край, чтобы изменить ширину, верхний или нижний — высоту.',"Drag the left or right edge to change the width, or the top or bottom edge to change the height.")}</p></div><output data-clock-card-dimensions>${cardSizeText(clock)}</output></div>`+
    `<div class="setting-row"><label>${t('Место',"Position")}</label><div class="clock-position"><span class="clock-position__value" data-clock-position>${positionText(clock)}</span>${button("clock-position",t('Ввести координаты',"Enter coordinates"))}${button("clock-center",t('По центру',"Center"))}${button("clock-centerHorizontal",t('По центру по ширине',"Center horizontally"))}</div></div>`+
    settingsColor("clock-color",t('Цвет виджета',"Component color"),clockColor(clock),busy),t('Размер и место',"Size and position"));
}
function clockStatus(state) {
  if(state.status === "error") return state.error === "runtime" ? t('Не удалось запустить часы. Проверьте шрифты и файлы программы.',"Could not start the desktop clock. Check the fonts and installation files.") : state.error === "rollback" ? t('Не удалось вернуть часы. Включите виджет снова.',"Could not restore the clock. Enable the widget again.") : t('Не удалось сохранить. Вернули прежние настройки. Попробуйте ещё раз.',"Could not save. Previous settings restored. Please try again.");
  return {loading:t('Загружаем настройки...',"Loading settings..."),unavailable:t('Нет связи с программой. Настройки не сохранены.',"Desktop host disconnected. Settings were not saved.")}[state.status] || "";
}
export function clockPage(state,tab="settings") {
  const description=t('Время на рабочем столе: пять стилей и пять карточек. В стилях 4 и 5 есть секунды, цвет можно поменять. В стиле 4 дата и день недели над временем, в стиле 5 дата под крупным временем.',"Display the time on your desktop in five styles and five card clocks. At 100% size, styles 1–5 are the same 400×190 strip as the weather widget. Styles 4 and 5 include seconds and default to white, with a customizable Widget color: style 4 places the date and weekday above the time, style 5 places the date below a large time display.");
  const body=tab === "settings" ? `<div class="setting-row"><label for="clock-style">${t('Стиль часов',"Clock style")}</label>${settingsSelect("clock-style",t('Стиль часов',"Clock style"),state.clock.style,styles(),state.status==="saving")}</div>${materialRow(state)}${layoutRows(state)}${glassSettingsSection("clock")}${settingsReset('reset',state.status==="saving",{currentStyle:true})}` : `<div class="settings-details"><h3>${t('О виджете',"About this widget")}</h3><p>${description}</p><p>${t('Виджет включается отдельно. Место запоминается после перетаскивания. При выходе из программы виджет закроется.',"Enable the widget independently. Its position is saved when dragged. The widget closes when you exit Obliq.")}</p></div>`;
  return settingsFrame({title:t('Часы',"Clock"),description,tab,body,status:clockStatus(state),error:state.status==="error",scope:"clock"});
}
export function updateClockPreview(host, style, now = new Date(), appearance = {}) {
  if (!host) return;
  const day = now.toLocaleDateString("en-US", { weekday: "long" }),
    month = now.toLocaleDateString("en-US", { month: "long" }),
    date = String(now.getDate()).padStart(2, "0");
  const time = `${String(now.getHours()).padStart(2, "0")}:${String(now.getMinutes()).padStart(2, "0")}`;
  host.className = "clock-preview " + style;
  host.classList.toggle("custom-color", !!appearance.customColor);
  host.style.setProperty("--clock-color", `#${(appearance.color ?? 0xffffff).toString(16).padStart(6,"0")}`);
  host.style.opacity = String((appearance.alpha ?? 255) / 255);
  if(cards.includes(style)) {
    host.innerHTML=`<div class="clock-time">${now.getHours()}:${String(now.getMinutes()).padStart(2,"0")}</div>`;
    return;
  }
  if(style === "simple" || style === "largeDate") {
    const weekday=["Вс","Пн","Вт","Ср","Чт","Пт","Сб"][now.getDay()];
    const dateText=style === "simple" ? `${now.getDate()}.${String(now.getMonth()+1).padStart(2,"0")} ${weekday}` :
      `${now.getFullYear()}.${String(now.getMonth()+1).padStart(2,"0")}.${date}`;
    host.innerHTML=`<div class="clock-date">${dateText}</div><div class="clock-time">${time}:${String(now.getSeconds()).padStart(2,"0")}</div>`;
    return;
  }
  const dateText =
    style === "welfare"
      ? `${date} ${month}`
      : style === "mond"
        ? `${date}  ${month},  ${now.getFullYear()}.`
        : `${date} ${month},${now.getFullYear()}.`;
  const timeText =
    style === "mond"
      ? `- ${time} -`
      : style === "insideDream"
        ? `${String(now.getHours() % 12 || 12).padStart(2, "0")}:${String(now.getMinutes()).padStart(2, "0")}|${now.getHours() < 12 ? "AM" : "PM"}`
        : time;
  host.innerHTML = `<div class="clock-day">${day}</div><div class="clock-time">${timeText}</div><div class="clock-date">${dateText}</div>`;
}

export function syncClockControls(root, state) {
  root.querySelectorAll('[data-action="toggle"]').forEach((button) => {
    button.classList.toggle("checked", state.clock.enabled);
    button.setAttribute("aria-checked", String(state.clock.enabled));
    button.disabled = state.status === "saving";
  });
  syncSettingsSelect(root,"clock-style",state.clock.style,styles(),state.status === "saving");
  syncSettingsSelect(root,"clock-material",state.clock.material??"none",materials(),state.status === "saving");
  const busy = state.status === "saving";
  syncSettingsRange(root,"clock-scale",state.clock.scale??100,40,300,"%",busy);
  const sizeRow=root.querySelector("[data-clock-card-size]");
  if (sizeRow) {
    sizeRow.hidden=!cards.includes(state.clock.style);
    sizeRow.querySelector("output").textContent=cardSizeText(state.clock);
  }
  const place = root.querySelector("[data-clock-position]"); if (place) place.textContent = positionText(state.clock);
  // Centring needs the clock on screen; the pickers only need the manager.
  for (const action of ["clock-position","clock-center","clock-centerHorizontal"]) {
    const control = root.querySelector(`[data-action="${action}"]`);
    if (control) control.disabled = busy || (action !== "clock-position" && !state.clock.running);
  }
  syncSettingsColor(root,"clock-color",clockColor(state.clock),busy);
  const reset = root.querySelector('[data-action="reset"]');
  if (reset) syncSettingsControlBusy(reset,state.status === "saving");
  const status = root.querySelector('[data-settings-scope="clock"] .status');
  if (status) {
    status.textContent = clockStatus(state);
    status.hidden = !status.textContent;
    status.setAttribute('role',state.status === 'error'?'alert':'status');
    status.classList.toggle("error", state.status === "error");
  }
  updateClockPreview(root.querySelector(".clock-preview"), state.clock.style, new Date(), state.clock);
}
