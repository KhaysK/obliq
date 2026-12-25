import {getLanguage} from './localization.js';

export const isGeoWeatherCity = value => typeof value === 'string' && /^geo-[1-9][0-9]{0,9}$/.test(value);

// The directory file: {countries:{CODE:[russian,english]}, cities:[[id,russian,english,CODE],...]}.
const text = value => typeof value === 'string' && value.length > 0;
const validCountry = value => Array.isArray(value) && value.length === 2 && value.every(text);
export function parseWeatherLocations(data) {
  if (!data || typeof data.countries !== 'object' || !Array.isArray(data.cities)) throw new Error('Invalid weather city directory');
  const countries = new Map(Object.entries(data.countries).filter(([, names]) => validCountry(names)));
  const cities = data.cities.filter(row => Array.isArray(row) && row.length === 4 && isGeoWeatherCity(row[0]) &&
    row.every(text) && countries.has(row[3]));
  return {countries, cities};
}

let locations;
export function loadWeatherLocations() {
  if (!locations) {
    locations = fetch(new URL('./assets/weather/locations.json', import.meta.url))
      .then(response => {
        if (!response.ok) throw new Error('Weather city directory unavailable');
        return response.json();
      })
      .then(parseWeatherLocations)
      .catch(error => {
        locations = undefined;
        throw error;
      });
  }
  return locations;
}

const nameIndex = () => getLanguage() === 'en' ? 1 : 0;
export const cityName = row => row[1 + nameIndex()];
export const countryName = (directory, code) => directory.countries.get(code)?.[nameIndex()] || '';
export const cityLabel = (directory, row) => cityName(row) + ' · ' + countryName(directory, row[3]);

const catalogs = new WeakMap();
export function weatherLocationCatalog(directory) {
  const language = getLanguage();
  const cached = catalogs.get(directory);
  if (cached?.language === language) return cached;
  const compare = new Intl.Collator(language).compare;
  const groups = new Map(), byId = new Map();
  for (const row of directory.cities) {
    byId.set(row[0], row);
    if (!groups.has(row[3])) groups.set(row[3], []);
    groups.get(row[3]).push(row);
  }
  for (const rows of groups.values()) rows.sort((a, b) => compare(cityName(a), cityName(b)));
  const catalog = {
    language,
    countries: [...groups.keys()].map(code => [code, countryName(directory, code)]).sort((a, b) => compare(a[1], b[1])),
    cities: code => groups.get(code) || [],
    locate: id => byId.get(id),
  };
  catalogs.set(directory, catalog);
  return catalog;
}

const normalize = value => value.normalize('NFKD').replace(/\p{M}/gu, '').toLowerCase();
const compact = value => value.replace(/[\s·,/'’-]+/g, '');
const searchIndices = new WeakMap();

function indexLocations(directory) {
  let index = searchIndices.get(directory);
  if (!index) {
    index = directory.cities.map(row => {
      const names = [row[1], row[2]].map(normalize);
      const countries = directory.countries.get(row[3]).map(normalize);
      return {row, names, variants: [...names, ...countries].map(compact)};
    });
    searchIndices.set(directory, index);
  }
  return index;
}

// Finds cities by the start or any part of a Russian or English name; extra
// words may name the country: "лондон канада".
export function findWeatherLocations(directory, query) {
  const queryText = normalize(query.trim());
  const words = queryText.split(/[\s,·]+/).map(compact).filter(Boolean);
  if (!words.length) return [];
  const groups = [[], [], [], []];
  for (const {row, names, variants} of indexLocations(directory)) {
    if (!words.every(word => variants.some(candidate => candidate.includes(word)))) continue;
    const group = names.includes(queryText) ? 0
      : names.some(name => name.startsWith(queryText)) ? 1
        : names.some(name => compact(name).includes(words[0])) ? 2 : 3;
    if (groups[group].length < 12) groups[group].push(row);
  }
  return groups.flat().slice(0, 12);
}
