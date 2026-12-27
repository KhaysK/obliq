#include "core/tools/activity.h"
#include "core/tools/agents.h"
#include "core/tools/ai_limits.h"
#include "core/tools/calculator.h"
#include "core/tools/key_machine.h"
#include "core/tools/line_edit.h"
#include "core/tools/match.h"
#include "core/tools/phrases.h"
#include "core/tools/quick_event.h"
#include "core/tools/racing.h"
#include "core/tools/reading.h"
#include "core/tools/search_results.h"
#include "core/tools/sign_in_code.h"
#include "core/tools/toast_text.h"
#include "core/tools/tools_preferences.h"
#include "core/tools/window_order.h"
#include "core/tools/workspaces.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace lume::tools;
using lume::calendar::Date;
#define CHECK(condition) do { if (!(condition)) { std::fprintf(stderr, "FAILED line %d: %s\n", __LINE__, #condition); std::exit(1); } } while (false)

static void Codes() {
    CHECK(SignInCode(L"Ваш код подтверждения: 482913. Никому его не говорите") == L"482913");
    CHECK(SignInCode(L"482 913 — ваш код для входа") == L"482913");
    CHECK(SignInCode(L"Код:5521") == L"5521");
    CHECK(SignInCode(L"Вход в аккаунт, пароль 5521") == L"5521");
    CHECK(SignInCode(L"Your login code is 482-913") == L"482913");
    CHECK(SignInCode(L"Verification code: 7KQ2XM") == L"7KQ2XM");
    CHECK(SignInCode(L"G-123456 is your Google verification code") == L"123456");
    for (const auto* text : {L"Встреча в 14:30, комната 204512", L"Your code review is ready, 2026", L"Промокод на покупку от 1990₽",
        L"Login from 192.168.1.10", L"Order #123456 login to view", L"Код домофона не работает", L"Вход в 18:30", L""})
        CHECK(SignInCode(text).empty());
}
static void Sums() {
    const auto is = [](const wchar_t* text, const wchar_t* want) { const auto v = Calculate(text); return v && NumberText(*v) == want; };
    CHECK(is(L"2*(3+4)", L"14")); CHECK(is(L"15% от 80", L"12")); CHECK(is(L"15% of 80", L"12")); CHECK(is(L"2,5 + 1", L"3.5"));
    CHECK(is(L"sqrt(2)^2", L"2")); CHECK(is(L"-2^2", L"-4")); CHECK(is(L"10/4=", L"2.5")); CHECK(is(L"1-0.9-0.1", L"0"));
    CHECK(is(L"120 х 3", L"360")); CHECK(is(L"3×4", L"12")); CHECK(is(L"2(3)", L"6")); CHECK(is(L"100000*100000", L"10000000000"));
    for (const auto* text : {L"", L"5", L"-5", L"3.14", L"1/0", L"2+", L"(2", L"photoshop 2024", L"7zip", L"e", L"1..2+1", L"."}) CHECK(!Calculate(text));
    CHECK(!Calculate(std::wstring(200, L'(') + L"1")); CHECK(!Calculate(L"2" + std::wstring(500, L'+') + L"1"));
}
static void Events() {
    const Date today{2026, 12, 23};   // Wednesday.
    const auto is = [&](const wchar_t* text, const wchar_t* title, Date day, int minutes) {
        const auto e = ReadEvent(text, today);
        return e && e->title == title && e->day == day && e->minutes.value_or(-1) == minutes;
    };
    CHECK(is(L"Стоматолог завтра в 15:00", L"Стоматолог", {2026, 12, 24}, 900));
    CHECK(is(L"позвонить маме в пятницу", L"позвонить маме", {2026, 12, 25}, -1));
    CHECK(is(L"Созвон в среду в 9:05", L"Созвон", {2026, 12, 30}, 545));
    CHECK(is(L"послезавтра в 15 часов встреча с Игорем", L"встреча с Игорем", {2026, 12, 25}, 900));
    CHECK(is(L"День рождения 5 января", L"День рождения", {2027, 1, 5}, -1));
    CHECK(is(L"Отчёт 28 декабря в 18", L"Отчёт", {2026, 12, 28}, 1080));
    CHECK(is(L"Dentist tomorrow 3 pm", L"Dentist", {2026, 12, 24}, 900));
    CHECK(is(L"lunch on Monday at 12am", L"lunch", {2026, 12, 28}, 0));
    CHECK(is(L"купить 2 билета", L"купить 2 билета", today, -1));
    CHECK(is(L"План на май", L"План на май", today, -1));
    CHECK(!ReadEvent(L"купить 2 билета", today)->dated); CHECK(ReadEvent(L"кино завтра", today)->dated);
    CHECK(!ReadEvent(L"завтра в 15:00", today)); CHECK(!ReadEvent(L"  ", today));
    CHECK(is(L"поезд 31 февраля", L"поезд 31 февраля", today, -1));
    const auto seconds = [](const wchar_t* text) { return ReadDuration(text).value_or(-1); };
    CHECK(seconds(L"25") == 1500); CHECK(seconds(L"10 мин") == 600); CHECK(seconds(L"1 ч 30 мин") == 5400); CHECK(seconds(L"1 ч 30") == 5400);
    CHECK(seconds(L"1,5 часа") == 5400); CHECK(seconds(L"90s") == 90); CHECK(seconds(L"1:30") == 90);
    for (const auto* text : {L"", L"0", L"25 часов", L"abc", L"1x", L"99999", L"мин", L"5 5"}) CHECK(seconds(text) == -1);
}
static void Matching() {
    const auto score = [](const wchar_t* q, const wchar_t* n) { return Score(q, n).value_or(-1); };
    CHECK(score(L"vsc", L"Visual Studio Code") > 0); CHECK(score(L"тел", L"Телеграм") > score(L"тел", L"Мой телефон"));
    CHECK(score(L"code", L"Visual Studio Code") > score(L"code", L"Unicodeine")); CHECK(score(L"елка", L"Ёлка") > 0);
    CHECK(score(L"photshop", L"Photoshop") > 0); CHECK(score(L"steam x", L"Steam") == -1); CHECK(score(L"", L"Steam") == -1);
    CHECK(score(L"steam", L"Steam") > score(L"steam", L"Steam Link"));
    CHECK(OtherLayout(L"ntktuhfv") == L"телеграм"); CHECK(OtherLayout(L"ыеуфь") == L"steam");
    CHECK(WebShortcut(L"yt lofi hip", false)->address == L"https://www.youtube.com/results?search_query=lofi%20hip");
    CHECK(WebShortcut(L"вики Дербент", false)->name == L"Википедия"); CHECK(!WebShortcut(L"yt", false)); CHECK(!WebShortcut(L"привет мир", false));
    CHECK(Encoded(L"ё&") == L"%D1%91%26");
    CHECK(WebAddress(L"github.com/x").value() == L"https://github.com/x"); CHECK(WebAddress(L"пример.рф"));
    for (const auto* text : {L"file.txt", L"me@mail.ru", L"привет", L".com", L"a b.com", L"https://"}) CHECK(!WebAddress(text));
}
static void Limits() {
    const auto claude = ReadClaudeLimits(R"({"model":{},"rate_limits":{"five_hour":{"used_percentage":34,"resets_at":1000},"seven_day":{"used_percentage":58.5,"resets_at":2000}}})", 5);
    CHECK(claude && claude->windows.size() == 2 && claude->windows[1].used == 58.5 && claude->Fullest(0)->length == 7 * 86400);
    CHECK(claude->Fullest(3000)->Used(3000) == 0);
    CHECK(!ReadClaudeLimits("nope", 0)); CHECK(!ReadClaudeLimits(R"({"rate_limits":{}})", 0)); CHECK(!ReadClaudeLimits(R"({"rate_limits":{"five_hour":{"used_percentage":"x"}}})", 0));
    const auto codex = ReadCodexLimits("{\"payload\":{\"rate_limits\":{\"primary\":{\"used_percent\":10.0,\"window_minutes\":300,\"resets_at\":50}}}}\n{\"x\":1}\n"
        "{\"payload\":{\"rate_limits\":{\"primary\":{\"used_percent\":46.0,\"window_minutes\":300,\"resets_at\":99},\"secondary\":{\"used_percent\":61.0,\"window_minutes\":10080,\"resets_in_seconds\":10}}}}\nbroken rate_limits\n", 100);
    CHECK(codex && codex->windows.size() == 2 && codex->windows[0].used == 46 && codex->windows[1].resetsAt == 110 && codex->windows[1].length == 604800);
    CHECK(!ReadCodexLimits("", 0)); CHECK(!ReadCodexLimits("\n\n", 0)); CHECK(!ReadCodexLimits("{\"payload\":{\"rate_limits\":null}}", 0));
    const LimitWindow window{80, 18000, 18000};
    CHECK(window.RunsOut(9000) && std::llabs(*window.RunsOut(9000) - 2250) < 3); CHECK(!LimitWindow({30, 604800, 604800}).RunsOut(432000));
    CHECK(LimitChange(89, 91) == LimitTurn::NearlyOut); CHECK(LimitChange(91, 95) == LimitTurn::None);
    CHECK(LimitChange(95, 89) == LimitTurn::None); CHECK(LimitChange(95, 0) == LimitTurn::Fresh);
}
static void Keys() {
    using K = KeyMachine;
    const KeysWanted on{true, true, false}, open{true, true, true};
    {   // Win+S is ours, Windows never sees S, and Win alone still opens Start.
        K m; CHECK(!m.Step(K::LWin, true, on).swallow);
        auto v = m.Step(K::S, true, on); CHECK(v.swallow && v.key == ToolKey::Search);
        v = m.Step(K::S, true, on); CHECK(v.swallow && v.key == ToolKey::None);   // Held down.
        CHECK(m.Step(K::S, false, on).swallow);
        v = m.Step(K::LWin, false, on); CHECK(!v.swallow && v.mask);
        m.Step(K::LWin, true, on); v = m.Step(K::LWin, false, on); CHECK(!v.swallow && !v.mask);
    }
    {   // Win+Shift+S, Ctrl+S and a plain S belong to others.
        K m; m.Step(K::LWin, true, on); m.Step(K::LShift, true, on); CHECK(!m.Step(K::S, true, on).swallow);
        K n; n.Step(K::LCtrl, true, on); CHECK(!n.Step(K::S, true, on).swallow);
        K p; CHECK(!p.Step(K::S, true, on).swallow);
        K q; q.Step(K::LWin, true, {}); CHECK(!q.Step(K::S, true, {}).swallow);
    }
    {   // Alt+Tab, other keys while it is open, then letting go.
        K m; m.Step(K::LAlt, true, on);
        auto v = m.Step(K::Tab, true, on); CHECK(v.swallow && v.key == ToolKey::Switch);
        CHECK(m.Step(K::Tab, false, open).swallow);
        m.Step(K::LShift, true, open); CHECK(m.Step(K::Tab, true, open).key == ToolKey::SwitchBack);
        v = m.Step('A', true, open); CHECK(v.swallow && v.key == ToolKey::SwitchKey);
        v = m.Step(K::LAlt, false, open); CHECK(!v.swallow && v.mask && v.key == ToolKey::SwitchDone);
        CHECK(m.Step('A', false, on).swallow);          // Its press was ours, so is its release.
        CHECK(!m.Step('A', true, on).swallow);
    }
    {   // Pressed before we listened: the release goes to Windows.
        K m; m.Step(K::LAlt, true, open); CHECK(!m.Step('A', false, open).swallow);
        K n; n.Step(K::LCtrl, true, on); n.Step(K::LAlt, true, on); CHECK(!n.Step(K::Tab, true, on).swallow);
    }
    {   // Win was let go on the lock screen.
        K m; m.Step(K::LWin, true, on); m.Agree('S', {}); CHECK(!m.Step(K::S, true, on).swallow);
    }
}
static void Activity() {
    ScreenTime time; time.Add(100, "a.exe", 60); time.Add(100, "b.exe", 90); time.Add(100, "a.exe", 60); time.Add(0, "x", 5); time.Add(100, "", 5);
    CHECK(time.Total(100) == 210 && time.Top(100, 1)[0].program == "a.exe" && time.Total(99) == 0);
    auto back = ScreenTime::Decode(time.Encode()); CHECK(back.Total(100) == 210);
    back.Add(140, "a.exe", 1); CHECK(back.Total(100) == 0 && back.Total(140) == 1);
    CHECK(ScreenTime::Decode("[]").Encode() == ScreenTime{}.Encode()); CHECK(ScreenTime::Decode("{\"days\":{\"5\":{\"a\":-9,\"b\":\"x\"}}}").Total(5) == 0);
    const auto days = ReadContributions("<td data-date=\"2026-12-24\" id=\"d-1\" data-level=\"3\" x></td><td id=\"d-0\" data-level=\"0\" data-date=\"2026-12-23\"></td><td data-date=\"bad\" data-level=\"1\">"
        "<tool-tip id=\"t1\" for=\"d-1\" x>1,013 contributions on December 24th.</tool-tip><tool-tip for=\"d-0\">No contributions.</tool-tip>");
    CHECK(days.size() == 2 && days[1].count == 1013 && days[1].level == 3 && days[0].count == 0 && days[1].day == days[0].day + 1);
    CHECK(ContributionStreak(days, days[1].day) == 1); CHECK(ContributionStreak({{1, 1, 1}, {2, 2, 2}, {3, 0, 0}}, 3) == 2);
    CHECK(ReadContributions("<td").empty()); CHECK(ValidGitHubName("KhaysK") && !ValidGitHubName("a/b") && !ValidGitHubName("") && !ValidGitHubName("-a"));
}
static void Toasts() {
    const auto lines = ToastLines("<toast launch=\"a>b\"><visual><binding><text>Bank &amp; Co</text><text hint='1'> Код: &#52;829&#x31;3\n</text><text/><textbox>x</textbox>"
        "<text><![CDATA[a<b]]></text></binding></visual><actions><input><text>no</text></input></actions></toast>");
    CHECK(lines.size() == 3 && lines[0] == "Bank & Co" && lines[1] == "Код: 482913" && lines[2] == "a<b");
    for (const auto* text : {"", "<text", "<text>", "<text a=\"", "<text></text>", "&"}) CHECK(ToastLines(text).empty());
    CHECK(ToastLines("<text>&bogus; &#99999999; &</text>")[0] == "&bogus; &#99999999; &");
}
static void Editing() {
    LineEdit e; e.Insert(L"привет мир"); CHECK(e.Caret() == 10);
    e.Back(true); CHECK(e.Text() == L"привет "); e.Back(false); CHECK(e.Text() == L"привет");
    e.Move(-1, true, false); CHECK(e.Selection() == L"т"); e.Insert(L"д\n\x01"); CHECK(e.Text() == L"привед ");
    e.SelectAll(); e.Move(-1, false, false); CHECK(e.Caret() == 0 && !e.Selected()); e.Back(true); CHECK(e.Text().size() == 7);
    e.Forward(true); CHECK(e.Text().empty()); e.Forward(false); e.Back(false); CHECK(e.Text().empty());
    e.Insert(std::wstring(500, L'a')); CHECK(e.Text().size() == LineEdit::Longest); e.Insert(L"b"); CHECK(e.Text().size() == LineEdit::Longest);
}
static void Preferences() {
    ToolsPreferences p; CHECK(p.On(Tool::Search) && !p.On(Tool::DockTint)); p.on[2] = false; p.engine = Engine::Google;
    CHECK(DecodeTools(EncodeTools(p)) == p); p.enabled = false; CHECK(!p.On(Tool::Search));
    CHECK(DecodeTools("{\"search\":1,\"engine\":\"x\",\"codes\":false}").on[1] == false); CHECK(DecodeTools("nope") == ToolsPreferences{});
}
static void Searching() {
    const std::vector<SearchApp> apps{{L"tg!App", L"Телеграм", L""}, {L"code", L"Visual Studio Code", L"C:\\c.exe"}, {L"steam:10", L"Counter-Strike", L"C:\\i.ico"}, {L"calc", L"Калькулятор", L""}};
    const std::vector<SearchWindow> windows{{7, L"Отчёт за декабрь — Word", L"C:\\w.exe"}};
    const std::vector<SearchFile> files{{L"C:\\d\\отчёт.docx", L"отчёт.docx", false}};
    const std::map<std::wstring, int> used{{L"calc", 3}, {L"code", 9}, {L"gone", 5}};
    SearchInput in; in.today = {2026, 12, 26}; in.apps = &apps; in.windows = &windows; in.files = &files; in.used = &used;
    const auto find = [&](const wchar_t* q) { in.query = q; return Search(in); };
    CHECK(find(L"").empty() && find(L"  ").empty());
    CHECK(find(L"тел")[0].value == L"tg!App"); CHECK(find(L"ntktuhfv")[0].value == L"tg!App"); CHECK(find(L"vsc")[0].value == L"code");
    CHECK(find(L"тел").back().kind == FoundKind::Address && find(L"тел").back().detail == L"Искать в интернете: Яндекс");
    CHECK(find(L"2+2")[0].value == L"4"); CHECK(find(L"counter")[0].detail == L"Игра" && find(L"counter")[0].icon == L"C:\\i.ico");
    auto timer = find(L"таймер 1 ч 30 чай"); CHECK(timer[0].kind == FoundKind::Timer && timer[0].number == 5400 && timer[0].detail == L"чай" && timer[0].title == L"Таймер на 1 ч 30 мин");
    CHECK(find(L"таймер чай")[0].kind != FoundKind::Timer);
    auto event = find(L"стоматолог завтра в 15:00"); CHECK(event[0].kind == FoundKind::Event && event[0].detail == L"завтра, 15:00" && event[0].event.title == L"стоматолог");
    CHECK(find(L"кино в пятницу")[0].detail == L"пт, 1 января");
    auto report = find(L"отчет"); CHECK(report[0].number == 7 && report[1].kind == FoundKind::File);
    CHECK(find(L"звук")[0].value == L"ms-settings:sound"); CHECK(find(L"выкл")[0].value == L"shutdown"); CHECK(find(L"yt lofi")[0].kind == FoundKind::Address);
    const auto start = SearchStart(in); CHECK(start.size() == 2 && start[0].value == L"code");
}
static void Windows() {
    const std::vector<NamedWindow> w{{L"Почта — Chrome", L"Google Chrome"}, {L"main.cpp", L"Visual Studio Code"}, {L"Телеграм", L"Telegram"}};
    CHECK((OrderWindows(w, L"") == std::vector<std::size_t>{0, 1, 2})); CHECK((OrderWindows(w, L"vsc") == std::vector<std::size_t>{1}));
    CHECK((OrderWindows(w, L"ntk") == std::vector<std::size_t>{2})); CHECK(OrderWindows(w, L"zzz").empty());
    const auto one = LayCards(1, 1000, 700, 232, 186, 12); CHECK(one.columns == 1 && one.rows == 1);
    const auto five = LayCards(5, 1000, 700, 232, 186, 12); CHECK(five.columns == 3 && five.rows == 2);
    const auto many = LayCards(99, 1000, 700, 232, 186, 12); CHECK(many.columns == 4 && many.rows == 3); CHECK(LayCards(3, 10, 10, 232, 186, 12).Page() == 1);
}
static void Agents() {
    const auto hook = [](const char* agent, const char* json, std::int64_t at) { return ReadAgentHook(agent, json, at); };
    const auto start = hook("claude", R"({"session_id":"a","cwd":"C:\\Work\\uyut-desktop\\","transcript_path":"t.jsonl","hook_event_name":"UserPromptSubmit","prompt":"secret"})", 100);
    CHECK(start && start->state == AgentState::Working && start->folder == "uyut-desktop" && start->text.empty() && start->transcript == "t.jsonl");
    const auto done = hook("claude", R"({"session_id":"a","cwd":"/x/uyut","hook_event_name":"Stop","last_assistant_message":"\n## **Готово**: `всё` собрано\nещё"})", 200);
    CHECK(done && done->state == AgentState::Done && done->text == "Готово: всё собрано");
    CHECK(hook("claude", R"({"session_id":"a","hook_event_name":"Notification","notification_type":"permission_prompt","message":"Claude needs your permission to use Bash"})", 1)->state == AgentState::Waiting);
    CHECK(hook("claude", R"({"session_id":"a","hook_event_name":"Notification","message":"Claude needs your permission to use Bash"})", 1)->state == AgentState::Waiting);
    CHECK(!hook("claude", R"({"session_id":"a","hook_event_name":"Notification","notification_type":"idle_prompt","message":"Claude is waiting"})", 1));
    CHECK(!hook("claude", R"({"session_id":"a","agent_id":"b","hook_event_name":"Stop"})", 1)); CHECK(!hook("claude", "[]", 1)); CHECK(!hook("claude", R"({"hook_event_name":"Stop"})", 1));
    const auto ask = hook("codex", R"({"session_id":"c","hook_event_name":"PermissionRequest","tool_name":"Bash","tool_input":{"command":"npm publish"}})", 300);
    CHECK(ask && ask->state == AgentState::Waiting && ask->text == "npm publish");
    const std::string longer(300, 'x'); const auto cut = hook("claude", ("{\"session_id\":\"a\",\"hook_event_name\":\"Stop\",\"last_assistant_message\":\"" + longer + "\"}").c_str(), 1); CHECK(cut->text.size() == 203);
    const auto again = DecodeAgentEvent(EncodeAgentEvent(*done)); CHECK(again && again->text == done->text && again->state == AgentState::Done && again->at == 200); CHECK(!DecodeAgentEvent("{}"));
    const std::string meta = R"({"timestamp":"x","type":"session_meta","payload":{"id":"c","cwd":"D:\\site","source":"cli"}})";
    const std::string go = "{\"type\":\"event_msg\",\"payload\":{\"type\":\"task_started\",\"turn_id\":\"1\"}}\n", end = "{\"type\":\"event_msg\",\"payload\":{\"type\":\"task_complete\",\"last_agent_message\":\"Done it\"}}\n";
    CHECK(ReadCodexSession(meta, go, 5)->state == AgentState::Working); CHECK(ReadCodexSession(meta, go + end, 5)->text == "Done it"); CHECK(ReadCodexSession(meta, go + end + go, 5)->state == AgentState::Working);
    CHECK(ReadCodexSession(meta, "cut\"}}\n{\"type\":\"event_msg\",\"payload\":{\"type\":\"turn_aborted\"}}", 5)->state == AgentState::Gone); CHECK(ReadCodexSession(meta, "", 5)->folder == "site");
    CHECK(!ReadCodexSession(R"({"type":"session_meta","payload":{"id":"s","source":{"subagent":"review"}}})", go, 5));
    CHECK(ClaudeInterrupted(R"({"type":"user","message":"[Request interrupted by user for tool use]"})")); CHECK(!ClaudeInterrupted("[Request interrupted by user]\n{\"type\":\"assistant\"}")); CHECK(!ClaudeInterrupted("x"));
    AgentBoard board; CHECK(!board.Take(*start)); CHECK(board.Shown("claude", 110)->state == AgentState::Working);
    CHECK(board.Take(*done)->text == done->text); CHECK(!board.Take(*done)); CHECK(!board.Take(*start)); CHECK(board.Shown("claude", 210)->state == AgentState::Done); CHECK(!board.Shown("claude", 2000)); CHECK(!board.Shown("codex", 210));
    // Two sources for one session: the file neither undoes what a hook said nor says it twice.
    AgentEvent file; file.agent = "codex"; file.session = "c"; file.file = true; file.state = AgentState::Working; file.at = 290; CHECK(!board.Take(file));
    CHECK(board.Take(*ask)); file.at = 301; CHECK(!board.Take(file)); CHECK(board.Shown("codex", 301)->state == AgentState::Waiting);
    file.at = 310; CHECK(!board.Take(file)); CHECK(board.Shown("codex", 311)->state == AgentState::Working);
    file.state = AgentState::Done; file.at = 320; CHECK(board.Take(file)); file.state = AgentState::Working; file.at = 322; CHECK(!board.Take(file)); CHECK(board.Shown("codex", 322)->state == AgentState::Done);
    AgentBoard late; CHECK(!late.Take(*done, true)); CHECK(late.All().size() == 1); CHECK(late.Tidy(200 + 700)); CHECK(late.All().empty());
    CHECK(!board.Take(*hook("claude", R"({"session_id":"a","hook_event_name":"SessionEnd"})", 400))); CHECK(!board.Shown("claude", 401));
    AgentBoard asked; asked.Take(*ask); asked.Touched("codex", "c", 301); CHECK(asked.Shown("codex", 302)->state == AgentState::Waiting); asked.Touched("codex", "c", 305); CHECK(asked.Shown("codex", 306)->state == AgentState::Working);
}
static void Phrases() {
    CHECK(ValidPhraseKey(L";адрес")); CHECK(ValidPhraseKey(L"ад.")); CHECK(!ValidPhraseKey(L"адрес")); CHECK(!ValidPhraseKey(L";")); CHECK(!ValidPhraseKey(L"; а"));
    PhraseMatcher m; m.SetKeys({L";адрес", L";ад", L"--"}); const auto type = [&](const wchar_t* text) { std::optional<std::size_t> out; for (; *text; ++text) out = m.Feed(*text); return out; };
    CHECK(type(L"привет ;ад") == std::optional<std::size_t>(1)); CHECK(m.Held().empty()); CHECK(!type(L"обычный текст")); CHECK(m.Held().empty()); CHECK(type(L";;ад") == std::optional<std::size_t>(1));
    m.SetKeys({L";адрес"}); CHECK(!type(L";адп")); CHECK(m.Held().empty()); CHECK(!type(L";адх")); type(L";адр"); m.Feed(L'к'); CHECK(m.Held().empty()); type(L";адр"); m.Back(); CHECK(m.Held() == L";ад"); CHECK(type(L"рес") == std::optional<std::size_t>(0));
    type(L";адр"); m.Reset(); CHECK(!type(L"ес"));
    const std::vector<Phrase> all{{L";адрес", L"Махачкала\nул. 1 \"а\""}, {L";ok", L"x"}}; const auto read = DecodePhrases(EncodePhrases({all[0]})); CHECK(read.size() == 1 && read[0] == all[0]); CHECK(DecodePhrases("x").empty());
    CHECK(DecodePhrases(R"({"phrases":[{"key":"слово","text":"a"},{"key":";a","text":""},{"key":";b","text":"1"},{"key":";b","text":"2"}]})").size() == 1);
    CHECK(FillPhrase(L"от {дата}, {time}, {дата}", 2026, 12, 7, 9, 5) == L"от 07.12.2026, 09:05, 07.12.2026");
}
static void Workspaces() {
    CHECK(ValidWorkspaceName("Работа")); CHECK(!ValidWorkspaceName("")); CHECK(!ValidWorkspaceName(" a")); CHECK(!ValidWorkspaceName("a\nb"));
    Workspace one; one.id = "1"; one.name = "Работа"; one.closeOthers = true; one.windows.push_back({"C:\\a.exe", "A", "\\\\.\\DISPLAY1", {0, 0, .5, 1}, true});
    const auto read = DecodeWorkspaces(EncodeWorkspaces({one, one})); CHECK(read.size() == 1 && read[0].name == one.name && read[0].closeOthers && read[0].windows[0].maximized && read[0].windows[0].place == one.windows[0].place);
    CHECK(DecodeWorkspaces("[]").empty()); CHECK(DecodeWorkspaces(R"({"workspaces":[{"id":"1","name":"a","windows":[]},5]})").empty());
    const Box small{0, 0, 1000, 700}, big{1000, 100, 3000, 1500}; const auto part = PlaceIn({100, 70, 600, 420}, small); const auto there = PlaceOn(part, big);
    CHECK(there.left == 1200 && there.top == 240 && there.right == 2200 && there.bottom == 940); const auto out = PlaceOn({-.5, .9, .5, 1.9}, small); CHECK(out.left == 0 && out.bottom == 700 && out.right == 1000);
    CHECK((MatchWindows({"C:\\A.exe", "c:\\a.exe", "b"}, {"x", "c:\\a.exe", "B"}) == std::vector<int>{1, -1, 2}));
    WallpaperClock clock; CHECK(SlotAt(clock, 10, 7 * 60).night && SlotAt(clock, 10, 7 * 60).number == SlotAt(clock, 9, 23 * 60).number); CHECK(!SlotAt(clock, 10, 8 * 60).night); CHECK(SlotAt(clock, 10, 20 * 60).number == 21);
    clock.dayStart = 6 * 60; clock.nightStart = 30; CHECK(!SlotAt(clock, 5, 10).night); CHECK(SlotAt(clock, 5, 60).night); CHECK(!SlotAt(clock, 5, 12 * 60).night); CHECK(SlotAt(clock, 6, 10).number == SlotAt(clock, 5, 800).number);
}
static void Racing() {
    CHECK(RaceTime("1970-01-02", "01:30:00Z") == 91800); CHECK(!RaceTime("2026-13-01", "")); CHECK(!RaceTime("", ""));
    const auto season = ReadSeason(R"({"MRData":{"RaceTable":{"season":"2026","Races":[{"round":"2","raceName":"Chinese Grand Prix","Circuit":{"Location":{"locality":"Shanghai"}},"date":"2026-03-15","time":"07:00:00Z","Sprint":{"date":"2026-03-14","time":"03:00:00Z"}},
        {"round":"1","raceName":"Australian Grand Prix","date":"2026-03-08","time":"04:00:00Z","Qualifying":{"date":"2026-03-07","time":"05:00:00Z"}}]}}})");
    CHECK(season.year == 2026 && season.races.size() == 2 && season.races[0].round == 1 && season.races[0].qualifying && season.races[1].sprint); const auto first = season.races[0].start;
    CHECK(NextRace(season, first + 3600)->round == 1); CHECK(NextRace(season, first + 8000)->round == 2); CHECK(!NextRace(season, first + 30 * 86400)); CHECK(RaceName(season.races[1], false) == L"Гран-при Китая"); CHECK(ReadSeason("x").races.empty());
    const auto table = ReadStandings(R"({"MRData":{"StandingsTable":{"StandingsLists":[{"season":"2026","round":"23","DriverStandings":[{"position":"1","points":"442.5","Driver":{"driverId":"antonelli","familyName":"Antonelli"},"Constructors":[{"name":"Mercedes"}]},{"points":"3","Driver":{"driverId":"new","familyName":"Néw"}}]}]}}})");
    CHECK(table.drivers.size() == 2 && table.drivers[1].place == 2 && table.drivers[0].team == "Mercedes"); CHECK(DriverName(table.drivers[0], false) == L"Антонелли" && DriverName(table.drivers[1], false) == L"Néw"); CHECK(PointsText(442.5) == L"442.5" && PointsText(3) == L"3");
    CHECK(TimeUntil(100, 200, false) == L"идёт сейчас"); CHECK(TimeUntil(86400 * 3 + 4 * 3600, 0, false) == L"3 дня 4 ч"); CHECK(TimeUntil(86400 * 71, 0, false) == L"71 день"); CHECK(TimeUntil(86400 * 12, 0, false) == L"12 дней"); CHECK(TimeUntil(7800, 0, false) == L"2 ч 10 мин"); CHECK(TimeUntil(59, 0, true) == L"1 min");
}
static void Reading() {
    CHECK(BestReading({L"npHBeT, KaK nena 3aBTpa", L"Привет, как дела завтра"}) == L"Привет, как дела завтра"); CHECK(BestReading({L"const value = 5", L"сопзt vа1uе = 5"}) == L"const value = 5"); CHECK(BestReading({L"", L"12:30"}) == L"12:30"); CHECK(BestReading({}).empty());
}
int main() { Agents(); Phrases(); Workspaces(); Racing(); Reading(); Windows(); Searching(); Toasts(); Editing(); Preferences(); Codes(); Sums(); Events(); Matching(); Limits(); Keys(); Activity(); }
