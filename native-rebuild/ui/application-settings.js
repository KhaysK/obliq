import {usualThemes,wholeThemes} from './themes.js';
import {titlebarBackIcon} from './dom.js';
import {syncSettingsControlBusy,syncSettingsPending} from './settings-frame.js';
import {mountAccount,LUME_LOGO,REFRESH_ICON} from './account.js';
import {validApplicationSettingsState} from './settings-account-protocol.js';
import {DIAGNOSTICS_ENABLED} from './diagnostics.js';
import {settingsRange} from './settings-range.js';
import {mountInterfaceScaleControl} from './interface-scale-control.js';

export {validApplicationSettingsState as isApplicationSettingsSnapshot};

const sections=['general','themes','performance','user',...(DIAGNOSTICS_ENABLED?['diagnostics']:[]),'support','about'];
const defaultPerformanceSettings={fullscreenBehavior:'pause',focusBehavior:'ignore',batteryBehavior:'ignore',
  powerSaverBehavior:'pause',remoteDesktopBehavior:'pause',restartAfterLockScreen:false,
  displayPausePolicy:'per-display',algorithm:'grid'};
const text={
  ru:{
    settings:'Настройки',categories:'Разделы настроек',back:'Назад',general:'Общие',themes:'Темы',themesDescription:'Тема меняет сразу всё: Dock, остров, виджеты, быстрые настройки и это окно.',themeUsual:'Обычная',themeUsualNote:'Стекло и ваши собственные настройки',performance:'Производительность',user:'Аккаунт',autostart:'Автозапуск',updateReminders:'Напоминать об обновлениях',diagnostics:'Диагностика',support:'Отчёт об ошибке',about:'О программе',agreement:'Соглашение',
    supportDescription:'Если виджет не появляется, пропал эффект стекла, барахлит панель задач, тормозят обои или программа падает, создайте отчёт. По нему можно найти причину.',
    supportPrivacy:'В отчёте есть сведения о системе и видеокарте, состояние функций, журналы и записи о сбоях. Паролей, данных входа и местоположения в нём нет. Он сохраняется на рабочем столе, и только вы решаете, кому его отправить.',
    supportCreate:'Создать отчёт',supportLogs:'Открыть папку журналов',supportWorking:'Создаём отчёт…',
    supportCopy:'Скопировать сведения',supportCopying:'Собираем сведения…',supportCopied:'Скопировано. Можно вставить в чат.',
    supportChecks:'Проверка при запуске',supportChecking:'Проверяем…',supportCheckOk:'В порядке',supportCheckProblem:'Проблема',supportCheckUnknown:'Неизвестно',supportFix:'Совет: ',
    supportHelp:'Решения смотрите здесь:',supportDocument:'Справка автора программы (на китайском)',
    supportDone:'Сохранено на рабочем столе: {file}.',supportFailed:'Не удалось создать отчёт: {error}',supportUnavailable:'Сейчас создать отчёт нельзя.',
    brandName:'Облик',copyrightOwn:'Облик © 2026 KhaysK',legal:'Лицензии',legalText:'«Облик» распространяется по лицензии GNU AGPL-3.0, без каких-либо гарантий. Его можно менять и передавать другим на тех же условиях.\n\nСделан на основе Lume, © 2026 LumeDesktop.\n\nТекст лицензии и список чужих частей: файлы LICENSE и THIRD-PARTY.md в папке программы.',language:'Язык',languageDescription:'Язык программы.',
    interfaceScale:'Размер текста и кнопок',interfaceScaleRatio:'Размер',
    interfaceScaleDescription:'Увеличьте, если текст в этом окне трудно читать. Обычный размер: 100%.',
    pauseWhenFullscreen:'Когда другая программа на весь экран',pauseWhenFocused:'Когда активна другая программа',pauseOnBattery:'При работе от батареи',
    pauseInPowerSaver:'При включённой экономии энергии',pauseInRemoteDesktop:'При удалённом рабочем столе',resumeAfterLock:'Возобновлять обои после разблокировки',
    displayPausePolicy:'Где ставить на паузу',pauseAlgorithm:'Как определять',pause:'Пауза',ignore:'Продолжать',
    perDisplay:'Для каждого экрана отдельно',allDisplays:'На всех экранах сразу',
    algorithmForeground:'Активная программа',algorithmAll:'Все программы',algorithmGrid:'По сетке',
    performanceDescription:'Как живые обои ведут себя при полноэкранных программах, работе от батареи и нескольких экранах.',
    autostartLabel:'Запускать вместе с Windows',
    dataFolder:'Папка с данными',dataFolderDescription:'После смены папки полностью закройте и снова откройте программу: настройки и задачи перенесутся.',
    dataFolderPending:'После полного перезапуска настройки и задачи перенесутся сюда: {path}',
    dataFolderCancel:'Чтобы отменить перенос, выберите текущую папку ещё раз.',
    'data-directory-invalid':'Выберите другую папку: не корень диска и не папку внутри или вокруг текущей.',
    'data-directory-unwritable':'В эту папку нельзя записывать. Выберите другую.',
    'data-directory-unavailable':'Папка с данными недоступна, пока используется запасная. Проверьте диск и полностью перезапустите программу.',
    'data-directory-conflict':'В этой папке уже есть такие данные. Выберите пустую.',
    'data-directory-save':'Не удалось сменить папку. Попробуйте ещё раз.',
    'data-move':'Перенос не удался, используется прежняя папка. Выберите папку заново.',
    wallpaperFolder:'Папка для обоев',wallpaperFolderDescription:'После перезапуска новые обои будут скачиваться сюда. Старые останутся на месте.',
    changeFolder:'Изменить…',
    autostartDescription:'Запускать программу при входе в Windows.',version:'Версия',checkUpdate:'Проверить обновления',
    downloadUpdate:'Обновить',installUpdate:'Установить',loading:'Загружаем настройки...',saving:'Сохраняем...',
    checking:'Проверяем обновления...',current:'Установлена последняя версия',available:'Есть новая версия:',
    incompatible:'Это обновление не подходит к вашей версии.',downloading:'Скачиваем обновление',
    ready:'Обновление скачано, можно устанавливать',installing:'Ставим. Программа закроется и откроется сама...',error:'Не удалось обновить. Попробуйте ещё раз.',
    save:'Не удалось сохранить. Вернули прежние настройки.',network:'Нет сети. Попробуйте ещё раз.',
    startupError:'Не удалось изменить автозапуск. Попробуйте ещё раз.',unavailable:'Нет связи с программой. Настройки не сохранены.',
    unsupported:'Сейчас это недоступно.',failure:'Не получилось. Попробуйте ещё раз.',
    readError:'Не удалось прочитать настройки. Попробуйте ещё раз.',balancedError:'Не удалось применить правила для обоев.',
    balancedRollback:'Не удалось вернуть правила для обоев.',performanceError:'Не удалось применить настройки производительности.',
    performanceRollback:'Не удалось вернуть настройки производительности.',startupRollback:'Не удалось вернуть автозапуск.',
    startupConflict:'В автозапуске уже есть запись от другой копии программы. Она не изменена.',
    updateDisabled:'В этой версии обновления не скачиваются.',
    updateInvalid:'Обновление не прошло проверку, установить его нельзя.',updateTimeout:'Проверка обновлений заняла слишком много времени. Попробуйте ещё раз.',
    updateCancelled:'Проверка отменена.',updateClosed:'Новых версий пока негде взять: страница программы закрыта для всех, кроме владельца.',updateFolder:'В папку с программой нельзя записывать. Перенесите её, например, в C:\\Obliq.',
    diagnosticDescription:'Программа сама записывает ошибки. При желании добавьте описание, потом скопируйте или сохраните сводку.',
    diagnosticPrivacy:'Записи хранятся только на этом компьютере и никуда не отправляются. Они не доказывают, что всё нарисовано на экране верно.',
    diagnosticSummary:'Описание проблемы (необязательно)',diagnosticSummaryPlaceholder:'Что вы увидели',
    diagnosticCopy:'Скопировать сводку',diagnosticExport:'Сохранить архив диагностики',
    diagnosticClear:'Очистить записи',diagnosticEvents:'Записано событий: {count}',diagnosticNative:'Диагностика программы: {status}',
    diagnosticMismatch:'Несоответствий: {count}',diagnosticFault:'Сбоев: {count}',
    diagnosticNativeReady:'Запись идёт',diagnosticNativeMemory:'Только до закрытия',diagnosticNativeUnavailable:'Недоступно',diagnosticNativeFailed:'Не удалось записать',
    diagnosticMismatchDetail:'{component}: должно быть {expected}, сейчас {actual}{reason}',
    diagnosticFaultDetail:'{component}: {code}{message}{count}',diagnosticReason:' ({reason})',diagnosticFaultMessage:' ({message})',diagnosticRepeat:'; повторов: {count}',
    diagnosticCopied:'Сводка скопирована.',
    diagnosticExported:'Архив сохранён.',diagnosticCleared:'Записи очищены.',
    diagnosticClearFailed:'Не удалось очистить записи. Попробуйте позже.',diagnosticClearConfirm:'Очистить описание и записи?',
  },
  en:{
    settings:'Settings',categories:'Settings categories',back:'Back',general:'General',themes:'Themes',themesDescription:'A theme changes everything at once: the Dock, the island, widgets, quick settings and this window.',themeUsual:'Usual',themeUsualNote:'Glass and your own settings',performance:'Performance',user:'User settings',autostart:'Startup',updateReminders:'Update reminders',diagnostics:'Diagnostics & maintenance',support:'Report a problem',about:'About',agreement:'User agreement',
    supportDescription:'If a component does not show, materials stop working, the taskbar misbehaves, the wallpaper stutters or Obliq crashes, create a diagnostic report and send it to us so the cause can be found directly.',
    supportPrivacy:'The report contains system and graphics information, component states, runtime logs and crash records. It never includes passwords, sign-in credentials or your location. It is saved on your desktop and you decide who receives it.',
    supportCreate:'Create diagnostic report',supportLogs:'Open log folder',supportWorking:'Creating the diagnostic report…',
    supportCopy:'Copy diagnostic info',supportCopying:'Collecting diagnostic info…',supportCopied:'Diagnostic info copied. Paste it into a comment or chat.',
    supportChecks:'Startup self-check',supportChecking:'Checking…',supportCheckOk:'OK',supportCheckProblem:'Problem',supportCheckUnknown:'Unknown',supportFix:'Suggestion: ',
    supportHelp:'For solutions, see',supportDocument:'Official bug troubleshooting guide',
    supportDone:'Saved to your desktop: {file}. Please send this file to us.',supportFailed:'Could not create the report: {error}',supportUnavailable:'The diagnostic report is not available right now.',
    brandName:'Obliq',copyrightOwn:'Obliq © 2026 KhaysK',legal:'Licenses',legalText:'Obliq is distributed under the GNU AGPL-3.0 license, with no warranty. You may change it and pass it on under the same terms.\n\nBased on Lume, © 2026 LumeDesktop.\n\nThe license text and the list of parts by others: the files LICENSE and THIRD-PARTY.md in the program folder.',language:'Language',languageDescription:'Choose the display language for Obliq.',
    interfaceScale:'Size of text and buttons',interfaceScaleRatio:'Size',
    interfaceScaleDescription:'Make it larger if the text in this window is hard to read. The usual size is 100%.',
    pauseWhenFullscreen:'When another app is fullscreen',pauseWhenFocused:'When another app is in focus',pauseOnBattery:'When running on battery',
    pauseInPowerSaver:'When Windows Energy Saver is on',pauseInRemoteDesktop:'When using Remote Desktop',resumeAfterLock:'Resume wallpaper after unlocking',
    displayPausePolicy:'Pause scope',pauseAlgorithm:'Pause algorithm',pause:'Pause wallpaper',ignore:'Keep playing',
    perDisplay:'Handle each display separately',allDisplays:'Pause all displays when any display triggers',
    algorithmForeground:'Foreground app',algorithmAll:'All apps',algorithmGrid:'Grid',
    performanceDescription:'Choose how dynamic wallpapers respond to fullscreen apps, system power state and multiple displays.',
    autostartLabel:'Start Obliq with Windows',
    dataFolder:'User data folder',dataFolderDescription:'After changing the folder, fully quit and restart Obliq to move your settings, tasks and related data.',
    dataFolderPending:'Once you fully quit and restart Obliq, your settings, tasks and related data will move to: {path}',
    dataFolderCancel:'Select the current folder again to cancel the move.',
    'data-directory-invalid':'Choose a valid folder other than a drive root, a parent of the current folder or a folder inside it.',
    'data-directory-unwritable':'Obliq cannot write to this folder. Choose a folder with write access.',
    'data-directory-unavailable':'Your configured data folder is temporarily unavailable. Obliq is using a fallback folder for this session. Check the original drive, then fully quit and restart Obliq.',
    'data-directory-conflict':'The destination already contains data with the same name. Choose an empty folder.',
    'data-directory-save':'Could not save the folder change. Please try again.',
    'data-move':'The move failed. Obliq is still using the original folder. Please choose a folder again.',
    wallpaperFolder:'Wallpaper folder',wallpaperFolderDescription:'After you restart Obliq, new wallpapers will download here. Existing wallpapers will stay where they are.',
    changeFolder:'Change…',
    autostartDescription:'Start Obliq automatically when you sign in to Windows.',version:'Version',checkUpdate:'Check for updates',
    downloadUpdate:'Update',installUpdate:'Install now',loading:'Loading settings...',saving:'Saving...',
    checking:'Checking for updates...',current:'You are up to date',available:'There is a new version:',
    incompatible:'This update is incompatible and cannot be installed directly.',downloading:'Downloading update',
    ready:'Update downloaded and ready to install',installing:'Installing. The program closes and opens again by itself...',error:'The update failed. Please try again.',
    save:'Could not save. Your previous settings have been restored.',network:'Network connection failed. Please try again.',
    startupError:'Could not save the startup setting. Please try again.',unavailable:'The host is disconnected. Settings were not saved.',
    unsupported:'This operation is currently unavailable.',failure:'The operation failed. Please try again.',
    readError:'Could not read the settings. Please try again.',balancedError:'Could not apply the wallpaper playback policy.',
    balancedRollback:'Could not restore the wallpaper playback policy.',performanceError:'Could not apply the performance settings.',
    performanceRollback:'Could not restore the performance settings.',startupRollback:'Could not restore the startup setting.',
    startupConflict:'A startup entry belongs to another installation or is unrecognized. It has not been changed.',
    updateDisabled:'Downloading and installing updates is not supported in this version.',
    updateInvalid:'Update verification failed. The update cannot be installed.',updateTimeout:'The update check timed out. Please try again.',
    updateCancelled:'Update check cancelled.',updateClosed:'There is nowhere to get new versions yet: the page of the program is open only to its owner.',updateFolder:'The folder of the program cannot be written to. Move it to C:\\Obliq, for example.',
    diagnosticDescription:'Obliq records module health and error states automatically. Add a note only if you want, then copy or export the redacted summary.',
    diagnosticPrivacy:'Runtime summaries are stored locally. You choose whether to share an export; nothing is uploaded automatically. Window and runtime state cannot prove every pixel is rendered correctly.',
    diagnosticSummary:'Additional description (optional)',diagnosticSummaryPlaceholder:'Add what you saw if you want to provide more context',
    diagnosticCopy:'Copy diagnostic summary',diagnosticExport:'Export diagnostic package',
    diagnosticClear:'Clear local records',diagnosticEvents:'{count} runtime events recorded',diagnosticNative:'Native diagnostics: {status}',
    diagnosticMismatch:'{count} effect mismatches detected',diagnosticFault:'{count} native faults detected',
    diagnosticNativeReady:'Recording normally',diagnosticNativeMemory:'Current process only',diagnosticNativeUnavailable:'Unavailable',diagnosticNativeFailed:'Local recording failed',
    diagnosticMismatchDetail:'{component}: expected {expected}, observed {actual}{reason}',
    diagnosticFaultDetail:'{component}: {code}{message}{count}',diagnosticReason:' ({reason})',diagnosticFaultMessage:' ({message})',diagnosticRepeat:'; repeated {count} times',
    diagnosticCopied:'Diagnostic summary copied. You can send it to the developer or AI.',
    diagnosticExported:'Diagnostic package exported.',diagnosticCleared:'Local diagnostic records cleared.',
    diagnosticClearFailed:'Native records could not be cleared. Try again later.',diagnosticClearConfirm:'Clear the issue note and runtime events?',
  },
};
const errorKeys={
  save:'save',storage:'save',language:'save','balanced-mode':'save','preferences-save':'save',
  'preferences-read':'readError','preferences-load':'readError','preferences-invalid':'readError','preferences-version':'readError','not-restored':'readError',
  autostart:'startupError',startup:'startupError','autostart-read':'startupError','autostart-write':'startupError',
  'autostart-command':'startupError','autostart-rollback':'startupRollback','balanced-runtime':'balancedError','balanced-rollback':'balancedRollback',
  'performance-runtime':'performanceError','performance-rollback':'performanceRollback',
  'autostart-conflict':'startupConflict',
  'startup-read':'startupError','startup-write':'startupError','startup-rollback':'startupRollback',
  network:'network','update-network':'network','update-offline':'network','update-http':'network',
  unavailable:'unavailable',unsupported:'unsupported','update-disabled':'updateDisabled','update-unavailable':'updateClosed','update-folder':'updateFolder','update-unpack':'updateInvalid','update-incompatible':'incompatible',
  'update-manifest':'updateInvalid','update-version':'updateInvalid','update-verification':'updateInvalid','update-tls':'updateInvalid',
  'update-response':'updateInvalid','update-too-large':'updateInvalid','update-redirect':'updateInvalid',
  'update-timeout':'updateTimeout','update-cancelled':'updateCancelled',
  'update-checksum':'updateInvalid','update-cache':'failure','update-installer':'failure','update-install-cancelled':'updateCancelled',
};
// Font Awesome icon paths.
const icon=(name,path,width=512)=>`<svg data-icon="${name}" viewBox="0 0 ${width} 512" aria-hidden="true"><path fill="currentColor" d="${path}"/></svg>`;
const sectionIcon={
  general:icon('sliders','M32 64C14.3 64 0 78.3 0 96s14.3 32 32 32l86.7 0c12.3 28.3 40.5 48 73.3 48s61-19.7 73.3-48L480 128c17.7 0 32-14.3 32-32s-14.3-32-32-32L265.3 64C253 35.7 224.8 16 192 16s-61 19.7-73.3 48L32 64zm0 160c-17.7 0-32 14.3-32 32s14.3 32 32 32l246.7 0c12.3 28.3 40.5 48 73.3 48s61-19.7 73.3-48l54.7 0c17.7 0 32-14.3 32-32s-14.3-32-32-32l-54.7 0c-12.3-28.3-40.5-48-73.3-48s-61 19.7-73.3 48L32 224zm0 160c-17.7 0-32 14.3-32 32s14.3 32 32 32l54.7 0c12.3 28.3 40.5 48 73.3 48s61-19.7 73.3-48L480 448c17.7 0 32-14.3 32-32s-14.3-32-32-32l-246.7 0c-12.3-28.3-40.5-48-73.3-48s-61 19.7-73.3 48L32 384z'),
  themes:icon('palette','M512 256c0 .9 0 1.800 0 2.700-.4 36.500-33.600 61.300-70.100 61.300L344 320c-26.500 0-48 21.500-48 48 0 3.400 .4 6.700 1 9.900 2.100 10.200 6.500 20 10.800 29.900 6.100 13.800 12.100 27.500 12.100 42 0 31.800-21.600 60.700-53.400 62-3.500 .1-7 .2-10.600 .2-141.400 0-256-114.600-256-256S114.600 0 256 0 512 114.600 512 256zM128 288a32 32 0 1 0-64 0 32 32 0 1 0 64 0zm0-96a32 32 0 1 0 0-64 32 32 0 1 0 0 64zM288 96a32 32 0 1 0-64 0 32 32 0 1 0 64 0zm96 96a32 32 0 1 0 0-64 32 32 0 1 0 0 64z'),
  performance:icon('gauge','M256 8C119 8 8 119 8 256c0 61.4 22.3 117.6 59.2 161.1 5.3 6.3 13.1 9.9 21.3 9.9h31.1c11.5 0 20.9-9.3 20.9-20.9 0-5.5-2.2-10.7-6-14.6C105.3 359.3 88 309.3 88 256c0-92.6 75.4-168 168-168s168 75.4 168 168c0 53.3-17.3 103.3-46.5 135.5-3.8 3.9-6 9.1-6 14.6 0 11.5 9.3 20.9 20.9 20.9h31.1c8.2 0 16-3.6 21.3-9.9C489.7 373.6 512 317.4 512 256 512 119 401 8 256 8zM224 288a64 64 0 1 0 64-64 64 64 0 0 0-64 64zm167.8-104.2a16 16 0 0 0-22.6 0l-46.3 46.3a80 80 0 0 1 22.6 22.6l46.3-46.3a16 16 0 0 0 0-22.6z'),
  user:icon('user-gear','M256.5 8a120 120 0 1 1 0 240 120 120 0 1 1 0-240zM226.7 304l59.4 0 1.5 0c-12.9 26.8-7.8 58.2 11.5 79.5-20.2 22.3-24.8 55.8-9.4 83.4l22.5 40.4c.9 1.6 1.9 3.2 2.9 4.7l-237 0c-16.4 0-29.7-13.3-29.7-29.7 0-98.5 79.8-178.3 178.3-178.3zm205.9-56.4c0-13.3 10.7-24 24-24l48 0c13.3 0 24 10.7 24 24l0 6.1c0 18.9 24.1 32.8 40.5 23.4l5-2.9c11.6-6.7 26.5-2.6 33 9.1l22.4 40.2c6.2 11.2 2.6 25.2-8.2 32l-4.7 2.9c-16.2 10.1-16.2 39.9 0 50.1l4.6 2.9c10.8 6.8 14.5 20.8 8.3 32L607 483.8c-6.5 11.7-21.4 15.9-33 9.1l-4.9-2.9c-16.4-9.5-40.5 4.5-40.5 23.4l0 6.1c0 13.3-10.7 24-24 24l-48 0c-13.3 0-24-10.7-24-24l0-5.9c0-19-24.2-33-40.7-23.5l-4.8 2.8c-11.6 6.7-26.4 2.6-33-9.1l-22.6-40.4c-6.2-11.2-2.6-25.3 8.3-32.1l4.4-2.7c16.3-10.1 16.3-40.1 0-50.2l-4.5-2.8c-10.9-6.8-14.5-20.9-8.3-32.1l22.5-40.3c6.5-11.7 21.4-15.8 32.9-9.1l4.8 2.8c16.5 9.5 40.7-4.5 40.7-23.5l0-5.9zm99.9 136.2a52 52 0 1 0 -104 0 52 52 0 1 0 104 0z',640),
  autostart:icon('rocket','M128 320L24.5 320c-24.9 0-40.2-27.1-27.4-48.5L50 183.3C58.7 168.8 74.3 160 91.2 160l95 0c76.1-128.9 189.6-135.4 265.5-124.3 12.8 1.9 22.8 11.9 24.6 24.6 11.1 75.9 4.6 189.4-124.3 265.5l0 95c0 16.9-8.8 32.5-23.3 41.2l-88.2 52.9c-21.3 12.8-48.5-2.6-48.5-27.4L192 384c0-35.3-28.7-64-64-64l-.1 0zM400 160a48 48 0 1 0 -96 0 48 48 0 1 0 96 0z'),
  diagnostics:icon('wrench','M497.9 115.7c-13.1-13.1-34.4-13.1-47.5 0l-59.1 59.1-44.1-44.1 59.1-59.1c13.1-13.1 13.1-34.4 0-47.5-57.6-57.6-151-57.6-208.6 0-37.8 37.8-50.2 91.7-37.3 140.3L29.8 334.9c-39.7 39.7-39.7 104 0 143.7s104 39.7 143.7 0l170.5-170.5c48.6 12.9 102.5.5 140.3-37.3 57.6-57.6 57.6-151 0-208.6zM125.6 435.8c-16 0-29-13-29-29s13-29 29-29 29 13 29 29-13 29-29 29z'),
  support:icon('message-exclamation','M64 0C28.7 0 0 28.7 0 64L0 352c0 35.3 28.7 64 64 64l96 0 0 80c0 6.1 3.4 11.6 8.8 14.3s11.9 2.1 16.8-1.5L309.3 416 448 416c35.3 0 64-28.7 64-64l0-288c0-35.3-28.7-64-64-64L64 0zM256 96c13.3 0 24 10.7 24 24l0 112c0 13.3-10.7 24-24 24s-24-10.7-24-24l0-112c0-13.3 10.7-24 24-24zM224 320a32 32 0 1 1 64 0 32 32 0 1 1 -64 0z'),
  about:icon('circle-info','M256 512a256 256 0 1 0 0-512 256 256 0 1 0 0 512zM224 160a32 32 0 1 1 64 0 32 32 0 1 1 -64 0zm-8 64l48 0c13.3 0 24 10.7 24 24l0 88 8 0c13.3 0 24 10.7 24 24s-10.7 24-24 24l-80 0c-13.3 0-24-10.7-24-24s10.7-24 24-24l24 0 0-64-24 0c-13.3 0-24-10.7-24-24s10.7-24 24-24z'),
};

/**
 * mountApplicationSettings(host,{bridge,onBack,onLanguage})
 * render(section?) reuses the DOM; show(section='general') shows the page and asks for both snapshots;
 * hide() keeps scroll positions and drafts; handleMessage(message) returns true for settings and account snapshots;
 * requestSnapshot() retries by hand; dispose() releases the child controller and events.
 * logout() goes through the same account controller and does not change the page.
 * onAccountBusyChange(boolean) passes on the account controller's busy state.
 * onBack() returns to the previous page; onLanguage(language) follows the shown language, also after a failed change;
 * onUpdateChange(update,busy) reports the update state and the request lock.
 * Load application-settings.css and connect onLanguage to titlebar.setLanguage.
 * DOM: button[data-settings-section] and [data-settings-panel] use general/performance/user/diagnostics/support/about.
 */
export function mountApplicationSettings(host,{bridge,onBack=()=>{},onLanguage=()=>{},onTheme=()=>{},onAccountBusyChange=()=>{},onUpdateChange=()=>{},
  diagnostics=null,getDiagnosticsContext=()=>({})}={}) {
  const doc=host.ownerDocument,root=doc.createElement('div');
  root.className='application-settings';root.dataset.applicationSettings='';
  root.innerHTML=`<button type="button" class="settings-side-nav__back settings-side-nav__back--titlebar" data-settings-back>${titlebarBackIcon}</button><aside class="application-settings__nav settings-side-nav"><div class="application-settings__title-row">
    <h1 class="settings-side-nav__title" data-settings-text="settings"></h1></div>
    <nav class="settings-side-nav__links">${sections.map(section=>`<button type="button" data-settings-section="${section}">${sectionIcon[section]}<span class="settings-side-nav__label" data-settings-text="${section}"></span></button>`).join('')}</nav></aside>
    <section class="application-settings__content"><h2 data-settings-heading></h2>
    <div class="application-settings__body"><div class="application-settings__panel" data-settings-panel="general">
    <div class="application-settings__fields">
    <div class="application-settings__field" data-interface-scale-control>
    <div class="application-settings__label" data-settings-text="interfaceScale"></div>
    <p class="application-settings__description" data-settings-text="interfaceScaleDescription"></p>
    ${settingsRange('application-interface-scale','Масштаб',100,70,150,'%',true,'app-settings','interfaceScale')}</div>
    <label class="application-settings__field"><span class="application-settings__label" data-settings-text="language"></span>
    <select data-setting="language"><option value="ru">Русский</option><option value="en">English</option></select></label>
    <div class="application-settings__field"><label class="application-settings__switch-row"><span class="application-settings__label" data-settings-text="autostartLabel"></span>
    <input type="checkbox" role="switch" data-setting="autostart"></label></div>
    <div class="application-settings__field"><label class="application-settings__switch-row"><span class="application-settings__label" data-settings-text="updateReminders"></span>
    <input type="checkbox" role="switch" data-setting="updateReminders"></label></div>
    <div class="application-settings__field"><div class="application-settings__label" data-settings-text="dataFolder"></div>
    <div class="application-settings__path-row"><code class="application-settings__path" data-settings-path="data">—</code>
    <button type="button" class="application-settings__path-button" data-settings-action="chooseDataDirectory" data-settings-text="changeFolder"></button></div>
    <p class="application-settings__message error" data-directory-error role="alert" hidden></p>
    <div class="application-settings__description application-settings__directory-note" role="status">
    <div data-directory-notice></div><div data-settings-text="dataFolderCancel" hidden></div></div></div>
    <div class="application-settings__field"><div class="application-settings__label" data-settings-text="wallpaperFolder"></div>
    <div class="application-settings__path-row"><code class="application-settings__path" data-settings-path="wallpaper">—</code>
    <button type="button" class="application-settings__path-button" data-settings-action="chooseWallpaperDirectory" data-settings-text="changeFolder"></button></div>
    <p class="application-settings__description" data-settings-text="wallpaperFolderDescription"></p></div></div></div>
    <div class="application-settings__panel" data-settings-panel="themes" hidden>
    <p class="application-settings__description" data-settings-text="themesDescription"></p>
    <div class="theme-grid" role="radiogroup">${[{id:'dark-violet'},...wholeThemes].map(({id})=>`<button type="button" class="theme-card" role="radio" data-theme-choice="${id}"><img src="assets/themes/${id}.webp" alt="" loading="lazy"><strong></strong><span></span></button>`).join('')}</div></div>
    <div class="application-settings__panel" data-settings-panel="performance" hidden>
    <div class="application-settings__diagnostics-intro"><div class="application-settings__label" data-settings-text="performance"></div>
    <p class="application-settings__description" data-settings-text="performanceDescription"></p></div>
    <div class="application-settings__fields">
    ${['fullscreenBehavior','focusBehavior','batteryBehavior','powerSaverBehavior','remoteDesktopBehavior'].map((key,index)=>{
      const labels=['pauseWhenFullscreen','pauseWhenFocused','pauseOnBattery','pauseInPowerSaver','pauseInRemoteDesktop'];
      return `<label class="application-settings__field"><span class="application-settings__label" data-settings-text="${labels[index]}"></span><select data-performance-setting="${key}"><option value="pause" data-settings-text="pause"></option><option value="ignore" data-settings-text="ignore"></option></select></label>`;
    }).join('')}
    <div class="application-settings__field"><label class="application-settings__switch-row"><span class="application-settings__label" data-settings-text="resumeAfterLock"></span>
    <input type="checkbox" role="switch" data-performance-setting="restartAfterLockScreen"></label></div>
    <label class="application-settings__field"><span class="application-settings__label" data-settings-text="displayPausePolicy"></span><select data-performance-setting="displayPausePolicy"><option value="per-display" data-settings-text="perDisplay"></option><option value="all" data-settings-text="allDisplays"></option></select></label>
    <label class="application-settings__field"><span class="application-settings__label" data-settings-text="pauseAlgorithm"></span><select data-performance-setting="algorithm"><option value="foreground" data-settings-text="algorithmForeground"></option><option value="all" data-settings-text="algorithmAll"></option><option value="grid" data-settings-text="algorithmGrid"></option></select></label>
    </div></div>
    <div class="application-settings__panel" data-settings-panel="user" hidden><div data-account-host></div></div>
    <div class="application-settings__panel application-settings__diagnostics" data-settings-panel="support" hidden>
    <div class="application-settings__diagnostics-intro"><div class="application-settings__label" data-settings-text="support"></div>
    <p class="application-settings__description" data-settings-text="supportDescription"></p>
    <p class="application-settings__privacy" data-settings-text="supportPrivacy"></p></div>
    <div class="application-settings__diagnostics-actions">
    <button type="button" data-support-action="create"><span class="application-settings__glyph" aria-hidden="true">&#xE896;</span><span data-settings-text="supportCreate"></span></button>
    <button type="button" data-support-action="copy"><span class="application-settings__glyph" aria-hidden="true">&#xE8C8;</span><span data-settings-text="supportCopy"></span></button>
    <button type="button" data-support-action="open-logs"><span class="application-settings__glyph" aria-hidden="true">&#xE838;</span><span data-settings-text="supportLogs"></span></button></div>
    <p class="application-settings__diagnostics-events" data-support-status role="status"></p>
    <div class="application-settings__field"><div class="application-settings__label" data-settings-text="supportChecks"></div>
    <div class="application-settings__diagnostics-evidence" data-support-checks></div></div></div>
    <div class="application-settings__panel application-settings__diagnostics" data-settings-panel="diagnostics" hidden>
    <div class="application-settings__diagnostics-intro"><div class="application-settings__label" data-settings-text="diagnostics"></div>
    <p class="application-settings__description" data-settings-text="diagnosticDescription"></p>
    <p class="application-settings__privacy" data-settings-text="diagnosticPrivacy"></p></div>
    <div class="application-settings__diagnostics-fields">
    <label class="application-settings__field"><span class="application-settings__label" data-settings-text="diagnosticSummary"></span>
    <textarea data-diagnostic-field="summary" data-settings-placeholder="diagnosticSummaryPlaceholder" rows="4" maxlength="240"></textarea></label></div>
    <div class="application-settings__diagnostics-actions">
    <button type="button" data-diagnostic-action="copy"><span class="application-settings__glyph" aria-hidden="true">&#xE8C8;</span><span data-settings-text="diagnosticCopy"></span></button>
    <button type="button" data-diagnostic-action="export"><span class="application-settings__glyph" aria-hidden="true">&#xE896;</span><span data-settings-text="diagnosticExport"></span></button>
    <button type="button" data-diagnostic-action="clear"><span class="application-settings__glyph" aria-hidden="true">&#xE74D;</span><span data-settings-text="diagnosticClear"></span></button></div>
    <p class="application-settings__diagnostics-events" data-diagnostic-events></p>
    <p class="application-settings__diagnostics-events" data-diagnostic-native></p>
    <p class="application-settings__diagnostics-events" data-diagnostic-mismatches></p>
    <p class="application-settings__diagnostics-events" data-diagnostic-faults></p>
    <div class="application-settings__diagnostics-evidence" data-diagnostic-evidence></div>
    </div>
    <div class="application-settings__panel application-settings__about" data-settings-panel="about" hidden>
    <div class="application-settings__brand"><div class="application-settings__logo">${LUME_LOGO}</div><div class="application-settings__brand-name" data-settings-text="brandName"></div>
    <div class="application-settings__version"><span data-settings-text="version"></span> <span data-app-version>1.1.7</span></div>
    <div class="application-settings__update-actions">${['checkUpdate','downloadUpdate','installUpdate'].map(action=>`<button type="button" data-settings-action="${action}">${action==='checkUpdate'?REFRESH_ICON:`<span class="application-settings__glyph" aria-hidden="true">${action==='downloadUpdate'?'&#xE896;':'&#xE74E;'}</span>`}<span data-settings-text="${action}"></span></button>`).join('')}</div>
    <div data-update-status role="status" aria-live="polite"></div><progress data-update-progress max="100" hidden></progress></div>
    <div class="application-settings__copyright"><span data-settings-text="copyrightOwn"></span><details><summary class="application-settings__legal" data-settings-text="legal"></summary><p class="application-settings__legal-text" data-settings-text="legalText"></p></details></div></div></div>
    <p class="application-settings__message" data-settings-message role="status" aria-live="polite"></p></section>`;
  host.replaceChildren(root);
  const $=selector=>root.querySelector(selector),panels=[...root.querySelectorAll('[data-settings-panel]')];
  const account=mountAccount($('[data-account-host]'),{bridge,onBusyChange:onAccountBusyChange});
  let state={revision:-1,language:'ru',performanceSettings:{...defaultPerformanceSettings},autostart:true,updateReminders:true,busy:false,error:'',update:{status:'idle',version:'',progress:0}};
  let confirmed={language:'ru',performanceSettings:{...defaultPerformanceSettings},autostart:true,updateReminders:true,interfaceScale:100,uiTheme:'dark-violet'};
  let section='general',pending=null,localError='',localNotice='',disposed=false,requested=false,
    displayLanguage='ru',pendingDiagnosticClear=null;
  const scroll=new Map();
  // Detached or hidden elements report scrollTop 0; do not overwrite the saved position with it.
  const captureScroll=()=>{
    if(!root.isConnected || root.hidden)return;
    panels.forEach(panel=>{if(!panel.hidden)scroll.set(panel.dataset.settingsPanel,panel.scrollTop);});
  };
  const effective=key=>pending?.action===key?pending.fields.value:confirmed[key];
  const interfaceScale=mountInterfaceScaleControl($('[data-interface-scale-control]'),{
    onPreview:value=>{
      try{return bridge?.applicationSettings?.('previewInterfaceScale',{value})===true;}catch{return false;}
    },
    onCommit:value=>request('interfaceScale',{value}),
  });
  function sync() {
    if(disposed) return;
    syncSettingsPending(root,state.revision>=0&&(state.busy||!!pending));
    const language=effective('language'),t=text[language]||text['ru'];
    root.lang=language;root.dataset.settingsSection=section;
    root.querySelector('nav').setAttribute('aria-label',t.categories);
    root.querySelectorAll('[data-settings-text]').forEach(e=>{e.textContent=t[e.dataset.settingsText];});
    root.querySelectorAll('[data-settings-placeholder]').forEach(e=>{e.placeholder=t[e.dataset.settingsPlaceholder];});
    $('[data-settings-heading]').textContent=t[section];
    $('[data-settings-back]').title=t.back;$('[data-settings-back]').setAttribute('aria-label',t.back);
    root.querySelectorAll('button[data-settings-section]').forEach(button=>{
      const selected=button.dataset.settingsSection===section;
      button.setAttribute('aria-label',t[button.dataset.settingsSection]);
      button.title=t[button.dataset.settingsSection];
      button.classList.toggle('active',selected);
      if(selected)button.setAttribute('aria-current','page');else button.removeAttribute('aria-current');
    });
    const busy=state.busy || !!pending || state.revision<0;
    interfaceScale.sync(effective('interfaceScale'),busy,t.interfaceScaleRatio);
    const dataPath=$('[data-settings-path="data"]'),wallpaperPath=$('[data-settings-path="wallpaper"]');
    dataPath.textContent=dataPath.title=state.dataDirectory || '—';
    wallpaperPath.textContent=wallpaperPath.title=state.wallpaperDirectory || '—';
    const target=state.pendingDataDirectory,folderError=$('[data-directory-error]');
    $('[data-directory-notice]').textContent=target
      ? t.dataFolderPending.replace('{path}',()=>target) : t.dataFolderDescription;
    $('[data-settings-text="dataFolderCancel"]').hidden=!target;
    folderError.hidden=!state.dataDirectoryError;
    folderError.textContent=state.dataDirectoryError ? (t[state.dataDirectoryError] || t.failure) : '';
    syncSettingsControlBusy($('[data-settings-action="chooseDataDirectory"]'),busy);
    syncSettingsControlBusy($('[data-settings-action="chooseWallpaperDirectory"]'),busy);
    for(const key of ['language','autostart','updateReminders']) {
      const control=root.querySelector('[data-setting="'+key+'"]');
      if(key==='language')control.value=effective(key);
      else {control.checked=effective(key);control.setAttribute('aria-checked',String(effective(key)));}
      syncSettingsControlBusy(control,busy);
    }
    const chosen=effective('uiTheme'),shown=usualThemes.includes(chosen)?'dark-violet':chosen;
    root.querySelectorAll('[data-theme-choice]').forEach(card=>{
      const theme=wholeThemes.find(item=>item.id===card.dataset.themeChoice);
      card.querySelector('strong').textContent=theme?theme[language]:t.themeUsual;
      card.querySelector('span').textContent=theme?(language==='en'?theme.noteEn:theme.noteRu):t.themeUsualNote;
      card.setAttribute('aria-checked',String(card.dataset.themeChoice===shown));
      syncSettingsControlBusy(card,busy);
    });
    onTheme(chosen);
    const performanceSettings=effective('performanceSettings');
    root.querySelectorAll('[data-performance-setting]').forEach(control=>{
      const key=control.dataset.performanceSetting,value=performanceSettings[key];
      if(control.type==='checkbox') {
        control.checked=value;control.setAttribute('aria-checked',String(value));
      } else control.value=value;
      syncSettingsControlBusy(control,busy);
    });
    const u=state.update,updateBusy=busy || ['checking','downloading','installing'].includes(u.status);
    for(const action of ['checkUpdate','downloadUpdate','installUpdate']) {
      const button=$(`[data-settings-action="${action}"]`);
      button.hidden=action==='downloadUpdate'?u.status!=='available':action==='installUpdate'?u.status!=='ready':false;
      syncSettingsControlBusy(button,updateBusy);
    }
    if(state.appVersion)$('[data-app-version]').textContent=state.appVersion;
    const status=$('[data-update-status]'),checking=u.status==='checking'||pending?.action==='checkUpdate';
    status.dataset.state=checking?'checking':u.status;
    status.textContent=checking?t.checking:u.status==='idle'?'':`${t[u.status] || ''}${['available','ready'].includes(u.status)&&u.version?` ${u.version}`:''}${u.status==='downloading'?` ${u.progress}%`:''}`;
    status.setAttribute('role',u.status==='error'?'alert':'status');
    $('[data-update-progress]').hidden=u.status!=='downloading';
    $('[data-update-progress]').value=u.progress;
    $('[data-update-progress]').setAttribute('aria-label',t.downloading);
    const error=localError || state.error,message=$('[data-settings-message]');
    const code=error.toLowerCase().replaceAll('_','-');
    const errorKey=errorKeys[code] || 'failure';
    message.textContent=localNotice || (error?t[errorKey]:state.revision<0?t.loading:'');
    message.hidden=!message.textContent;message.classList.toggle('error',!!error && !localNotice);
    message.setAttribute('role',error?'alert':'status');
    account.setLanguage(language);
    if(displayLanguage!==language) {displayLanguage=language;onLanguage(language);}
    onUpdateChange({...u},updateBusy,effective('updateReminders'));
    if (diagnostics) {
      const note=diagnostics.note();
      for (const key of ['summary']) {
        const field=$(`[data-diagnostic-field="${key}"]`);
        if (field && doc.activeElement !== field && field.value !== note[key]) field.value=note[key];
      }
      const events=$('[data-diagnostic-events]');
      if (events) events.textContent=t.diagnosticEvents.replace('{count}',String(diagnostics.diagnosticCount?.() ?? diagnostics.list().length));
      const native=diagnostics.native?.() || {};
      const nativeStatus=native.storage==='failed' ? t.diagnosticNativeFailed :
        native.storage==='unavailable' ? (native.available===false ? t.diagnosticNativeUnavailable : t.diagnosticNativeMemory) :
        (native.available===false ? t.diagnosticNativeUnavailable : t.diagnosticNativeReady);
      const nativeLabel=$('[data-diagnostic-native]');
      if (nativeLabel) nativeLabel.textContent=t.diagnosticNative.replace('{status}',nativeStatus);
      const mismatches=diagnostics.mismatches?.() || native.mismatches || [];
      const mismatchLabel=$('[data-diagnostic-mismatches]');
      if (mismatchLabel) mismatchLabel.textContent=mismatches.length
        ? t.diagnosticMismatch.replace('{count}',String(mismatches.length)) : '';
      const faultsLabel=$('[data-diagnostic-faults]');
      if (faultsLabel) faultsLabel.textContent=(native.faults || []).length
        ? t.diagnosticFault.replace('{count}',String(native.faults.length)) : '';
      const evidence=$('[data-diagnostic-evidence]');
      if(evidence) {
        evidence.replaceChildren();
        const names={taskbar:['Панель задач','Taskbar'],wallpaper:['Обои','Wallpaper'],icons:['Значки','Desktop icons'],organizer:['Группы значков','Icon groups'],
          weather:['Погода','Weather'],calendar:['Календарь','Calendar'],performance:['Система','Performance'],dock:['Dock','Dock']};
        const componentName=value=>names[value]?.[language==='en'?1:0] || value;
        for(const mismatch of mismatches.slice(0,12)) {
          const row=doc.createElement('p');
          row.className='application-settings__diagnostics-evidence-item';
          const reason=mismatch.reason?t.diagnosticReason.replace('{reason}',mismatch.reason):'';
          row.textContent=t.diagnosticMismatchDetail.replace('{component}',componentName(mismatch.component))
            .replace('{expected}',mismatch.expected).replace('{actual}',mismatch.actual).replace('{reason}',reason);
          evidence.append(row);
        }
        for(const fault of (native.faults||[]).slice(0,12)) {
          const row=doc.createElement('p');
          row.className='application-settings__diagnostics-evidence-item';
          const message=fault.message?t.diagnosticFaultMessage.replace('{message}',fault.message):'';
          const count=fault.count>1?t.diagnosticRepeat.replace('{count}',String(fault.count)):'';
          row.textContent=t.diagnosticFaultDetail.replace('{component}',componentName(fault.component))
            .replace('{code}',fault.code).replace('{message}',message).replace('{count}',count);
          evidence.append(row);
        }
      }
    }
  }
  let supportBusy=false,supportStatus='',supportChecks=null;
  function syncSupport() {
    const t=text[effective('language')]||text['ru'];
    const status=$('[data-support-status]');
    if(status){status.textContent=supportStatus;status.hidden=!supportStatus;}
    for(const action of ['create','copy']) {
      const button=$(`[data-support-action="${action}"]`);
      if(button){button.disabled=supportBusy;button.setAttribute('aria-busy',String(supportBusy));}
    }
    const list=$('[data-support-checks]');
    if(!list)return;
    list.replaceChildren();
    if(!supportChecks){const row=doc.createElement('p');row.className='application-settings__diagnostics-evidence-item';row.textContent=t.supportChecking;list.append(row);return;}
    for(const check of supportChecks) {
      const row=doc.createElement('p');
      row.className='application-settings__diagnostics-evidence-item';
      row.dataset.checkStatus=check.status;
      const mark=check.status==='ok'?t.supportCheckOk:check.status==='problem'?t.supportCheckProblem:t.supportCheckUnknown;
      row.textContent=`[${mark}] ${check.title}${check.detail?': '+check.detail:''}`;
      list.append(row);
      if(check.fix){const fix=doc.createElement('p');fix.className='application-settings__diagnostics-evidence-item';fix.textContent=t.supportFix+check.fix;list.append(fix);}
    }
  }
  function render(nextSection) {
    if(disposed) return null;
    if(nextSection==='diagnostics'&&!DIAGNOSTICS_ENABLED)nextSection='general';
    captureScroll();
    if(sections.includes(nextSection))section=nextSection;
    if(root.parentNode!==host)host.replaceChildren(root);
    panels.forEach(panel=>{panel.hidden=panel.dataset.settingsPanel!==section;});
    const panel=$(`[data-settings-panel="${section}"]`);
    panel.scrollTop=scroll.get(section) || 0;
    sync();
    if(section==='diagnostics')try {bridge?.diagnostics?.('snapshot');} catch {}
    if(section==='support'){supportChecks=null;syncSupport();try {bridge?.diagnosticReport?.('self-check');} catch {}}
    return root;
  }
  function request(action,fields={}) {
    if(disposed) return false;
    const snapshot=action==='snapshot';
    // Choosing a folder is confirmed or cancelled by the user, so it never enters the saving state.
    const picking=action==='chooseWallpaperDirectory' || action==='chooseDataDirectory';
    if(!snapshot && (state.revision<0 || state.busy || pending)) return false;
    if(action==='downloadUpdate' && state.update.status!=='available')return false;
    if(action==='installUpdate' && state.update.status!=='ready')return false;
    if(!snapshot && !picking) {pending={action,fields,revision:state.revision};localError='';sync();}
    let sent=false;
    try {sent=bridge?.applicationSettings?.(action,fields)===true;} catch { /* reported as a short status */ }
    if(!sent) {if(!snapshot && !picking)pending=null;localError='unavailable';sync();}
    return sent;
  }
  function handleMessage(message) {
    if(disposed) return false;
    if(message?.type==='account-state')return account.handleMessage(message);
    if(message?.type==='diagnostic-report-state') {
      const t=text[effective('language')];
      const action=message.action||'create';
      if(action==='self-check') {
        if(message.status==='done'&&Array.isArray(message.checks))supportChecks=message.checks;
        syncSupport();return true;
      }
      supportBusy=message.status==='working';
      supportStatus=message.status==='working'?(action==='copy'?t.supportCopying:t.supportWorking):
        message.status==='done'?(action==='copy'?t.supportCopied:t.supportDone.replace('{file}',message.file||'')):
        t.supportFailed.replace('{error}',message.error||'');
      syncSupport();
      return true;
    }
    if(message?.type==='diagnostics-state') {
      if(!DIAGNOSTICS_ENABLED)return false;
      diagnostics?.record?.(message);
      sync();
      if(pendingDiagnosticClear!==null&&message.revision>pendingDiagnosticClear) {
        pendingDiagnosticClear=null;
        if(message.storage!=='failed') {
          diagnostics?.clear();diagnostics?.clearNote();diagnostics?.record?.(message);
        }
        setDiagnosticMessage(message.storage==='failed'
          ? text[effective('language')].diagnosticClearFailed
          : text[effective('language')].diagnosticCleared);
      }
      return true;
    }
    if(!validApplicationSettingsState(message))return false;
    if(message.revision<=state.revision)return true;
    const showFolderChange=state.revision>=0 && section==='general' && !root.hidden &&
      ((message.pendingDataDirectory && message.pendingDataDirectory!==state.pendingDataDirectory) ||
       (message.dataDirectoryError && message.dataDirectoryError!==state.dataDirectoryError));
    state={...message,update:{...message.update}};
    // A settled snapshot has the confirmed value; show it even after a failed rollback.
    if(!message.busy)confirmed={language:message.language,performanceSettings:{...message.performanceSettings},
      autostart:message.autostart,updateReminders:message.updateReminders??true,interfaceScale:message.interfaceScale??100,uiTheme:message.uiTheme??'dark-violet'};
    if(pending && !message.busy && message.revision>pending.revision)pending=null;
    localError='';sync();
    if(showFolderChange)$('[data-directory-notice]').closest('.application-settings__field').scrollIntoView?.({block:'nearest'});
    return true;
  }
  const onClick=event=>{
    const button=event.target.closest?.('button, a[data-support-action]');
    if(!button || !root.contains(button) || button.closest('[hidden]'))return;
    if(button.hasAttribute('data-settings-back')) {hide();onBack();return;}
    if(button.dataset.settingsSection) {render(button.dataset.settingsSection);return;}
    if(button.dataset.themeChoice && !button.disabled && button.getAttribute('aria-disabled')!=='true') {
      if(button.getAttribute('aria-checked')!=='true')request('uiTheme',{value:button.dataset.themeChoice});
      return;
    }
    if(button.dataset.settingsAction && !button.disabled && button.getAttribute('aria-disabled')!=='true')
      request(button.dataset.settingsAction);
    if(button.dataset.supportAction) {
      event.preventDefault();
      if((button.dataset.supportAction==='create'||button.dataset.supportAction==='copy')&&supportBusy)return;
      let sent=false;
      try {sent=bridge?.diagnosticReport?.(button.dataset.supportAction,'')===true;} catch { /* reported as a short status */ }
      const t=text[effective('language')];
      if(!sent) supportStatus=t.supportUnavailable;
      else if(button.dataset.supportAction==='create') {supportBusy=true;supportStatus=t.supportWorking;}
      else if(button.dataset.supportAction==='copy') {supportBusy=true;supportStatus=t.supportCopying;}
      syncSupport();
      return;
    }
    if(DIAGNOSTICS_ENABLED&&button.dataset.diagnosticAction) {
      const note=readDiagnosticNote();
      if(button.dataset.diagnosticAction==='clear') {
        const confirmed=typeof globalThis.confirm==='function' ? globalThis.confirm(text[effective('language')].diagnosticClearConfirm) : true;
        if(confirmed) {
          const nativeWasAvailable=diagnostics?.native?.().available===true;
          if(pendingDiagnosticClear!==null)return;
          const revision=diagnostics?.native?.().revision??0;
          pendingDiagnosticClear=revision;
          let sent=false;
          try { sent=bridge?.diagnostics?.('clear')===true; } catch { /* native diagnostics are optional */ }
          if(!sent && nativeWasAvailable) {
            pendingDiagnosticClear=null;
            setDiagnosticMessage(text[effective('language')].diagnosticClearFailed);return;
          }
          if(!sent) {
            pendingDiagnosticClear=null;
            diagnostics?.clear();diagnostics?.clearNote();
            setDiagnosticMessage(text[effective('language')].diagnosticCleared);
          } else setTimeout(()=>{
            if(!disposed&&pendingDiagnosticClear===revision) {
              pendingDiagnosticClear=null;
              setDiagnosticMessage(text[effective('language')].diagnosticClearFailed);
            }
          },5000);
        }
      } else if(button.dataset.diagnosticAction==='copy') copyDiagnostics(note);
      else if(button.dataset.diagnosticAction==='export') exportDiagnostics(note);
    }
  };
  const readDiagnosticNote=()=>Object.fromEntries(['summary'].map(key=>[
    key,$(`[data-diagnostic-field="${key}"]`)?.value || "",
  ]));
  const setDiagnosticMessage=message=>{
    localError='';localNotice=message;sync();
    setTimeout(()=>{if(localNotice===message){localNotice='';sync();}},3500);
  };
  const reportFor=note=>{
    const context=typeof getDiagnosticsContext==='function'?getDiagnosticsContext():{};
    return diagnostics?.buildReport ? diagnostics.buildReport({
      ...context, note, native: diagnostics.native?.(), mismatches: diagnostics.mismatches?.(),
    }) : null;
  };
  const copyDiagnostics=async note=>{
    const report=reportFor(note);if(!report)return;
    const value=diagnostics.text(report);
    try {
      if (typeof globalThis.navigator?.clipboard?.writeText==='function') await globalThis.navigator.clipboard.writeText(value);
      else {
        const area=doc.createElement('textarea');area.value=value;area.style.position='fixed';area.style.opacity='0';
        doc.body.append(area);area.select();doc.execCommand?.('copy');area.remove();
      }
      diagnostics.saveNote(note);setDiagnosticMessage(text[effective('language')].diagnosticCopied);
    } catch {setDiagnosticMessage(text[effective('language')].failure);}
  };
  const exportDiagnostics=note=>{
    const report=reportFor(note);if(!report)return;
    try {
      const blob=new Blob([diagnostics.text(report)],{type:'application/json'});
      const url=URL.createObjectURL(blob),anchor=doc.createElement('a');
      anchor.href=url;anchor.download=`lume-diagnostic-${new Date().toISOString().replaceAll(':','-')}.json`;
      anchor.click();setTimeout(()=>URL.revokeObjectURL(url),0);
      diagnostics.saveNote(note);setDiagnosticMessage(text[effective('language')].diagnosticExported);
    } catch {setDiagnosticMessage(text[effective('language')].failure);}
  };
  const onChange=event=>{
    const performanceKey=event.target.dataset.performanceSetting;
    if(performanceKey) {
      if(event.target.getAttribute('aria-disabled')==='true') {sync();return;}
      const next={...effective('performanceSettings'),[performanceKey]:event.target.type==='checkbox'?event.target.checked:event.target.value};
      request('performanceSettings',{value:next});return;
    }
    const key=event.target.dataset.setting;
    if(!['language','autostart','updateReminders'].includes(key))return;
    if(event.target.getAttribute('aria-disabled')==='true') {sync();return;}
    const value=key==='language'?event.target.value:event.target.checked;
    if(key==='language' && !['ru','en'].includes(value)) {sync();return;}
    request(key,{value});
  };
  const onInput=event=>{
    if(DIAGNOSTICS_ENABLED&&event.target.dataset.diagnosticField && diagnostics) diagnostics.saveNote(readDiagnosticNote());
  };
  const onScroll=event=>{if(event.target.hasAttribute?.('data-settings-panel'))scroll.set(event.target.dataset.settingsPanel,event.target.scrollTop);};
  function hide() {if(disposed)return;interfaceScale.cancel();captureScroll();root.hidden=true;}
  function requestSnapshot() {
    const settingsSent=request('snapshot'),accountSent=account.requestSnapshot();
    let diagnosticsSent=true;
    if(DIAGNOSTICS_ENABLED)try { diagnosticsSent=bridge?.diagnostics?.('snapshot') !== false; } catch { diagnosticsSent=false; }
    return settingsSent && accountSent && diagnosticsSent;
  }
  root.addEventListener('click',onClick);root.addEventListener('change',onChange);root.addEventListener('input',onInput);root.addEventListener('scroll',onScroll,true);
  render();
  return {
    render,handleMessage,hide,requestSnapshot,
    downloadUpdate:()=>request('downloadUpdate'),
    installUpdate:()=>request('installUpdate'),
    logout:()=>account.logout(),
    show(nextSection='general') {
      if(disposed)return null;
      render(nextSection);root.hidden=false;
      $(`[data-settings-panel="${section}"]`).scrollTop=scroll.get(section) || 0;
      if(!requested)requested=requestSnapshot();
      return root;
    },
    dispose() {
      if(disposed)return;
      interfaceScale.dispose();
      disposed=true;root.removeEventListener('click',onClick);root.removeEventListener('change',onChange);
      root.removeEventListener('scroll',onScroll,true);root.removeEventListener('input',onInput);account.dispose();pending=null;scroll.clear();root.remove();
    },
  };
}
