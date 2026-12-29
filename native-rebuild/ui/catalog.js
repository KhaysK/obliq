import { t } from "./localization.js";

export const modules = [
  {
    id: "taskbar",
    title: "Панель задач",
    description: "Делает панель задач Windows прозрачной",
    toggle: true,
  },
  {
    id: "icons",
    title: "Скрытие значков",
    description: "Двойной щелчок по рабочему столу прячет значки",
    toggle: true,
  },
  {
    id: "minimize",
    title: "Анимация окон как в macOS",
    description: "Плавное сворачивание окон",
    toggle: true,
    hidden: true, // Temporarily keep the feature and preferences, but omit its entry.
  },
  {
    id: "dock",
    title: "Dock",
    description: "Любимые и открытые программы внизу экрана, меню всех программ",
    toggle: true,
  },
  {
    id: "dynamicIsland",
    title: "Остров",
    description: "Музыка, задачи, таймеры и уведомления сверху экрана",
    toggle: true,
  },
  {
    id: "tools",
    title: "Инструменты",
    description: "Поиск, Alt+Tab с картинками, снимки экрана, готовые фразы",
    toggle: true,
  },
  {
    id: "agents",
    title: "Claude Code и Codex",
    description: "Остров скажет, кто закончил или ждёт ответа, и покажет лимиты",
  },
  {
    id: "radial",
    title: "Круговое меню",
    description: "Быстрый доступ к инструментам",
    toggle: true,
    hidden: true, // Temporarily keep the feature and preferences, but omit its entry.
  },
  {
    id: "widgets",
    title: "Виджеты",
    description: "Часы, календарь, погода, музыка, Формула 1, экранное время и другие",
  },
];
export const widgets = [
  {
    id: "clock",
    title: "Часы",
    description: "Время на рабочем столе в разных стилях.",
  },
  {
    id: "calendar",
    title: "Календарь",
    description: "Календарь на месяц с выделенным сегодняшним днём.",
  },
  {
    id: "weather",
    title: "Погода",
    description: "Текущая погода на рабочем столе.",
  },
  {id:"todayTodo",title: "Список задач",description: "Задачи на сегодня: отмечайте, меняйте и удаляйте прямо на рабочем столе."},
  {
    id: "performance",
    title: "Система",
    description: "Процессор, видеокарта, память и сеть.",
  },
  {
    id: "music",
    title: "Музыка",
    description: "Что играет в Windows и управление с рабочего стола.",
  },
  {
    id: "spectrum",
    title: "Спектр звука",
    description: "Цветной спектр звука, который играет.",
  },
  { id: "pomodoro", title: "Помодоро", description: "Таймер работы и перерывов." },
  { id: "moments", title: "Моменты", description: "Ваши фото и видео на рабочем столе." },
  { id: "countdown", title: "Отсчёт дней", description: "Сколько дней до даты или после неё." },
  {
    id: "notes",
    title: "Заметки",
    description: "Заметка на рабочем столе. Откройте её, чтобы писать.",
    hidden: true,
  },
  {
    id: "organizer",
    title: "Группы значков",
    description: "Собирает ярлыки, файлы и папки в группы.",
  },
];

const englishItems = {
  todayTodo:["To-do list","Manage today’s tasks on your desktop: complete, edit or delete them."],
  tools: ["Tools", "Search, Alt+Tab with pictures, screenshots, phrases"],
  agents: ["Claude Code and Codex", "The island tells who has finished or needs an answer, and shows the limits"],
  taskbar: ["Taskbar appearance", "Makes the Windows taskbar transparent"],
  icons: ["Icon hiding", "Double-click the desktop to hide icons"],
  minimize: ["macOS minimize animation", "Smooth window minimizing"],
  dock: ["Dock", "Favourite and open apps at the bottom of the screen, a menu of all apps"],
  dynamicIsland: ["Dynamic Island", "Music, tasks, timers and notifications at the top of the screen"],
  radial: ["Radial menu", "Quick access to screenshot and desktop tools"],
  widgets: ["Desktop widgets", "Clock, calendar, weather, music, Formula 1, screen time and more"],
  notes: ["Notes", "Show a sticky note on your desktop; open it to write and manage Markdown notes."],
  clock: ["Clock", "Display the time on your desktop in a style you like."],
  calendar: ["Calendar", "Display a monthly calendar on your desktop with today highlighted."],
  weather: ["Weather", "Display current weather on your desktop."],
  performance: ["Performance", "View CPU, GPU, memory and network status on your desktop."],
  music: ["Desktop music", "Show media playing in Windows and control playback from the desktop."],
  pomodoro: ["Pomodoro timer", "Time your work with focus sessions, short breaks and long breaks."],
  moments: ["Moments", "Put your own photos and videos on the desktop; several take turns."],
  countdown: ["Countdown", "Count down to a day or up from one: a holiday, a birthday, an anniversary."],
  spectrum: ["Audio spectrum", "Show a colorful audio spectrum of whatever your computer is playing."],
  organizer: ["Icon groups", "Organize shortcuts, files and folders on your desktop."],
};

// Translate only built-in catalog entries. Search and host/user records stay untouched.
export function localizedItem(item) {
  const original = [...modules, ...widgets].find(entry => entry.id === item.id);
  const english = englishItems[item.id];
  if (!original || !english || item.title !== original.title || item.description !== original.description) return item;
  return { ...item, title: t(item.title, english[0]), description: t(item.description, english[1]) };
}
