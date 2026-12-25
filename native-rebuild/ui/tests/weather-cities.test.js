import test from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {setLanguage} from '../localization.js';
import {cityLabel,findWeatherLocations,parseWeatherLocations,weatherLocationCatalog} from '../weather-location.js';

const directory = parseWeatherLocations(JSON.parse(readFileSync(new URL('../assets/weather/locations.json', import.meta.url), 'utf8')));
const first = query => cityLabel(directory, findWeatherLocations(directory, query)[0]);

test('the city list is complete in both languages', () => {
  assert.ok(directory.cities.length > 6000 && directory.countries.size > 190);
  for (const row of directory.cities) assert.ok(!/[\u3400-\u9fff]/.test(row[1] + row[2]), row[0]);
  assert.ok(directory.cities.filter(row => row[3] === 'RU').every(row => /[а-яё]/i.test(row[1])));
});
test('cities are found by a Russian or English name, with a country when needed', () => {
  setLanguage('ru');
  assert.equal(first('махач'), 'Махачкала · Россия');
  assert.equal(first('derbent'), 'Дербент · Россия');
  assert.equal(first('Орел'), 'Орёл · Россия');
  assert.equal(first('лондон'), 'Лондон · Великобритания');
  setLanguage('en');
  assert.equal(first('лондон канада'), 'London · Canada');
  assert.deepEqual(findWeatherLocations(directory, 'xyzxyz'), []);
});
test('countries and cities are sorted for the selected language', () => {
  setLanguage('ru');
  const catalog = weatherLocationCatalog(directory);
  assert.equal(catalog.countries[0][1], 'Австралия');
  assert.equal(catalog.locate('geo-532096')[2], 'Makhachkala');
  assert.ok(catalog.cities('RU').length > 1000);
});
