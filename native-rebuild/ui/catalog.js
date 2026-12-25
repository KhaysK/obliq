import { t } from "./localization.js";

export const modules = [
  {
    id: "taskbar",
    title: "任务栏美化",
    description: "任务栏透明",
    toggle: true,
  },
  {
    id: "icons",
    title: "图标隐藏",
    description: "双击桌面隐藏图标",
    toggle: true,
  },
  {
    id: "minimize",
    title: "macOS 最小化动画",
    description: "窗口流畅缩小",
    toggle: true,
    hidden: true, // Temporarily keep the feature and preferences, but omit its entry.
  },
  {
    id: "dock",
    title: "Dock栏美化",
    description: "启动台与常用应用",
    toggle: true,
  },
  {
    id: "dynamicIsland",
    title: "灵动岛",
    description: "音乐播放信息与控制",
    toggle: true,
  },
  {
    id: "radial",
    title: "轮盘菜单",
    description: "快速使用截图等桌面工具",
    toggle: true,
    hidden: true, // Temporarily keep the feature and preferences, but omit its entry.
  },
  {
    id: "widgets",
    title: "桌面组件",
    description: "时间、日历、天气、黄历、性能、音乐、音频频谱与图标收纳",
  },
];
export const widgets = [
  {
    id: "clock",
    title: "时间",
    description:
      "在桌面显示时间，提供样式一、样式二、样式三三种样式。",
  },
  {
    id: "calendar",
    title: "日历",
    description: "在桌面显示月视图日历，并高亮今日日期。",
  },
  {
    id: "weather",
    title: "天气",
    description: "在桌面显示当前天气。",
  },
  {id:"todayTodo",title:"待办清单",description:"在桌面管理今日待办，支持勾选、编辑和删除。"},
  { id: "almanac", title: "黄历", description: "在桌面显示农历与每日宜忌。" },
  {
    id: "performance",
    title: "性能",
    description: "在桌面查看 CPU、GPU、内存与网络状态。",
  },
  {
    id: "music",
    title: "桌面音乐",
    description: "在桌面显示 Windows 正在播放的媒体，支持播放、暂停与切歌。",
  },
  {
    id: "spectrum",
    title: "音频频谱",
    description: "跟随电脑正在播放的声音，在桌面显示彩色音频频谱。",
  },
  { id: "pomodoro", title: "番茄钟", description: "用番茄工作法计时：专注、短休息、长休息。" },
  { id: "moments", title: "时光", description: "把自己的照片和视频放在桌面上，多个时轮流显示。" },
  { id: "countdown", title: "倒数日", description: "倒数到一个日子，或从一个日子起正数：节日、生日、纪念日。" },
  {
    id: "notes",
    title: "便签",
    description: "双击桌面便签直接编辑，在设置中统一管理笔记。",
    hidden: true,
  },
  {
    id: "organizer",
    title: "图标收纳",
    description: "在桌面集中收纳快捷方式、文件与文件夹。",
  },
];

const englishItems = {
  todayTodo:["Список задач", "Задачи на сегодня: отмечайте, меняйте и удаляйте прямо на рабочем столе."],
  taskbar: ["Панель задач", "Прозрачная панель задач"],
  icons: ["Скрытие значков", "Двойной щелчок прячет значки"],
  minimize: ["Анимация окон как в macOS", "Плавное сворачивание окон"],
  dock: ["Dock", "Меню программ и любимые приложения"],
  dynamicIsland: ["Динамический остров", "Музыка: что играет и управление"],
  radial: ["Круговое меню", "Быстрый доступ к инструментам"],
  widgets: ["Виджеты", "Часы, календарь, погода, производительность, музыка, спектр и группы значков"],
  notes: ["Заметки", "Заметка на рабочем столе. Откройте её, чтобы писать."],
  clock: ["Часы", "Время на рабочем столе в разных стилях."],
  calendar: ["Календарь", "Календарь на месяц с выделенным сегодняшним днём."],
  weather: ["Погода", "Текущая погода на рабочем столе."],
  almanac: ["Китайский календарь", "Лунные даты и советы на день. Содержимое на китайском."],
  performance: ["Производительность", "Процессор, видеокарта, память и сеть."],
  music: ["Музыка", "Что играет в Windows и управление с рабочего стола."],
  pomodoro: ["Помодоро", "Таймер работы и перерывов."],
  moments: ["Моменты", "Ваши фото и видео на рабочем столе."],
  countdown: ["Отсчёт дней", "Сколько дней до даты или после неё."],
  spectrum: ["Спектр звука", "Цветной спектр звука, который играет."],
  organizer: ["Группы значков", "Собирает ярлыки, файлы и папки в группы."],
};

// Translate only built-in catalog entries. Search and host/user records stay untouched.
export function localizedItem(item) {
  const original = [...modules, ...widgets].find(entry => entry.id === item.id);
  const english = englishItems[item.id];
  if (!original || !english || item.title !== original.title || item.description !== original.description) return item;
  return { ...item, title: t(item.title, english[0]), description: t(item.description, english[1]) };
}
