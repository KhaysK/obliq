// Every visible text is written as t(Russian, English).
let language = "ru";

export const languages = ["ru", "en"];

export function setLanguage(value) {
  language = value === "en" ? "en" : "ru";
  return language;
}

export function getLanguage() {
  return language;
}

export function t(russian, english = russian) {
  return language === "en" ? english : russian;
}
