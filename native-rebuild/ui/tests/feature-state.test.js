import test from 'node:test';
import assert from 'node:assert/strict';
import {initialIslandState,reduceIslandState} from '../island-state.js';
import {initialSystemFeatureState,reduceSystemFeatureState} from '../system-feature-state.js';
import {initialState,reduce,taskbarDisplayedPreferences} from '../state.js';

test('feature reducers work without navigation, wallpaper or another feature state',()=>{
  const island=initialIslandState();
  const requested=reduceIslandState(island,{type:'request',scope:'island-notifications',key:'set'});
  assert.equal(requested.islandNotificationsStatus,'saving');
  assert.equal(requested.islandNotifications,island.islandNotifications);
  assert.equal(Object.hasOwn(requested,'wallpaper'),false);
  const system=initialSystemFeatureState();
  const enabled=reduceSystemFeatureState(system,{type:'request',scope:'taskbar',key:'enabled',value:true});
  assert.equal(enabled.taskbar.enabled,false,'a request cannot overwrite host confirmation');
  assert.deepEqual(taskbarDisplayedPreferences(enabled),{...system.taskbar,enabled:true});
  assert.equal(Object.hasOwn(enabled,'dynamicIsland'),false);
});

test('unowned events and consumed stale messages have distinct routing results',()=>{
  const island=initialIslandState(),system=initialSystemFeatureState();
  for(const reducer of [reduceIslandState,reduceSystemFeatureState]) {
    assert.equal(reducer({}, {type:'navigate',view:'home'}),undefined);
    assert.equal(reducer({}, {type:'host',message:{type:'future-feature-state'}}),undefined);
  }
  assert.equal(reduceIslandState(island,{type:'host',message:{type:'island-notifications-state'}}),island);
  assert.equal(reduceSystemFeatureState({...system,taskbarRevision:3},
    {type:'host',message:{type:'taskbar-state',revision:2}}).taskbarRevision,3);
  const state=initialState();
  assert.equal(reduce(state,{type:'host',message:{type:'island-notifications-state'}}),state);
  assert.equal(reduce(state,{type:'host',message:{type:'future-feature-state'}}),state);
});

test('feature defaults do not share writable nested state between instances',()=>{
  const firstIsland=initialIslandState(),secondIsland=initialIslandState();
  firstIsland.dynamicIsland.screens.push(2);
  firstIsland.islandNotifications.preferences.messagesQQ=true;
  assert.deepEqual(secondIsland.dynamicIsland.screens,[1]);
  assert.equal(secondIsland.islandNotifications.preferences.messagesQQ,false);
  const firstSystem=initialSystemFeatureState(),secondSystem=initialSystemFeatureState();
  firstSystem.taskbar.enabled=true;
  assert.equal(secondSystem.taskbar.enabled,false);
});

test('global disconnect settles feature requests while retaining confirmed settings and navigation',()=>{
  let state=reduce(initialState(),{type:'navigate',view:'dynamicIsland'});
  state=reduce(state,{type:'request',scope:'taskbar',key:'enabled',value:true});
  state=reduce(state,{type:'request',scope:'island-notifications',key:'set'});
  const disconnected=reduce(state,{type:'unavailable',scope:'all'});
  for(const key of ['taskbarStatus','iconsStatus','minimizeStatus','dynamicIslandStatus','islandNotificationsStatus'])
    assert.equal(disconnected[key],'unavailable',key);
  assert.equal(disconnected.taskbarPending,null);
  assert.equal(disconnected.taskbarRequestRevision,null);
  assert.equal(disconnected.taskbar,state.taskbar);
  assert.equal(disconnected.islandNotifications,state.islandNotifications);
  assert.equal(disconnected.view,'dynamicIsland');
  assert.equal(disconnected.history,state.history);
  assert.equal(state.taskbarStatus,'saving','the input state remains unchanged');
});

import {initialTools,toolKeys,toolsAction,toolsPage,toolsSelect,validPhraseKey,validToolsCommand,validToolsState} from '../tools.js';
test('tools: the state of the program is checked, commands follow the switches',()=>{
  const {on,...rest}=initialTools();
  const message={version:1,type:'tools-state',...rest,on:{...on,search:true},enabled:true,running:true,error:''};
  assert.equal(validToolsState(message),true);
  for(const wrong of [{...message,extra:1},{...message,on:{}},{...message,engine:'x'},{...message,github:'a b'},{...message,error:'?'}])assert.equal(validToolsState(wrong),false);
  const state=reduceSystemFeatureState(initialSystemFeatureState(),{type:'host',message});
  assert.equal(state.toolsStatus,'idle');assert.equal(state.tools.on.search,true);
  const sent=[];const send=(action,fields)=>sent.push([action,fields]);
  assert.equal(toolsAction('tools-set-search',state,send),true);assert.equal(toolsAction('tools-claude',state,send),true);
  assert.equal(toolsAction('tools-toggle',state,send),false);assert.equal(toolsAction('dock-toggle',state,send),false);
  assert.deepEqual(sent,[['set',{key:'search',value:false}],['claude',{value:true}]]);
  for(const [action,fields] of sent)assert.equal(validToolsCommand(action,fields),true);
  assert.equal(validToolsCommand('set',{key:'github',value:'a/b'}),false);assert.equal(validToolsCommand('set',{key:'evil',value:true}),false);
  const tabs=['settings','agents','phrases','workspaces','details'].map(tab=>toolsPage(state,tab));
  for(const page of tabs)assert.match(page,/data-settings-scope="tools"/);
  for(const key of toolKeys)assert.match(tabs.join(''),new RegExp(`tools-set-${key}"`));
  // Phrases, workspaces and wallpapers by the clock.
  const full={...message,phrases:[{key:';a',text:'<b>'}],workspaces:[{id:'1',name:'Работа',closeOthers:true,wallpaper:'',programs:['A','A']}],clock:{day:'local-1',night:'',dayStart:0,nightStart:1439}};
  assert.equal(validToolsState(full),true);
  for(const wrong of [{...full,phrases:[{key:';a'}]},{...full,clock:{...full.clock,dayStart:1440}},{...full,workspaces:[{...full.workspaces[0],extra:1}]},{...full,micKeyChoice:'F5'}])assert.equal(validToolsState(wrong),false);
  const filled=reduceSystemFeatureState(initialSystemFeatureState(),{type:'host',message:full}),later=[];
  assert.match(toolsPage(filled,'phrases'),/&lt;b&gt;/);assert.match(toolsPage(filled,'workspaces'),/<label>A<\/label>/);assert.match(toolsPage(filled),/value="23:59"/);
  const add=(action,fields)=>later.push([action,fields]);
  for(const action of ['tools-phrase-remove-0','tools-work-open-0','tools-work-close-0','tools-work-save-0','tools-work-remove-0','tools-work-open-7','tools-codex'])assert.equal(toolsAction(action,filled,add),true);
  assert.equal(toolsSelect('tools-work-wallpaper-0','local-1',filled,add),true);assert.equal(toolsSelect('tools-clockNight','local-1',filled,add),true);assert.equal(toolsSelect('dock-x','1',filled,add),false);
  assert.deepEqual(later.map(([action])=>action),['phraseRemove','workspaceOpen','workspaceSet','workspaceSave','workspaceRemove','codex','workspaceSet','set']);
  for(const [action,fields] of later)assert.equal(validToolsCommand(action,fields),true,action);
  for(const [key,fine] of [[';адрес',true],['адрес',false],['!!',true],[';',false],['; a',false]])assert.equal(validPhraseKey(key),fine,key);
});
