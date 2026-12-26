import test from 'node:test';
import assert from 'node:assert/strict';
import {wallpaperCollection} from '../wallpapers.js';
import {initialState, reduce, wallpaperListSource} from '../state.js';
import {library} from '../pages.js';

const item = (id, extra = {}) => ({id, title: id, kind: 'video', thumbnail: '', url: 'https://lume-wallpaper.local/a.mp4', bytes: 1, missing: false, ...extra});
const open = (steam, items = []) => {
  const state = reduce(initialState(), {type: 'navigate', view: 'wallpaperSteam'});
  return {...state, wallpaper: {...state.wallpaper, steam, library: items}};
};
test('wallpapers from Steam have a tab of their own', () => {
  const state = open({status: 'ready', other: 2}, [item('custom-1'), item('steam-1', {steam: true})]);
  assert.equal(wallpaperListSource(state.view), 'steam');
  assert.deepEqual(wallpaperCollection(state).items.map(entry => entry.id), ['steam-1']);
  assert.deepEqual(wallpaperCollection({...state, view: 'wallpaperLocal'}).items.map(entry => entry.id), ['custom-1']);
  const page = library(state);
  assert.match(page, /data-wallpaper-id="steam-1" data-wallpaper-source="local"/);
  assert.match(page, /Не показаны: 2/);
});
test('the empty tab says what is missing', () => {
  assert.match(library(open({status: 'noSteam', other: 0})), /Установите Steam/);
  assert.match(library(open({status: 'noEngine', other: 0})), /купил Wallpaper Engine/);
  assert.match(library(open({status: 'ready', other: 0})), /Подпишитесь на обои/);
});
test('the catalog starts with the free sites', () => {
  const state = {...open({status: 'noSteam', other: 0}), view: 'wallpaperOfficial'};
  const actions = page => [...page.matchAll(/data-wallpaper-action="(open\w+)"/g)].map(match => match[1]);
  for (const catalogStatus of ['idle', 'loading', 'ready', 'failed'])
    assert.deepEqual(actions(library({...state, wallpaper: {...state.wallpaper, catalogStatus}})), ['openMotionBgs', 'openWallhaven']);
});
test('scenes are not called pictures and the one for music stays', () => {
  const state = open({status: 'ready', other: 0}, [item('steam-1', {steam: true, scene: true, kind: 'image'}), item('now-playing', {scene: true, kind: 'image'})]);
  assert.match(library(state), /Живые/);
  assert.doesNotMatch(library(state), /Картинка/);
  assert.deepEqual(wallpaperCollection({...state, view: 'wallpaperLocal'}).items.map(entry => entry.id), ['now-playing']);
});
