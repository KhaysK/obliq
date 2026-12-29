import test from 'node:test';
import assert from 'node:assert/strict';
import {readdirSync,readFileSync} from 'node:fs';
import {join} from 'node:path';
import {fileURLToPath} from 'node:url';

const root = fileURLToPath(new URL('../..', import.meta.url));
const skip = /(^|\/)(build|vendor|node_modules)(\/|$)/;
function* files(folder) {
  for (const entry of readdirSync(join(root, folder), {withFileTypes: true})) {
    const path = folder + '/' + entry.name;
    if (skip.test(path)) continue;
    if (entry.isDirectory()) yield* files(path);
    else if (/\.(m?js|css|html|json|cpp|h|inc|rc|cmake|md|ps1|in|manifest)$/.test(entry.name)) yield path;
  }
}
// The program is in Russian and English only. One parser still knows the
// credit lines ("composed by") of song files that come from outside.
const allowed = new Set(['core/music/music_online_lyrics.cpp', 'tests/unit/music_online_lyrics_test.cpp']);
// Answers of music services that are compared, never shown.
const service = /^platform\/windows\/(music_online_provider|music_providers\/(kugou|qq)_account)\.cpp$/;
test('no Chinese text in the program', () => {
  const found = [];
  for (const folder of ['ui', 'apps', 'core', 'platform', 'cmake', 'packaging', 'tests'])
    for (const path of files(folder)) {
      if (allowed.has(path)) continue;
      const text = readFileSync(join(root, path), 'utf8');
      // One caption hid from this check as the bytes of its letters: "\\xe5\\x90\\xaf".
      if (!service.test(path) && /\\xe[4-9]\\x[89ab][0-9a-f]\\x[89ab][0-9a-f]/i.test(text)) found.push(`${path}: bytes`);
      if (/[\u3000-\u303f\u3400-\u9fff\uff00-\uffef]/.test(text) || /\\u[4-9][0-9a-f]{3}/i.test(text.replace(/\\u9fff|\\u4e00/gi, ''))) found.push(path);
    }
  assert.deepEqual(found, []);
});
