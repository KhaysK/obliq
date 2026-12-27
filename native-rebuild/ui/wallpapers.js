import {validWallpaperMediaUrl} from "./bridge.js";
import {t} from "./localization.js";

export const wallpaperPageSize = 36;

export const REFERENCE_HOME_WALLPAPER_ORDER = Object.freeze([
  "forest-2",
  "floating-in-space-by-visualdon",
  "gargantua-bgm",
  "the-dock",
  "mountain-landscape-and-house-art-wallpaper",
  "wavy-grass-4k60fps",
  "atlantic-ocean-4k",
  "girl-under-rain-4k",
  "ender-miles-morales-snow-time-wuhd-4k",
  "eb-sunflower-girl",
]);

const STATIC_ORIGIN = "https://static.lumedesktop.com";
const COS_ORIGIN = "https://lume-12345-1444884137.cos.ap-nanjing.myqcloud.com";
const MAX_WALLPAPER_ASSET_STATES = 256;
export const WALLPAPER_INITIAL_PRELOAD_COUNT = 8;
const wallpaperAssetStates = new Map();

function wallpaperAssetUrl(value) {
  if (!validWallpaperMediaUrl(value)) return "";
  try {
    return new URL(value).href;
  } catch {
    return "";
  }
}

function wallpaperAssetKey(value) {
  const href=wallpaperAssetUrl(value);
  if (!href) return "";
  const url=new URL(href);
  if ([STATIC_ORIGIN,COS_ORIGIN].includes(url.origin))
    return `${STATIC_ORIGIN}${url.pathname}${url.search}`;
  return href;
}

function wallpaperAssetBaseCandidates(value) {
  const href=wallpaperAssetUrl(value);
  if (!href) return [];
  const url=new URL(href);
  if (![STATIC_ORIGIN,COS_ORIGIN].includes(url.origin)) return [href];
  // CDN only: reading the COS bucket directly is billed as COS egress.
  return [`${STATIC_ORIGIN}${url.pathname}${url.search}`];
}

function wallpaperAssetState(key) {
  let state = wallpaperAssetStates.get(key);
  if (state) return state;
  if (wallpaperAssetStates.size >= MAX_WALLPAPER_ASSET_STATES)
    wallpaperAssetStates.delete(wallpaperAssetStates.keys().next().value);
  state = {preferred:"",failed:new Set()};
  wallpaperAssetStates.set(key, state);
  return state;
}

export function wallpaperAssetCandidates(value) {
  const key = wallpaperAssetKey(value);
  if (!key) return [];
  const state = wallpaperAssetStates.get(key);
  // A transient CDN failure must not blacklist a wallpaper for the session.
  // Individual surfaces own their bounded retries; reopening can try again.
  const candidates = wallpaperAssetBaseCandidates(key);
  if (state?.preferred && candidates.includes(state.preferred))
    return [state.preferred, ...candidates.filter(candidate => candidate !== state.preferred)];
  return candidates;
}

export function wallpaperAssetPreferredUrl(value) {
  return wallpaperAssetCandidates(value)[0] || "";
}

export function rememberWallpaperAssetSuccess(source, resolved) {
  const key = wallpaperAssetKey(source);
  const candidate = wallpaperAssetUrl(resolved);
  if (!key || !wallpaperAssetBaseCandidates(key).includes(candidate)) return;
  const state = wallpaperAssetState(key);
  state.preferred = candidate;
  state.failed.delete(candidate);
}

export function rememberWallpaperAssetFailure(source, resolved) {
  const key = wallpaperAssetKey(source);
  const candidate = wallpaperAssetUrl(resolved);
  if (!key || !wallpaperAssetBaseCandidates(key).includes(candidate)) return;
  const state = wallpaperAssetState(key);
  state.failed.add(candidate);
  if (state.preferred === candidate) state.preferred = "";
}

export function wallpaperAssetFallbackUrl(value) {
  return wallpaperAssetCandidates(value)[1] || "";
}

export function wallpaperHeroImageUrl(item) {
  if (!item) return "";
  const explicit=item.heroThumbnail || item.heroThumbnailUrl;
  if (validWallpaperMediaUrl(explicit)) return explicit;
  const thumbnail=validWallpaperMediaUrl(item.thumbnail) ? item.thumbnail : "";
  if (thumbnail) {
    const url=new URL(thumbnail);
    if (url.pathname.includes("/wallpapers/official/thumbnails/")) {
      url.pathname=url.pathname.replace("/wallpapers/official/thumbnails/","/wallpapers/official/hero-thumbnails/");
      return url.href;
    }
    return thumbnail;
  }
  return item.kind==="image" && validWallpaperMediaUrl(item.url) ? item.url : "";
}

export function wallpaperThumbnailUrl(item) {
  if (!item) return "";
  if (validWallpaperMediaUrl(item.thumbnail)) return item.thumbnail;
  return item.kind==="image" && validWallpaperMediaUrl(item.url) ? item.url : "";
}

// The home carousel is backed by the same official catalog as the library.
// Keep the official carousel order, then fill absent entries from the current
// directory. A static-only directory remains a valid offline fallback.
export function wallpaperHomeItems(state) {
  const catalog = Array.isArray(state?.wallpaper?.catalog) ? state.wallpaper.catalog : [];
  const videos = catalog.filter(item => item.kind === "video");
  const candidates=videos.length ? videos : catalog;
  const byId=new Map(candidates.map(item=>[item.id,item]));
  const selected=[];
  const selectedIds=new Set();
  const addById=id=>{
    const item=byId.get(id);
    if (!item || selectedIds.has(item.id)) return false;
    selected.push(item);
    selectedIds.add(item.id);
    return selected.length===10;
  };
  for (const id of REFERENCE_HOME_WALLPAPER_ORDER)
    if (addById(id)) return selected;
  const ranked=candidates.filter(item=>Number.isInteger(item.homeOrder)).sort((a,b)=>a.homeOrder-b.homeOrder);
  for (const item of ranked)
    if (addById(item.id)) return selected;
  for (const item of candidates)
    if (addById(item.id)) return selected;
  return selected;
}

export function wallpaperPreloadTargets(state) {
  const targets=[];
  const seen=new Set();
  const add=(item,kind,source)=>{
    if (!item || !source) return;
    const url=wallpaperAssetPreferredUrl(source);
    if (!url) return;
    const key=`${kind}:${source}`;
    if (seen.has(key)) return;
    seen.add(key);
    targets.push({kind,url,source});
  };
  if (state?.view==="home") {
    const items=wallpaperHomeItems(state);
    if (items.length) {
      const index=((state.slide % items.length)+items.length)%items.length;
      add(items[index],"hero",wallpaperHeroImageUrl(items[index]));
      if (items.length>1) add(items[(index+1)%items.length],"hero",
        wallpaperHeroImageUrl(items[(index+1)%items.length]));
    }
  } else if (state?.view==="wallpaperOfficial") {
    const collection=wallpaperCollection(state);
    for (const item of collection.items.slice(0,WALLPAPER_INITIAL_PRELOAD_COUNT))
      add(item,"thumbnail",wallpaperThumbnailUrl(item));
  }
  return targets;
}
export function wallpaperHomePreloadTargets(state){
  const items=wallpaperHomeItems(state),index=items.length?((state.slide%items.length)+items.length)%items.length:0;
  return items.map((_,offset)=>items[(index+offset)%items.length]).map(item=>{
    const source=wallpaperHeroImageUrl(item);return {kind:'hero',source,url:wallpaperAssetPreferredUrl(source)};
  }).filter(target=>target.url);
}

export function wallpaperCollection(state) {
  const source=state.view === "wallpaperOfficial" ? "official" : state.view === "wallpaperSteam" ? "steam" : "local";
  const filter=state.wallpaperBrowse[source];
  const all=source === "official" ? state.wallpaper.catalog :
    state.wallpaper.library.filter(item=>!!item.steam === (source === "steam"));
  const query=filter.query.trim().toLocaleLowerCase();
  const filtered=all.filter(item=>(filter.kind === "all" || item.kind === filter.kind) &&
    item.title.toLocaleLowerCase().includes(query));
  const pages=Math.max(1,Math.ceil(filtered.length/wallpaperPageSize));
  const page=Math.min(filter.page,pages);
  return {source,...filter,page,pages,total:filtered.length,
    items:filtered.slice((page-1)*wallpaperPageSize,page*wallpaperPageSize)};
}

export function selectedWallpaper(state) {
  const selection=state.wallpaperSelection;
  if (!selection || !["official","local"].includes(selection.source)) return null;
  const all=selection.source === "official" ? state.wallpaper.catalog : state.wallpaper.library;
  const item=all.find(entry=>entry.id === selection.id);
  if (!item) return null;
  const libraryItem=selection.source === "local" ? item :
    selection.source === "official" ? state.wallpaper.library.find(entry=>entry.id === item.libraryId) : null;
  const officialItem=selection.source==="official" ? item : selection.source==="local" && item.official!==false ?
    state.wallpaper.catalog.find(entry=>entry.libraryId===item.id || entry.id===item.id) : null;
  return {...item,
    thumbnail:item.thumbnail || officialItem?.thumbnail || "",
    heroThumbnail:item.heroThumbnail || officialItem?.heroThumbnail || "",
    source:selection.source,libraryItem:libraryItem || null,
    officialId:officialItem?.id || (item.official===true?item.id:""),
    width:item.width || officialItem?.width || 0,height:item.height || officialItem?.height || 0,
    missing:!!(item.missing || libraryItem?.missing)};
}

export function selectedWallpaperEngagement(state,item=selectedWallpaper(state)) {
  const engagement=state.wallpaperEngagement;
  return item?.officialId && engagement?.id===item.officialId ? engagement : null;
}

export function canLikeWallpaper(state,item=selectedWallpaper(state)) {
  const engagement=selectedWallpaperEngagement(state,item);
  return !!(engagement?.status==="ready" && !engagement.error && engagement.canLike && !engagement.busy &&
    state.wallpaper.status!=="busy" && !["loading","saving","unavailable"].includes(state.wallpaperStatus));
}

export function selectedWallpaperDisplay(state) {
  return state.wallpaper.displays.find(display=>display.id === state.wallpaperDisplay) || null;
}

export function wallpaperPages(page, total) {
  if (total <= 7) return Array.from({length:total},(_,index)=>index+1);
  const chosen=new Set([1,total,page-1,page,page+1]);
  if (page <= 3) [2,3,4,5].forEach(value=>chosen.add(value));
  if (page >= total-2) [total-4,total-3,total-2,total-1].forEach(value=>chosen.add(value));
  const numbers=[...chosen].filter(value=>value>=1 && value<=total).sort((a,b)=>a-b);
  return numbers.flatMap((value,index)=>index && value-numbers[index-1]>1 ? ["…",value] : [value]);
}

export function wallpaperBytes(value) {
  if (!value) return "";
  // Russian writes the fraction with a comma.
  const number=amount=>t(amount.toFixed(1).replace(".",","),amount.toFixed(1));
  if (value >= 1024*1024*1024) return `${number(value/(1024*1024*1024))} ${t('ГБ',"GB")}`;
  if (value >= 1024*1024) return `${number(value/(1024*1024))} ${t('МБ',"MB")}`;
  return `${Math.max(1,Math.round(value/1024))} ${t('КБ',"KB")}`;
}

export function wallpaperDownloadActive(state) {
  return !["loading","unavailable"].includes(state.wallpaperStatus) &&
    state.wallpaper.status==="busy" && state.wallpaper.download.status==="running";
}

export function wallpaperNotice(state) {
  const wallpaper=state.wallpaper;
  if (state.wallpaperStatus === "unavailable") return t('Нет связи с программой. Обои недоступны.',"Host disconnected. Wallpaper operations are unavailable.");
  if (wallpaper.loadStatus === "failed") return t('Не удалось загрузить обои. Попробуйте ещё раз.',"Could not load the wallpaper library. Please try again.");
  if (wallpaper.error) return wallpaperError(wallpaper.error);
  if (wallpaper.loadStatus === "recovered") return t('Список обоев восстановлен из копии.',"Wallpaper library restored from backup.");
  return "";
}

export function wallpaperEngagementError(error) {
  if (!error) return "";
  const code=typeof error==="string" ? error.replace(/^WALLPAPER_/,"") : "";
  switch (code) {
    case "STATS_UNAVAILABLE":
      return t('Статистика недоступна. Попробуйте позже.',"Statistics are unavailable. Please try again later.");
    case "LIKE_FAILED":
      return t('Не удалось поставить отметку. Попробуйте позже.',"Like operation failed. Please try again later.");
    case "AUTH_REQUIRED":
      return t('Войдите, чтобы отмечать понравившиеся обои',"Sign in to like wallpapers");
    case "DOWNLOAD_STATS_FAILED":
      return t('Обои скачаны, но счётчик скачиваний не обновился.',"Wallpaper downloaded, but recording the download count failed.");
    case "DOWNLOAD_STATS_QUOTA":
      return t('Обои скачаны, но счётчик не обновился из-за дневного предела сервера.',"Wallpaper downloaded, but recording the download count is limited by the server's daily quota.");
    default:
      return t('Сведения недоступны. Попробуйте позже.',"Engagement information is unavailable. Please try again later.");
  }
}

export function wallpaperError(error) {
  if (error==="WALLPAPER_CATALOG_CACHED") return "";
  const category=/^(video|image):/.exec(error);
  if (category) return `${category[1]==="video"?t('Живые обои: ',"Dynamic wallpapers: "):t('Обычные обои: ',"Static wallpapers: ")}${wallpaperError(error.slice(category[0].length))}`;
  const messages={
    "WALLPAPER_DOWNLOAD_QUOTA":t('Скачивания на сегодня закончились',"Today's download quota is used up"),
    "WALLPAPER_DOWNLOAD_QUEUE_FULL":t('В очереди слишком много обоев. Попробуйте чуть позже.',"Too many wallpapers are waiting to download. Try again shortly."),
    "WALLPAPER_DOWNLOAD_AUTHORIZATION":t('Не удалось проверить, сколько скачиваний осталось. Проверьте сеть.',"Could not verify the download allowance. Check your connection and retry."),
    "WALLPAPER_CATALOG_OFFLINE":t('Не удалось обновить каталог. Показываем сохранённый.',"Cannot update the official catalog. Showing cached wallpapers."),
    "WALLPAPER_CATALOG_CACHE_SAVE":t('Каталог обновлён, но не сохранён на компьютере.',"The official catalog was updated, but its local cache could not be saved."),
    "WALLPAPER_PLAYER_EXITED":t('Проигрыватель обоев неожиданно закрылся. Поставьте обои ещё раз.','The wallpaper player exited unexpectedly. Click "Apply" to try again.'),
    "WALLPAPER_RUNTIME_FAILED":t('Сбой обоев. Перезапустите программу.',"The wallpaper service failed. Restart the program."),
    "WALLPAPER_BUSY":t('Обрабатываем обои, подождите.',"Processing wallpaper. Please wait."),
    "WALLPAPER_SAVE_FAILED":t('Не удалось сохранить настройки обоев. Попробуйте ещё раз.',"Could not save wallpaper settings. Please try again."),
    "WALLPAPER_FAVORITES_LOAD":t('Не удалось загрузить отметки. Попробуйте ещё раз.',"Could not load local likes. Please try again."),
    "WALLPAPER_FAVORITES_SAVE":t('Не удалось сохранить отметки. Попробуйте ещё раз.',"Could not save local likes. Please try again."),
    "WALLPAPER_CATALOG_CONFLICT":t('Сведения об обоях изменились. Обновите каталог.',"Official wallpaper information has changed. Refresh the catalog and try again."),
    "WALLPAPER_MEDIA_IN_USE":t('Эти обои сейчас стоят. Сначала снимите их и закройте предпросмотр.',"This wallpaper is in use. Stop wallpaper playback and its preview first."),
    "WALLPAPER_FILE_BUSY":t('Файл обоев занят. Остановите обои и попробуйте снова.',"The wallpaper file is in use. Stop playback and try again."),
    "WALLPAPER_DISPLAY_MISSING":t('Выбранный экран отключился. Выберите экран заново.',"The selected display was disconnected. Select a display again."),
    "WALLPAPER_PLAYER_MISSING":t('Нет проигрывателя. Проверьте файлы программы.',"Player unavailable. Check the installation files."),
    "MPV_EXECUTABLE_NOT_FOUND":t('Нет проигрывателя. Проверьте файлы программы.',"Player unavailable. Check the installation files."),
    "WALLPAPER_FILE_MISSING":t('Файла нет. Добавьте или скачайте его снова.',"File missing. Import or download it again."),
    "WALLPAPER_IMPORT_MISSING":t('Файла нет. Выберите его снова.',"File missing. Select the file again."),
    "WALLPAPER_NOT_PLAYING":t('На этом экране обоев нет.',"No wallpaper is playing on the selected display."),
    "WALLPAPER_IMPORT_FORMAT":t('Такой формат обоев не поддерживается.',"This wallpaper format is not supported."),
    "WALLPAPER_IMPORT_LIMIT":t('За раз можно добавить до 32 файлов обоев.',"You can import up to 32 wallpaper files at a time."),
    "WALLPAPER_COMES_WITH_PROGRAM":t('Эти обои идут вместе с программой, их нельзя удалить.',"This wallpaper comes with the program and cannot be removed."),
    "WALLPAPER_SCENE_PLAYER_MISSING":t('Нет программы для сцен (папка wallpaper-runtime/scenes). Скачайте «Облик» заново.',"The scene player is missing (folder wallpaper-runtime/scenes). Download the program again."),
    "WALLPAPER_SCENE_FAILED":t('Эту сцену показать не получилось. Попробуйте другие обои.',"This scene could not be shown. Try another wallpaper."),
    "WALLPAPER_STEAM_ITEM":t('Эти обои хранит Steam. Чтобы убрать их, отпишитесь от них в Мастерской.',"Steam keeps this wallpaper. To remove it, unsubscribe from it in the Workshop."),
    "WALLPAPER_LIBRARY_NOT_FOUND":t('Этих обоев больше нет на компьютере. Выберите другие.',"This wallpaper is no longer on the computer. Choose another one."),
    "WALLPAPER_CANCELLED":t('Отменено.',"Operation cancelled."),
    "WALLPAPER_MEDIA_SERVER":t('Предпросмотр пока недоступен. Попробуйте ещё раз.',"Wallpaper preview is temporarily unavailable. Please try again."),
    "WALLPAPER_MEDIA_CAPABILITY":t('Файл обоев временно недоступен. Поставьте их ещё раз.',"Wallpaper media is temporarily unavailable. Apply it again."),
    "WALLPAPER_SYSTEM_EFFECTS_DISABLED":t('В проверочном режиме обои выключены.',"Desktop wallpapers are disabled in this validation environment."),
    "player-unavailable":t('Нет проигрывателя. Проверьте файлы программы.',"Player unavailable. Check the installation files."),
    "missing-player":t('Нет проигрывателя. Проверьте файлы программы.',"Player unavailable. Check the installation files."),
    "player-start":t('Не удалось запустить обои. Попробуйте ещё раз.',"Could not start the wallpaper. Please try again."),
    "missing":t('Файла нет. Добавьте его снова.',"File missing. Please import it again."),
    "missing-file":t('Файла нет. Добавьте его снова.',"File missing. Please import it again."),
    "download":t('Не удалось скачать. Попробуйте ещё раз.',"Download failed. Please try again."),
    "network":t('Нет сети. Попробуйте ещё раз.',"Network connection failed. Please try again."),
    "save":t('Не удалось сохранить настройки обоев. Попробуйте ещё раз.',"Could not save wallpaper settings. Please try again."),
    "load":t('Не удалось загрузить обои. Попробуйте ещё раз.',"Could not load the wallpaper library. Please try again."),
    "busy":t('Обрабатываем обои, подождите.',"Processing wallpaper. Please wait."),
    "unsupported":t('Такой формат обоев не поддерживается.',"This wallpaper format is not supported."),
    "import":t('Не удалось добавить. Проверьте файл.',"Import failed. Check the file and try again."),
    "cancelled":t('Скачивание отменено.',"Download cancelled."),
  };
  const code=error?.split(":",1)[0];
  if (messages[code]) return messages[code];
  if (/^WALLPAPER_HTTP_/.test(error)) return t('Каталог временно недоступен. Попробуйте позже.',"Official wallpapers are temporarily unavailable. Please try again later.");
  if (/^WALLPAPER_(PROTECTION_|PROTECTED_FILE_)/.test(error)) return t('Не удалось прочитать файл обоев. Скачайте его снова.',"Could not read the wallpaper file. Download it again.");
  if (/^WALLPAPER_IMPORT_/.test(error)) return t('Не удалось добавить. Проверьте файл.',"Import failed. Check the file and try again.");
  if (/^WALLPAPER_LIBRARY_/.test(error)) return t('Не получилось. Попробуйте ещё раз.',"Wallpaper library operation failed. Please try again.");
  if (/^WALLPAPER_(CATALOG_|DOWNLOAD_|CONTENT_)/.test(error)) return t('Не удалось загрузить каталог. Обновите и попробуйте снова.',"Could not load official wallpapers. Refresh and try again.");
  if (/^MPV_/.test(error)) return t('Обои остановились с ошибкой. Поставьте их ещё раз.',"Wallpaper playback failed. Apply the wallpaper again.");
  return messages[error] || (error ? t(`Ошибка обоев: ${error}`,`Wallpaper operation failed: ${error}`) : "");
}

// Playback intent belongs to the page. This controller owns only the current
// media source and decoder, which are released whenever the surface is hidden.
export function createWallpaperPreviewController({getVideo,getImage=()=>null,onChange=()=>{},onError=()=>{},timeoutMs=12000}) {
  let active=null,generation=0;
  const visible=surface=>surface.nativeVisible && surface.documentVisible && surface.view === "wallpaperDetail";
  function stop() {
    generation++;
    if (!active) return;
    const {element,kind,previousSrc,previousAssetSource,cancel}=active;
    active=null;
    cancel?.();
    if (kind==="video") {
      if(element.dataset)delete element.dataset.ready;
      element.pause();
      element.removeAttribute("src");
      element.load();
    } else {
      element.removeAttribute("src");
      if (previousSrc) element.setAttribute("src",previousSrc);
      if (element.dataset) {
        if (previousAssetSource) element.dataset.wallpaperAssetSource=previousAssetSource;
        else delete element.dataset.wallpaperAssetSource;
      }
    }
    onChange(false);
  }
  async function decodeImage(image) {
    if (typeof image.decode==="function") {
      await image.decode();
      return;
    }
    if (image.complete) return;
    await new Promise((resolve,reject)=>{
      const loaded=()=>{cleanup();resolve();};
      const failed=()=>{cleanup();reject(Error("image decode failed"));};
      const cleanup=()=>{
        image.removeEventListener?.("load",loaded);
        image.removeEventListener?.("error",failed);
      };
      image.addEventListener?.("load",loaded,{once:true});
      image.addEventListener?.("error",failed,{once:true});
    });
  }
  return {
    get playing() { return active?.playing===true; },
    async play(item,surface,{reportError=true}={}) {
      if (!visible(surface) || !["video","image"].includes(item?.kind) || item.missing ||
        !validWallpaperMediaUrl(item.url)) return false;
      stop();
      const kind=item.kind,element=kind==="video" ? getVideo() : getImage();
      if (!element) return false;
      const token=++generation;
      active={element,kind,id:item.id,previousSrc:element.getAttribute?.("src") || "",
        previousAssetSource:element.dataset?.wallpaperAssetSource || ""};
      if (kind==="image" && element.dataset) {
        if (item.assetSource) element.dataset.wallpaperAssetSource=item.assetSource;
        else delete element.dataset.wallpaperAssetSource;
      }
      element.src=item.url;
      if (kind==="video") {
        element.muted=true;
        element.loop=true;
      }
      let timer;
      try {
        const stopped=new Promise((_,reject)=>{
          active.cancel=()=>reject(Error("preview stopped"));
          // Video play() resolves once buffering permits playback. A slow CDN
          // must not turn that pending playback into a permanent preview error.
          // Navigation still cancels immediately, and media errors reject play().
          if(kind!=="video")timer=setTimeout(()=>reject(Error("preview timeout")),timeoutMs);
        });
        await Promise.race([kind==="video"?element.play():decodeImage(element),stopped]);
        if(token!==generation || active?.element!==element)return false;
        active.playing=true;
        if(kind==="video"&&element.dataset)element.dataset.ready="true";
        onChange(true);
        return true;
      } catch {
        if (token===generation) {
          stop();
          if (reportError) onError(t('Не удалось показать предпросмотр. Проверьте сеть или файл.',"Preview playback failed. Check the network or media file."));
        }
        return false;
      } finally {
        clearTimeout(timer);
        if(token===generation&&active)active.cancel=null;
      }
    },
    update(surface) {
      if (active && (!visible(surface) || active.id !== surface.id)) stop();
    },
    stop,
    dispose:stop,
  };
}
