import {escapeHTML as h} from './dom.js';
import {settingsFrame,settingsGroup,settingsSelect,syncSettingsSelect,settingsReset,syncSettingsControlBusy} from './settings-frame.js';
import {settingsWidgetSize,syncWidgetSize} from './settings-range.js';
import {glassSettingsSection} from './glass-settings.js';
import {getLanguage,t} from './localization.js';
import {cityLabel,cityName,findWeatherLocations,isGeoWeatherCity,loadWeatherLocations,weatherLocationCatalog} from './weather-location.js';

export const weatherStyles=()=>[['1',t('Стиль 1','Style 1')],['2',t('Стиль 2','Style 2')],['3',t('Стиль 3','Style 3')],['4',t('Стиль 4','Style 4')]];
const materials=()=>[['liquid-glass',t('Жидкое стекло','Liquid glass')],['frosted-glass',t('Матовое стекло','Frosted glass')],['acrylic',t('Акрил','Acrylic')],['none',t('Без эффекта','No material')]];
// Labels of cities already looked up, by language and city.
const cityLabels = new Map();
const labelKey = city => getLanguage() + ':' + city;
const currentCityLabel = city => isGeoWeatherCity(city)
  ? cityLabels.get(labelKey(city)) || t('Выбранный город','Selected city')
  : t('Автоматически','Automatic');
const locationOptions = new WeakMap();
const locationDrafts = new WeakMap();
const citySearch = disabled => '<div class="setting-row weather-city-search" data-weather-city-panel>'+
  '<label for="weather-city-search">'+t('Поиск города','Search cities')+'</label>'+
  '<div class="weather-city-search__controls">'+
    '<input type="search" class="setting-select-trigger" id="weather-city-search" data-weather-city-search maxlength="80" autocomplete="off" '+
      'aria-controls="weather-city-results" placeholder="'+h(t('Например, Дербент','For example, London'))+'" '+(disabled?'disabled':'')+'>'+
    '<p class="weather-city-search__hint" data-weather-city-feedback role="status" hidden></p>'+
    '<ul id="weather-city-results" class="weather-city-search__results" data-weather-city-results hidden></ul>'+
  '</div></div>';

function locationGroup(city,disabled) {
  return `<section class="settings-group" data-weather-location-group><div class="settings-group__body">
    <div class="setting-row"><label for="weather-location-mode">${t('Как определять место','Location mode')}</label>
      <select id="weather-location-mode" class="setting-select-trigger" data-weather-location="mode" ${disabled?'disabled':''}>
        <option value="auto" ${city==='auto'?'selected':''}>${t('Автоматически','Automatic location')}</option>
        <option value="manual" ${city!=='auto'?'selected':''}>${t('Выбрать вручную','Choose manually')}</option>
      </select>
    </div>
    <div data-weather-location-manual ${city==='auto'?'hidden':''}>
    <div class="setting-row"><label for="weather-country">${t('Страна','Country')}</label>
        <select id="weather-country" class="setting-select-trigger" data-weather-location="country" disabled></select></div>
      <div class="setting-row"><label for="weather-place">${t('Город','City')}</label>
        <select id="weather-place" class="setting-select-trigger" data-weather-location="city" disabled></select></div>
      <p class="weather-city-search__hint" data-weather-location-feedback role="status" hidden></p>
      ${citySearch(disabled)}
    </div>
  </div></section>`;
}

function syncLocationSelect(control, options, value, disabled) {
  const signature = JSON.stringify(options);
  if (control.dataset.options !== signature) {
    const fragment = control.ownerDocument.createDocumentFragment();
    for (const [key, label] of options) {
      const option = control.ownerDocument.createElement('option');
      option.value = key;
      option.textContent = label;
      fragment.append(option);
    }
    control.replaceChildren(fragment);
    control.dataset.options = signature;
  }
  control.value = value;
  syncSettingsControlBusy(control,disabled);
}

function updateLocationGroup(group,draft) {
  const {catalog,mode,country,city,busy} = draft;
  const picker = key => group.querySelector('[data-weather-location="'+key+'"]');
  picker('mode').value = mode;
  syncSettingsControlBusy(picker('mode'),busy);
  picker('mode').disabled=busy;
  group.querySelector('[data-weather-location-manual]').hidden = mode==='auto';
  if (mode==='auto') return;
  const countries = catalog?.countries || [];
  const cities = (catalog?.cities(country) || []).map(row=>[row[0],cityName(row)]);
  syncLocationSelect(picker('country'),[['',t('Выберите страну','Choose a country')],...countries],
    country,busy||!countries.length);
  syncLocationSelect(picker('city'),[['',t('Выберите город','Choose a city')],...cities],
    city,busy||!cities.length);
}

function restoreLocationDraft(draft) {
  const row = draft.catalog?.locate(draft.confirmed);
  draft.country = row?.[3] || '';
  draft.city = row?.[0] || '';
}

function loadLocationGroup(group,draft) {
  if (draft.catalog || draft.loading) return;
  const feedback = group.querySelector('[data-weather-location-feedback]');
  feedback.textContent = t('Загружаем список городов…','Loading city directory…');
  feedback.hidden = false;
  draft.loading = true;
  loadWeatherLocations().then(directory=>{
    draft.catalog = weatherLocationCatalog(directory);
    restoreLocationDraft(draft);
    if (group.isConnected) {
      feedback.hidden = true;
      updateLocationGroup(group,draft);
    }
  }).catch(()=>{
    if (group.isConnected) feedback.textContent = t('Не удалось загрузить список городов. Выберите ручной режим ещё раз.','Could not load the city directory. Select manual location again to retry.');
  }).finally(()=>{draft.loading=false;});
}

function syncLocationGroup(group,city,busy,status) {
  let draft = locationDrafts.get(group);
  if (!draft) {
    draft = {confirmed:city,mode:city==='auto'?'auto':'manual',country:'',city:'',busy};
    locationDrafts.set(group,draft);
  }
  if (draft.confirmed!==city || (draft.busy && !busy && ['error','unavailable'].includes(status))) {
    draft.confirmed = city;
    draft.mode = city==='auto'?'auto':'manual';
    restoreLocationDraft(draft);
  }
  draft.busy = busy;
  updateLocationGroup(group,draft);
  if (draft.mode==='manual') loadLocationGroup(group,draft);
}

export function selectWeatherLocation(target, state, request) {
  const key = target.dataset.weatherLocation;
  const group = target.closest('[data-weather-location-group]');
  if (!group) return;
  if (!locationDrafts.has(group)) syncLocationGroup(group,state.weather.city,false,state.weatherStatus);
  const draft = locationDrafts.get(group);
  if (target.disabled || draft.busy || state.weatherStatus==='saving') return;
  const value = target.value;
  if (key==='mode') {
    draft.mode = value;
    if (value==='auto') {
      if (draft.confirmed!=='auto') request('weather','city','auto');
    } else loadLocationGroup(group,draft);
  } else if (key==='country') {
    draft.country = value;
    draft.city = '';
  } else if (key==='city') {
    draft.city = value;
    if (isGeoWeatherCity(value) && value!==draft.confirmed) request('weather','city',value);
  }
  updateLocationGroup(group,draft);
}

export async function searchWeatherCities(input) {
  const panel = input.closest('[data-weather-city-panel]');
  if (!panel) return;
  const feedback = panel.querySelector('[data-weather-city-feedback]');
  const results = panel.querySelector('[data-weather-city-results]');
  const setFeedback = text => {
    feedback.textContent = text;
    feedback.hidden = !text;
  };
  const query = input.value.trim();
  const request = {};
  locationOptions.set(input, request);
  results.replaceChildren();
  results.hidden = true;
  if (!query || input.disabled || input.readOnly) { setFeedback(''); return; }
  const current = () => input.isConnected && locationOptions.get(input) === request;
  setFeedback(t('Загружаем список городов…','Loading city directory…'));
  try {
    const directory = await loadWeatherLocations();
    if (!current()) return;
    const matches = findWeatherLocations(directory, query);
    for (const row of matches) {
      const item = input.ownerDocument.createElement('li');
      const option = input.ownerDocument.createElement('button');
      option.type = 'button';
      option.dataset.action = 'weather-city-' + row[0];
      option.textContent = cityLabel(directory, row);
      option.disabled = input.disabled || input.readOnly;
      item.append(option);
      results.append(item);
      cityLabels.set(labelKey(row[0]), cityLabel(directory, row));
    }
    results.hidden = matches.length === 0;
    setFeedback(matches.length ? '' : t('Такого города нет','No matching cities'));
  } catch {
    if (current()) setFeedback(t('Не удалось загрузить список городов. Измените запрос.','Could not load the city directory. Edit your search to retry.'));
  }
}
const locationFailed=state=>state.weather.enabled&&state.weather.city==='auto'&&state.weatherData.error==='location';
const locationButton=(action,label,hidden=false,disabled=false)=>
  `<button type="button" class="settings-reset-button clock-position-button" data-action="${action}" ${hidden?'hidden':''} ${disabled?'disabled':''}>${h(label)}</button>`;
export function weatherStatus(state) {
  if(state.weatherStatus==='saving')return '';
  if(state.weatherStatus==='loading')return t('Загружаем настройки...','Loading settings...');
  if(state.weatherStatus==='unavailable')return t('Нет связи с программой. Настройки не сохранены.','Desktop host disconnected. Weather settings were not saved.');
  if(state.weatherStatus==='error')return {
    runtime:t('Не удалось запустить. Проверьте файлы программы.','Could not start the weather widget. Check the installation files.'),
    layer:t('Не удалось поместить виджет на рабочий стол. Возможно, мешает программа с правами администратора. Закройте её и попробуйте снова.','Could not place the weather widget on the desktop layer. A higher-privilege overlay may block it; close it and try again.'),
    save:t('Не удалось сохранить. Вернули прежние настройки. Попробуйте ещё раз.','Could not save weather settings. Previous settings restored. Please try again.'),
    rollback:t('Не удалось восстановить. Включите ещё раз.','Could not restore the weather widget. Enable it again.'),
  }[state.weatherError] || t('Не удалось загрузить настройки. Используются стандартные, они ещё не сохранены.','Could not load weather settings. Using defaults; not yet saved.');
  if(state.weatherLoadStatus==='recovered')return t('Настройки восстановлены из копии, но ещё не сохранены.','Weather settings restored from backup; not yet saved to the main configuration.');
  if(!state.weather.enabled)return '';
  if(state.weatherData.loading)return t('Загружаем погоду...','Fetching weather...');
  if(locationFailed(state))return state.weatherData.hasWeather?
    t('Не удалось определить место. Показана прошлая погода. Повторите или выберите город.','IP location failed. Showing the last weather. Retry or select a city.'):
    t('Не удалось определить место. Повторите или выберите город.','IP location failed. Retry or select a city.');
  if(state.weatherData.error)return state.weatherData.hasWeather?t('Не удалось обновить погоду. Показана прошлая.','Weather update failed. Showing the last available weather.'):t('Погода временно недоступна. Попробуйте позже.','Weather is temporarily unavailable. Refresh later.');
  if(state.weatherData.cacheWriteFailed)return t('Погода обновлена, но не сохранена.','Weather updated, but the local cache could not be saved.');
  if(state.weatherData.approximateLocation)return t('Город определён по IP. Если он неверный, выберите сами.','The current city is estimated from your IP. Select a city if it is incorrect.');
  if(state.weatherMaterialStatus==='transparent-fallback')return t('Используется совместимый эффект.','Using a compatible material.');
  return '';
}
export function weatherNotice(state,{previousStatus,hasInlineStatus=false}={}) {
  if(hasInlineStatus)return null;
  if(['error','unavailable','recovered'].includes(state.weatherStatus))return weatherStatus(state);
  if(state.weatherStatus==='saved'&&previousStatus==='saving')return t('Настройки погоды сохранены','Weather settings applied and saved');
  return null;
}
export function weatherPage(state,tab='settings') {
  const description=t('Текущая погода на рабочем столе.','Display current weather on your desktop.');
  const disabled=state.weatherStatus==='saving',p=state.weather;
  const failed=locationFailed(state);
  const body=tab==='settings'?
    `<div class="setting-row weather-location-current"><span class="setting-row__label">${t('Текущее место','Current location')}</span><span id="weather-city"><span>${h(currentCityLabel(p.city))}</span></span></div>`+
    locationGroup(p.city,disabled)+
    `<div class="setting-row" data-weather-location-recovery ${failed?'':'hidden'}><label>${t('Место по IP','IP location')}</label><div class="clock-position">${locationButton('weather-location-retry',t('Определить ещё раз','Retry location'),false,disabled||state.weatherData.loading)}</div></div>`+
    settingsGroup(
      `<div class="setting-row"><label for="weather-style">${t('Стиль','Style')}</label>${settingsSelect('weather-style',t('Стиль','Style'),p.style||'1',weatherStyles(),disabled)}</div>`+
      `<div class="setting-row">${settingsWidgetSize('weather-size',p.width??400,400,disabled,'weather')}</div>`+
      `<div class="setting-row"><label for="weather-material">${t('Эффект фона','Material')}</label>${settingsSelect('weather-material',t('Эффект фона','Material'),p.material,materials(),disabled)}</div>`,t('Внешний вид','Appearance'))+
    glassSettingsSection('weather')+
    `${settingsReset('weather-reset',disabled)}`:
    `<div class="settings-details"><h3>${t('О виджете','About this widget')}</h3><p>${h(description)}</p><p>${t('Виджет можно двигать, растягивать и закреплять. Город выбирается в меню по правой кнопке, F5 обновляет погоду.','Drag, resize or lock the widget. Right-click it to choose a city, or press F5 to refresh the weather.')}</p>`+
    `</div>`;
  return settingsFrame({title:t('Погода','Weather'),description,tab,body,status:weatherStatus(state),error:state.weatherStatus==='error',scope:'weather'});
}
export function syncWeatherControls(root,state) {
  const disabled=state.weatherStatus==='saving';
  root.querySelectorAll('[data-action="weather-toggle"]').forEach(button=>{
    button.classList.toggle('checked',state.weather.enabled);
    button.setAttribute('aria-checked',String(state.weather.enabled));button.disabled=disabled;
  });
  syncSettingsSelect(root,'weather-style',state.weather.style||'1',weatherStyles(),disabled);
  syncWidgetSize(root,'weather-size',state.weather.width??400,400,disabled);
  const city = state.weather.city;
  const cityTrigger = root.querySelector('#weather-city');
  if (cityTrigger) cityTrigger.querySelector('span').textContent=currentCityLabel(city);
  if (cityTrigger && isGeoWeatherCity(city) && !cityLabels.has(labelKey(city))) {
    loadWeatherLocations().then(directory => {
      const row = weatherLocationCatalog(directory).locate(city);
      if (!row || !cityTrigger.isConnected || cityTrigger.dataset.city !== city) return;
      const label = cityLabel(directory, row);
      cityLabels.set(labelKey(city), label);
      cityTrigger.querySelector('span').textContent = label;
    }).catch(() => {});
  }
  if (cityTrigger) cityTrigger.dataset.city = city;
  const location = root.querySelector('[data-weather-location-group]');
  if (location) syncLocationGroup(location,city,disabled,state.weatherStatus);
  const search = root.querySelector('[data-weather-city-search]');
  if (search) syncSettingsControlBusy(search,disabled);
  root.querySelectorAll('[data-weather-city-results] button').forEach(button => { button.disabled = disabled; });
  syncSettingsSelect(root,'weather-material',state.weather.material,materials(),disabled);
  const recovery=root.querySelector('[data-weather-location-recovery]');
  if(recovery) {
    recovery.hidden=!locationFailed(state);
    const retry=recovery.querySelector('[data-action="weather-location-retry"]');
    if(retry)retry.disabled=disabled||state.weatherData.loading;
  }
  const reset=root.querySelector('[data-action="weather-reset"]');if(reset)reset.disabled=disabled;
  const status=root.querySelector('[data-settings-scope="weather"] .status');
  if(status) {
    status.textContent=weatherStatus(state);status.hidden=!status.textContent;
    status.setAttribute('role',state.weatherStatus==='error'?'alert':'status');
    status.classList.toggle('error',state.weatherStatus==='error');
  }
}
