// Win31Desktop.cpp —— Windows 3.1 桌面模拟器
//
// 单文件源码（unity build 展平版）。开发时按模块拆在 src\part01..09.inc，
// 发布时按同样顺序拼接成这一个文件，编译行为与拆分版完全一致。
//
// 依赖：mingw-w64（g++ 13+ / C++17）、WebView2 SDK 头文件（WebView2.h）。
// 链接：-lgdi32 -luser32 -lcomdlg32 -lgdiplus -lcomctl32 -lws2_32 -lwinmm
//       -lole32 -luuid -lurlmon -lshell32 -ladvapi32 -lcrypt32 -mwindows
//

// ============================================================================
// part01.inc
// ============================================================================
// Win31Desktop.cpp// 完整Windows 3.1桌面模拟 - 中文版
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <windowsx.h>
#include <richedit.h>
#include <gdiplus.h>
#include "WebView2.h"
#include <urlmon.h>
#include <algorithm>
#include <map>
#include <vector>
#include <set>
#include <string>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <cctype>
#include <fstream>
#include <sstream>
#include <stdarg.h>
#include <cstdio>
#include <regex>
#pragma comment(lib, "gdi32")
#pragma comment(lib, "user32")
#pragma comment(lib, "comdlg32")
#pragma comment(lib, "comctl32")
#pragma comment(lib, "gdiplus")
#pragma comment(lib, "ws2_32")
using namespace Gdiplus;
// ======================== 常量定义 ========================
const char DESKTOP_CLASS[] = "Win31Desktop";
const char TITLE_CLASS[] = "Win31Title";
const char APP_CLASS[] = "Win31App";
// 颜色常量（桌面背景 / 标题条颜色可在控制面板修改，见下方全局变量）
const COLORREF COLOR_TITLE_DEFAULT_BG = RGB(0x00, 0x00, 0x80);
const COLORREF COLOR_TITLE_DEFAULT_TEXT = RGB(0xFF, 0xFF, 0xFF);
const COLORREF COLOR_WINDOW_FRAME = RGB(0x00, 0x00, 0x00);
const COLORREF COLOR_BUTTON_FACE = RGB(0xC0, 0xC0, 0xC0);
const COLORREF COLOR_BUTTON_HIGHLIGHT = RGB(0xFF, 0xFF, 0xFF);
const COLORREF COLOR_BUTTON_SHADOW = RGB(0x80, 0x80, 0x80);
// 应用程序类型
enum AppType {
	APP_PROGMAN = 0,
	APP_CLOCK,
	APP_NOTEPAD,
	APP_CALCULATOR,
	APP_SOLITAIRE,
	APP_MINED,
	APP_WINVER,
	APP_TASKMAN,
	APP_ABOUT,
	APP_FILEMAN,
	APP_WRITE,
	APP_PAINT,
	APP_TERMINAL,
	APP_PSHELL,
	APP_CPPEDIT,
	APP_PYEDIT,
	APP_CONTROL,
	APP_REVERSI,
	APP_TASK_LIST,
	APP_CHARMAP,
	APP_CLIPVIEW,
	APP_HELP,
	APP_SYSEDIT,
	APP_IE,
	APP_SNDREC,
	APP_MACROREC,
	APP_CARDFILE,
	APP_CALENDAR,
	APP_MPLAYER,
	APP_SYSINFO,
	APP_PIFEDIT,
	APP_PACKAGER,
	APP_FONTVIEW,
	APP_CHAT,
	APP_PRINTMAN,
	APP_FREDOS}
;
static LRESULT CALLBACK SndRecWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
static LRESULT CALLBACK MacroRecWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
static LRESULT CALLBACK CardfileWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
static LRESULT CALLBACK CalendarWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
static LRESULT CALLBACK MPlayerWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
static LRESULT CALLBACK SysInfoWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
static LRESULT CALLBACK PifWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
static LRESULT CALLBACK PackagerWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
static LRESULT CALLBACK FontViewWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
static LRESULT CALLBACK ChatWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
// ======================== 全局变量 ========================
HINSTANCE g_hInst;
HWND g_hDesktop;
std::vector<HWND> g_appWindows;
bool g_systemShutdown = false;
HBITMAP g_hWallpaper = NULL;
char g_currentWallpaper[MAX_PATH] = "";
bool g_showWallpaper = true;
// ---- 颜色方案（控制面板可改，INI 持久化）----
COLORREF g_colorDesktopBg = RGB(0x00, 0x80, 0x80);
COLORREF g_colorTitleBg = RGB(0x00, 0x00, 0x80);
COLORREF g_colorTitleText = RGB(0xFF, 0xFF, 0xFF);
// ---- #28 键盘布局（0 QWERTY 1 Dvorak 2 AZERTY 3 QWERTZ）----
int g_kbLayout = 0;
// ---- #29 深色模式：跟随系统 AppsUseLightTheme ----
bool g_darkMode = false;
// ---- #24 WEP 退出链：注册的回调在退出时按注册逆序执行 ----
struct WepEntry { const char* name;
 void (*fn)();
 }
;
static std::vector<WepEntry> g_wepChain;
static void WepRegister(const char* name, void (*fn)()) {
	g_wepChain.push_back({name, fn}
);
}
static void WepRunAll() {
	FILE* f = NULL;
	CreateDirectoryA("D:\\win3.1", NULL);
	f = fopen("D:\\win3.1\\WEP.LOG", "ab");
	if (f) {
		SYSTEMTIME st;

	GetLocalTime(&st);

	fprintf(f, "[%04d-%02d-%02d %02d:%02d:%02d] WEP 开始，共 %d 个回调（逆序）\r\n",

		st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, (int)g_wepChain.size());
	}
	for (int i = (int)g_wepChain.size() - 1;
 i >= 0;
 i--) {
		if (f) fprintf(f, "  WEP: %s ... ", g_wepChain[i].name);

	if (g_wepChain[i].fn) g_wepChain[i].fn();

	if (f) fprintf(f, "done\r\n");
	}
	if (f) { fprintf(f, "[WEP 完成]\r\n");
 fclose(f);
 }
	g_wepChain.clear();
}
// #27 区域格式（定义在 part04，按控制面板「国际」的国家输出日期/时间/货币）
void CtrlFormatDateFull(char* out, int n);
void CtrlFormatTimeFull(char* out, int n);
void CtrlFormatMoney(double v, char* out, int n);
void ApplyColorScheme();
void ThemeInit();
void TrayInit(HWND owner);
void TrayRemove();
void ImeToggle();
void ImeInit();
void OpenPluginWindow(HWND owner);
void OpenScriptWindow(HWND owner);
void LangAutoTranslateTick();
// ---- 桌面图案 8x8（1 = 前景点），平铺成 64x64 位图 ----
BYTE g_pattern[8][8] = {
	{1, 1, 0, 0, 1, 1, 0, 0}
,
	{1, 0, 0, 0, 0, 1, 0, 0}
,
	{0, 0, 0, 0, 0, 0, 0, 0}
,
	{0, 0, 0, 1, 0, 0, 0, 0}
,
	{1, 1, 0, 0, 1, 1, 0, 0}
,
	{1, 0, 0, 0, 0, 1, 0, 0}
,
	{0, 0, 0, 0, 0, 0, 0, 0}
,
	{0, 0, 0, 1, 0, 0, 0, 0}
}
;
COLORREF g_patternFg = RGB(0x00, 0x60, 0x60);
COLORREF g_patternBg = RGB(0x00, 0x80, 0x80);
bool g_usePattern = true;
HBITMAP g_hPatternBmp = NULL;
// ---- 屏幕保护 ----
int g_lang = 0;
                 // 0=中文 1=English 2=日本語
int g_saverType = 0;
            // 0=关 1=飘带 2=星空 3=跑马灯
int g_saverTimeoutMin = 5;
char g_saverPassword[64] = "";
   // 屏保密码，空 = 不保护
bool g_highContrast = false;
              // 跟随系统高对比度配色
HWND g_hSaverWnd = NULL;
// ---- 最小化到桌面的图标 ----
std::vector<HWND> g_deskIcons;
// ---- 桌面快捷方式（D:\win3.1\DESKTOP\*.LNK，纯文本 [Shortcut] / Name= / Target=）----
struct DeskLink { std::string file;
 std::string name;
 std::string target;
 }
;
std::vector<DeskLink> g_deskLinks;
static int g_deskMenuLink = -1;
          // 右键落在哪个快捷方式上，-1 = 空白处
static void DeskLinksLoad(void);
static void DeskLinkRect(int i, RECT* r);
static void DeskLinkLaunch(int i);
static bool DeskLinkCreate(HWND owner);
static void DeskLinkDelete(int i);
// ---- 应用窗口子类化（统一拦截最小化 / 控制菜单）----
struct SubRec { HWND hWnd;
 WNDPROC orig;
 }
;
std::vector<SubRec> g_subs;
// ---- 应用窗口尺寸记忆 ----
int g_winW = 0, g_winH = 0, g_winX = 0, g_winY = 0;
// ======================== INI 配置（WIN.INI 风格） ========================
static const char* g_iniPath = "D:\\win3.1\\WIN.INI";
// 手写 INI 落盘：WritePrivateProfileStringA 在部分机器/安全软件下会返回 0（拒绝访问），// 自己解析节与键并整体重写，保证配置真的存得住。文件按 ANSI(GBK) 读写，不改动原有字节。
static bool IniWriteManual(const char* sec, const char* key, const char* val) {
	std::string content;
	FILE* f = fopen(g_iniPath, "rb");
	if (f) {
		char buf[4096];

	size_t n;

	while ((n = fread(buf, 1, sizeof(buf), f)) > 0) content.append(buf, n);

	fclose(f);
	}
	std::vector<std::string> lines;
	size_t i = 0;
	while (true) {
		size_t j = content.find('\n', i);

	std::string line = (j == std::string::npos) ? content.substr(i) : content.substr(i, j - i);

	if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);

	lines.push_back(line);

	if (j == std::string::npos) break;

	i = j + 1;
	}
	std::string secHead = "[";
	secHead += sec;
	secHead += "]";
	while (!lines.empty() && lines[lines.size() - 1].empty()) lines.pop_back();
   // 去掉尾部空行

int secIdx = -1;
	for (int k = 0;
 k < (int)lines.size();
 k++)
		if (_stricmp(lines[k].c_str(), secHead.c_str()) == 0) { secIdx = k;
 break;
 }
	if (secIdx < 0) {
		if (!lines.empty()) lines.push_back("");

	lines.push_back(secHead);

	lines.push_back(std::string(key) + "=" + val);
	}
 else {
		int end = (int)lines.size();

	for (int k = secIdx + 1;
 k < (int)lines.size();
 k++)

	if (!lines[k].empty() && lines[k][0] == '[') { end = k;
 break;
 }

	bool done = false;

	for (int k = secIdx + 1;
 k < end;
 k++) {

	size_t eq = lines[k].find('=');

		if (eq == std::string::npos) continue;

		std::string name = lines[k].substr(0, eq);

		while (!name.empty() && name[name.size() - 1] == ' ') name.erase(name.size() - 1);

		if (_stricmp(name.c_str(), key) == 0) {

		lines[k] = std::string(key) + "=" + val;

	done = true;

	break;

		}

	}

	if (!done) {

	int at = end;
                                        // 追加在本节末尾（跳过空行）

	while (at > secIdx + 1 && lines[at - 1].
empty()) at--;

		lines.insert(lines.begin() + at, std::string(key) + "=" + val);

	}
	}
	std::string out;
	for (size_t k = 0;
 k < lines.size();
 k++) { out += lines[k];
 out += "\r\n";
 }
	f = fopen(g_iniPath, "wb");
	if (!f) return false;
	fwrite(out.data(), 1, out.size(), f);
	fclose(f);
	return true;
}
static void IniSetStr(const char* sec, const char* key, const char* val) {
	// 不走 WritePrivateProfileStringA：它在部分环境会“返回成功但只写进内存缓存”，
	// 进程退出时缓存并不保证落盘，实测配置会丢。这里直接整体重写文件。

IniWriteManual(sec, key, val);
}
static void IniSetInt(const char* sec, const char* key, int val) {
	char b[32];
	sprintf(b, "%d", val);
	IniSetStr(sec, key, b);
}
static bool IniReadValue(const char* sec, const char* key, char* out, int n) {
	// 不用 GetPrivateProfileStringA：本机会返回系统缓存里的旧值（即使文件已改），
	// 所以这里直接读文件解析，行为可预期。
	out[0] = 0;
	FILE* f =
fopen(g_iniPath, "rb");
	if (!f) return false;
	std::string content;
	char buf[4096];
	size_t got = 0;
	while ((got = fread(buf, 1, sizeof(buf), f)) > 0) content.append(buf, got);
	fclose(f);
	std::string secHead = "[";
	secHead += sec;
	secHead += "]";
	size_t i = 0;
	int secIdx = -1, endIdx = -1, idx = 0;
	while (i <= content.size()) {
		size_t j = content.find('\n', i);

	std::string line = (j == std::string::npos) ? content.substr(i) : content.substr(i, j - i);

	if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);

	if (secIdx < 0) {

	if (_stricmp(line.c_str(), secHead.c_str()) == 0) secIdx = idx;

	}
 else if (!line.empty() && line[0] == '[') {

	endIdx = idx;

		break;

	}

	idx++;

	if (j == std::string::npos) break;

	i = j + 1;
	}
	if (secIdx < 0) return false;
	if (endIdx < 0) endIdx = idx;
	// 第二轮：取节内 key
	i = 0; idx = 0;
	while (i <= content.
size()) {
		size_t j = content.find('\n', i);

	std::string line = (j == std::string::npos) ? content.substr(i) : content.substr(i, j - i);

	if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);

	if (idx > secIdx && idx < endIdx) {

	size_t eq = line.find('=');

		if (eq != std::string::npos) {

		std::string name = line.substr(0, eq);

	while (!name.empty() && name[name.size() - 1] == ' ') name.erase(name.size() - 1);

	if (_stricmp(name.c_str(), key) == 0) {

	std::string val = line.substr(eq + 1);

		while (!val.empty() && (val[0] == ' ' || val[0] == '\t')) val.erase(0, 1);

		strncpy(out, val.c_str(), n - 1);

		out[n - 1] = 0;

		return true;

	}

		}

	}

	idx++;

	if (j == std::string::npos) break;

	i = j + 1;
	}
	return false;
}
static int IniGetInt(const char* sec, const char* key, int def) {
	// 不用 GetPrivateProfileIntA（同样会拿到缓存旧值）。

char b[64] = "";
	if (!IniReadValue(sec, key, b, 64)) return def;
	if (!b[0]) return def;
	return atoi(b);
}
static void IniGetStr(const char* sec, const char* key, const char* def, char* out, int n) {
	if (!IniReadValue(sec, key, out, n)) {
		strncpy(out, def, n - 1);

	out[n - 1] = 0;
	}
}
static COLORREF IniGetColor(const char* sec, const char* key, COLORREF def) {
	char buf[64] = "";
	IniGetStr(sec, key, "", buf, 64);
	int r = 0, g = 0, b = 0;
	if (sscanf(buf, "%d,%d,%d", &r, &g, &b) == 3) return RGB(r, g, b);
	return def;
}
static void IniSetColor(const char* sec, const char* key, COLORREF c) {
	char b[32];
	sprintf(b, "%d,%d,%d", (int)GetRValue(c), (int)GetGValue(c), (int)GetBValue(c));
	IniSetStr(sec, key, b);
}
// 文件管理器虚拟 C 盘根目录（所有文件都存这里）
static const char* g_virtualRoot = "D:\\win3.1";
// ---- 控制面板「日期/时间」：只调本程序内部时钟的偏移，绝不动系统时间 ----
static long long g_timeOffsetSec = 0;
static void Win31Now(SYSTEMTIME* st) {
	SYSTEMTIME t;
	GetLocalTime(&t);
	if (g_timeOffsetSec == 0) { *st = t;
 return;
 }
	FILETIME ft;
	SystemTimeToFileTime(&t, &ft);
	ULARGE_INTEGER u;
	u.LowPart = ft.dwLowDateTime;
	u.HighPart = ft.dwHighDateTime;
	u.QuadPart += (ULONGLONG)(g_timeOffsetSec * 10000000LL);
	ft.dwLowDateTime = u.LowPart;
	ft.dwHighDateTime = u.HighPart;
	FileTimeToSystemTime(&ft, st);
}
// 编辑器预打开文件（文件管理器双击 .cpp/.py 时传入）
static char g_openCppPath[MAX_PATH] = "";
static char g_openPyPath[MAX_PATH] = "";
// 其它内置程序预打开路径（文件关联双击 / 拖放时传入，创建窗口后读一次并清零）
static char g_openDocPath[MAX_PATH] = "";
      // 记事本
static char g_openWritePath[MAX_PATH] = "";
    // 写字板
static char g_openBmpPath[MAX_PATH] = "";
      // 画图
static char g_openDirPath[MAX_PATH] = "";
      // 文件管理器（定位到目录）
static char g_openMediaPath[MAX_PATH] = "";
    // 媒体播放器// ======================== 窗口过程声明 ========================
LRESULT CALLBACK DesktopWndProc(HWND, UINT, WPARAM, LPARAM);
// 桌面右键菜单的唯一实现：所有入口（WM_CONTEXTMENU / 子类化转发）都调它，// 以后加“新建快捷方式 / 排列图标”只改这一处
static void DeskContextMenu(HWND owner, int x, int y);
LRESULT CALLBACK RunDlgWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK TitleWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK AppWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK NotepadWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK CalculatorWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK SolitaireWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK MinesweeperWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK WinVerWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK TaskManWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK AboutWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK FileManWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK WriteWndProc(HWND, UINT, WPARAM, LPARAM);
static std::string IEMdToHtml(const std::string& md, const char* title);
static bool WritePdfExport(const char* path, const std::string& text);
LRESULT CALLBACK PaintWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK TerminalWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK PShellWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK CppEditWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK PyEditWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK InputDlgWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK IEWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK FredOSWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK BootDOSWndProc(HWND, UINT, WPARAM, LPARAM);
static void RunBootDOSShell();
// ======================== 辅助函数 ========================
void Draw3DRect(HDC hdc, RECT* rect, bool raised);
HWND CreateApplication(int appType, HWND parent, int x, int y, int w, int h);
void RegisterAppClasses(HINSTANCE hInst);
HBITMAP LoadWallpaper(const char* filename);
void DrawWallpaper(HDC hdc, RECT* rect);
void DrawDesktopPattern(HDC hdc, RECT* rect);
LRESULT CALLBACK ControlPanelWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK CtrlPageWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK ReversiWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK TaskListWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK SaverWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK AppChromeProc(HWND, UINT, WPARAM, LPARAM);
// 拖放 / 关联打开 / 文件管理器拖拽（定义在“附件补齐”一节）
static void HandleDroppedFiles(HWND hWnd, HDROP hDrop);
static void DispatchOpenPath(const char* path, HWND owner);
static int AssocLookup(const char* path);
static void FmListDragInstall(HWND hList);
static void PrintPreviewOpen(HWND owner, const char* appName, const char* text, const char* curFile);
// 系统工具窗口（定义在“附件补齐”一节）
static void DfOpen(void);
static void SdOpen(void);
static void SsOpen(void);
          // 声音方案编辑器
static void FontMgrOpen(void);
     // 字体安装/删除
static void DrWatsonOpen(void);
    // Dr.Watson 崩溃报告
static void SysMonOpen(void);
      // 系统监视器
static void FindReplaceOpen(HWND owner, HWND hEdit);
  // 增强查找替换
static void GameStatsOpen(void);
                      // 游戏统计 / 排行榜
static int GameStatGet(const char* sec, const char* key);
static void GameStatAdd(const char* sec, const char* key, int delta);
static bool GameStatBest(const char* sec, const char* key, int val);
LRESULT CALLBACK CharMapWndProc(HWND, UINT, WPARAM, LPARAM);
static void PrintDocToPrn(HWND hWnd, const char* appName, const char* text, const char* curFile);
static bool DeskLinkCreateFromPath(const char* path, char* outName);
static void DeskLinksLoad();
LRESULT CALLBACK ClipViewWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK HelpWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK SysEditWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK SecDlgWndProc(HWND, UINT, WPARAM, LPARAM);
static void OpenSecDialog();
static LRESULT CALLBACK AltTabWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
static LRESULT CALLBACK PrintManWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
static void AltTabShow();
static void AltTabCommit();
static void ApplyLanguage(int lang);
static void ArrangeWin31Windows(int mode);
static void CaptureDesktopShot(void);
static void RegEditOpen(void);
static void RecentAdd(const char* path);
static void RebuildRecentMenu();
static void OpenRecent(int idx);
static void FmSendToBin(const char* path);
LRESULT CALLBACK ProgManWndProc(HWND, UINT, WPARAM, LPARAM);
void OpenHelpWindow(HWND owner, const char* topic);
void HandleGlobalHotkey(MSG* msg);
HFONT GetCachedFont(int size, int weight, bool italic, const char* face);
HPEN GetCachedPen(COLORREF c, int w);
HBRUSH GetCachedBrush(COLORREF c);
void ClearGDICache();
// ---------- #28 窗口状态统一登记 ----------// 每个窗口持有的状态对象都在这里留一条（HWND + 种类），关窗时销账。// 系统信息面板显示存活数量，数字跟打开的窗口对不上就是有窗口漏了状态。
static std::vector<std::pair<HWND, std::string> > g_stateLive;
static void StateReg(HWND h, const char* kind) {
	g_stateLive.push_back(std::make_pair(h, std::string(kind)));
}
static void StateUnreg(HWND h) {
	for (size_t i = 0;
 i < g_stateLive.size();
 i++)
		if (g_stateLive[i].first == h) { g_stateLive.erase(g_stateLive.begin() + i);
 return;
 }
}
static int StateLiveCount() { return (int)g_stateLive.size();
 }
static std::string StateLiveSummary() {
	if (g_stateLive.empty()) return "无";
	std::string s;
	for (size_t i = 0;
 i < g_stateLive.size();
 i++) {
		if (i) s += ", ";

	s += g_stateLive[i].second;
	}
	char buf[96];
	snprintf(buf, sizeof(buf), "%d (%s)", (int)g_stateLive.size(), s.c_str());
	return std::string(buf);
}
void DrawDesktopIcons(HDC hdc);
void DeskIconRemove(HWND hWnd);
void DeskIconAdd(HWND hWnd);
void StartScreenSaver();
static void ShowTaskList();
static void CloseAllAppWindows(HWND owner);
      // 选项 → 关闭全部窗口（实现见 part08）
static bool WLogIsOn();
static void WLogSetOn(bool on);
static void WLogLine(const char* fmt, ...);
static void ShowBootSplash();
static void MyComputerOpen();
static void HexEditOpen();
static void TetrisOpen();
static void SnakeOpen();
static void OpenShutdownDialog();
static void OpenBlackTaskList();
static void PMRunStartupGroup();
// ---- part09（N1 批次）里定义、被前面分片用到的入口 ----
static bool W31DropDispatch(HWND h, HDROP drop);
static void W31DropRegister(const char* cls, bool (*fn)(HWND, HDROP));
static void W31ShowItemProperties(int gi, int idx);
static void W31RegisterPart09Classes(HINSTANCE hi);
static void W31SessionSave();
static void W31SessionSnapshot();
static void W31SessionRestore();
static void N1InstallAll();
static void OpenCtrlPage(HWND owner, int page);
static void ApplyDesktopSettings();
static void DeskIconRect(int i, RECT* r);
static void DeskSortIcons(int mode);
static void DeskIconRestore(HWND hWnd);
static void DownloadMgrOpen();
static void ProjectMgrOpen();
static std::string Win31Prompt(HWND owner, const char* title, const char* label, const char* init);
static COLORREF PickColor(HWND owner, COLORREF init);
static LRESULT CALLBACK FindDlgWndProc(HWND, UINT, WPARAM, LPARAM);
static LRESULT CALLBACK IconEdWndProc(HWND, UINT, WPARAM, LPARAM);
static void IconEdOpen(HWND owner, int gi, const char* item);
// ======================== 壁纸函数 ========================
static HBITMAP LoadWallpaperViaGdiplus(const char* filename) {
	// 把 GBK 文件名转成宽字符
	wchar_t wname[MAX_PATH * 2];

MultiByteToWideChar(CP_ACP, 0, filename, -1, wname, MAX_PATH * 2);
	Bitmap bmp(wname);
	if (bmp.GetLastStatus() != Ok) return NULL;
	HBITMAP hbmp = NULL;
	bmp.GetHBITMAP(Color(255, 255, 255), &hbmp);
	return hbmp;
}
HBITMAP LoadWallpaper(const char* filename) {
	HBITMAP hBitmap = (HBITMAP)LoadImage(NULL, filename, IMAGE_BITMAP, 0, 0,

		 LR_LOADFROMFILE | LR_DEFAULTSIZE);
	if (hBitmap) return hBitmap;
	// BMP 之外（jpg/png/gif 等）用 GDI+ 加载
	hBitmap =
LoadWallpaperViaGdiplus(filename);
	if (!hBitmap) {
		hBitmap = (HBITMAP)LoadImage(GetModuleHandle(NULL), filename, IMAGE_BITMAP, 0, 0, LR_DEFAULTCOLOR);
	}
	return hBitmap;
}
// ---- 生成 Win3.1 风格默认壁纸（D:\win3.1\WIN31.BMP，缺失时自动重建）----
static void SaveBmp24(HDC hdc, HBITMAP hbmp, int w, int h, const char* path) {
	BITMAPINFOHEADER bi = {}
;
	bi.biSize = sizeof(bi);
	bi.biWidth = w;
	bi.biHeight = h;
	bi.biPlanes = 1;
	bi.biBitCount = 24;
	bi.biCompression = BI_RGB;
	int stride = ((w * 3 + 3) / 4) * 4;
	int size = stride * h;
	BYTE* buf = (BYTE*)malloc(size);
	if (!buf) return;
	memset(buf, 0, size);
	GdiFlush();
	GetDIBits(hdc, hbmp, 0, h, buf, (BITMAPINFO*)&bi, DIB_RGB_COLORS);
	FILE* f = fopen(path, "wb");
	if (!f) { free(buf);
 return;
 }
	BITMAPFILEHEADER bh = {}
;
	bh.bfType = 0x4D42;
	bh.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
	bh.bfSize = bh.bfOffBits + size;
	fwrite(&bh, sizeof(bh), 1, f);
	fwrite(&bi, sizeof(bi), 1, f);
	fwrite(buf, size, 1, f);
	fclose(f);
	free(buf);
}
static void EnsureWin31Wallpaper() {
	char path[MAX_PATH];
	sprintf(path, "%s\\WIN31.BMP", g_virtualRoot);
	if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES) return;
	const int W = 640, H = 480;
	HDC scr = GetDC(NULL);
	HDC dc = CreateCompatibleDC(scr);
	HBITMAP bmp = CreateCompatibleBitmap(scr, W, H);
	HGDIOBJ ob = SelectObject(dc, bmp);
	// 经典青绿桌面色
	RECT all = {0, 0, W, H
};
	FillRect(dc, &all, GetCachedBrush(RGB(0, 128, 128)));
	// 四面小旗（Win3.1 徽标）

int fx = 200, fy = 120, pw = 60, ph = 52;
	COLORREF pane[4] = {RGB(255, 0, 0), RGB(0, 160, 0), RGB(0, 0, 255), RGB(255, 255, 0)}
;
	for (int r = 0;
 r < 2;
 r++) {
		for (int c = 0;
 c < 2;
 c++) {

	int sx = fx + c * (pw + 3);

		int sy = fy + r * (ph + 3);

		int skew = (r == 0) ? 10 : 0;

		POINT q[4];

		q[0].x = sx + skew;
              q[0].y = sy;

		q[1].x = sx + pw + skew - 6;
     q[1].y = sy;

		q[2].x = sx + pw;
                q[2].y = sy + ph;

		q[3].x = sx - 6;
                 q[3].y = sy + ph;

		HBRUSH b = GetCachedBrush(pane[r * 2 + c]);

		HGDIOBJ obr = SelectObject(dc, b);

		HGDIOBJ opn = SelectObject(dc, GetStockObject(NULL_PEN));

		Polygon(dc, q, 4);

		SelectObject(dc, obr);

		SelectObject(dc, opn);

	}
	}
	// 旗杆
	RECT pole = {fx - 14, fy - 8, fx - 6, fy + 2 * (ph + 3) + 20
};
	FillRect(dc, &pole, GetCachedBrush(RGB(200, 200, 200)));
	// 文字

SetBkMode(dc, TRANSPARENT);
	SetTextColor(dc, RGB(255, 255, 255));
	HFONT f1 = GetCachedFont(34, FW_BOLD, true, "Arial");
	HGDIOBJ of = SelectObject(dc, f1);
	RECT tr = {0, 300, W, 360}
;
	DrawTextA(dc, "Windows 3.1", -1, &tr, DT_CENTER | DT_SINGLELINE);
	HFONT f2 = GetCachedFont(20, FW_NORMAL, false, "SimSun");
	SelectObject(dc, f2);
	RECT tr2 = {0, 356, W, 396}
;
	DrawTextA(dc, "Microsoft Windows 3.1 中文版", -1, &tr2, DT_CENTER | DT_SINGLELINE);
	HFONT f3 = GetCachedFont(13, FW_NORMAL, false, "SimSun");
	SelectObject(dc, f3);
	SetTextColor(dc, RGB(180, 220, 220));
	RECT tr3 = {0, 440, W - 20, 466}
;
	DrawTextA(dc, "Microsoft Corporation 1992", -1, &tr3, DT_RIGHT | DT_SINGLELINE);
	SelectObject(dc, of);
	SelectObject(dc, ob);
	GdiFlush();
	SaveBmp24(dc, bmp, W, H, path);
	DeleteObject(bmp);
	DeleteDC(dc);
	ReleaseDC(NULL, scr);
}
static void BuildPatternBitmap() {
	if (g_hPatternBmp) { DeleteObject(g_hPatternBmp);
 g_hPatternBmp = NULL;
 }
	// 必须以“屏幕色彩格式”为参考，
	// CreateCompatibleDC(NULL) 得到的是 1bpp 单色 DC，
	// 用它做参考生成出来的位图会退化成黑白点阵（早期现象）

HDC hScr = GetDC(NULL);
	HDC hdc = CreateCompatibleDC(hScr);
	if (!hdc) { ReleaseDC(NULL, hScr);
 return;
 }
	const int S = 64;
	g_hPatternBmp = CreateCompatibleBitmap(hScr, S, S);
	HGDIOBJ oldBmp = SelectObject(hdc, g_hPatternBmp);
	HBRUSH hBg = CreateSolidBrush(g_patternBg);
	RECT all = {0, 0, S, S}
;
	FillRect(hdc, &all, hBg);
	DeleteObject(hBg);
	HBRUSH hFg = CreateSolidBrush(g_patternFg);
	for (int r = 0;
 r < 8;
 r++) {
		for (int c = 0;
 c < 8;
 c++) {

	if (g_pattern[r][c]) {

		RECT cell = {c * 8, r * 8, c * 8 + 8, r * 8 + 8}
;

	FillRect(hdc, &cell, hFg);

		}

	}
	}
	DeleteObject(hFg);
	SelectObject(hdc, oldBmp);
	DeleteDC(hdc);
	ReleaseDC(NULL, hScr);
}
void DrawDesktopPattern(HDC hdc, RECT* rect) {
	if (!g_hPatternBmp || !g_usePattern) {
		HBRUSH hb = CreateSolidBrush(g_patternBg);

	FillRect(hdc, rect, hb);

	DeleteObject(hb);

	return;
	}
	HDC hdcMem = CreateCompatibleDC(hdc);
	HGDIOBJ hOld = SelectObject(hdcMem, g_hPatternBmp);
	for (int y = rect->top;
 y < rect->bottom;
 y += 64) {
		for (int x = rect->left;
 x < rect->right;
 x += 64) {

	BitBlt(hdc, x, y, 64, 64, hdcMem, 0, 0, SRCCOPY);

	}
	}
	SelectObject(hdcMem, hOld);
	DeleteDC(hdcMem);
}
void DrawWallpaper(HDC hdc, RECT* rect) {
	if (g_hWallpaper && g_showWallpaper) {
	// 壁纸 DC 缓存：原来每次 WM_PAINT 都要 CreateCompatibleDC + SelectObject 壁纸

static HDC s_wpDc = NULL;
	static HBITMAP s_wpBmp = NULL;
	static HGDIOBJ s_wpOld = NULL;
	static HBITMAP s_wpSrc = NULL;
	BITMAP bm;
	GetObject(g_hWallpaper, sizeof(BITMAP), &bm);
	if (!s_wpDc || s_wpSrc != g_hWallpaper) {
		if (s_wpDc) { SelectObject(s_wpDc, s_wpOld);
 DeleteObject(s_wpBmp);
 DeleteDC(s_wpDc);
 s_wpDc = NULL;
 }

	s_wpDc = CreateCompatibleDC(hdc);

	s_wpBmp = CreateCompatibleBitmap(hdc, bm.bmWidth, bm.bmHeight);

	s_wpOld = SelectObject(s_wpDc, s_wpBmp);

	HDC tmp = CreateCompatibleDC(hdc);

	HGDIOBJ tmpOld = SelectObject(tmp, g_hWallpaper);

	BitBlt(s_wpDc, 0, 0, bm.bmWidth, bm.bmHeight, tmp, 0, 0, SRCCOPY);

	SelectObject(tmp, tmpOld);

	DeleteDC(tmp);

	s_wpSrc = g_hWallpaper;
	}
	if (bm.bmWidth <= rect->right && bm.bmHeight <= rect->bottom) {
		// Win3.1 的 Wallpaper 默认是“居中”（不拼接、不拉伸）；四周铺桌面底色

FillRect(hdc, rect, GetCachedBrush(g_patternBg));

	BitBlt(hdc, (rect->right - bm.bmWidth) / 2, (rect->bottom - bm.bmHeight) / 2,

	   bm.bmWidth, bm.bmHeight, s_wpDc, 0, 0, SRCCOPY);
	}
 else {
		StretchBlt(hdc, 0, 0, rect->right, rect->bottom, s_wpDc, 0, 0,

		   bm.bmWidth, bm.bmHeight, SRCCOPY);
	}
	}
 else {
		DrawDesktopPattern(hdc, rect);
	}
}
// ======================== 13. 自动保存 + 崩溃恢复 ========================// 每 30 秒（桌面定时器驱动）把记事本/写字板/C++/Python 编辑器里的正文快照到 D:\win3.1\RECOVER\，// 正常退出时写 CLEAN 标记；下次启动如果只有快照没 CLEAN，就提示恢复。
#define RECOVER_DIR "D:\\win3.1\\RECOVER"
static std::string ReadTextFileAuto(const char* path);
static bool RecoverFindDocEdit(HWND hTop, HWND* out) {
	// 在窗口里找一个“最大面积的可见 Edit/RichEdit 子窗”

struct Ctx { HWND best;
 long bestArea;
 }
 ctx = {NULL, -1}
;
	struct Helper {
		static BOOL CALLBACK Proc(HWND h, LPARAM lp) {

	Ctx* c = (Ctx*)lp;

		if (!IsWindowVisible(h)) return TRUE;

		char cls[64] = "";

		GetClassNameA(h, cls, 64);

		bool isEdit = (_stricmp(cls, "Edit") == 0 || _stricmp(cls, "RichEdit20W") == 0 ||

		   _stricmp(cls, "RichEdit20A") == 0 || _stricmp(cls, "RICHEDIT") == 0);

		if (isEdit) {

		RECT r;

	GetWindowRect(h, &r);

	long area = (r.right - r.left) * (r.bottom - r.top);

	if (area > c->bestArea) { c->bestArea = area;
 c->best = h;
 }

		}

		return TRUE;

	}
	}
;
	EnumChildWindows(hTop, Helper::Proc, (LPARAM)&ctx);
	*out = ctx.best;
	return ctx.best != NULL;
}
static std::string RecoverGetText(HWND hEdit) {
	int len = (int)SendMessageA(hEdit, WM_GETTEXTLENGTH, 0, 0);
	if (len <= 0) return std::string();
	if (len > 4 * 1024 * 1024) len = 4 * 1024 * 1024;
	std::vector<char> buf(len + 2, 0);
	SendMessageA(hEdit, WM_GETTEXT, (WPARAM)(len + 1), (LPARAM)buf.data());
	return std::string(buf.data());
}
// 从窗口标题里取原始文件名： "记事本 - D:\win3.1\A.TXT" → 路径；无标题则空
static std::string RecoverOrigName(HWND hWnd) {
	char title[256] = "";
	GetWindowTextA(hWnd, title, 256);
	const char* dash = strstr(title, " - ");
	if (!dash) return std::string();
	std::string tail = dash + 3;
	size_t br = tail.find(" [");
	if (br != std::string::npos) tail = tail.substr(0, br);
	if (tail.find('\\') == std::string::npos && tail.find(':') == std::string::npos) return std::string();
	return tail;
}
static void RecoverAutoSaveTick(void) {
	CreateDirectoryA(RECOVER_DIR, NULL);
	static const struct { const char* cls;
 const char* tag;
 }
 APPS[] = {
		{"Win31Notepad", "NOTEPAD"}
, {"Win31Write", "WRITE"}
,
		{"Win31CppEdit", "CPPEDIT"}
, {"Win31PyEdit", "PYEDIT"}
	}
;
	std::string index;
	int saved = 0;
	for (int a = 0;
 a < 4;
 a++) {
		HWND found = NULL;

	int seq = 0;

	while (true) {

	found = FindWindowExA(NULL, found, APPS[a].cls, NULL);

		if (!found) break;

		HWND ed = NULL;

		if (!RecoverFindDocEdit(found, &ed) || !ed) { seq++;
 continue;
 }

		std::string text = RecoverGetText(ed);

		if (text.empty()) { seq++;
 continue;
 }

		char snap[MAX_PATH];

		sprintf(snap, "%s\\%s_%d.TXT", RECOVER_DIR, APPS[a].tag, seq);

		FILE* f = fopen(snap, "wb");

		if (f) {

		fwrite(text.c_str(), 1, text.size(), f);

	fclose(f);

	std::string orig = RecoverOrigName(found);

	if (orig.empty()) orig = "(无标题)";

	SYSTEMTIME st;

	Win31Now(&st);

	char line[600];

	sprintf(line, "%s|%s|%s|%04d-%02d-%02d %02d:%02d:%02d\n",

		APPS[a].tag, snap, orig.c_str(), st.wYear, st.wMonth, st.wDay,

		st.wHour, st.wMinute, st.wSecond);

	index += line;

	saved++;

		}

		seq++;

	}
	}
	FILE* fi = fopen(RECOVER_DIR "\\INDEX.TXT", "wb");
	if (fi) {
		fputs(index.c_str(), fi);

	fclose(fi);
	}
	FILE* fl = fopen(RECOVER_DIR "\\AUTOSAVE.LOG", "ab");
	if (fl) {
		SYSTEMTIME st;

	Win31Now(&st);

	fprintf(fl, "%04d-%02d-%02d %02d:%02d:%02d autosave: %d 个文档已快照\r\n",

		st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, saved);

	fclose(fl);
	}
}
static void RecoverMarkClean(void) {
	FILE* f = fopen(RECOVER_DIR "\\CLEAN.TXT", "wb");
	if (f) {
		SYSTEMTIME st;

	Win31Now(&st);

	fprintf(f, "clean exit %04d-%02d-%02d %02d:%02d:%02d\r\n",

		st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);

	fclose(f);
	}
}
// 启动时检查：有快照、没有 CLEAN 标记 → 提示恢复
static void RecoverPromptRestore(HWND owner) {
	if (GetFileAttributesA(RECOVER_DIR "\\INDEX.TXT") == INVALID_FILE_ATTRIBUTES) return;
	if (GetFileAttributesA(RECOVER_DIR "\\CLEAN.TXT") != INVALID_FILE_ATTRIBUTES) {
		DeleteFileA(RECOVER_DIR "\\CLEAN.TXT");

	DeleteFileA(RECOVER_DIR "\\INDEX.TXT");

	return;
	}
	std::string idx = ReadTextFileAuto(RECOVER_DIR "\\INDEX.TXT");
	if (idx.empty()) return;
	// 统计
	std::vector<std::string> snaps;
	std::string list;

size_t pos = 0;
	while (pos < idx.size()) {
		size_t nl = idx.find('\n', pos);

	if (nl == std::string::npos) nl = idx.size();

	std::string line = idx.substr(pos, nl - pos);

	pos = nl + 1;

	if (line.size() < 4) continue;

	size_t p1 = line.find('|');

	size_t p2 = line.find('|', p1 + 1);

	if (p1 == std::string::npos || p2 == std::string::npos) continue;

	std::string snap = line.substr(p1 + 1, p2 - p1 - 1);

	if (GetFileAttributesA(snap.c_str()) == INVALID_FILE_ATTRIBUTES) continue;

	snaps.push_back(snap);

	list += "· " + line.substr(p2 + 1) + "\n";
	}
	if (snaps.empty()) return;
	char msg[2000];
	sprintf(msg, "上次运行没有正常退出，自动保存里留下了 %d 个文档快照：\n\n%s\n是否现在逐个打开恢复？",

	(int)snaps.size(), list.c_str());
	int r = MessageBoxA(owner ? owner : g_hDesktop, msg, "Windows 3.1 - 自动保存恢复",

		MB_YESNO | MB_ICONQUESTION);
	if (r == IDYES) {
		for (size_t i = 0;
 i < snaps.size();
 i++) DispatchOpenPath(snaps[i].c_str(), owner);
	}
	// 无论恢复与否，都把快照标记成已处理，避免每次启动都弹

RecoverMarkClean();
}
// 高对比度：系统开了就换黑底黄字；WIN.INI [colors] HighContrast=1/0 可强制
struct HCW { DWORD cbSize;
 DWORD dwFlags;
 LPSTR def;
 }
;
static void DetectHighContrast() {
	HCW hc;
	hc.cbSize = sizeof(HCW);
 hc.dwFlags = 0;
 hc.def = NULL;
	g_highContrast = SystemParametersInfoA(0x0042 /*SPI_GETHIGHCONTRAST*/, sizeof(hc), &hc, 0) &&

	 (hc.dwFlags & 0x00000001 /*HCF_HIGHCONTRASTON*/) != 0;
}
static void ApplyHighContrastColors() {
	if (!g_highContrast) return;
	g_colorDesktopBg = RGB(0, 0, 0);
	g_patternBg = RGB(0, 0, 0);
	g_patternFg = RGB(0, 0, 0);
	g_usePattern = false;
	g_colorTitleBg = RGB(0, 0, 0);
	g_colorTitleText = RGB(255, 255, 0);
}
// 读取/保存 INI 设置
static void LoadSettings() {
	char wp[MAX_PATH] = "";
	IniGetStr("desktop", "Wallpaper", "win31.bmp", wp, MAX_PATH);
	g_showWallpaper = IniGetInt("desktop", "ShowWallpaper", 1) != 0;
	// 配置里可能是别的系统壁纸（比如 Win10 的 img0.jpg），缺失或非本程序生成的一律回落到 Win3.1 壁纸
	{

char test[MAX_PATH];

	if (wp[1] == ':') strcpy(test, wp);

	else sprintf(test, "%s\\%s", g_virtualRoot, wp);

	bool ok = GetFileAttributesA(test) != INVALID_FILE_ATTRIBUTES;

	// 不分大小写地判断是不是系统自带壁纸（windows\web\...）

	if (ok) {

char low[MAX_PATH];

		strcpy(low, test);

		CharLowerA(low);

		if (strstr(low, "\\windows\\web\\") != NULL) ok = false;

	}

	if (!ok) sprintf(wp, "%s\\WIN31.BMP", g_virtualRoot);
	}

	g_colorDesktopBg = IniGetColor("colors", "Desktop", RGB(0x00, 0x80, 0x80));
	g_colorTitleBg = IniGetColor("colors", "TitleBar", COLOR_TITLE_DEFAULT_BG);
	g_colorTitleText = IniGetColor("colors", "TitleText", COLOR_TITLE_DEFAULT_TEXT);

	g_patternFg = IniGetColor("pattern", "Fg", RGB(0x00, 0x60, 0x60));
	g_patternBg = IniGetColor("pattern", "Bg", g_colorDesktopBg);
	g_usePattern = IniGetInt("pattern", "Enabled", 0) != 0;
	g_colorDesktopBg = g_patternBg;
	char bits[128] = "";
	IniGetStr("pattern", "Bits", "", bits, 128);
	if (strlen(bits) == 64) {
		for (int i = 0;
 i < 64;
 i++) g_pattern[i / 8][i % 8] = (bits[i] == '1') ? 1 : 0;
	}

	g_saverType = IniGetInt("screensaver", "Type", 0);
	g_saverTimeoutMin = IniGetInt("screensaver", "Timeout", 5);
	if (g_saverTimeoutMin < 1) g_saverTimeoutMin = 1;
	IniGetStr("screensaver", "Password", "", g_saverPassword, sizeof(g_saverPassword));
	g_timeOffsetSec = (long long)IniGetInt("datetime", "OffsetSec", 0);

	g_winX = IniGetInt("windows", "X", -1);
	g_winY = IniGetInt("windows", "Y", -1);
	g_winW = IniGetInt("windows", "W", 0);
	g_winH = IniGetInt("windows", "H", 0);

	if (wp[0]) {
		strcpy(g_currentWallpaper, wp);

	g_hWallpaper = LoadWallpaper(wp);
	}
	int hcOv = IniGetInt("colors", "HighContrast", -1);
	if (hcOv == 1) g_highContrast = true;
	else if (hcOv == 0) g_highContrast = false;
	else DetectHighContrast();
	if (g_highContrast) ApplyHighContrastColors();
	BuildPatternBitmap();
}
static void SaveSettings() {
	{
		// 别把系统自带壁纸写回配置（下次启动又会变成 Win10 壁纸）

char low[MAX_PATH];

	strcpy(low, g_currentWallpaper);

	CharLowerA(low);

	if (strstr(low, "\\windows\\web\\") != NULL || !g_currentWallpaper[0])

	sprintf(g_currentWallpaper, "%s\\WIN31.BMP", g_virtualRoot);
	}
	IniSetStr("desktop", "Wallpaper", g_currentWallpaper);
	IniSetInt("desktop", "ShowWallpaper", g_showWallpaper ? 1 : 0);
	IniSetColor("colors", "Desktop", g_colorDesktopBg);
	IniSetColor("colors", "TitleBar", g_colorTitleBg);
	IniSetColor("colors", "TitleText", g_colorTitleText);
	IniSetColor("pattern", "Fg", g_patternFg);
	IniSetColor("pattern", "Bg", g_patternBg);
	IniSetInt("pattern", "Enabled", g_usePattern ? 1 : 0);
	char bits[65];
	for (int i = 0;
 i < 64;
 i++) bits[i] = g_pattern[i / 8][i % 8] ? '1' : '0';
	bits[64] = 0;
	IniSetStr("pattern", "Bits", bits);
	IniSetInt("screensaver", "Type", g_saverType);
	IniSetInt("screensaver", "Timeout", g_saverTimeoutMin);
	IniSetStr("screensaver", "Password", g_saverPassword);
	if (g_hDesktop && IsWindow(g_hDesktop)) {
		RECT r;

	GetWindowRect(g_hDesktop, &r);

	IniSetInt("windows", "X", r.left);

	IniSetInt("windows", "Y", r.top);

	IniSetInt("windows", "W", r.right - r.left);

	IniSetInt("windows", "H", r.bottom - r.top);
	}
}
// ======================== 注册窗口类 ========================
bool RegisterWindowClasses(HINSTANCE hInst) {
	WNDCLASSEX wc = {}
;

	wc.cbSize = sizeof(WNDCLASSEX);
	wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
	wc.hInstance = hInst;
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);

	wc.lpfnWndProc = DesktopWndProc;
	wc.hbrBackground = NULL;
	wc.lpszClassName = DESKTOP_CLASS;
	if (!RegisterClassEx(&wc)) return false;

	wc.lpfnWndProc = TitleWndProc;
	wc.hbrBackground = CreateSolidBrush(COLOR_BUTTON_FACE);
	wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
	wc.lpszClassName = TITLE_CLASS;
	if (!RegisterClassEx(&wc)) return false;

	wc.lpfnWndProc = AppWndProc;
	wc.hbrBackground = CreateSolidBrush(COLOR_BUTTON_FACE);
	wc.lpszClassName = APP_CLASS;
	if (!RegisterClassEx(&wc)) return false;

	RegisterAppClasses(hInst);
	return true;
}
void RegisterAppClasses(HINSTANCE hInst) {
	WNDCLASSEX wc = {}
;
	wc.cbSize = sizeof(WNDCLASSEX);
	wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
	wc.hInstance = hInst;
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = CreateSolidBrush(COLOR_BUTTON_FACE);
	wc.lpfnWndProc = SecDlgWndProc;
	wc.lpszClassName = "Win31SecDlg";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = NotepadWndProc;
	wc.lpszClassName = "Win31Notepad";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = CalculatorWndProc;
	wc.lpszClassName = "Win31Calculator";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = SolitaireWndProc;
	wc.lpszClassName = "Win31Solitaire";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = MinesweeperWndProc;
	wc.lpszClassName = "Win31Minesweeper";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = WinVerWndProc;
	wc.lpszClassName = "Win31WinVer";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = TaskManWndProc;
	wc.lpszClassName = "Win31TaskMan";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = AboutWndProc;
	wc.lpszClassName = "Win31About";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = FileManWndProc;
	wc.lpszClassName = "Win31FileMan";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = WriteWndProc;
	wc.lpszClassName = "Win31Write";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = PaintWndProc;
	wc.lpszClassName = "Win31Paint";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = TerminalWndProc;
	wc.lpszClassName = "Win31Terminal";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = PShellWndProc;
	wc.lpszClassName = "Win31PShell";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = CppEditWndProc;
	wc.lpszClassName = "Win31CppEdit";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = PyEditWndProc;
	wc.lpszClassName = "Win31PyEdit";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = RunDlgWndProc;
	wc.lpszClassName = "Win31RunDlg";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = InputDlgWndProc;
	wc.lpszClassName = "Win31InputDlg";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = ControlPanelWndProc;
	wc.lpszClassName = "Win31Control";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = CtrlPageWndProc;
	wc.lpszClassName = "Win31CtrlPage";
	RegisterClassEx(&wc);
	wc.lpfnWndProc = FindDlgWndProc;
	wc.lpszClassName = "Win31FindDlg";
	RegisterClassEx(&wc);
	wc.lpfnWndProc = IconEdWndProc;
	wc.lpszClassName = "Win31IconEd";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = ReversiWndProc;
	wc.lpszClassName = "Win31Reversi";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = TaskListWndProc;
	wc.lpszClassName = "Win31TaskList";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = CharMapWndProc;
	wc.lpszClassName = "Win31CharMap";
	RegisterClassEx(&wc);
	wc.lpfnWndProc = SndRecWndProc;
	wc.lpszClassName = "Win31SndRec";
	RegisterClassEx(&wc);
	wc.lpfnWndProc = MacroRecWndProc;
	wc.lpszClassName = "Win31MacroRec";
	RegisterClassEx(&wc);
	wc.lpfnWndProc = CardfileWndProc;
	wc.lpszClassName = "Win31Cardfile";
	RegisterClassEx(&wc);
	wc.lpfnWndProc = CalendarWndProc;
	wc.lpszClassName = "Win31Calendar";
	RegisterClassEx(&wc);
	wc.lpfnWndProc = MPlayerWndProc;
	wc.lpszClassName = "Win31MPlayer";
	RegisterClassEx(&wc);
	wc.lpfnWndProc = SysInfoWndProc;
	wc.lpszClassName = "Win31SysInfo";
	RegisterClassEx(&wc);
	wc.lpfnWndProc = PifWndProc;
	wc.lpszClassName = "Win31PIF";
	RegisterClassEx(&wc);
	wc.lpfnWndProc = PackagerWndProc;
	wc.lpszClassName = "Win31Packager";
	RegisterClassEx(&wc);
	wc.lpfnWndProc = AltTabWndProc;
	wc.lpszClassName = "Win31AltTab";
	RegisterClassEx(&wc);
	wc.lpfnWndProc = PrintManWndProc;
	wc.lpszClassName = "Win31PrintMan";
	RegisterClassEx(&wc);
	wc.lpfnWndProc = FredOSWndProc;
	wc.lpszClassName = "Win31FredOS";
	RegisterClassEx(&wc);
	wc.lpfnWndProc = BootDOSWndProc;
	wc.lpszClassName = "Win31BootDOS";
	RegisterClassEx(&wc);
	wc.lpfnWndProc = FontViewWndProc;
	wc.lpszClassName = "Win31FontView";
	RegisterClassEx(&wc);
	wc.lpfnWndProc = ChatWndProc;
	wc.lpszClassName = "Win31Chat";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = ClipViewWndProc;
	wc.lpszClassName = "Win31ClipView";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = HelpWndProc;
	wc.lpszClassName = "Win31Help";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = SysEditWndProc;
	wc.lpszClassName = "Win31SysEdit";
	RegisterClassEx(&wc);

	wc.lpfnWndProc = ProgManWndProc;
	wc.lpszClassName = "Win31ProgMan";
	RegisterClassEx(&wc);

	wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
	wc.lpfnWndProc = IEWndProc;
	wc.lpszClassName = "Win31IE";
	RegisterClassEx(&wc);

	// 屏保窗口：黑底、无边框
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.hbrBackground = (HBRUSH)
GetStockObject(BLACK_BRUSH);
	wc.lpfnWndProc = SaverWndProc;
	wc.lpszClassName = "Win31Saver";
	RegisterClassEx(&wc);
	wc.hbrBackground = CreateSolidBrush(COLOR_BUTTON_FACE);
}
// ======================== 3D矩形绘制 ========================
void Draw3DRect(HDC hdc, RECT* rect, bool raised) {
	HPEN hPenOld = (HPEN)SelectObject(hdc, GetStockObject(raised ? WHITE_PEN : BLACK_PEN));
	MoveToEx(hdc, rect->left, rect->bottom - 1, NULL);
	LineTo(hdc, rect->left, rect->top);
	LineTo(hdc, rect->right - 1, rect->top);
	SelectObject(hdc, GetStockObject(raised ? BLACK_PEN : WHITE_PEN));
	LineTo(hdc, rect->right - 1, rect->bottom - 1);
	LineTo(hdc, rect->left, rect->bottom - 1);
	SelectObject(hdc, hPenOld);
}
// ======================== 创建应用程序 ========================
HWND CreateApplication(int appType, HWND parent, int x, int y, int w, int h) {
	const char* title = "";
	const char* className = APP_CLASS;
	DWORD style = WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_CLIPCHILDREN;
	HINSTANCE hInst = (HINSTANCE)GetWindowLongPtr(parent, GWLP_HINSTANCE);

	switch(appType) {
		case APP_PROGMAN: title = "程序管理器";
 className = "Win31ProgMan";
 w=700;
 h=520;
 break;

	case APP_CLOCK: title = "时钟";
 className = TITLE_CLASS;
 w=220;
 h=160;
 break;

	case APP_NOTEPAD: title = "记事本 - 无标题";
 className = "Win31Notepad";
 w=500;
 h=400;
 break;

	case APP_CALCULATOR: title = "计算器";
 className = "Win31Calculator";
 w=290;
 h=440;
 break;

	case APP_SOLITAIRE: title = "纸牌";
 className = "Win31Solitaire";
 w=700;
 h=580;
 break;

	case APP_MINED: title = "扫雷";
 className = "Win31Minesweeper";
 w=340;
 h=440;
 break;

	case APP_WINVER: title = "关于 Windows 3.1";
 className = "Win31WinVer";
 w=350;
 h=300;
 break;

	case APP_TASKMAN: title = "任务管理器";
 className = "Win31TaskMan";
 w=480;
 h=300;
 break;

	case APP_ABOUT: title = "关于";
 className = "Win31About";
 w=350;
 h=300;
 break;

	case APP_FILEMAN: title = "文件管理器";
 className = "Win31FileMan";
 w=500;
 h=400;
 break;

	case APP_WRITE: title = "写字板 - 无标题";
 className = "Win31Write";
 w=600;
 h=450;
 break;

	case APP_PAINT: title = "画图 - 无标题";
 className = "Win31Paint";
 w=640;
 h=470;
 break;

	case APP_TERMINAL: title = "终端";
 className = "Win31Terminal";
 w=500;
 h=350;
 break;

	case APP_PSHELL: title = "PowerShell";
 className = "Win31PShell";
 w=560;
 h=380;
 break;

	case APP_CPPEDIT: title = "C++ 编辑器 - 无标题";
 className = "Win31CppEdit";
 w=640;
 h=460;
 break;

	case APP_PYEDIT: title = "Python 编辑器 - 无标题";
 className = "Win31PyEdit";
 w=640;
 h=460;
 break;

	case APP_CONTROL: title = "控制面板";
 className = "Win31Control";
 w=520;
 h=560;
 break;

	case APP_REVERSI: title = "黑白棋";
 className = "Win31Reversi";
 w=560;
 h=620;
 break;

	case APP_TASK_LIST: title = "任务列表";
 className = "Win31TaskList";
 w=340;
 h=280;
 break;

	case APP_CHARMAP: title = "字符映射表";
 className = "Win31CharMap";
 w=620;
 h=600;
 break;

	case APP_CLIPVIEW: title = "剪贴板查看器";
 className = "Win31ClipView";
 w=500;
 h=520;
 break;

	case APP_HELP: title = "Windows 帮助";
 className = "Win31Help";
 w=720;
 h=540;
 break;

	case APP_SYSEDIT: title = "SysEdit - 系统配置编辑器";
 className = "Win31SysEdit";
 w=650;
 h=520;
 break;

	case APP_IE: title = "IE 浏览器";
 className = "Win31IE";
 w=960;
 h=640;
 break;

	case APP_SNDREC: title = "录音机";
 className = "Win31SndRec";
 w=380;
 h=300;
 break;

	case APP_MACROREC: title = "宏录制器";
 className = "Win31MacroRec";
 w=400;
 h=260;
 break;

	case APP_CARDFILE: title = "卡片文件";
 className = "Win31Cardfile";
 w=560;
 h=420;
 break;

	case APP_CALENDAR: title = "日历";
 className = "Win31Calendar";
 w=640;
 h=520;
 break;

	case APP_MPLAYER: title = "媒体播放器";
 className = "Win31MPlayer";
 w=520;
 h=420;
 break;

	case APP_SYSINFO: title = "系统信息";
 className = "Win31SysInfo";
 w=460;
 h=420;
 break;

	case APP_PIFEDIT: title = "PIF 编辑器";
 className = "Win31PIF";
 w=480;
 h=520;
 break;

	case APP_PACKAGER: title = "对象包装器";
 className = "Win31Packager";
 w=480;
 h=300;
 break;

	case APP_FONTVIEW: title = "字体查看器";
 className = "Win31FontView";
 w=620;
 h=520;
 break;

	case APP_CHAT: title = "聊天（Chat）";
 className = "Win31Chat";
 w=520;
 h=440;
 break;

	case APP_PRINTMAN: title = "打印管理器";
 className = "Win31PrintMan";
 w=520;
 h=380;
 break;

	case APP_FREDOS: title = "FredOS 16 位系统";
	 className = "Win31FredOS";
	 w=520;
	 h=360;
	 break;
	}

	// 记事本 / 写字板是「一个窗口多标签」的 MDI 式程序，文档列表与标签条都是全局的；
	// 再开一次会造出第二个窗口共用同一份文档（标签串台、自动保存快照互相覆盖）。
	// 所以直接复用已有窗口并叫到前面（收成桌面图标时先还原）。
	// 时钟也一起收成单实例：CreateApplication 里时钟窗口位置是固定的 (450,20)，
	// 再开一个会精确叠在第一个上面，看起来就是"两条标题带 + 数字重影"。
	if (appType == APP_NOTEPAD || appType == APP_WRITE || appType == APP_CLOCK) {

const char* existCls = (appType == APP_NOTEPAD) ? "Win31Notepad"

		: (appType == APP_WRITE ? "Win31Write" : TITLE_CLASS);

	HWND exist = FindWindowA(existCls, NULL);

	if (exist) {

	if (!IsWindowVisible(exist)) DeskIconRestore(exist);

		else { ShowWindow(exist, SW_SHOW);
 SetForegroundWindow(exist);
 BringWindowToTop(exist);
 }

		return exist;

	}
	}
	HWND hWnd = CreateWindowEx(0, className, title, style, x, y, w, h,

	   parent, NULL, hInst, (LPVOID)(INT_PTR)appType);

	if (hWnd) {
		// 统一挂接：最小化到桌面图标、控制菜单

	SubRec rec;

	rec.hWnd = hWnd;

	rec.orig = (WNDPROC)
SetWindowLongPtr(hWnd, GWLP_WNDPROC, (LONG_PTR)AppChromeProc);

	g_subs.push_back(rec);

	g_appWindows.push_back(hWnd);

	// 去掉系统标题栏，改用自绘 Win3.1 标题栏（DWM 会接管带 WS_CAPTION 的窗口，

	// 导致 WM_NCPAINT 自绘被覆盖，所以这里换成 WS_THICKFRAME 边框 + 自算标题栏高度）

char clsName[64] = "";

	GetClassNameA(hWnd, clsName, sizeof(clsName));

	if (strcmp(clsName, TITLE_CLASS) != 0) {

	LONG_PTR st = GetWindowLongPtr(hWnd, GWL_STYLE);

		SetWindowLongPtr(hWnd, GWL_STYLE,

	 (st & ~(LONG_PTR)WS_CAPTION) | WS_THICKFRAME);

		SetWindowPos(hWnd, NULL, 0, 0, 0, 0,

		 SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);

	}

	ShowWindow(hWnd, SW_SHOW);

	UpdateWindow(hWnd);

	// 所有窗口都接受文件拖放，落点分派在 AppChromeProc 的 WM_DROPFILES 里

DragAcceptFiles(hWnd, TRUE);
	}

	return hWnd;
}
// ======================== 文本文件编码工具（UTF-8/GBK 自动识别） ========================
static bool LooksLikeUtf8(const std::string& s) {
	size_t i = 0;
	bool multi = false;
	while (i < s.size()) {
		unsigned char c = (unsigned char)s[i];

	if (c < 0x80) { i++;
 continue;
 }

	int extra = ((c & 0xE0) == 0xC0) ? 1 : ((c & 0xF0) == 0xE0) ? 2 : ((c & 0xF8) == 0xF0) ? 3 : -1;

	if (extra < 0 || i + (size_t)extra >= s.size()) return false;

	for (int k = 1;
 k <= extra;
 k++)

	if (((unsigned char)s[i + k] & 0xC0) != 0x80) return false;

	multi = true;

	i += (size_t)extra + 1;
	}
	return multi;
}
static std::string Utf8ToGbk(const std::string& u) {
	int wlen = MultiByteToWideChar(CP_UTF8, 0, u.c_str(), (int)u.size(), NULL, 0);
	if (wlen <= 0) return u;
	std::wstring w;
	w.resize(wlen);
	MultiByteToWideChar(CP_UTF8, 0, u.c_str(), (int)u.size(), &w[0], wlen);
	int glen = WideCharToMultiByte(936, 0, w.c_str(), wlen, NULL, 0, NULL, NULL);
	if (glen <= 0) return u;
	std::string g;
	g.resize(glen);
	WideCharToMultiByte(936, 0, w.c_str(), wlen, &g[0], glen, NULL, NULL);
	g.resize(strlen(g.c_str()));
	return g;
}
static std::string GbkToUtf8(const std::string& g) {
	int wlen = MultiByteToWideChar(936, 0, g.c_str(), (int)g.size(), NULL, 0);
	if (wlen <= 0) return g;
	std::wstring w;
	w.resize(wlen);
	MultiByteToWideChar(936, 0, g.c_str(), (int)g.size(), &w[0], wlen);
	int ulen = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), wlen, NULL, 0, NULL, NULL);
	if (ulen <= 0) return g;
	std::string u;
	u.resize(ulen);
	WideCharToMultiByte(CP_UTF8, 0, w.c_str(), wlen, &u[0], ulen, NULL, NULL);
	u.resize(strlen(u.c_str()));
	return u;
}
// 读取文本文件，自动识别 UTF-8（含 BOM）/UTF-16LE，返回 GBK 字符串
static std::string ReadTextFileAuto(const char* path) {
	std::string content;
	FILE* f = fopen(path, "rb");
	if (!f) return content;
	char chunk[4097];
	size_t n;
	while ((n = fread(chunk, 1, 4096, f)) > 0) { chunk[n] = 0;
 content += chunk;
 }
	fclose(f);
	if (content.size() >= 3 && (unsigned char)content[0] == 0xEF &&
		(unsigned char)content[1] == 0xBB && (unsigned char)content[2] == 0xBF) {
		return Utf8ToGbk(content.substr(3));
	}
	if (content.size() >= 2 && (unsigned char)content[0] == 0xFF && (unsigned char)content[1] == 0xFE) {
		std::wstring w((const wchar_t*)(content.data() + 2), (content.size() - 2) / 2);

	int glen = WideCharToMultiByte(936, 0, w.c_str(), (int)w.size(), NULL, 0, NULL, NULL);

	if (glen > 0) {

	std::string g;

		g.resize(glen);

		WideCharToMultiByte(936, 0, w.c_str(), (int)w.size(), &g[0], glen, NULL, NULL);

		return g;

	}

	return content;
	}
	if (LooksLikeUtf8(content)) return Utf8ToGbk(content);
	return content;
}
// 以 UTF-8 写文本文件（GBK 字符串转 UTF-8），方便 VS Code / 记事本 继续编辑
static bool WriteTextFileUtf8(const char* path, const std::string& gbkText) {
	FILE* f = fopen(path, "wb");
	if (!f) return false;
	std::string u = GbkToUtf8(gbkText);
	size_t written = fwrite(u.c_str(), 1, u.size(), f);
	fclose(f);
	return written == u.size();
}
// ======================== 运行对话框 ========================
WNDPROC g_oldRunEditProc = NULL;
LRESULT CALLBACK RunEditSubProc(HWND hEdit, UINT msg, WPARAM wParam, LPARAM lParam) {
	if (msg == WM_KEYDOWN && wParam == VK_RETURN) {
		SendMessage(GetParent(hEdit), WM_COMMAND, 1, 0);

	return 0;
	}
	return CallWindowProc(g_oldRunEditProc, hEdit, msg, wParam, lParam);
}
LRESULT CALLBACK RunDlgWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE: {

	RECT rect;

		GetClientRect(hWnd, &rect);

	HWND hLabel = CreateWindow("STATIC", "请输入程序、文件夹、文档或 Internet 资源的名称:",

	   WS_CHILD | WS_VISIBLE,

	   12, 10, rect.right - 24, 20, hWnd, NULL, g_hInst, NULL);

		SendMessage(hLabel, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);

	HWND hEdit = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "",

		 WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,

		 12, 34, rect.right - 24, 24, hWnd, (HMENU)100, g_hInst, NULL);

		SendMessage(hEdit, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);

		g_oldRunEditProc = (WNDPROC)SetWindowLongPtr(hEdit, GWLP_WNDPROC, (LONG_PTR)RunEditSubProc);

	HWND hBrowse = CreateWindow("BUTTON", "浏览(&B)...",

		WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,

		rect.right - 330, 66, 100, 26, hWnd, (HMENU)3, g_hInst, NULL);

		SendMessage(hBrowse, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);

	HWND hOK = CreateWindow("BUTTON", "确定",

	WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,

	rect.right - 220, 66, 100, 26, hWnd, (HMENU)1, g_hInst, NULL);

		SendMessage(hOK, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);

	HWND hCancel = CreateWindow("BUTTON", "取消",

		WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,

		rect.right - 110, 66, 100, 26, hWnd, (HMENU)2, g_hInst, NULL);

		SendMessage(hCancel, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);

	SetFocus(hEdit);

		break;

	}

	case WM_COMMAND: {

	int id = LOWORD(wParam);

		if (id == 1) {

		char cmdline[1024] = "";

	GetDlgItemText(hWnd, 100, cmdline, 1024);

	// 去掉首尾空白

char* s = cmdline;

	while (*s == ' ' || *s == '\t') s++;

	char* e = s + strlen(s);

	while (e > s && (e[-1] == ' ' || e[-1] == '\t')) e--;

	*e = 0;

	if (strlen(s) == 0) {

	MessageBox(hWnd, "请输入要运行的程序路径", "运行", MB_OK);

	}
 else {

	ShellExecuteA(hWnd, "open", s, NULL, NULL, SW_SHOWNORMAL);

		DestroyWindow(hWnd);

	}

		}
 else if (id == 2) {

		DestroyWindow(hWnd);

		}
 else if (id == 3) {

		OPENFILENAME ofn = {}
;

	char fileName[MAX_PATH] = "";

	ofn.lStructSize = sizeof(OPENFILENAME);

	ofn.hwndOwner = hWnd;

	ofn.lpstrFilter = "可执行文件\0*.exe\0所有文件\0*.*\0";

	ofn.lpstrFile = fileName;

	ofn.nMaxFile = MAX_PATH;

	ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;

	if (GetOpenFileName(&ofn)) {

	SetDlgItemText(hWnd, 100, fileName);

	}

		}

		break;

	}

	case WM_CLOSE: {

	DestroyWindow(hWnd);

		break;

	}

		default:
		return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}
// ======================== 桌面窗口过程 ========================// ======================== 局域网共享（浏览器远程体验） ========================// 思路：本机开一个极简 HTTP 服务，把 Win3.1 桌面的真实画面（PrintWindow 合成 + JPEG）// 发给浏览器；浏览器发回的鼠标/滚轮/键盘/文字，用 SetCursorPos + SendInput 注入本机，// 所以远端看到、用到的就是这个程序本身 —— 功能与桌面版完全一致，不是另做的网页版。// 注：网络共享这个功能本身只在主机端存在，远端页面里没有"共享"入口。
static bool g_shareOn = false;
static int g_sharePort = 8080;
static HANDLE g_shareThr = NULL;
static SOCKET g_shareListenSock = INVALID_SOCKET;
static volatile LONG g_shareStopFlag = 0;
static CRITICAL_SECTION g_shareCapCs;
static bool g_shareCsInit = false;
static HANDLE g_shareCapEvent = NULL;
static std::string g_shareCapBuf;
// 远端会话判定：最近一次远端请求时间；有远端在用时临时摘掉“网络共享”菜单
static volatile DWORD g_shareLastReq = 0;
static HMENU g_hMainMenuG = NULL;
static HMENU g_hRecentMenu = NULL;
static HMENU g_hNetMenuG = NULL;
static int g_netMenuPos = 3;
static bool g_netMenuHidden = false;
static DWORD g_netMenuSwappedAt = 0;
static bool g_shareTopmost = false;
static char g_shareUrl[160] = "";
static char g_shareToken[40] = "";
   // #34 共享 token：URL ?t=...
void NbOnPacket();
                   // #35 网络邻居 UDP 广播收包
void NbShowWindow();
// —— 声音转发 ——
static volatile LONG g_sndSeq = 0;
static int g_sndNo[64];
static int g_sndType[64];
static CRITICAL_SECTION g_sndCs;
static bool g_sndCsInit = false;
// —— 并发连接计数 ——
static volatile LONG g_shareActive = 0;
static DWORD g_shareUrlAt = 0;
static std::string g_shareFrameCache;
static int g_shareFrameW = -1;
static DWORD g_shareFrameAt = 0;
static volatile LONG g_shareCapTotal = 0;
     // 真正抓帧次数
static volatile LONG g_shareReqTotal = 0;
     // /frame.jpg 请求次数
static const int SHARE_MSG_CAP = WM_APP + 40;
   // UI 线程：合成一帧
static bool ShareCaptureJpeg(int outW, std::string& out);
static bool ShareRequestFrame(int outW, std::string& out, int timeoutMs);
static void ShareDoInput(const std::string& q);
static void ShareHandleClient(SOCKET c);
static void ShareTypeText(const std::string& u8);
static void ShareSetClipboardText(const std::wstring& w);
static std::wstring ShareWideUtf8(const std::string& u8);
static bool ShareStart(int port);
static void ShareStop();
static void ShareInfoDialog();
static void ShareCopyUrl();
static void ShareRaiseOwn();
static void ShareScreenPt(int nx, int ny, int& sx, int& sy);
static void ShareKeyTap(WORD vk);
static const char* SharePage();
static void ShareNotifySound(int type);
static void ShareInitSound();
static std::string ShareBeepWav(int type);
static void ShareSndList(std::string& out, int since);
static void ShareRefreshUrl();
static void AppBeep(int type);
static std::string g_toastMsg;
static DWORD g_toastUntil = 0;
static void ShowToast(const char* msg, int ms) {
	g_toastMsg = msg;
	g_toastUntil = GetTickCount() + (DWORD)ms;
	if (g_hDesktop) {
		SetTimer(g_hDesktop, 9500, 700, NULL);

	InvalidateRect(g_hDesktop, NULL, FALSE);
	}
}
static void DrawToast(HDC hdc, const RECT* rc) {
	if (g_toastMsg.empty()) return;
	if ((int)(g_toastUntil - GetTickCount()) <= 0) return;
	int tw = 460, th = 34;
	int x = rc->right - tw - 18, y = rc->bottom - th - 18;
	RECT box = {x, y, x + tw, y + th}
;
	FillRect(hdc, &box, GetCachedBrush(RGB(255, 255, 225)));
	FrameRect(hdc, &box, GetCachedBrush(RGB(0, 0, 0)));
	RECT tl = {box.left + 1, box.top + 1, box.left + 5, box.bottom - 1}
;
	FillRect(hdc, &tl, GetCachedBrush(RGB(0, 0, 128)));
	SetBkMode(hdc, TRANSPARENT);
	SetTextColor(hdc, RGB(0, 0, 0));
	HFONT f = GetCachedFont(14, FW_NORMAL, false, "SimSun");
	HGDIOBJ of = SelectObject(hdc, f);
	RECT tr = {box.left + 12, box.top, box.right - 6, box.bottom}
;
	DrawTextA(hdc, g_toastMsg.c_str(), -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
	SelectObject(hdc, of);
}
LRESULT CALLBACK DesktopWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	static HMENU hMenu = NULL;
	static bool showDesktop = true;

	switch (msg) {
		case WM_CREATE: {
		hMenu = CreateMenu();

	HMENU hFileMenu = CreatePopupMenu();

	HMENU hAppMenu = CreatePopupMenu();

	HMENU hOptionsMenu = CreatePopupMenu();

	HMENU hHelpMenu = CreatePopupMenu();

	HMENU hNetMenu = CreatePopupMenu();

	AppendMenu(hFileMenu, MF_STRING, 100, "运行...");

	AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);

	AppendMenu(hFileMenu, MF_STRING, 101, "退出 Windows...");

	AppendMenu(hAppMenu, MF_STRING, 200, "程序管理器");

	AppendMenu(hAppMenu, MF_STRING, 201, "时钟");

	AppendMenu(hAppMenu, MF_SEPARATOR, 0, NULL);

	AppendMenu(hAppMenu, MF_STRING, 202, "记事本");

	AppendMenu(hAppMenu, MF_STRING, 203, "计算器");

	AppendMenu(hAppMenu, MF_STRING, 211, "写字板");

	AppendMenu(hAppMenu, MF_STRING, 212, "画图");

	AppendMenu(hAppMenu, MF_SEPARATOR, 0, NULL);

	AppendMenu(hAppMenu, MF_STRING, 204, "纸牌");

	AppendMenu(hAppMenu, MF_STRING, 205, "扫雷");

	AppendMenu(hAppMenu, MF_SEPARATOR, 0, NULL);

	AppendMenu(hAppMenu, MF_STRING, 206, "任务管理器");

	AppendMenu(hAppMenu, MF_STRING, 210, "文件管理器");

	AppendMenu(hAppMenu, MF_STRING, 213, "终端");

	AppendMenu(hAppMenu, MF_SEPARATOR, 0, NULL);

	AppendMenu(hAppMenu, MF_STRING, 217, "控制面板");

	AppendMenu(hAppMenu, MF_STRING, 208, "黑白棋");

	AppendMenu(hAppMenu, MF_STRING, 209, "字符映射表");

	AppendMenu(hAppMenu, MF_STRING, 218, "剪贴板查看器");

	AppendMenu(hAppMenu, MF_STRING, 219, "SysEdit 系统配置");

	AppendMenu(hAppMenu, MF_SEPARATOR, 0, NULL);

	AppendMenu(hAppMenu, MF_STRING, 230, "录音机（Sound Recorder）");

	AppendMenu(hAppMenu, MF_STRING, 231, "宏录制器（Recorder）");

	AppendMenu(hAppMenu, MF_STRING, 232, "卡片文件（Cardfile）");

	AppendMenu(hAppMenu, MF_STRING, 233, "日历（Calendar）");

	AppendMenu(hAppMenu, MF_STRING, 234, "媒体播放器（Media Player）");

	AppendMenu(hAppMenu, MF_STRING, 235, "系统信息（Setup）");

	AppendMenu(hAppMenu, MF_STRING, 236, "PIF 编辑器");

	AppendMenu(hAppMenu, MF_STRING, 237, "对象包装器（Object Packager）");

	AppendMenu(hAppMenu, MF_STRING, 238, "字体查看器（TrueType）");

	AppendMenu(hAppMenu, MF_STRING, 239, "聊天（Chat）");

	AppendMenu(hAppMenu, MF_STRING, 240, "打印管理器（Print Manager）");

	AppendMenu(hAppMenu, MF_STRING, 241, "FredOS 16 位系统（16-bit OS）");

	AppendMenu(hAppMenu, MF_STRING, 220, "IE 浏览器（Chromium 内核）");

	AppendMenu(hAppMenu, MF_SEPARATOR, 0, NULL);

	AppendMenu(hAppMenu, MF_STRING, 214, "PowerShell");

	AppendMenu(hAppMenu, MF_STRING, 215, "C++ 编辑器");

	AppendMenu(hAppMenu, MF_STRING, 216, "Python 编辑器");

	AppendMenu(hAppMenu, MF_SEPARATOR, 0, NULL);

	AppendMenu(hAppMenu, MF_STRING, 341, "磁盘碎片整理（Defrag）");

	AppendMenu(hAppMenu, MF_STRING, 342, "磁盘扫描（ScanDisk）");

	AppendMenu(hAppMenu, MF_STRING, 343, "声音方案编辑器");

	AppendMenu(hAppMenu, MF_STRING, 344, "系统监视器");

	AppendMenu(hAppMenu, MF_STRING, 345, "Dr. Watson 崩溃报告");

	AppendMenu(hAppMenu, MF_STRING, 346, "字体安装 / 删除");

	AppendMenu(hAppMenu, MF_STRING, 347, "游戏统计（排行榜）");

	AppendMenu(hOptionsMenu, MF_STRING, 400, "设置壁纸...");

	AppendMenu(hOptionsMenu, MF_STRING, 401, "显示壁纸");

	AppendMenu(hOptionsMenu, MF_STRING, 402, "隐藏壁纸");

	AppendMenu(hOptionsMenu, MF_SEPARATOR, 0, NULL);

	AppendMenu(hOptionsMenu, MF_STRING, 403, "控制面板（全部设置）...");

	AppendMenu(hOptionsMenu, MF_STRING, 404, "屏幕保护设置...");

	AppendMenu(hOptionsMenu, MF_STRING, 405, "立即启动屏幕保护");

	AppendMenu(hOptionsMenu, MF_SEPARATOR, 0, NULL);

	AppendMenu(hOptionsMenu, MF_STRING, 406, "拼音输入法（Ctrl+Space）");

	AppendMenu(hOptionsMenu, MF_STRING, 407, "插件管理器（DLL）...");

	AppendMenu(hOptionsMenu, MF_STRING, 408, "脚本播放器（W31S）...");

	AppendMenu(hOptionsMenu, MF_SEPARATOR, 0, NULL);

	AppendMenu(hOptionsMenu, MF_STRING, 409, "关闭全部窗口(&C)");

	AppendMenu(hOptionsMenu, MF_STRING, 410, "窗口操作日志(&L)");

	AppendMenu(hNetMenu, MF_STRING, 4001, "开启局域网共享");

	AppendMenu(hNetMenu, MF_STRING, 4002, "关闭局域网共享");

	AppendMenu(hNetMenu, MF_SEPARATOR, 0, NULL);

	AppendMenu(hNetMenu, MF_STRING, 4003, "查看 / 复制访问地址");

	AppendMenu(hNetMenu, MF_STRING, 4004, "浏览器打开本机测试页");

	AppendMenu(hNetMenu, MF_SEPARATOR, 0, NULL);

	AppendMenu(hNetMenu, MF_STRING, 4006, "网络邻居（局域网发现）...");

	AppendMenu(hHelpMenu, MF_STRING, 500, "帮助目录(&C)...");

	AppendMenu(hHelpMenu, MF_SEPARATOR, 0, NULL);

	AppendMenu(hHelpMenu, MF_STRING, 302, "安全…（Ctrl+Alt+Ins）");

	AppendMenu(hHelpMenu, MF_SEPARATOR, 0, NULL);

	AppendMenu(hHelpMenu, MF_STRING, 320, "语言：中文");

	AppendMenu(hHelpMenu, MF_STRING, 321, "Language: English");

	AppendMenu(hHelpMenu, MF_STRING, 322, "言語：日本語");

	AppendMenu(hHelpMenu, MF_SEPARATOR, 0, NULL);

	AppendMenu(hHelpMenu, MF_STRING, 330, "窗口：层叠(&C)");

	AppendMenu(hHelpMenu, MF_STRING, 331, "窗口：横向平铺(&T)");

	AppendMenu(hHelpMenu, MF_STRING, 332, "窗口：纵向平铺(&V)");

	AppendMenu(hHelpMenu, MF_STRING, 340, "注册表编辑器(&R)");

	AppendMenu(hHelpMenu, MF_SEPARATOR, 0, NULL);

	AppendMenu(hHelpMenu, MF_STRING, 300, "关于 Windows 3.1...");

	AppendMenu(hHelpMenu, MF_STRING, 301, "关于模拟器...");

	g_hRecentMenu = CreatePopupMenu();

	RebuildRecentMenu();

	AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);

	AppendMenu(hFileMenu, MF_POPUP, (UINT_PTR)g_hRecentMenu, "最近打开(&R)");

	AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFileMenu, "文件(&F)");

	AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hAppMenu, "应用程序(&A)");

	AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hOptionsMenu, "选项(&O)");

	AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hNetMenu, "网络共享(&N)");

	g_hMainMenuG = hMenu;

	g_hNetMenuG = hNetMenu;

	g_netMenuPos = 3;
                 // 文件0 应用1 选项2 网络3 帮助4

	g_netMenuHidden = false;

AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hHelpMenu, "帮助(&H)");

	SetMenu(hWnd, hMenu);

	// 壁纸与图案由
	// LoadSettings() 在 WinMain 中读取（INI 持久化），这里不再写死

	// 启动后默认只显示桌面（不自动打开任何窗口）

SetTimer(hWnd, 1, 1000, NULL);

	SetTimer(hWnd, 9100, 30000, NULL);
      // 30 秒自动保存编辑器正文

DeskLinksLoad();
                        // 读 D:\win3.1\DESKTOP 下的 .LNK

	break;

}

	case WM_PAINT: {

	PAINTSTRUCT ps;

		HDC hdc = BeginPaint(hWnd, &ps);

		RECT rect;

		GetClientRect(hWnd, &rect);

		if (rect.right > 0 && rect.bottom > 0) {

		// #37 离屏缓冲常驻：只有窗口尺寸变化才重建，重绘不再每帧新建 DC/位图

static HDC s_mem = NULL;

	static HBITMAP s_bmp = NULL;

	static int s_bw = 0, s_bh = 0;

	if (!s_mem) s_mem = CreateCompatibleDC(hdc);

	if (!s_bmp || s_bw != rect.right || s_bh != rect.bottom) {

	HBITMAP nb = CreateCompatibleBitmap(hdc, rect.right, rect.bottom);

		HGDIOBJ ob = SelectObject(s_mem, nb);

		if (s_bmp) DeleteObject(s_bmp);

		else if (ob) { }

		s_bmp = nb;

		s_bw = rect.right;

		s_bh = rect.bottom;

	}

	DrawWallpaper(s_mem, &rect);

	DrawDesktopIcons(s_mem);

	DrawToast(s_mem, &rect);

	BitBlt(hdc, 0, 0, rect.right, rect.bottom, s_mem, 0, 0, SRCCOPY);

		}

		EndPaint(hWnd, &ps);

		return 0;

	}

	case WM_ERASEBKGND: {

	return 1;

	}

	case WM_TIMER: {

	if (wParam == 9500) {

		if ((int)(g_toastUntil - GetTickCount()) <= 0) {

	KillTimer(hWnd, 9500);

		g_toastMsg.clear();

		InvalidateRect(hWnd, NULL, FALSE);

	}

	break;

		}

		if (wParam == 9100) {           // 每 30 秒自动保存一次编辑器正文

RecoverAutoSaveTick();

		}

		if (wParam == 9200) {           // #26：非中文界面下，新弹出的对话框标题也翻

LangAutoTranslateTick();

		// #13 会话快照：常驻窗口列表每 2 秒落一次，退出时窗口已销毁也不影响恢复
		W31SessionSnapshot();

		}

		// 远端退出 15 秒后自动还原，主机自己仍可随时开关

	if (g_shareOn) {

DWORD now2 = GetTickCount();

	if (g_shareUrlAt == 0 || now2 - g_shareUrlAt > 5000) ShareRefreshUrl();

		}

		if (g_shareOn && g_hMainMenuG && g_netMenuSwappedAt < 3) {

		DWORD now = GetTickCount();

	bool active = (g_shareLastReq != 0) && (now - g_shareLastReq < 15000);

	if (active && !g_shareTopmost) {

	SetWindowPos(hWnd, HWND_TOPMOST, 0, 0, 0, 0,

		SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);

		g_shareTopmost = true;

	}
 else if (!active && g_shareTopmost) {

	SetWindowPos(hWnd, HWND_NOTOPMOST, 0, 0, 0, 0,

		SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);

		g_shareTopmost = false;

	}

	if (active && !g_netMenuHidden) {

	RemoveMenu(g_hMainMenuG, g_netMenuPos, MF_BYPOSITION);

		DrawMenuBar(hWnd);

		g_netMenuHidden = true;

	}
 else if (!active && g_netMenuHidden) {

	InsertMenu(g_hMainMenuG, g_netMenuPos, MF_BYPOSITION | MF_POPUP,

		(UINT_PTR)g_hNetMenuG, "网络共享(&N)");

		DrawMenuBar(hWnd);

		g_netMenuHidden = false;

	}

		}

		// 屏幕保护空闲检测

	if (g_saverType > 0 && !(g_hSaverWnd &&
IsWindow(g_hSaverWnd))) {

		LASTINPUTINFO lii;

	lii.cbSize = sizeof(LASTINPUTINFO);

	lii.dwTime = 0;

	if (GetLastInputInfo(&lii)) {

	DWORD idle = GetTickCount() - lii.dwTime;

		DWORD limit = (DWORD)g_saverTimeoutMin * 60000;

		if (idle >= limit) StartScreenSaver();

	}

		}

		break;

	}

	case WM_LBUTTONDBLCLK: {

	POINT pt = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)}
;

	for (size_t i = 0;
 i < g_deskIcons.size();
 i++) {

	RECT r;

		DeskIconRect((int)i, &r);

		if (PtInRect(&r, pt)) {

		DeskIconRestore(g_deskIcons[i]);

	break;

		}

	}

	for (size_t i = 0;
 i < g_deskLinks.size();
 i++) {

	RECT r;

		DeskLinkRect((int)i, &r);

		if (PtInRect(&r, pt)) {

		DeskLinkLaunch((int)i);

	break;

		}

	}

	break;

	}

	case WM_APP + 3:            // 安全热键 Ctrl+Alt+Ins（物理 Ctrl+Alt+Del 被系统 SAS 吃掉）

OpenSecDialog();

		return 0;

	case WM_APP + 20:           // Alt+Tab

AltTabShow();

		return 0;

	case WM_APP + 21:           // Alt 抬起：切换到选中窗口

AltTabCommit();

		return 0;

	case WM_APP + 1: {          // Ctrl+Esc（钩子拦截后转投）

ShowTaskList();

		break;

	}

	case WM_APP + 2: {          // Win+L（钩子拦截后转投）

StartScreenSaver();

		break;

	}

	case WM_APP + 41: {                                   // 桌面右键（子类化转发进来）

DeskContextMenu(hWnd, -1, -1);

		return 0;

	}

	case WM_APP + 99: {                    // 第二个实例把 /open:文件 转过来

	std::string path =
ReadTextFileAuto("D:\\win3.1\\OPENREQ.TXT");

		DeleteFileA("D:\\win3.1\\OPENREQ.TXT");

		FILE* bf = fopen("D:\\win3.1\\BOOT.LOG", "ab");

		if (bf) { fprintf(bf, "wm_app+99: open request [%s]\r\n", path.c_str());
 fclose(bf);
 }

		if (!path.empty()) {

		// 已有同类程序窗口时复用（记事本/写字板等用 1201 开新标签），

	// 不再新开第二个窗口——那几个程序的文档表是全局的，双窗口会互相踩。

int assoc = AssocLookup(path.c_str());

	const char* wantCls = NULL;

	char* dstPath = NULL;

	if (assoc == 202) { wantCls = "Win31Notepad";
 dstPath = g_openDocPath;
 }

	else if (assoc == 211) { wantCls = "Win31Write";
 dstPath = g_openWritePath;
 }

	else if (assoc == 212) { wantCls = "Win31Paint";
 dstPath = g_openBmpPath;
 }

	else if (assoc == 234) { wantCls = "Win31MPlayer";
 dstPath = g_openMediaPath;
 }

	HWND target = NULL;

	if (wantCls) {

	for (size_t i = 0;
 i < g_appWindows.size();
 i++) {

		HWND h = g_appWindows[i];

	if (!IsWindow(h)) continue;

	char c[64] = "";

	GetClassNameA(h, c, sizeof(c));

	if (!strcmp(c, wantCls)) { target = h;
 break;
 }

		}

	}

	if (target && dstPath) {

	strcpy(dstPath, path.c_str());

		PostMessageA(target, WM_COMMAND, 1201, 0);

		SetForegroundWindow(target);

		if (bf = fopen("D:\\win3.1\\BOOT.LOG", "ab")) {

		fprintf(bf, "wm_app+99: 复用已有窗口 %s hwnd=0x%p\r\n", wantCls, (void*)target);

	fclose(bf);

		}

	}
 else {

	DispatchOpenPath(path.c_str(), hWnd);

	}

		}

		return 0;

	}

	case WM_PARENTNOTIFY:                 // 右键落在桌面图标子窗口时，父窗口也能收到

	// 以前靠 fall through 顺带弹菜单，结果跟 WM_CONTEXTMENU 一起弹两遍；

	// 这里只吞掉，菜单统一由 WM_CONTEXTMENU 出

	return 0;

case WM_RBUTTONUP:

	// 交给 DefWindowProc 补发 WM_CONTEXTMENU，菜单只在 WM_CONTEXTMENU 里弹一次

return DefWindowProcA(hWnd, msg, wParam, lParam);

	case WM_CONTEXTMENU: {   // 桌面右键菜单（唯一入口）

	if (hWnd != g_hDesktop) return 0;

	POINT cpt;

	if ((LONG)(LONG_PTR)lParam == -1) {
GetCursorPos(&cpt);
 ScreenToClient(hWnd, &cpt);
 }

		else { cpt.x = GET_X_LPARAM(lParam);
 cpt.y = GET_Y_LPARAM(lParam);
 ScreenToClient(hWnd, &cpt);
 }

		g_deskMenuLink = -1;

		for (size_t i = 0;
 i < g_deskLinks.size();
 i++) {

		RECT r;

	DeskLinkRect((int)i, &r);

	if (PtInRect(&r, cpt)) { g_deskMenuLink = (int)i;
 break;
 }

		}

		if ((LONG)(LONG_PTR)lParam == -1) DeskContextMenu(hWnd, -1, -1);

		else DeskContextMenu(hWnd, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));

		return 0;

	}

	case WM_APP + 80: {       // #35 UDP 广播收到别的实例

NbOnPacket();

		return 0;

	}

	case WM_APP + 70: {       // #32 托盘图标回调

	if (lParam == WM_LBUTTONDBLCLK) {

ShowWindow(hWnd, SW_SHOW);

	SetForegroundWindow(hWnd);

		}
 else if (lParam == WM_RBUTTONUP) {

		POINT pt;

	GetCursorPos(&pt);

	HMENU m = CreatePopupMenu();

	AppendMenu(m, MF_STRING, 4500, "显示桌面");

	AppendMenu(m, MF_STRING, 4501, "最小化全部窗口");

	AppendMenu(m, MF_SEPARATOR, 0, NULL);

	AppendMenu(m, MF_STRING, 4502, "退出 Windows...");

	SetForegroundWindow(hWnd);

	TrackPopupMenu(m, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hWnd, NULL);

	DestroyMenu(m);

		}

		return 0;

	}

	case WM_SETTINGCHANGE: {   // #29 系统切深色/浅色时跟着换色

ApplyColorScheme();

		return 0;

	}

	case WM_DISPLAYCHANGE: {   // #30 插拔显示器/改分辨率：桌面重新铺满虚拟屏幕

	if (
IniGetInt("display", "MultiMonitor", 1) != 0) {

		int x = GetSystemMetrics(SM_XVIRTUALSCREEN);

	int y = GetSystemMetrics(SM_YVIRTUALSCREEN);

	int w = GetSystemMetrics(SM_CXVIRTUALSCREEN);

	int h = GetSystemMetrics(SM_CYVIRTUALSCREEN);

	if (w > 0 && h > 0) {

	SetWindowPos(hWnd, NULL, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE);

		char b[100];

		sprintf(b, "显示器变化：虚拟桌面 %dx%d @ (%d,%d)", w, h, x, y);

		ShowToast(b, 4000);

	}

		}

		return 0;

	}

	case WM_APP + 42: {

	std::string* tp = (std::string*)lParam;

		if (tp) { ShowToast(tp->c_str(), 6000);
 delete tp;
 }

		return 0;

	}

	case WM_APP + 40: {         // 局域网共享：在当前(UI)线程合成一帧 JPEG

	if (g_shareCsInit && g_shareCapEvent) {

ShareCaptureJpeg((int)wParam, g_shareCapBuf);

	SetEvent(g_shareCapEvent);

		}

		break;

	}

	case WM_HOTKEY: {

	if (wParam == 1) ShowTaskList();

		break;

	}

	case WM_COMMAND: {

	int cmd = LOWORD(wParam);

		switch(cmd) {

		case 302: OpenSecDialog();
 break;

	case 4500:      // 托盘菜单：显示桌面

ShowWindow(hWnd, SW_SHOW);

		SetForegroundWindow(hWnd);

		break;

	case 4501: {    // 托盘菜单：最小化全部应用窗口

	for (
size_t i = 0;
 i < g_appWindows.size();
 i++)

		if (IsWindow(g_appWindows[i]))

	ShowWindow(g_appWindows[i], SW_MINIMIZE);

		break;

	}

	case 4502:      // 托盘菜单：退出

OpenShutdownDialog();

		break;

	case 4100: case 4101: case 4102: case 4103: case 4104:

		case 4105: case 4106: case 4107: case 4108: case 4109:

	OpenRecent(cmd - 4100);

		break;

	case 100: {

	RECT dr;

		GetWindowRect(hWnd, &dr);

		CreateWindowEx(0, "Win31RunDlg", "运行",

		   WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,

		   dr.left + (dr.right - dr.left - 360) / 2,

		   dr.top + (dr.bottom - dr.top - 130) / 2,

		   360, 130, hWnd, NULL, g_hInst, NULL);

		break;

	}

		case 101:

		OpenShutdownDialog();
   // Win3.1 那个“关闭 Windows”对话框，不再直接 DestroyWindow

	break;

	case 5001:
InvalidateRect(hWnd, NULL, TRUE);
 break;

	case 5002: {

	CreateDirectoryA("D:\\win3.1\\新文件夹", NULL);

		MessageBeep(MB_OK);

		InvalidateRect(hWnd, NULL, TRUE);

		break;

	}

	case 5003: {

	FILE* f = fopen("D:\\win3.1\\新建文本文档.txt", "ab");

		if (f) fclose(f);

		MessageBeep(MB_OK);

		break;

	}

	case 5004: PostMessageA(hWnd, WM_COMMAND, 217, 0);
 break;

	case 5014: DeskLinkCreate(hWnd);
 break;

	case 5020: DeskLinkLaunch(g_deskMenuLink);
 break;

	case 5021: DeskLinkDelete(g_deskMenuLink);
 break;

	case 5010: DeskSortIcons(0);
 DeskLinksLoad();
 break;

	case 5011: DeskSortIcons(1);
 DeskLinksLoad();
 break;

	case 5012: DeskSortIcons(2);
 DeskLinksLoad();
 break;

	case 5013: DeskSortIcons(3);
 DeskLinksLoad();
 break;

	case 340: RegEditOpen();
 break;

	case 341: DfOpen();
 break;

	case 342: SdOpen();
 break;

	case 343: SsOpen();
 break;

	case 344: SysMonOpen();
 break;

	case 345: DrWatsonOpen();
 break;

	case 346: FontMgrOpen();
 break;

		case 348: MyComputerOpen();
 break;
      // 我的电脑

	case 349:
HexEditOpen();
 break;
         // 十六进制编辑器

	case 353:
DownloadMgrOpen();
 break;
     // 下载管理器

	case 354:
ProjectMgrOpen();
 break;
      // C++ 项目

	case 351:
TetrisOpen();
 break;
          // 俄罗斯方块

	case 352:
SnakeOpen();
 break;
           // 贪吃蛇

	case 347:
GameStatsOpen();
 break;

	case 330: ArrangeWin31Windows(0);
 break;

	case 331: ArrangeWin31Windows(1);
 break;

	case 332: ArrangeWin31Windows(2);
 break;

	case 320: ApplyLanguage(0);
 break;

	case 321: ApplyLanguage(1);
 break;

	case 322: ApplyLanguage(2);
 break;

	case 200: CreateApplication(APP_PROGMAN, hWnd, 20, 20, 660, 500);
 break;

	case 201: CreateApplication(APP_CLOCK, hWnd, 450, 20, 220, 160);
 break;

	case 202: CreateApplication(APP_NOTEPAD, hWnd, 50, 50, 500, 400);
 break;

	case 203: CreateApplication(APP_CALCULATOR, hWnd, 100, 60, 290, 440);
 break;

	case 204: CreateApplication(APP_SOLITAIRE, hWnd, 30, 30, 700, 580);
 break;

	case 205: CreateApplication(APP_MINED, hWnd, 80, 80, 340, 440);
 break;

	case 206: CreateApplication(APP_TASKMAN, hWnd, 200, 150, 400, 300);
 break;

	case 210: CreateApplication(APP_FILEMAN, hWnd, 50, 50, 500, 400);
 break;

	case 211: CreateApplication(APP_WRITE, hWnd, 70, 70, 600, 450);
 break;

	case 212: CreateApplication(APP_PAINT, hWnd, 90, 90, 500, 400);
 break;

	case 213: CreateApplication(APP_TERMINAL, hWnd, 60, 60, 500, 350);
 break;

	case 214: CreateApplication(APP_PSHELL, hWnd, 60, 60, 560, 380);
 break;

	case 215: CreateApplication(APP_CPPEDIT, hWnd, 60, 60, 640, 460);
 break;

	case 216: CreateApplication(APP_PYEDIT, hWnd, 60, 60, 640, 460);
 break;

	case 230: CreateApplication(APP_SNDREC, hWnd, 80, 80, 380, 300);
 break;

	case 231: CreateApplication(APP_MACROREC, hWnd, 100, 100, 400, 260);
 break;

	case 232: CreateApplication(APP_CARDFILE, hWnd, 70, 70, 560, 420);
 break;

	case 233: CreateApplication(APP_CALENDAR, hWnd, 60, 40, 640, 520);
 break;

	case 234: CreateApplication(APP_MPLAYER, hWnd, 90, 80, 520, 420);
 break;

	case 235: CreateApplication(APP_SYSINFO, hWnd, 120, 80, 460, 420);
 break;

	case 236: CreateApplication(APP_PIFEDIT, hWnd, 130, 60, 480, 520);
 break;

	case 237: CreateApplication(APP_PACKAGER, hWnd, 140, 110, 480, 300);
 break;

	case 238: CreateApplication(APP_FONTVIEW, hWnd, 150, 60, 620, 520);
 break;

	case 239: CreateApplication(APP_CHAT, hWnd, 160, 100, 520, 440);
 break;

	case 240: CreateApplication(APP_PRINTMAN, hWnd, 170, 110, 520, 380);
 break;

	case 241: CreateApplication(APP_FREDOS, hWnd, 160, 90, 520, 360);
 break;

		case 300:

		CreateApplication(APP_WINVER, hWnd,

		  (GetSystemMetrics(SM_CXSCREEN)-350)/2,

		  (GetSystemMetrics(SM_CYSCREEN)-250)/2, 350, 250);

	break;

		case 301:

		CreateApplication(APP_ABOUT, hWnd,

		  (GetSystemMetrics(SM_CXSCREEN)-300)/2,

		  (GetSystemMetrics(SM_CYSCREEN)-200)/2, 300, 200);

	break;

	case 400: {

	OPENFILENAME ofn = {}
;

		char fileName[MAX_PATH] = "";

		ofn.lStructSize = sizeof(OPENFILENAME);

		ofn.hwndOwner = hWnd;

		ofn.lpstrFilter = "图片文件\0*.bmp;*.jpg;*.jpeg;*.png;*.gif\0位图文件\0*.bmp\0所有文件\0*.*\0";

		ofn.lpstrFile = fileName;

		ofn.nMaxFile = MAX_PATH;

		ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;

	if (GetOpenFileName(&ofn)) {

		HBITMAP hNew = LoadWallpaper(fileName);

	if (hNew) {

	if (g_hWallpaper) DeleteObject(g_hWallpaper);

		g_hWallpaper = hNew;

		strcpy(g_currentWallpaper, fileName);

		g_showWallpaper = true;

		InvalidateRect(hWnd, NULL, TRUE);

	}
 else {

	MessageBox(hWnd, "加载壁纸失败", "错误", MB_OK);

	}

		}

		break;

	}

		case 401:

		g_showWallpaper = true;

	InvalidateRect(hWnd, NULL, TRUE);

	break;

		case 402:

		g_showWallpaper = false;

	SaveSettings();

	InvalidateRect(hWnd, NULL, TRUE);

	break;

		case 403: {

		HWND h = CreateApplication(APP_CONTROL, hWnd,

		   (GetSystemMetrics(SM_CXSCREEN)-520)/2,

		   (GetSystemMetrics(SM_CYSCREEN)-470)/2, 520, 470);

	break;

		}

		case 404:

		OpenCtrlPage(hWnd, 7);

	break;

		case 9001:

		ShowTaskList();

	break;

		case 9002:

		StartScreenSaver();

	break;

		case 405:

		StartScreenSaver();

	break;

		case 406:

		ImeToggle();

	break;

		case 407:

		OpenPluginWindow(hWnd);

	break;

		case 408:

		OpenScriptWindow(hWnd);

	break;

		case 409:

		CloseAllAppWindows(hWnd);

	break;

		case 410: {

		bool on = !WLogIsOn();

	WLogSetOn(on);

	CheckMenuItem(GetMenu(hWnd), 410, MF_BYCOMMAND | (on ? MF_CHECKED : MF_UNCHECKED));

	ShowToast(on ? "窗口操作日志：开（D:\\win3.1\\WINDOW.LOG）" : "窗口操作日志：关", 2500);

	break;

		}

		case 4001: {

		if (g_shareOn) { ShareInfoDialog();
 break;
 }

	int port = IniGetInt("share", "Port", 8080);

	if (port < 1024 || port > 65000) port = 8080;

	if (ShareStart(port)) {

	IniSetInt("share", "Enabled", 1);

		ShareInfoDialog();

	}
 else {

	char m[256];

		sprintf(m, "端口 %d 监听失败（可能被别的程序占用，或防火墙拦截）。\r\n换个端口：编辑 %s 里的 [share] Port=。", port, g_iniPath);

		MessageBoxA(hWnd, m, "网络共享", MB_OK | MB_ICONWARNING);

	}

	break;

		}

		case 4002:

		ShareStop();

	IniSetInt("share", "Enabled", 0);

	MessageBoxA(hWnd, "局域网共享已关闭。", "网络共享", MB_OK | MB_ICONINFORMATION);

	break;

		case 4003:

		if (g_shareOn) ShareInfoDialog();

	else ShareCopyUrl();

	break;

		case 4004:

		if (!g_shareOn) {

	MessageBoxA(hWnd, "共享还没开启。", "网络共享", MB_OK | MB_ICONINFORMATION);

	}
 else {

	ShellExecuteA(NULL, "open", g_shareUrl, NULL, NULL, SW_SHOWNORMAL);

	}

	break;

		case 4006:      // #35 网络邻居

NbShowWindow();

	break;

		case 217:

		CreateApplication(APP_CONTROL, hWnd,

		  (GetSystemMetrics(SM_CXSCREEN)-520)/2,

		  (GetSystemMetrics(SM_CYSCREEN)-470)/2, 520, 470);

	break;

		case 208:

		CreateApplication(APP_REVERSI, hWnd, 200, 60, 560, 620);

	break;

		case 209:

		CreateApplication(APP_CHARMAP, hWnd, 240, 40, 620, 600);

	break;

		case 218:

		CreateApplication(APP_CLIPVIEW, hWnd, 260, 80, 500, 520);

	break;

		case 219:

		CreateApplication(APP_SYSEDIT, hWnd, 80, 40, 650, 520);

	break;

		case 220:

		CreateApplication(APP_IE, hWnd, 40, 40, 960, 640);

	break;

		case 500:

		OpenHelpWindow(hWnd, "总览");

	break;

		}

		break;

	}

	case WM_DESTROY: {

	SaveSettings();

		RecoverMarkClean();
          // 正常退出：标记干净，下次启动不再提示恢复

ClearGDICache();

		if (g_hWallpaper) DeleteObject(g_hWallpaper);

		KillTimer(hWnd, 1);

		PostQuitMessage(0);

		break;

	}

		default:
		return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}
// ======================== 程序管理器启动项 ========================
struct PMEntry { const char* name;
 int appType;
 const char* exe;
 }
;
static const PMEntry g_pmEntries[] = {
	{"时钟", APP_CLOCK, NULL}
,
	{"记事本", APP_NOTEPAD, NULL}
,
	{"计算器", APP_CALCULATOR, NULL}
,
	{"纸牌", APP_SOLITAIRE, NULL}
,
	{"扫雷", APP_MINED, NULL}
,
	{"任务管理器", APP_TASKMAN, NULL}
,
	{"文件管理器", APP_FILEMAN, NULL}
,
	{"写字板", APP_WRITE, NULL}
,
	{"画图", APP_PAINT, NULL}
,
	{"终端", APP_TERMINAL, NULL}
,
	{"PowerShell", APP_PSHELL, NULL}
,
	{"C++ 编辑器", APP_CPPEDIT, NULL}
,
	{"Python 编辑器", APP_PYEDIT, NULL}
}
;
static const int g_pmCount = (int)(sizeof(g_pmEntries) / sizeof(g_pmEntries[0]));
static const int PM_ROWS = 5;
static void PMGetRect(int i, RECT* r) {
	int col = i / PM_ROWS;
	int row = i % PM_ROWS;
	r->left = 15 + col * 130;
	r->top = 45 + row * 75;
	r->right = r->left + 118;
	r->bottom = r->top + 70;
}
static void PMLaunch(int i, HWND parent) {
	if (i < 0 || i >= g_pmCount) return;
	if (g_pmEntries[i].exe) {
		ShellExecuteA(parent, "open", g_pmEntries[i].exe, NULL, NULL, SW_SHOWNORMAL);
	}
 else {
		CreateApplication((AppType)g_pmEntries[i].appType, parent, 40 + (i % 3) * 50, 40 + (i / 3) * 40, 0, 0);
	}
}
// ======================== 标题窗口过程 ========================
static bool g_clockAnalog = true;
    // Win3.1 时钟默认是指针式
static bool g_clockSeconds = true;
LRESULT CALLBACK TitleWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE: {

	// 时钟自带 1 秒定时器：原来靠桌面每秒遍历 g_appWindows 找标题「时钟」再 InvalidateRect，

	// 窗口一多就是 O(n)，而且任何一次标题判错的场景整只表就停走（本轮实测确有这个问题）

char t0[64] = "";

		GetWindowText(hWnd, t0, 64);

		if (strcmp(t0, "时钟") == 0) {

		SetTimer(hWnd, 9300, 1000, NULL);

	// 指针表盘需要方一些的窗口，原尺寸是按两行数字排的

SetWindowPos(hWnd, NULL, 0, 0, 230, 270, SWP_NOMOVE | SWP_NOZORDER);

	HMENU hm = CreateMenu();

	HMENU hs = CreatePopupMenu();

	AppendMenuA(hs, MF_STRING, 9401, "指针式(&A)");

	AppendMenuA(hs, MF_STRING, 9402, "数字式(&D)");

	AppendMenuA(hs, MF_SEPARATOR, 0, NULL);

	AppendMenuA(hs, MF_STRING, 9403, "显示秒针(&S)");

	AppendMenu(hm, MF_POPUP, (UINT_PTR)hs, "设置(&S)");

	SetMenu(hWnd, hm);

	CheckMenuItem(hm, 9401, MF_BYCOMMAND | (g_clockAnalog ? MF_CHECKED : MF_UNCHECKED));

	CheckMenuItem(hm, 9402, MF_BYCOMMAND | (g_clockAnalog ? MF_UNCHECKED : MF_CHECKED));

	CheckMenuItem(hm, 9403, MF_BYCOMMAND | (g_clockSeconds ? MF_CHECKED : MF_UNCHECKED));

		}

		break;

	}

	case WM_TIMER: {

	if (wParam == 9300) InvalidateRect(hWnd, NULL, TRUE);
   // 必须擦背景：抗锯齿数字原地重绘会糊成一团

	break;

}
	case WM_COMMAND: {

	int cmd = LOWORD(wParam);

		if (cmd == 9401 || cmd == 9402) {

		g_clockAnalog = (cmd == 9401);

	HMENU hm = GetMenu(hWnd);

	CheckMenuItem(hm, 9401, MF_BYCOMMAND | (g_clockAnalog ? MF_CHECKED : MF_UNCHECKED));

	CheckMenuItem(hm, 9402, MF_BYCOMMAND | (g_clockAnalog ? MF_UNCHECKED : MF_CHECKED));

	InvalidateRect(hWnd, NULL, TRUE);

		}
 else if (cmd == 9403) {

		g_clockSeconds = !g_clockSeconds;

	CheckMenuItem(GetMenu(hWnd), 9403, MF_BYCOMMAND | (g_clockSeconds ? MF_CHECKED : MF_UNCHECKED));

	InvalidateRect(hWnd, NULL, TRUE);

		}

		break;

	}

	case WM_PAINT: {

	bool isClock = false;

		char title[64];

		GetWindowText(hWnd, title, 64);

		if (strcmp(title, "时钟") == 0) isClock = true;

	PAINTSTRUCT ps;

	HDC hdc = BeginPaint(hWnd, &ps);

	RECT rect;

	GetClientRect(hWnd, &rect);

	RECT titleRect = rect;

	titleRect.bottom = 30;

	HBRUSH hBrush = CreateSolidBrush(g_colorTitleBg);

	FillRect(hdc, &titleRect, hBrush);

	DeleteObject(hBrush);

	SetBkMode(hdc, TRANSPARENT);

	SetTextColor(hdc, g_colorTitleText);

	DrawText(hdc, title, -1, &titleRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

	Draw3DRect(hdc, &rect, true);

	if (isClock) {

	SYSTEMTIME st;

		Win31Now(&st);

		if (g_clockAnalog) {

		// 经典十二点表盘：外圈 + 12 刻度 + 时/分/秒三针 + 中心球

int cx = (rect.left + rect.right) / 2;

	int top = 36;

	int cy = (top + rect.bottom) / 2;

	int rad = (rect.right - rect.left) / 2 - 14;

	int rad2 = (rect.bottom - top) / 2 - 12;

	if (rad2 < rad) rad = rad2;

	if (rad < 20) rad = 20;

	const double PI = 3.14159265358979;

	HPEN hCircle = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));

	HPEN hOldPen = (HPEN)SelectObject(hdc, hCircle);

	Ellipse(hdc, cx - rad, cy - rad, cx + rad, cy + rad);

	for (int i = 0;
 i < 12;
 i++) {

	double a = i * 30.0 * PI / 180.0;

		int x1 = cx + (int)(sin(a) * (rad - 7));

		int y1 = cy - (int)(cos(a) * (rad - 7));

		int len = (i % 3 == 0) ? 12 : 6;

		int x2 = cx + (int)(sin(a) * (rad - 7 - len));

		int y2 = cy - (int)(cos(a) * (rad - 7 - len));

		MoveToEx(hdc, x1, y1, NULL);

		LineTo(hdc, x2, y2);

	}

	// 时针

double ha = ((st.wHour % 12) + st.wMinute / 60.0) * 30.0 * PI / 180.0;

	HPEN hp = CreatePen(PS_SOLID, 4, RGB(0, 0, 0));

	SelectObject(hdc, hp);

	MoveToEx(hdc, cx, cy, NULL);

	LineTo(hdc, cx + (int)(sin(ha) * (rad * 0.52)), cy - (int)(cos(ha) * (rad * 0.52)));

	DeleteObject(hp);

	// 分针

double ma = st.wMinute * 6.0 * PI / 180.0;

	hp = CreatePen(PS_SOLID, 3, RGB(0, 0, 0));

	SelectObject(hdc, hp);

	MoveToEx(hdc, cx, cy, NULL);

	LineTo(hdc, cx + (int)(sin(ma) * (rad * 0.80)), cy - (int)(cos(ma) * (rad * 0.80)));

	DeleteObject(hp);

	// 秒针（可关）

	if (g_clockSeconds) {

double sa = st.wSecond * 6.0 * PI / 180.0;

		hp = CreatePen(PS_SOLID, 1, RGB(200, 0, 0));

		SelectObject(hdc, hp);

		MoveToEx(hdc, cx, cy, NULL);

		LineTo(hdc, cx + (int)(sin(sa) * (rad * 0.92)), cy - (int)(cos(sa) * (rad * 0.92)));

		DeleteObject(hp);

	}

	// 中心球

HBRUSH hC = CreateSolidBrush(RGB(0, 0, 0));

	HBRUSH hOldB = (HBRUSH)SelectObject(hdc, hC);

	Ellipse(hdc, cx - 3, cy - 3, cx + 3, cy + 3);

	SelectObject(hdc, hOldB);

	DeleteObject(hC);

	SelectObject(hdc, hOldPen);

	DeleteObject(hCircle);

		}
 else {

	char timeStr[64], dateStr[64];

		// #27 时间/日期按控制面板「国际」的国家格式显示

CtrlFormatTimeFull(timeStr, sizeof(timeStr));

		CtrlFormatDateFull(dateStr, sizeof(dateStr));

	RECT timeRect = rect;

		timeRect.top += 45;

		timeRect.bottom = timeRect.top + 50;

	HFONT hFont = CreateFont(40, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,

	 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,

	 CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,

	 DEFAULT_PITCH | FF_DONTCARE, "Arial");

		HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);

		SetTextColor(hdc, RGB(0, 0, 0));

		DrawText(hdc, timeStr, -1, &timeRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

		SelectObject(hdc, hOldFont);

		DeleteObject(hFont);

	RECT dateRect = rect;

		dateRect.top += 100;

		HFONT hDateFont = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,

		 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,

		 CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,

		 DEFAULT_PITCH | FF_DONTCARE, "SimSun");

		hOldFont = (HFONT)SelectObject(hdc, hDateFont);

		DrawText(hdc, dateStr, -1, &dateRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

		SelectObject(hdc, hOldFont);

		DeleteObject(hDateFont);

		}

	}
 else {

	for (int i = 0;
 i < g_pmCount;
 i++) {

		RECT itemRect;

	PMGetRect(i, &itemRect);

	// 图标

	RECT iconRect = {itemRect.left + 8, itemRect.top, itemRect.left + 44, itemRect.top + 36
};

	HBRUSH hIconBrush = CreateSolidBrush(RGB(255, 255, 255));

	FillRect(hdc, &iconRect, hIconBrush);

	DeleteObject(hIconBrush);

	Draw3DRect(hdc, &iconRect, true);

	// 图标文字（中文取首字，英文取前 3 字符）

char first[4] = "";

	strncpy(first, g_pmEntries[i].name, 3);

	HFONT hIconFont = CreateFont(16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,

	DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,

	CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,

	DEFAULT_PITCH | FF_DONTCARE, "SimSun");

	HFONT hSave = (HFONT)SelectObject(hdc, hIconFont);

	SetTextColor(hdc, RGB(0, 0, 0));

	DrawText(hdc, first, -1, &iconRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

	SelectObject(hdc, hSave);

	DeleteObject(hIconFont);

	// 名称

	RECT textRect = {itemRect.left, itemRect.top + 40, itemRect.right, itemRect.bottom
};

	DrawText(hdc, g_pmEntries[i].name, -1, &textRect, DT_CENTER | DT_TOP | DT_WORDBREAK);

		}

	}

	EndPaint(hWnd, &ps);

	return 0;
	}

	case WM_LBUTTONDBLCLK: {

	char title[64];

		GetWindowText(hWnd, title, 64);

		if (strcmp(title, "时钟") != 0) {

		POINT pt;

	GetCursorPos(&pt);

	ScreenToClient(hWnd, &pt);

	for (int i = 0;
 i < g_pmCount;
 i++) {

	RECT r;

		PMGetRect(i, &r);

		if (pt.x >= r.left && pt.x <= r.right && pt.y >= r.top && pt.y <= r.bottom) {

		PMLaunch(i, g_hDesktop);

	break;

		}

	}

		}

		break;

	}

	case WM_NCHITTEST: {

	// 仅标题条区域可拖动，其余区域放行鼠标事件（否则点击永远到不了窗口过程）

	POINT pt = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)
};

		ScreenToClient(hWnd, &pt);

		if (pt.y < 30) return HTCAPTION;

		return HTCLIENT;

	}

		default:
		return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}
static char g_inputResult[MAX_PATH];
                     // 输入对话框结果（定义在输入对话框段使用）
static bool InputDlgAsk(HWND owner, const char* title, const char* defValue);
  // 实现见文件后部// ======================== 程序管理器（分组 / 程序项 / 拖动排序 / 持久化） ========================// px/py：图标在组窗口内容区里的像素偏移（-1 = 还没摆过，按序号自动落格）
struct PMItem { std::string name;
 int appType;
 std::string exe;
 int cmd;
 std::string dir;
 int px = -1;
 int py = -1;
 int runMode = 0;      // #12 0 普通 1 最小化 2 最大化
 unsigned short hotkey = 0;   // #12 HKM 热键（低字节虚拟键，高字节修饰）
 }
;
struct PMGroup { std::string name;
 std::vector<PMItem> items;
 }
;
struct PMState {
	std::vector<PMGroup> groups;
	int active, sel, dragFrom;
	POINT down;
	bool dragging;
	HWND wnd;
	std::vector<RECT> gw;
      // #6 one layered window per group
	std::vector<int> gz;       // z-order of group windows, last = topmost

bool gwDrag;
 int gwIdx;
 POINT gwGrab;
 RECT gwStart;
	PMState() { active = 0;
 sel = -1;
 dragFrom = -1;
 down.x = down.y = 0;
 dragging = false;
 wnd = NULL;

	gwDrag = false;
 gwIdx = -1;
 gwGrab.x = gwGrab.y = 0;
 }
}
;
static PMState g_pmFallback;
static PMState* g_pmCur = &g_pmFallback;
static PMState* PMStateOf(HWND h, bool create) {
	PMState* S = (PMState*)GetWindowLongPtr(h, GWLP_USERDATA);
	if (!S && create) { S = new PMState();
 StateReg(h, "程序管理器");
 SetWindowLongPtr(h, GWLP_USERDATA, (LONG_PTR)S);
 }
	return S;
}
#define g_pmGroups   (g_pmCur->groups)
#define g_pmActive   (g_pmCur->active)
#define g_pmSel      (g_pmCur->sel)
#define g_pmDragFrom (g_pmCur->dragFrom)
#define g_pmDown     (g_pmCur->down)
#define g_pmDragging (g_pmCur->dragging)
#define g_pmWnd      (g_pmCur->wnd)
#define g_pmGw       (g_pmCur->gw)
#define g_pmGz       (g_pmCur->gz)
#define g_pmGwDrag   (g_pmCur->gwDrag)
#define g_pmGwIdx    (g_pmCur->gwIdx)
#define g_pmGwGrab   (g_pmCur->gwGrab)
#define g_pmGwStart  (g_pmCur->gwStart)
struct PMNameMap { const char* n;
 int t;
 }
;
static const PMNameMap g_pmNameMap[] = {
	{"时钟", APP_CLOCK}
, {"记事本", APP_NOTEPAD}
, {"计算器", APP_CALCULATOR}
,
	{"纸牌", APP_SOLITAIRE}
, {"扫雷", APP_MINED}
, {"黑白棋", APP_REVERSI}
,
	{"任务管理器", APP_TASKMAN}
, {"文件管理器", APP_FILEMAN}
, {"写字板", APP_WRITE}
,
	{"画图", APP_PAINT}
, {"终端", APP_TERMINAL}
, {"PowerShell", APP_PSHELL}
,
	{"C++ 编辑器", APP_CPPEDIT}
, {"Python 编辑器", APP_PYEDIT}
, {"控制面板", APP_CONTROL}
,
	{"字符映射表", APP_CHARMAP}
, {"剪贴板查看器", APP_CLIPVIEW}
, {"SysEdit", APP_SYSEDIT}
,
	{"帮助", APP_HELP}
, {"Cardfile", APP_CARDFILE}
, {"日历", APP_CALENDAR}
,
	{"录音机", APP_SNDREC}
, {"媒体播放器", APP_MPLAYER}
, {"宏录制器", APP_MACROREC}
,
	{"系统信息", APP_SYSINFO}
, {"PIF 编辑器", APP_PIFEDIT}
, {"对象包装器", APP_PACKAGER}
,
	{"字体查看器", APP_FONTVIEW}
, {"聊天", APP_CHAT}
, {"打印管理器", APP_PRINTMAN}
, {"FredOS 16 位系统", APP_FREDOS}
,
	{"Windows 版本", APP_WINVER}
, {"关于", APP_ABOUT}
, {"IE 浏览器", APP_IE}
}
;
static const int g_pmNameCount = (int)(sizeof(g_pmNameMap) / sizeof(g_pmNameMap[0]));
static int PMTypeOfName(const std::string& s) {
	for (int i = 0;
 i < g_pmNameCount;
 i++)
		if (s == g_pmNameMap[i].n) return g_pmNameMap[i].t;
	return -1;
}
// ---- 组文件（.GRP）：每个分组落一个文件，程序管理器以它为准，INI 只留索引与活动组 ----
#define PM_GRP_DIR "D:\\win3.1\\PM"
static std::string PMGrpPath(const std::string& group) {
	std::string nm = group;
	for (size_t i = 0;
 i < nm.size();
 i++) {
		char c = nm[i];

	if (c == '\\' || c == '/' || c == ':' || c == '*' || c == '?' ||

	c == '"' || c == '<' || c == '>' || c == '|' || c == '\r' || c == '\n') nm[i] = '_';
	}
	if (nm.empty()) nm = "组";
	return std::string(PM_GRP_DIR) + "\\" + nm + ".GRP";
}
static bool PMGrpWriteBinary(const PMGroup& g, const char* path);
   // 实现在下方（需要模板字节）
static bool PMGrpWrite(const PMGroup& g) {
	CreateDirectoryA(PM_GRP_DIR, NULL);
	std::string path = PMGrpPath(g.name);
	return PMGrpWriteBinary(g, path.c_str());
        // 落真·Win3.1 二进制 .GRP
}static bool PMGrpWriteText(const PMGroup& g) {
	CreateDirectoryA(PM_GRP_DIR, NULL);
	std::string path = PMGrpPath(g.name);
	FILE* f = fopen(path.c_str(), "wb");
	if (!f) return false;
	fprintf(f, "Win31GroupFile\r\nName=%s\r\n", g.name.c_str());
	for (size_t i = 0;
 i < g.items.size();
 i++)
		fprintf(f, "Item=%s~%d~%s~%d\r\n", g.items[i].name.c_str(), g.items[i].appType,

		g.items[i].exe.c_str(), g.items[i].cmd);
	fclose(f);
	return true;
}
// ---- 真·Windows 3.x 二进制组文件（magic "PMCC"）读写 ----// 结构不是查文档推的，是从 archive.org 的 Windows 3.1 VHD 里解出的// MAIN.GRP / ACCESSOR.GRP / GAMES.GRP / STARTUP.GRP / APPLICAT.GRP 实测出来的：//   0x00 "PMCC" | 0x04 校验字 | 0x06 WORD 文件长度 | 0x08 WORD 版本(=2)//   0x0A..0x16 组窗口 x,y,cx,cy 与两个未确认字段 | 0x18/0x1A 图标 32x32//   0x20 WORD 项数 | 0x22 WORD 首项偏移 | 0x24 起 (项数-1) 个 WORD 偏移//   偏移表之后是组名\0，再往后是各程序项：//   12 字节前缀 + 6 个 WORD（图标头/图标位/图标末/名称/命令行/工作目录）//   + 名称\0 命令行\0 目录\0 + 12 字节图标头(32x32,1bpp) + 128 字节位图
static unsigned short GrpRd16(const std::vector<unsigned char>& b, size_t o) {
	if (o + 1 >= b.size()) return 0;
	return (unsigned short)(b[o] | ((unsigned short)b[o + 1] << 8));
}
static void GrpWr16(std::vector<unsigned char>& b, size_t o, unsigned v) {
	if (o + 1 >= b.size()) return;
	b[o] = (unsigned char)(v & 0xFF);
	b[o + 1] = (unsigned char)((v >> 8) & 0xFF);
}
static std::string GrpRdStr(const std::vector<unsigned char>& b, size_t o) {
	std::string s;
	if (o == 0 || o >= b.size()) return s;
	while (o < b.size() && b[o]) { s += (char)b[o];
 o++;
 }
	return s;
}
// 头部模板直接抄真空组 STARTUP.GRP，保证版本/图标网格/窗口尺寸都是 Win3.1 认的值
static const unsigned char GRP_HDR_TPL[0x20] = {
	0x50, 0x4D, 0x43, 0x43, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x42, 0x00, 0x42, 0x00, 0xE2, 0x01,
	0x0C, 0x01, 0xAB, 0x00, 0xDA, 0x00, 0x24, 0x00, 0x20, 0x00, 0x20, 0x00, 0x01, 0x04, 0x00, 0x00}
;
static const unsigned char GRP_ITEM_TPL[12] = {0x15, 0, 0, 0, 0, 0, 0x0C, 0, 0x80, 0, 0x00, 0x02}
;
static const unsigned char GRP_ICON_TPL[12] = {0x10, 0, 0x10, 0, 0x20, 0, 0x20, 0, 0x04, 0, 0x04, 0x01}
;
static bool PMGrpReadBinary(const char* path, PMGroup& g) {
	FILE* f = fopen(path, "rb");
	if (!f) return false;
	fseek(f, 0, SEEK_END);
	long sz = ftell(f);
	fseek(f, 0, SEEK_SET);
	if (sz < 0x24) { fclose(f);
 return false;
 }
	std::vector<unsigned char> b((size_t)sz, 0);
	size_t rd = fread(&b[0], 1, (size_t)sz, f);
	fclose(f);
	if (rd < 0x24 || memcmp(&b[0], "PMCC", 4) != 0) return false;
	int n = GrpRd16(b, 0x20), first = GrpRd16(b, 0x22);
	if (n < 0 || n > 256) return false;
	std::vector<size_t> offs;
	if (n > 0) offs.push_back((size_t)first);
	for (int i = 1;
 i < n;
 i++) offs.push_back((size_t)GrpRd16(b, 0x24 + (i - 1) * 2));
	size_t nameAt = 0x24 + (n > 1 ? (size_t)(n - 1) * 2 : 0);
	size_t nameEnd = (first > 0 && (size_t)first <= b.size()) ? (size_t)first : b.size();
	std::string gn;
	while (nameAt < nameEnd && b[nameAt]) { gn += (char)b[nameAt];
 nameAt++;
 }
	g.name = gn.empty() ? "组" : gn;
	g.items.clear();
	for (int i = 0;
 i < n;
 i++) {
		size_t o = offs[i];

	if (o < 0x20 || o + 24 > b.size()) continue;
      // 越界项直接跳过，不炸

	PMItem it;

	it.cmd = 0;

size_t q = o + 12;

	// 前缀头两个 WORD 就是图标的 x / y（真机组文件里是 21,96,171… 步长 75 的格点）

int rx = GrpRd16(b, o), ry = GrpRd16(b, o + 2);

	if (rx > 0 || ry > 0) {

	int col = (rx > 15) ? (rx - 15) / 75 : 0;

		int row = (ry > 0) ? ry / 72 : 0;

		if (col < 0) col = 0;

		if (col > 40) col = 40;

		if (row < 0) row = 0;

		if (row > 40) row = 40;

		it.px = 6 + col * 150;

		it.py = 6 + row * 74;

	}

	it.name = GrpRdStr(b, GrpRd16(b, q + 6));

	it.exe = GrpRdStr(b, GrpRd16(b, q + 8));

	it.dir = GrpRdStr(b, GrpRd16(b, q + 10));

	if (it.name.empty()) continue;

	it.appType = PMTypeOfName(it.name);
               // 认得出的内置程序优先走内置

	g.items.
push_back(it);
	}
	return true;
}
static bool PMGrpWriteBinary(const PMGroup& g, const char* path) {
	std::vector<unsigned char> b(GRP_HDR_TPL, GRP_HDR_TPL + 0x20);
	int n = (int)g.items.size();
	if (n > 256) n = 256;
	b.resize(0x20 + 4 + (n > 1 ? (size_t)(n - 1) * 2 : 0), 0);
   // 项数/首项偏移/偏移表占位
	std::string gn = g.name.
empty() ? "组" : g.name;
	for (size_t i = 0;
 i < gn.size();
 i++) b.push_back((unsigned char)gn[i]);
	b.push_back(0);
	std::vector<size_t> offs;
	for (int i = 0;
 i < n;
 i++) {
		const PMItem& it = g.items[i];

	offs.push_back(b.size());

	// 前缀：x,y 用真机格点（步长 75x72，原点 15,0），后 8 字节照抄真样本

int col = (it.px > 6) ? (it.px - 6) / 150 : (it.px < 0 ? i % 6 : 0);

	int row = (it.py > 6) ? (it.py - 6) / 74 : (it.py < 0 ? i / 6 : 0);

	if (col < 0) col = 0;

	if (row < 0) row = 0;

	unsigned char pre[12];

	memcpy(pre, GRP_ITEM_TPL, 12);

	pre[0] = (unsigned char)((15 + col * 75) & 0xFF);

	pre[1] = (unsigned char)(((15 + col * 75) >> 8) & 0xFF);

	pre[2] = (unsigned char)((row * 72) & 0xFF);

	pre[3] = (unsigned char)(((row * 72) >> 8) & 0xFF);

	for (int k = 0;
 k < 12;
 k++) b.push_back(pre[k]);

	size_t wAt = b.size();

	b.resize(b.size() + 12, 0);

	size_t nameOff = b.size();

	for (size_t k = 0;
 k < it.name.size();
 k++) b.push_back((unsigned char)it.name[k]);

	b.push_back(0);

	size_t cmdOff = b.size();

	for (size_t k = 0;
 k < it.exe.size();
 k++) b.push_back((unsigned char)it.exe[k]);

	b.push_back(0);

	size_t dirOff = b.size();

	for (size_t k = 0;
 k < it.dir.size();
 k++) b.push_back((unsigned char)it.dir[k]);

	b.push_back(0);

	size_t icoOff = b.size();

	for (int k = 0;
 k < 12;
 k++) b.push_back(GRP_ICON_TPL[k]);

	b.resize(b.size() + 128, 0);
                      // 32x32x1bpp 空白图标占位

GrpWr16(b, wAt + 0, (unsigned)icoOff);

	GrpWr16(b, wAt + 2, (unsigned)(icoOff + 12));

	GrpWr16(b, wAt + 4, (unsigned)(icoOff + 12 + 128));

	GrpWr16(b, wAt + 6, (unsigned)nameOff);

	GrpWr16(b, wAt + 8, (unsigned)cmdOff);

	GrpWr16(b, wAt + 10, (unsigned)dirOff);
	}
	GrpWr16(b, 0x06, (unsigned)b.size());
	GrpWr16(b, 0x20, (unsigned)n);
	GrpWr16(b, 0x22, n > 0 ? (unsigned)offs[0] : 0);
	for (int i = 1;
 i < n;
 i++) GrpWr16(b, 0x24 + (i - 1) * 2, (unsigned)offs[i]);
	FILE* f = fopen(path, "wb");
	if (!f) return false;
	size_t wn = fwrite(&b[0], 1, b.size(), f);
	fclose(f);
	return wn == b.size();
}
static bool PMGrpReadText(const char* path, PMGroup& g) {
	FILE* f = fopen(path, "r");
	if (!f) return false;
	char line[2048];
	bool ok = false;
	g.items.clear();
	g.name.clear();
	while (fgets(line, sizeof(line), f)) {
		char* p = line;

	while (*p == '\r' || *p == '\n' || *p == ' ') p++;

	char* e = p + strlen(p);

	while (e > p && (e[-1] == '\r' || e[-1] == '\n')) *--e = 0;

	if (!strncmp(p, "Win31GroupFile", 14)) { ok = true;
 continue;
 }

	if (!_strnicmp(p, "Name=", 5)) { g.name = p + 5;
 continue;
 }

	if (_strnicmp(p, "Item=", 5) != 0) continue;

	std::string one = p + 5;

	PMItem it;

	it.appType = -1;

	it.cmd = 0;

	size_t t1 = one.find('~');

	if (t1 != std::string::npos) {

	it.name = one.substr(0, t1);

		size_t t2 = one.find('~', t1 + 1);

		it.appType = atoi(one.substr(t1 + 1, (t2 == std::string::npos ? one.size() : t2) - t1 - 1).c_str());

		if (t2 != std::string::npos) {

		size_t t3 = one.find('~', t2 + 1);

	it.exe = one.substr(t2 + 1, (t3 == std::string::npos ? one.size() : t3) - t2 - 1);

	if (t3 != std::string::npos) it.cmd = atoi(one.substr(t3 + 1).c_str());

		}

	}
 else {

	it.name = one;

		it.appType = PMTypeOfName(one);

	}

	if (!it.name.empty()) g.items.push_back(it);
	}
	fclose(f);
	if (g.name.empty()) g.name = "组";
	return ok;
}
// 读：先看 magic，是 PMCC 就走二进制，否则回退老的自定义文本格式（老存档别丢）
static bool PMGrpRead(const char* path, PMGroup& g) {
	FILE* f = fopen(path, "rb");
	if (!f) return false;
	unsigned char m[4] = {0, 0, 0, 0}
;
	size_t rd = fread(m, 1, 4, f);
	fclose(f);
	if (rd == 4 && !memcmp(m, "PMCC", 4)) return PMGrpReadBinary(path, g);
	return PMGrpReadText(path, g);
}
// 写：落真·二进制 .GRP，导出的文件拿去 PS/2 上的 Win3.1 也能被程序管理器认
static bool PMGrpWriteEx(const PMGroup& g, const char* path) { return PMGrpWriteBinary(g, path);
 }
static void PMGrpWriteAll() {
	CreateDirectoryA(PM_GRP_DIR, NULL);
	for (size_t i = 0;
 i < g_pmGroups.size();
 i++) PMGrpWrite(g_pmGroups[i]);
	// 顺手清掉已删除分组的 .GRP，不然下次启动又会被重新读回来
	WIN32_FIND_DATAA fd;

HANDLE h = FindFirstFileA("D:\\win3.1\\PM\\*.GRP", &fd);
	if (h != INVALID_HANDLE_VALUE) {
		do {

	if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;

		bool keep = false;

		for (size_t i = 0;
 i < g_pmGroups.size();
 i++) {

		std::string p = PMGrpPath(g_pmGroups[i].name);

	const char* base = strrchr(p.c_str(), '\\');

	if (base && _stricmp(base + 1, fd.cFileName) == 0) { keep = true;
 break;
 }

		}

		if (!keep) {

		char path[MAX_PATH * 2];

	sprintf(path, "D:\\win3.1\\PM\\%s", fd.cFileName);

	DeleteFileA(path);

		}

	}
 while (FindNextFileA(h, &fd));

	FindClose(h);
	}
}
static bool PMGrpLoadAll() {
	WIN32_FIND_DATAA fd;
	HANDLE h = FindFirstFileA("D:\\win3.1\\PM\\*.GRP", &fd);
	if (h == INVALID_HANDLE_VALUE) return false;
	std::vector<PMGroup> got;
	do {
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;

	char path[MAX_PATH * 2];

	sprintf(path, "D:\\win3.1\\PM\\%s", fd.cFileName);

	PMGroup g;

	if (PMGrpRead(path, g)) got.push_back(g);
	}
 while (FindNextFileA(h, &fd));
	FindClose(h);
	if (got.empty()) return false;
	g_pmGroups = got;
	return true;
}
static void PMSaveGroups() {
	IniSetInt("progman", "Active", g_pmActive);
	for (int i = 0;
 i < (int)g_pmGroups.size();
 i++) {
		char kname[48], kitems[48];

	sprintf(kname, "Group%dName", i);

	IniSetStr("progman", kname, g_pmGroups[i].name.c_str());

	std::string s;

	for (size_t j = 0;
 j < g_pmGroups[i].items.size();
 j++) {

	if (j) s += "|";

		s += g_pmGroups[i].items[j].name;

		s += "~";

		s += std::to_string(g_pmGroups[i].items[j].appType);

		s += "~";

		s += g_pmGroups[i].items[j].exe;

		s += "~";

		s += std::to_string(g_pmGroups[i].items[j].cmd);

		s += "~";

		s += std::to_string(g_pmGroups[i].items[j].runMode);

		s += "~";

		s += std::to_string((int)g_pmGroups[i].items[j].hotkey);

	}

	sprintf(kitems, "Group%dItems", i);

	IniSetStr("progman", kitems, s.c_str());
	}
	PMGrpWriteAll();
}
static void PMDefaultGroups() {
	g_pmGroups.clear();
	PMGroup g1;
	g1.name = "主群组";
	g1.items.push_back({"时钟", APP_CLOCK, ""}
);
	g1.items.push_back({"记事本", APP_NOTEPAD, ""}
);
	g1.items.push_back({"计算器", APP_CALCULATOR, ""}
);
	g1.items.push_back({"文件管理器", APP_FILEMAN, ""}
);
	g1.items.push_back({"任务管理器", APP_TASKMAN, ""}
);
	g1.items.push_back({"控制面板", APP_CONTROL, ""}
);
	g1.items.push_back({"打印管理器", APP_PRINTMAN, ""}
);
	g1.items.push_back({"字体查看器", APP_FONTVIEW, ""}
);
	g1.items.push_back({"系统信息", APP_SYSINFO, ""}
);
	g1.items.push_back({"Windows 版本", APP_WINVER, ""}
);
	g1.items.push_back({"关于", APP_ABOUT, ""}
);
	g1.items.push_back({"我的电脑", -1, "", 348}
);
	g_pmGroups.push_back(g1);
	PMGroup g2;
	g2.name = "附件";
	g2.items.push_back({"写字板", APP_WRITE, ""}
);
	g2.items.push_back({"画图", APP_PAINT, ""}
);
	g2.items.push_back({"终端", APP_TERMINAL, ""}
);
	g2.items.push_back({"字符映射表", APP_CHARMAP, ""}
);
	g2.items.push_back({"剪贴板查看器", APP_CLIPVIEW, ""}
);
	g2.items.push_back({"SysEdit", APP_SYSEDIT, ""}
);
	g2.items.push_back({"Cardfile", APP_CARDFILE, ""}
);
	g2.items.push_back({"日历", APP_CALENDAR, ""}
);
	g2.items.push_back({"录音机", APP_SNDREC, ""}
);
	g2.items.push_back({"媒体播放器", APP_MPLAYER, ""}
);
	g2.items.push_back({"宏录制器", APP_MACROREC, ""}
);
	g2.items.push_back({"FredOS 16 位系统", APP_FREDOS, ""}
);
	g2.items.push_back({"IE 浏览器", APP_IE, ""}
);
	g2.items.push_back({"下载管理器", -1, "", 353}
);
	g2.items.push_back({"拼音输入法", -1, "", 406}
);
	g2.items.push_back({"帮助", APP_HELP, ""}
);
	g2.items.push_back({"十六进制编辑器", -1, "", 349}
);
	g_pmGroups.push_back(g2);
	PMGroup g3;
	g3.name = "游戏";
	g3.items.push_back({"纸牌", APP_SOLITAIRE, ""}
);
	g3.items.push_back({"扫雷", APP_MINED, ""}
);
	g3.items.push_back({"黑白棋", APP_REVERSI, ""}
);
	g3.items.push_back({"游戏统计", -1, "", 347}
);
	g3.items.push_back({"俄罗斯方块", -1, "", 351}
);
	g3.items.push_back({"贪吃蛇", -1, "", 352}
);
	g_pmGroups.push_back(g3);
	PMGroup g4;
	g4.name = "系统工具";
	g4.items.push_back({"注册表编辑器", -1, "", 340}
);
	g4.items.push_back({"磁盘碎片整理", -1, "", 341}
);
	g4.items.push_back({"磁盘扫描", -1, "", 342}
);
	g4.items.push_back({"声音方案", -1, "", 343}
);
	g4.items.push_back({"系统监视器", -1, "", 344}
);
	g4.items.push_back({"Dr.Watson", -1, "", 345}
);
	g4.items.push_back({"字体安装", -1, "", 346}
);
	g4.items.push_back({"插件管理器", -1, "", 407}
);
	g4.items.push_back({"脚本播放器", -1, "", 408}
);
	g4.items.push_back({"PIF 编辑器", APP_PIFEDIT, ""}
);
	g4.items.push_back({"对象包装器", APP_PACKAGER, ""}
);
	g_pmGroups.push_back(g4);
	PMGroup g5;
	g5.name = "开发工具";
	g5.items.push_back({"PowerShell", APP_PSHELL, ""}
);
	g5.items.push_back({"C++ 编辑器", APP_CPPEDIT, ""}
);
	g5.items.push_back({"C++ 项目", -1, "", 354}
);
	g5.items.push_back({"Python 编辑器", APP_PYEDIT, ""}
);
	g5.items.push_back({"聊天", APP_CHAT, ""}
);
	g_pmGroups.push_back(g5);
	// Win3.1 的“启动”组：开机自动运行里面的程序项
	PMGroup g6;
	g6.name = "启动";
	g6.items.
push_back({"时钟", APP_CLOCK, ""}
);
	g_pmGroups.push_back(g6);
	g_pmActive = 0;
	g_pmSel = -1;
	PMSaveGroups();
}
// ---- 内建程序清单：老配置里缺哪个就补进对应分组，用户自定义的分组/排序不动 ----
struct PMSpec { const char* group;
 const char* name;
 int appType;
 int cmd;
 }
;
static const PMSpec g_pmBuiltins[] = {
	{"主群组", "时钟", APP_CLOCK, 0}
, {"主群组", "记事本", APP_NOTEPAD, 0}
,
	{"主群组", "计算器", APP_CALCULATOR, 0}
, {"主群组", "文件管理器", APP_FILEMAN, 0}
,
	{"主群组", "任务管理器", APP_TASKMAN, 0}
, {"主群组", "控制面板", APP_CONTROL, 0}
,
	{"主群组", "打印管理器", APP_PRINTMAN, 0}
, {"主群组", "字体查看器", APP_FONTVIEW, 0}
,
	{"主群组", "系统信息", APP_SYSINFO, 0}
, {"主群组", "Windows 版本", APP_WINVER, 0}
,
	{"主群组", "关于", APP_ABOUT, 0}
, {"主群组", "我的电脑", -1, 348}
,
	{"附件", "写字板", APP_WRITE, 0}
, {"附件", "画图", APP_PAINT, 0}
,
	{"附件", "终端", APP_TERMINAL, 0}
, {"附件", "字符映射表", APP_CHARMAP, 0}
,
	{"附件", "剪贴板查看器", APP_CLIPVIEW, 0}
, {"附件", "SysEdit", APP_SYSEDIT, 0}
,
	{"附件", "Cardfile", APP_CARDFILE, 0}
, {"附件", "日历", APP_CALENDAR, 0}
,
	{"附件", "录音机", APP_SNDREC, 0}
, {"附件", "媒体播放器", APP_MPLAYER, 0}
,
	{"附件", "宏录制器", APP_MACROREC, 0}
, {"附件", "FredOS 16 位系统", APP_FREDOS, 0}
, {"附件", "IE 浏览器", APP_IE, 0}
,
	{"附件", "帮助", APP_HELP, 0}
, {"附件", "十六进制编辑器", -1, 349}
,
	{"附件", "下载管理器", -1, 353}
, {"附件", "拼音输入法", -1, 406}
,
	{"游戏", "纸牌", APP_SOLITAIRE, 0}
, {"游戏", "扫雷", APP_MINED, 0}
,
	{"游戏", "黑白棋", APP_REVERSI, 0}
, {"游戏", "游戏统计", -1, 347}
, {"游戏", "俄罗斯方块", -1, 351}
,
	{"游戏", "贪吃蛇", -1, 352}
,
	{"系统工具", "注册表编辑器", -1, 340}
, {"系统工具", "磁盘碎片整理", -1, 341}
,
	{"系统工具", "磁盘扫描", -1, 342}
, {"系统工具", "声音方案", -1, 343}
,
	{"系统工具", "系统监视器", -1, 344}
, {"系统工具", "Dr.Watson", -1, 345}
,
	{"系统工具", "字体安装", -1, 346}
,
	{"系统工具", "插件管理器", -1, 407}
, {"系统工具", "脚本播放器", -1, 408}
,
	{"系统工具", "PIF 编辑器", APP_PIFEDIT, 0}
, {"系统工具", "对象包装器", APP_PACKAGER, 0}
,
	{"开发工具", "PowerShell", APP_PSHELL, 0}
, {"开发工具", "C++ 编辑器", APP_CPPEDIT, 0}
,
	{"开发工具", "C++ 项目", -1, 354}
,
	{"开发工具", "Python 编辑器", APP_PYEDIT, 0}
, {"开发工具", "聊天", APP_CHAT, 0}
,
	{"启动", "时钟", APP_CLOCK, 0}
}
;
static const int g_pmBuiltinCount = (int)(sizeof(g_pmBuiltins) / sizeof(g_pmBuiltins[0]));
static void PMEnsureBuiltins() {
	bool changed = false;
	// “启动”组必须存在：老配置里没有就补一个空组
	{

bool hasStart = false;

	for (size_t g = 0;
 g < g_pmGroups.size();
 g++)

	if (g_pmGroups[g].name == "启动") { hasStart = true;
 break;
 }

	if (!hasStart) {

	PMGroup g;
 g.name = "启动";

		g_pmGroups.push_back(g);

		changed = true;

	}
	}
	for (int i = 0;
 i < g_pmBuiltinCount;
 i++) {
		const PMSpec& sp = g_pmBuiltins[i];

	bool found = false;

		// 按“组 + 名字”判重：同一个程序名可以同时出现在主群组和启动组

	for (
size_t g = 0;
 g < g_pmGroups.size() && !found;
 g++) {

		if (g_pmGroups[g].name != sp.group) continue;

	for (size_t k = 0;
 k < g_pmGroups[g].items.size();
 k++)

	if (g_pmGroups[g].items[k].name == sp.name) { found = true;
 break;
 }

		}
if (found) continue;

	int gi = -1;

	for (size_t g = 0;
 g < g_pmGroups.size();
 g++)

	if (g_pmGroups[g].name == sp.group) { gi = (int)g;
 break;
 }

	if (gi < 0) {

	PMGroup g;

		g.name = sp.group;

		g_pmGroups.push_back(g);

		gi = (int)g_pmGroups.size() - 1;

	}

	PMItem it;

	it.name = sp.name;

	it.appType = sp.appType;

	it.cmd = sp.cmd;

	g_pmGroups[gi].items.push_back(it);

	changed = true;
	}
	if (changed) PMSaveGroups();
}
static void PMLoadGroups() {
	// #1 组文件优先：D:\win3.1\PM 下存在 .GRP 就以它为准（Win3.1 里分组本来就是文件）
	if (
PMGrpLoadAll()) {
		g_pmActive = IniGetInt("progman", "Active", 0);

	if (g_pmActive < 0 || g_pmActive >= (int)g_pmGroups.size()) g_pmActive = 0;

	g_pmSel = -1;

	PMEnsureBuiltins();

	PMSaveGroups();

	return;
	}
	int n = IniGetInt("progman", "Count", 0);
	if (n <= 0 || n > 64) { PMDefaultGroups();
 return;
 }
	g_pmGroups.clear();
	for (int i = 0;
 i < n;
 i++) {
		char k[48], buf[4096] = "";

	sprintf(k, "Group%dName", i);

	IniGetStr("progman", k, "组", buf, sizeof(buf));

	PMGroup g;

	g.name = buf[0] ? buf : "组";

	char k2[48];

	sprintf(k2, "Group%dItems", i);

	char items[4096] = "";

	IniGetStr("progman", k2, "", items, sizeof(items));

	std::string all = items;

	size_t pos = 0;

	while (pos < all.size()) {

	size_t bar = all.find('|', pos);

		std::string one = all.substr(pos, bar == std::string::npos ? std::string::npos : bar - pos);

		if (!one.empty()) {

		size_t t1 = one.find('~');

	size_t t2 = (t1 == std::string::npos) ? std::string::npos : one.find('~', t1 + 1);

	PMItem it;

	it.appType = -1;

	it.cmd = 0;

	if (t1 == std::string::npos) {

	it.name = one;

		it.appType = PMTypeOfName(one);

	}
 else {

	it.name = one.substr(0, t1);

		it.appType = atoi(one.substr(t1 + 1, (t2 == std::string::npos ? one.size() : t2) - t1 - 1).c_str());

		if (t2 != std::string::npos) {

		size_t t3 = one.find('~', t2 + 1);

	it.exe = one.substr(t2 + 1, (t3 == std::string::npos ? one.size() : t3) - t2 - 1);

	if (t3 != std::string::npos) it.cmd = atoi(one.substr(t3 + 1).c_str());

			// #12 新增两段：运行方式、快捷键（老配置没有就保持默认）
			if (t3 != std::string::npos) {
				size_t t4 = one.find('~', t3 + 1);
				if (t4 != std::string::npos) {
					it.runMode = atoi(one.substr(t3 + 1, t4 - t3 - 1).c_str());
					size_t t5 = one.find('~', t4 + 1);
					it.hotkey = (unsigned short)atoi(one.substr(t4 + 1, (t5 == std::string::npos ? one.size() : t5) - t4 - 1).c_str());
				}
			}

		}

	}

	g.items.push_back(it);

		}

		if (bar == std::string::npos) break;

		pos = bar + 1;

	}

	g_pmGroups.push_back(g);
	}
	if (g_pmGroups.empty()) { PMDefaultGroups();
 return;
 }
	g_pmActive = IniGetInt("progman", "Active", 0);
	if (g_pmActive < 0 || g_pmActive >= (int)g_pmGroups.size()) g_pmActive = 0;
	g_pmSel = -1;
	PMEnsureBuiltins();
     // 老配置里没有的新工具补进去，不会重复也不会打乱用户排序

PMGrpWriteAll();
        // 首次从 INI 迁移：把现有分组落成 .GRP，之后就以文件为准
}static int PMCols() { return 4;
 }
static RECT PMCellRect(HWND hWnd, int i) {
	int col = i % PMCols(), row = i / PMCols();
	RECT r = {16 + col * 160, 36 + row * 76, 16 + col * 160 + 150, 36 + row * 76 + 74}
;
	(void)hWnd;
 (void)r;
	return r;
}
static int PMGroupBarTop(HWND hWnd) {
	RECT rc;
	GetClientRect(hWnd, &rc);
	return rc.bottom - 78;
}
static RECT PMGroupRect(HWND hWnd, int i) {
	int top = PMGroupBarTop(hWnd);
	RECT r = {14 + i * 84, top + 6, 14 + i * 84 + 74, top + 70}
;
	return r;
}
// ---------- #6 multi group windows (MDI-like cascade) ----------
static const int PM_GW_TITLE = 22;
static void PMGwToFront(int gi) {
	for (size_t k = 0;
 k < g_pmGz.size();
 k++)
		if (g_pmGz[k] == gi) { g_pmGz.erase(g_pmGz.begin() + k);
 break;
 }
	g_pmGz.push_back(gi);
}
static RECT PMGwRectOf(int gi) {
	if (gi >= 0 && gi < (int)g_pmGw.size()) return g_pmGw[gi];
	RECT r = {10, 8, 450, 276}
;
	return r;
}
static void PMGwSaveAll() {
	char wkey[128], wbuf[64];
	for (int gi = 0;
 gi < (int)g_pmGw.size() && gi < (int)g_pmGroups.size();
 gi++) {
		snprintf(wkey, sizeof(wkey), "Win_%s", g_pmGroups[gi].name.c_str());

	snprintf(wbuf, sizeof(wbuf), "%d,%d,%d,%d", (int)g_pmGw[gi].left, (int)g_pmGw[gi].top,

	(int)(g_pmGw[gi].right - g_pmGw[gi].left), (int)(g_pmGw[gi].bottom - g_pmGw[gi].top));

	IniSetStr("progman", wkey, wbuf);
	}
}
static void PMGwCascade(HWND hWnd) {
	RECT rc;
	GetClientRect(hWnd, &rc);
	int lim = PMGroupBarTop(hWnd) - 8;
	int n = (int)g_pmGw.size();
	for (int i = 0;
 i < n;
 i++) {
		RECT r;

	r.left = 10 + i * 24;

	r.top = 8 + i * 20;

	r.right = r.left + 440;

	r.bottom = r.top + 260;

	if (r.right > rc.right - 8) { r.right = rc.right - 8;
 if (r.right < r.left + 140) r.right = r.left + 140;
 }

	if (r.bottom > lim) { r.bottom = lim;
 if (r.bottom < r.top + 90) r.bottom = r.top + 90;
 }

	g_pmGw[i] = r;

	g_pmGz[i] = i;
	}
}
static void PMGwTile(HWND hWnd) {
	RECT rc;
	GetClientRect(hWnd, &rc);
	int lim = PMGroupBarTop(hWnd) - 6;
	int n = (int)g_pmGw.size();
	if (n <= 0) return;
	int cols = 1;
	while (cols * cols < n) cols++;
	int rows = (n + cols - 1) / cols;
	int gap = 4;
	int cw = (rc.right - gap * (cols + 1)) / cols;
	int ch = (lim - gap * (rows + 1)) / rows;
	if (cw < 120) cw = 120;
	if (ch < 80) ch = 80;
	for (int i = 0;
 i < n;
 i++) {
		int c = i % cols, r = i / cols;

	RECT q;

	q.left = gap + c * (cw + gap);

	q.top = gap + r * (ch + gap);

	q.right = q.left + cw;

	q.bottom = q.top + ch;

	g_pmGw[i] = q;

	g_pmGz[i] = i;
	}
}
static void PMGwEnsure(HWND hWnd) {
	RECT rc;
	GetClientRect(hWnd, &rc);
	int n = (int)g_pmGroups.size();
	if (n <= 0) { g_pmGw.clear();
 g_pmGz.clear();
 return;
 }
	for (int gi = (int)g_pmGw.size();
 gi < n;
 gi++) {
		RECT r;

	r.left = 10 + gi * 26;

	r.top = 8 + gi * 22;

	r.right = r.left + 440;

	r.bottom = r.top + 268;

	char wkey[128], wbuf[64];

	snprintf(wkey, sizeof(wkey), "Win_%s", g_pmGroups[gi].name.c_str());

	IniGetStr("progman", wkey, "", wbuf, sizeof(wbuf));

	if (wbuf[0]) {

	int x = 0, y = 0, ww = 0, hh = 0;

		if (sscanf(wbuf, "%d,%d,%d,%d", &x, &y, &ww, &hh) == 4 && ww > 120 && hh > 80) {

		r.left = x;
 r.top = y;
 r.right = x + ww;
 r.bottom = y + hh;

		}

	}

	if (r.right > rc.right - 12) { r.right = rc.right - 12;
 if (r.right < r.left + 140) r.right = r.left + 140;
 }

	int lim = PMGroupBarTop(hWnd) - 8;

	if (r.bottom > lim) { r.bottom = lim;
 if (r.bottom < r.top + 90) r.bottom = r.top + 90;
 }

	g_pmGw.push_back(r);

	g_pmGz.insert(g_pmGz.begin(), gi);
   // 鏂扮粍绐楀彛鍏堝灚鍦ㄦ渶搴曞眰

}	if ((int)g_pmGw.size() > n) g_pmGw.erase(g_pmGw.begin() + n, g_pmGw.end());
	for (int k = (int)g_pmGz.size() - 1;
 k >= 0;
 k--)
		if (g_pmGz[k] < 0 || g_pmGz[k] >= n) g_pmGz.erase(g_pmGz.begin() + k);
	for (int gi = 0;
 gi < n;
 gi++) {
		bool found = false;

	for (size_t k = 0;
 k < g_pmGz.size();
 k++) if (g_pmGz[k] == gi) { found = true;
 break;
 }

	if (!found) g_pmGz.insert(g_pmGz.begin(), gi);
	}
	if (g_pmActive >= 0 && g_pmActive < n) PMGwToFront(g_pmActive);
}

// ============================================================================
// part02.inc
// ============================================================================
static int PMGwHitWindow(HWND hWnd, POINT pt, bool* inTitle) {
	(void)hWnd;
	for (int k = (int)g_pmGz.size() - 1; k >= 0; k--) {
		int gi = g_pmGz[k];
		if (gi < 0 || gi >= (int)g_pmGw.size()) continue;
		RECT r = g_pmGw[gi];
		if (pt.x >= r.left && pt.x < r.right && pt.y >= r.top && pt.y < r.bottom) {
			if (inTitle) *inTitle = (pt.y < r.top + PM_GW_TITLE);
			return gi;
		}
	}
	if (inTitle) *inTitle = false;
	return -1;
}

// 图标格点：列宽 150（图标 + 两行名字）、行高 74，内容区左上角再留 6 像素
static bool PMAutoArrange = true;    // 自动排列：开时按序号落格，关时用每项自己的 px/py
#define PM_ICON_CW 150
#define PM_ICON_CH 74

static RECT PMCellRectIn(int gi, int i) {
	RECT w = PMGwRectOf(gi);
	int bw = w.right - w.left - 8;
	int cols = (bw - 12) / PM_ICON_CW;
	if (cols < 1) cols = 1;
	const PMItem* it = NULL;
	if (gi >= 0 && gi < (int)g_pmGroups.size() && i >= 0 && i < (int)g_pmGroups[gi].items.size())
		it = &g_pmGroups[gi].items[i];
	int ox, oy;
	if (it && it->px >= 0 && !PMAutoArrange) {
		ox = it->px;
		oy = it->py;
	} else {
		int col = i % cols, row = i / cols;
		ox = 6 + col * PM_ICON_CW;
		oy = 6 + row * PM_ICON_CH;
	}
	RECT r;
	r.left = w.left + ox;
	r.top = w.top + PM_GW_TITLE + oy;
	r.right = r.left + 144;
	r.bottom = r.top + 72;
	int lim = w.bottom - 4;
	if (r.bottom > lim) r.bottom = lim;
	return r;
}

// 把像素偏移吸到最近的格点（正负都算），和 Win3.1 的 75x72 网格同一套
static void PMSnapOffset(int* ox, int* oy) {
	int x = *ox - 6, y = *oy - 6;
	if (x < 0) x = 0;
	if (y < 0) y = 0;
	int col = (x + PM_ICON_CW / 2) / PM_ICON_CW;
	int row = (y + PM_ICON_CH / 2) / PM_ICON_CH;
	*ox = 6 + col * PM_ICON_CW;
	*oy = 6 + row * PM_ICON_CH;
}

// 自由摆放模式下，把还没落位的项按顺序塞进空格子
static void PMNormalizeIconPositions(int gi) {
	if (gi < 0 || gi >= (int)g_pmGroups.size()) return;
	std::vector<PMItem>& v = g_pmGroups[gi].items;
	if (PMAutoArrange) return;
	for (size_t a = 0; a < v.size(); a++) {
		if (v[a].px >= 0) continue;
		for (int slot = 0; slot < 512; slot++) {
			int sx = 6 + (slot % 6) * PM_ICON_CW;
			int sy = 6 + (slot / 6) * PM_ICON_CH;
			bool used = false;
			for (size_t k = 0; k < v.size(); k++)
				if (k != a && v[k].px == sx && v[k].py == sy) { used = true; break; }
			if (!used) { v[a].px = sx; v[a].py = sy; break; }
		}
	}
}

static int PMHitItemIn(HWND hWnd, int gi, POINT pt) {
	(void)hWnd;
	if (gi < 0 || gi >= (int)g_pmGroups.size()) return -1;
	RECT w = PMGwRectOf(gi);
	if (pt.y < w.top + PM_GW_TITLE) return -1;
	int n = (int)g_pmGroups[gi].items.size();
	for (int i = 0; i < n; i++) {
		RECT r = PMCellRectIn(gi, i);
		if (r.top >= w.bottom - 8) { if (PMAutoArrange) break; else continue; }
		if (pt.x >= r.left && pt.x < r.right && pt.y >= r.top && pt.y < r.bottom) return i;
	}
	return -1;
}

static int PMHitItem(HWND hWnd, POINT pt) {
	(void)hWnd;
	if (g_pmGroups.empty()) return -1;
	if (g_pmActive < 0 || g_pmActive >= (int)g_pmGroups.size()) return -1;
	return PMHitItemIn(NULL, g_pmActive, pt);
}

static int PMHitGroup(HWND hWnd, POINT pt) {
	RECT rc;
	GetClientRect(hWnd, &rc);
	if (pt.y < PMGroupBarTop(hWnd)) return -1;
	for (int i = 0; i < (int)g_pmGroups.size(); i++) {
		RECT r = PMGroupRect(hWnd, i);
		if (pt.x >= r.left && pt.x < r.right && pt.y >= r.top && pt.y < r.bottom) return i;
	}
	return -1;
}

// ---- 程序项自绘图标（32x32，16 色，存在 WIN.INI [progman] 里）----
static const COLORREF PM_ICON_PAL[16] = {
	RGB(0, 0, 0), RGB(128, 0, 0), RGB(0, 128, 0), RGB(128, 128, 0),
	RGB(0, 0, 128), RGB(128, 0, 128), RGB(0, 128, 128), RGB(192, 192, 192),
	RGB(128, 128, 128), RGB(255, 0, 0), RGB(0, 255, 0), RGB(255, 255, 0),
	RGB(0, 0, 255), RGB(255, 0, 255), RGB(0, 255, 255), RGB(255, 255, 255)
};

static void PmIconKey(char* out, int n, int gi, const char* item) {
	const char* gname = (gi >= 0 && gi < (int)g_pmGroups.size()) ? g_pmGroups[gi].name.c_str() : "?";
	snprintf(out, n, "Icon_%s_%s", gname, item ? item : "");
}

static bool PmIconLoad(int gi, const char* item, unsigned char* bits) {
	char key[300], buf[1100] = "";
	PmIconKey(key, sizeof(key), gi, item);
	IniGetStr("progman", key, "", buf, sizeof(buf));
	if (strlen(buf) != 1024) return false;
	for (int i = 0; i < 1024; i++) {
		char c = buf[i];
		int v;
		if (c >= '0' && c <= '9') v = c - '0';
		else if (c >= 'a' && c <= 'f') v = c - 'a' + 10;
		else return false;
		bits[i] = (unsigned char)v;
	}
	return true;
}

static void PmIconSave(int gi, const char* item, const unsigned char* bits) {
	char key[300], buf[1025];
	PmIconKey(key, sizeof(key), gi, item);
	static const char* hex = "0123456789abcdef";
	for (int i = 0; i < 1024; i++) buf[i] = hex[bits[i] & 15];
	buf[1024] = 0;
	IniSetStr("progman", key, buf);
}

static void PMRender(HDC hdc, HWND hWnd) {	RECT rc;
	GetClientRect(hWnd, &rc);
	PMGwEnsure(hWnd);
	FillRect(hdc, &rc, GetCachedBrush(RGB(192, 192, 192)));
	HFONT hf = GetCachedFont(14, 400, false, "SimSun");
	HGDIOBJ oldFont = SelectObject(hdc, hf);
	SetBkMode(hdc, TRANSPARENT);

	// draw each group window with its own items, back to front
	for (size_t k = 0; k < g_pmGz.size(); k++) {
		int gi = g_pmGz[k];
		if (gi < 0 || gi >= (int)g_pmGroups.size()) continue;
		RECT wr = PMGwRectOf(gi);
		bool act = (gi == g_pmActive);
		Draw3DRect(hdc, &wr, true);
		RECT tb = {wr.left + 3, wr.top + 3, wr.right - 3, wr.top + PM_GW_TITLE};
		if (act) {
			FillRect(hdc, &tb, GetCachedBrush(RGB(0, 0, 128)));
			SetTextColor(hdc, RGB(255, 255, 255));
		} else {
			FillRect(hdc, &tb, GetCachedBrush(RGB(192, 192, 192)));
			SetTextColor(hdc, RGB(0, 0, 0));
		}
		DrawTextA(hdc, g_pmGroups[gi].name.c_str(), -1, &tb, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
		SetTextColor(hdc, RGB(0, 0, 0));

		RECT body = {wr.left + 3, wr.top + PM_GW_TITLE + 1, wr.right - 3, wr.bottom - 3};
		FillRect(hdc, &body, GetCachedBrush(RGB(255, 255, 255)));
		Draw3DRect(hdc, &body, false);

		std::vector<PMItem>& items = g_pmGroups[gi].items;
		for (int i = 0; i < (int)items.size(); i++) {
			RECT r = PMCellRectIn(gi, i);
			if (r.top >= wr.bottom - 8) { if (PMAutoArrange) break; else continue; }
			if (act && i == g_pmSel) {
				RECT hl = {r.left + 2, r.top - 4, r.right - 2, r.bottom - 2};
				FillRect(hdc, &hl, GetCachedBrush(RGB(0, 0, 128)));
			}
			RECT iconRect = {r.left + 52, r.top, r.left + 92, r.top + 36};
			if (iconRect.bottom > wr.bottom - 6) break;
			FillRect(hdc, &iconRect, GetCachedBrush(RGB(192, 192, 192)));
			Draw3DRect(hdc, &iconRect, true);
			unsigned char ibits[1024];
			if (PmIconLoad(gi, items[i].name.c_str(), ibits)) {
				for (int yy = 0; yy < 32; yy++)
					for (int xx = 0; xx < 32; xx++) {
						int ci = ibits[yy * 32 + xx];
						if (!ci) continue;
						SetPixelV(hdc, iconRect.left + 2 + xx, iconRect.top + yy, PM_ICON_PAL[ci & 15]);
					}
			} else {
				char first[8] = "";
				const char* nm = items[i].name.c_str();
				if ((unsigned char)nm[0] < 0x80) strncpy(first, nm, 3);
				else { strncpy(first, nm, 2); first[2] = 0; }
				SetTextColor(hdc, RGB(0, 0, 0));
				DrawTextA(hdc, first, -1, &iconRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
			}
			RECT tr = {r.left, r.top + 40, r.right, r.top + 70};
			SetTextColor(hdc, (act && i == g_pmSel) ? RGB(255, 255, 255) : RGB(0, 0, 0));
			DrawTextA(hdc, items[i].name.c_str(), -1, &tr, DT_CENTER | DT_TOP | DT_WORDBREAK | DT_END_ELLIPSIS);
			SetTextColor(hdc, RGB(0, 0, 0));
		}
	}

	// group bar
	int gbTop = PMGroupBarTop(hWnd);
	RECT gb = {0, gbTop, rc.right, rc.bottom};
	FillRect(hdc, &gb, GetCachedBrush(RGB(192, 192, 192)));
	RECT ln = {0, gbTop, rc.right, gbTop + 1};
	FillRect(hdc, &ln, GetCachedBrush(RGB(255, 255, 255)));
	RECT ln2 = {0, gbTop + 1, rc.right, gbTop + 2};
	FillRect(hdc, &ln2, GetCachedBrush(RGB(64, 64, 64)));
	for (int i = 0; i < (int)g_pmGroups.size(); i++) {
		RECT r = PMGroupRect(hWnd, i);
		if (r.right > rc.right) break;
		RECT gi2 = {r.left, r.top + 4, r.right, r.top + 30};
		FillRect(hdc, &gi2, GetCachedBrush(RGB(255, 255, 255)));
		Draw3DRect(hdc, &gi2, true);
		SetTextColor(hdc, RGB(0, 0, 0));
		char first[8] = "";
		const char* nm = g_pmGroups[i].name.c_str();
		if ((unsigned char)nm[0] < 0x80) strncpy(first, nm, 3);
		else { strncpy(first, nm, 2); first[2] = 0; }
		DrawTextA(hdc, first, -1, &gi2, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
		RECT tn = {r.left, r.top + 32, r.right, r.bottom};
		if (i == g_pmActive) {
			FillRect(hdc, &tn, GetCachedBrush(RGB(0, 0, 128)));
			SetTextColor(hdc, RGB(255, 255, 255));
		}
		DrawTextA(hdc, g_pmGroups[i].name.c_str(), -1, &tn, DT_CENTER | DT_TOP | DT_SINGLELINE | DT_END_ELLIPSIS);
		SetTextColor(hdc, RGB(0, 0, 0));
	}

	SelectObject(hdc, oldFont);
}

static void PMDraw(HWND hWnd) {
	PAINTSTRUCT ps;
	HDC hdc = BeginPaint(hWnd, &ps);
	PMRender(hdc, hWnd);
	EndPaint(hWnd, &ps);
}

static void PMLaunchItem(int idx) {
	if (g_pmGroups.empty() || g_pmActive >= (int)g_pmGroups.size()) return;
	if (idx < 0 || idx >= (int)g_pmGroups[g_pmActive].items.size()) return;
	PMItem& it = g_pmGroups[g_pmActive].items[idx];
	if (it.cmd > 0) {
		// 菜单命令型工具（RegEdit / Defrag / ScanDisk / 声音方案 / 系统监视器 / Dr.Watson / 字体安装 / 游戏统计）
		PostMessageA(g_hDesktop, WM_COMMAND, it.cmd, 0);
	} else if (it.appType >= 0) {
		HWND nh = CreateApplication((AppType)it.appType, g_hDesktop, 60, 60, 0, 0);
		// #12 运行方式：属性里选的「普通 / 最小化 / 最大化」在这里生效
		if (nh && it.runMode == 1) ShowWindow(nh, SW_SHOWMINIMIZED);
		else if (nh && it.runMode == 2) ShowWindow(nh, SW_SHOWMAXIMIZED);
	} else if (!it.exe.empty()) {
		ShellExecuteA(g_hDesktop, "open", it.exe.c_str(), NULL, NULL, SW_SHOWNORMAL);
	} else {
		MessageBoxA(g_pmWnd, "这个程序项没有可启动的目标。", "程序管理器", MB_OK | MB_ICONINFORMATION);
	}
}

// 开机跑一遍“启动”组里的程序项（Win3.1 的真实行为）
static HWND PMFindAppWindow() {
	HWND h = GetForegroundWindow();
	for (int i = 0; i < 6 && h; i++) {
		if (h != g_hDesktop && IsWindowVisible(h)) return h;
		h = GetWindow(h, GW_HWNDNEXT);
	}
	return NULL;
}

static void PMRunStartupGroup() {
	// 程序管理器窗口是懒创建的，这里是开机最早用到分组表的地方：表空就先读配置
	if (g_pmGroups.empty()) { PMLoadGroups(); PMEnsureBuiltins(); }
	int gi = -1;
	for (size_t g = 0; g < g_pmGroups.size(); g++)
		if (g_pmGroups[g].name == "启动") { gi = (int)g; break; }
	if (gi < 0) return;
	int saved = g_pmActive;
	g_pmActive = gi;   // PMLaunchItem 按当前组取项
	for (size_t i = 0; i < g_pmGroups[gi].items.size(); i++) {
		FILE* b = fopen("D:\\win3.1\\BOOT.LOG", "ab");
		if (b) { fprintf(b, "startup: %s\r\n", g_pmGroups[gi].items[i].name.c_str()); fclose(b); }
		PMLaunchItem((int)i);
	}
	g_pmActive = saved;
}


static int PMSortMode = 0;        // 0 名称 1 类型 2 命令行
static bool g_pmMinFullScreen = false;
static POINT g_pmIconGrab = {0, 0};   // 按下时鼠标落在格子内的偏移，拖动定位用

static bool PMCmpName(const PMItem& a, const PMItem& b) {
	return _stricmp(a.name.c_str(), b.name.c_str()) < 0;
}
static bool PMCmpType(const PMItem& a, const PMItem& b) {
	if (a.appType != b.appType) return a.appType < b.appType;
	return _stricmp(a.name.c_str(), b.name.c_str()) < 0;
}
static bool PMCmpCmd(const PMItem& a, const PMItem& b) {
	if (_stricmp(a.exe.c_str(), b.exe.c_str()) != 0)
		return _stricmp(a.exe.c_str(), b.exe.c_str()) < 0;
	return _stricmp(a.name.c_str(), b.name.c_str()) < 0;
}
static void PMArrangeIcons() {
	if (g_pmGroups.empty()) return;
	std::vector<PMItem>& v = g_pmGroups[g_pmActive].items;
	if (PMSortMode == 0) std::sort(v.begin(), v.end(), PMCmpName);
	else if (PMSortMode == 1) std::sort(v.begin(), v.end(), PMCmpType);
	else std::sort(v.begin(), v.end(), PMCmpCmd);
}
static void PMSyncArrangeChecks(HWND hWnd) {
	HMENU hm = GetMenu(hWnd);
	if (!hm) return;
	for (int i = 0; i < 3; i++)
		CheckMenuItem(hm, 11 + i, MF_BYCOMMAND | (PMSortMode == i ? MF_CHECKED : MF_UNCHECKED));
	CheckMenuItem(hm, 14, MF_BYCOMMAND | (PMAutoArrange ? MF_CHECKED : MF_UNCHECKED));
}

static void PMBuildMenu(HWND hWnd) {
	HMENU hMenu = CreateMenu();
	HMENU hFile = CreatePopupMenu();
	HMENU hHelp = CreatePopupMenu();
	HMENU hWin = CreatePopupMenu();
	AppendMenuA(hFile, MF_STRING, 1, "新建组(&N)...");
	AppendMenuA(hFile, MF_STRING, 2, "删除组(&D)...");
	AppendMenuA(hFile, MF_STRING, 3, "重命名组(&R)...");
	AppendMenuA(hFile, MF_SEPARATOR, 0, NULL);
	AppendMenuA(hFile, MF_STRING, 4, "新建程序项(&I)...");
	AppendMenuA(hFile, MF_STRING, 32, "导入组文件(&O)...");
	AppendMenuA(hFile, MF_STRING, 33, "导出当前组(&E)...");
	AppendMenuA(hFile, MF_STRING, 31, "运行(&R)...");
	AppendMenuA(hFile, MF_STRING, 5, "删除程序项(&E)...");
	AppendMenuA(hFile, MF_STRING, 8, "属性(&P)...");
	AppendMenuA(hFile, MF_STRING, 9, "编辑图标(&G)...");
	AppendMenuA(hFile, MF_SEPARATOR, 0, NULL);
	HMENU hArrange = CreatePopupMenu();
	AppendMenuA(hArrange, MF_STRING, 11, "按名称(&N)");
	AppendMenuA(hArrange, MF_STRING, 12, "按类型(&T)");
	AppendMenuA(hArrange, MF_STRING, 13, "按命令行(&C)");
	AppendMenuA(hArrange, MF_SEPARATOR, 0, NULL);
	AppendMenuA(hArrange, MF_STRING, 14, "自动排列(&A)");

	AppendMenuA(hFile, MF_POPUP, (UINT_PTR)hArrange, "排列图标(&I)");
	AppendMenuA(hFile, MF_STRING, 15, "最小化时全屏显示程序管理器(&M)");
	AppendMenuA(hFile, MF_SEPARATOR, 0, NULL);
	AppendMenuA(hFile, MF_STRING, 6, "退出 Windows(&X)...");
	AppendMenuA(hHelp, MF_STRING, 7, "关于程序管理器(&A)...");
	AppendMenuA(hWin, MF_STRING, 21, "层叠(&C)");
	AppendMenuA(hWin, MF_STRING, 22, "平铺(&T)");
	AppendMenuA(hWin, MF_SEPARATOR, 0, NULL);
	AppendMenuA(hWin, MF_STRING, 23, "重排组窗口(&R)");
	AppendMenuA(hMenu, MF_POPUP, (UINT_PTR)hFile, "文件(&F)");
	AppendMenuA(hMenu, MF_POPUP, (UINT_PTR)hWin, "窗口(&W)");
	AppendMenuA(hMenu, MF_POPUP, (UINT_PTR)hHelp, "帮助(&H)");

	SetMenu(hWnd, hMenu);
	PMSyncArrangeChecks(hWnd);
}

LRESULT CALLBACK ProgManWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	PMState* S = PMStateOf(hWnd, msg == WM_CREATE);
	g_pmCur = S ? S : &g_pmFallback;
	if (msg == WM_NCDESTROY) {
		if (S) { SetWindowLongPtr(hWnd, GWLP_USERDATA, 0); StateUnreg(hWnd); delete S; }
		g_pmCur = &g_pmFallback;
	}
	switch (msg) {
		case WM_CREATE: {
			g_pmWnd = hWnd;
			PMAutoArrange = IniGetInt("progman", "AutoArrange", 1) != 0;
			PMLoadGroups();
			PMGwEnsure(hWnd);
			PMBuildMenu(hWnd);
			if (!PMAutoArrange && g_pmActive >= 0 && g_pmActive < (int)g_pmGroups.size())
				PMNormalizeIconPositions(g_pmActive);
			break;
		}
		case WM_PAINT:
			PMDraw(hWnd);
			return 0;
		case WM_ERASEBKGND:
			return 1;
		case WM_PRINTCLIENT: {
			PMRender((HDC)wParam, hWnd);
			GdiFlush();
			return 0;
		}
		case WM_LBUTTONDOWN: {
			POINT pt = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
			PMGwEnsure(hWnd);
			int gi = PMHitGroup(hWnd, pt);
			if (gi >= 0) {
				g_pmActive = gi;
				PMGwToFront(gi);
				g_pmSel = -1;
				InvalidateRect(hWnd, NULL, TRUE);
				return 0;
			}
			bool inTitle = false;
			int wg = PMGwHitWindow(hWnd, pt, &inTitle);
			if (wg >= 0) {
				g_pmActive = wg;
				PMGwToFront(wg);
				if (inTitle) {
					g_pmSel = -1;
					g_pmGwDrag = true;
					g_pmGwIdx = wg;
					g_pmGwGrab = pt;
					g_pmGwStart = g_pmGw[wg];
					SetCapture(hWnd);
					InvalidateRect(hWnd, NULL, TRUE);
					return 0;
				}
				int it2 = PMHitItemIn(hWnd, wg, pt);
				if (it2 >= 0) {
					g_pmSel = it2;
					g_pmDragFrom = it2;
					g_pmDown = pt;
					g_pmDragging = false;
					{
						RECT cr = PMCellRectIn(wg, it2);
						g_pmIconGrab.x = pt.x - cr.left;
						g_pmIconGrab.y = pt.y - cr.top;
					}
					SetCapture(hWnd);
				} else {
					g_pmSel = -1;
				}
				InvalidateRect(hWnd, NULL, TRUE);
				return 0;
			}
			g_pmSel = -1;
			InvalidateRect(hWnd, NULL, TRUE);
			return 0;
		}
		case WM_MOUSEMOVE: {
			if (g_pmGwDrag) {
				POINT pt = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
				int gi = g_pmGwIdx;
				if (gi >= 0 && gi < (int)g_pmGw.size()) {
					RECT r = g_pmGw[gi];
					int w = r.right - r.left, h = r.bottom - r.top;
					RECT rc2; GetClientRect(hWnd, &rc2);
					int nx = g_pmGwStart.left + (pt.x - g_pmGwGrab.x);
					int ny = g_pmGwStart.top + (pt.y - g_pmGwGrab.y);
					if (nx < 0) nx = 0;
					if (ny < 0) ny = 0;
					if (nx + w > rc2.right) nx = rc2.right - w;
					if (ny + h > PMGroupBarTop(hWnd) - 2) ny = PMGroupBarTop(hWnd) - 2 - h;
					r.left = nx; r.top = ny; r.right = nx + w; r.bottom = ny + h;
					g_pmGw[gi] = r;
					InvalidateRect(hWnd, NULL, TRUE);
				}
				break;
			}
			if (GetCapture() != hWnd || g_pmDragFrom < 0) break;
			POINT pt = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
			if (!g_pmDragging) {
				if (abs(pt.x - g_pmDown.x) < 6 && abs(pt.y - g_pmDown.y) < 6) break;
				g_pmDragging = true;
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case WM_LBUTTONUP: {
			if (g_pmGwDrag) {
				g_pmGwDrag = false;
				g_pmGwIdx = -1;
				if (GetCapture() == hWnd) ReleaseCapture();
				PMGwSaveAll();
				InvalidateRect(hWnd, NULL, TRUE);
				return 0;
			}
			if (GetCapture() == hWnd) ReleaseCapture();
			// 跨组：拖到别的分组条上就移到那个组
			if (g_pmDragging && g_pmDragFrom >= 0 &&
				g_pmDragFrom < (int)g_pmGroups[g_pmActive].items.size()) {
				POINT pg = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
				int tg = PMHitGroup(hWnd, pg);
				if (tg >= 0 && tg != g_pmActive && tg < (int)g_pmGroups.size()) {
					PMItem mv = g_pmGroups[g_pmActive].items[g_pmDragFrom];
					// Ctrl+拖拽 = 复制；不按 Ctrl 才是 Win3.1 的默认“移动”
					if (GetKeyState(VK_CONTROL) >= 0)
						g_pmGroups[g_pmActive].items.erase(g_pmGroups[g_pmActive].items.begin() + g_pmDragFrom);
					g_pmGroups[tg].items.push_back(mv);
					g_pmActive = tg;
					g_pmSel = (int)g_pmGroups[tg].items.size() - 1;
					PMSaveGroups();
					g_pmDragging = false;
					g_pmDragFrom = -1;
					InvalidateRect(hWnd, NULL, TRUE);
					return 0;
				}
			}
			if (g_pmDragging && g_pmDragFrom >= 0) {
				POINT pt = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
				RECT crc; GetClientRect(hWnd, &crc);
				if (!PtInRect(&crc, pt)) {     // 拖出窗口 = 桌面上留一个图标
					int idx = g_pmDragFrom;
					g_pmDragFrom = -1;
					g_pmDragging = false;
					InvalidateRect(hWnd, NULL, TRUE);
					PMLaunchItem(idx);
					for (int k = 0; k < 40; k++) {
						Sleep(20);
						HWND found = PMFindAppWindow();
						if (found) { PostMessageA(found, WM_SYSCOMMAND, SC_MINIMIZE, 0); break; }
					}
					return 0;
				}
				if (!PMAutoArrange) {
					// 自由摆放：落点吸到最近格点；目标格已有别的项就和对面的换位
					int gi = g_pmActive;
					if (gi < 0 || gi >= (int)g_pmGroups.size()) break;
					std::vector<PMItem>& v = g_pmGroups[gi].items;
					if (g_pmDragFrom >= (int)v.size()) { g_pmDragging = false; g_pmDragFrom = -1; break; }
					RECT w = PMGwRectOf(gi);
					int ox = pt.x - w.left - g_pmIconGrab.x;
					int oy = pt.y - w.top - PM_GW_TITLE - g_pmIconGrab.y;
					PMSnapOffset(&ox, &oy);
					for (size_t k = 0; k < v.size(); k++) {
						if ((int)k == g_pmDragFrom) continue;
						if (v[k].px == ox && v[k].py == oy) {
							v[k].px = v[g_pmDragFrom].px;
							v[k].py = v[g_pmDragFrom].py;
							break;
						}
					}
					v[g_pmDragFrom].px = ox;
					v[g_pmDragFrom].py = oy;
					g_pmSel = g_pmDragFrom;
					PMSaveGroups();
					g_pmDragging = false;
					g_pmDragFrom = -1;
					InvalidateRect(hWnd, NULL, TRUE);
					return 0;
				}
				int to = PMHitItem(hWnd, pt);
				if (to < 0 || to != g_pmDragFrom) {
					if (to < 0) to = (int)g_pmGroups[g_pmActive].items.size() - 1;
				}
				if (to >= 0 && to != g_pmDragFrom) {
					std::vector<PMItem>& v = g_pmGroups[g_pmActive].items;
					PMItem mv = v[g_pmDragFrom];
					bool copyItem = (GetKeyState(VK_CONTROL) < 0);   // Ctrl 拖拽 = 复制
					if (!copyItem) v.erase(v.begin() + g_pmDragFrom);
					if (to > (int)v.size()) to = (int)v.size();
					v.insert(v.begin() + to, mv);
					g_pmSel = to;
					PMSaveGroups();
				}
			}
			g_pmDragging = false;
			g_pmDragFrom = -1;
			InvalidateRect(hWnd, NULL, TRUE);
			return 0;
		}
		case WM_LBUTTONDBLCLK: {
			POINT pt = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
			PMGwEnsure(hWnd);
			bool inTitle2 = false;
			int wg2 = PMGwHitWindow(hWnd, pt, &inTitle2);
			if (wg2 >= 0 && !inTitle2) {
				int it3 = PMHitItemIn(hWnd, wg2, pt);
				if (it3 >= 0) {
					g_pmActive = wg2;
					PMGwToFront(wg2);
					g_pmSel = it3;
					PMLaunchItem(it3);
					InvalidateRect(hWnd, NULL, TRUE);
				}
			}
			return 0;
		}
		case WM_COMMAND: {
			int id = LOWORD(wParam);
			if (id == 1) {          // 新建组
				if (!InputDlgAsk(hWnd, "新建组", "组名称（如 游戏2）")) break;
				PMGroup g;
				g.name = g_inputResult;
				if (g.name.empty()) g.name = "新组";
				g_pmGroups.push_back(g);
				g_pmActive = (int)g_pmGroups.size() - 1;
				g_pmSel = -1;
				PMSaveGroups();
				InvalidateRect(hWnd, NULL, TRUE);
			} else if (id == 2) {   // 删除组
				if (g_pmGroups.size() <= 1) {
					MessageBoxA(hWnd, "至少要保留一个分组。", "程序管理器", MB_OK | MB_ICONINFORMATION);
					break;
				}
				MessageBoxA(hWnd, "该分组及其中的程序项将被删除。", "删除组", MB_OK | MB_ICONWARNING);
				{
					// 组窗口位置也按组名存着，删组时把这条键一起清掉，免得 INI 越攒越多
					int gi = g_pmActive;
					if (gi >= 0 && gi < (int)g_pmGroups.size()) {
						char wkey[128];
						snprintf(wkey, sizeof(wkey), "Win_%s", g_pmGroups[gi].name.c_str());
						IniSetStr("progman", wkey, "");
						g_pmGw.erase(g_pmGw.begin() + gi);
						for (size_t k = 0; k < g_pmGz.size(); k++)
							if (g_pmGz[k] > gi) g_pmGz[k]--;
						for (int k = (int)g_pmGz.size() - 1; k >= 0; k--)
							if (g_pmGz[k] == gi) g_pmGz.erase(g_pmGz.begin() + k);
					}
				}
				g_pmGroups.erase(g_pmGroups.begin() + g_pmActive);
				if (g_pmActive >= (int)g_pmGroups.size()) g_pmActive = (int)g_pmGroups.size() - 1;
				g_pmSel = -1;
				PMSaveGroups();
				InvalidateRect(hWnd, NULL, TRUE);
			} else if (id == 32) {    // 文件 → 导入组文件（真 Win3.1 二进制 .GRP）
				char path[MAX_PATH * 2] = {0};
				OPENFILENAMEA ofn;
				memset(&ofn, 0, sizeof(ofn));
				ofn.lStructSize = sizeof(ofn);
				ofn.hwndOwner = hWnd;
				ofn.lpstrFilter = "程序组文件 (*.GRP)\0*.grp\0所有文件 (*.*)\0*.*\0";
				ofn.lpstrFile = path;
				ofn.nMaxFile = sizeof(path);
				ofn.lpstrTitle = "导入组文件（Windows 3.x .GRP）";
				ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
				if (!GetOpenFileNameA(&ofn)) break;
				PMGroup ng;
				if (!PMGrpRead(path, ng)) {
					MessageBoxA(hWnd, "打不开或不是 Win3.1 组文件：文件里没有 PMCC 标记，\n也不是早期版本生成的文本组文件。", "导入组文件", MB_OK | MB_ICONWARNING);
					break;
				}
				std::string nm = ng.name;
				for (int dup = 2;; dup++) {
					bool hit = false;
					for (size_t i = 0; i < g_pmGroups.size(); i++)
						if (g_pmGroups[i].name == nm) hit = true;
					if (!hit) break;
					char buf[320];
					sprintf(buf, "%s (%d)", ng.name.c_str(), dup);
					nm = buf;
				}
				ng.name = nm;
				g_pmGroups.push_back(ng);
				g_pmActive = (int)g_pmGroups.size() - 1;
				g_pmSel = -1;
				PMSaveGroups();
				InvalidateRect(hWnd, NULL, TRUE);
				char msg[600];
				sprintf(msg, "已导入分组「%s」，共 %d 个程序项。\n\n来源：%s", ng.name.c_str(), (int)ng.items.size(), path);
				MessageBoxA(hWnd, msg, "导入组文件", MB_OK | MB_ICONINFORMATION);
			} else if (id == 33) {    // 文件 → 导出当前组（写 PMCC 二进制）
				if (g_pmActive < 0 || g_pmActive >= (int)g_pmGroups.size()) break;
				PMGroup& cg = g_pmGroups[g_pmActive];
				char path[MAX_PATH * 2] = {0};
				strncpy(path, cg.name.c_str(), sizeof(path) - 8);
				strcat(path, ".GRP");
				OPENFILENAMEA ofn;
				memset(&ofn, 0, sizeof(ofn));
				ofn.lStructSize = sizeof(ofn);
				ofn.hwndOwner = hWnd;
				ofn.lpstrFilter = "程序组文件 (*.GRP)\0*.grp\0所有文件 (*.*)\0*.*\0";
				ofn.lpstrFile = path;
				ofn.nMaxFile = sizeof(path);
				ofn.lpstrTitle = "导出当前组为 .GRP";
				ofn.lpstrDefExt = "GRP";
				ofn.Flags = OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY;
				if (!GetSaveFileNameA(&ofn)) break;
				if (!PMGrpWriteBinary(cg, path)) {
					MessageBoxA(hWnd, "写入失败：目标路径不可写，或被占用。原文件未改动。", "导出组文件", MB_OK | MB_ICONERROR);
					break;
				}
				long long fsz = 0;
				HANDLE hf = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
				if (hf != INVALID_HANDLE_VALUE) {
					LARGE_INTEGER li;
					if (GetFileSizeEx(hf, &li)) fsz = li.QuadPart;
					CloseHandle(hf);
				}
				char msg[600];
				sprintf(msg, "已导出分组「%s」（%d 个程序项，%lld 字节）。\n\n%s\n\n格式：Win3.1 二进制 .GRP（PMCC），图标为 32x32 占位图标。",
						cg.name.c_str(), (int)cg.items.size(), fsz, path);
				MessageBoxA(hWnd, msg, "导出组文件", MB_OK | MB_ICONINFORMATION);
			} else if (id == 21 || id == 22 || id == 23) {
				PMGwEnsure(hWnd);
				if (id == 21) PMGwCascade(hWnd);
				else if (id == 22) PMGwTile(hWnd);
				else {
					for (size_t k = 0; k < g_pmGz.size(); k++) g_pmGz[k] = (int)k;
					if (g_pmActive >= 0 && g_pmActive < (int)g_pmGroups.size()) PMGwToFront(g_pmActive);
				}
				PMGwSaveAll();
				InvalidateRect(hWnd, NULL, TRUE);
			} else if (id == 3) {   // 重命名组
				if (!InputDlgAsk(hWnd, "重命名组", g_pmGroups[g_pmActive].name.c_str())) break;
				if (g_inputResult[0]) g_pmGroups[g_pmActive].name = g_inputResult;
				PMSaveGroups();
				InvalidateRect(hWnd, NULL, TRUE);
			} else if (id == 4) {   // 新建程序项
				if (!InputDlgAsk(hWnd, "新建程序项", "程序名称（如 画图）")) break;
				std::string nm = g_inputResult;
				if (nm.empty()) break;
				char def[256];
				sprintf(def, "%s", "程序名或 .exe 路径（如 画图 / C:\\Windows\\notepad.exe）");
				if (!InputDlgAsk(hWnd, "新建程序项", def)) break;
				std::string prog = g_inputResult;
				int type = PMTypeOfName(prog);
				PMItem it;
				it.name = nm;
				it.appType = type;
				if (type < 0) it.exe = prog;
				g_pmGroups[g_pmActive].items.push_back(it);
				if (PMAutoArrange) PMArrangeIcons();
				g_pmSel = (int)g_pmGroups[g_pmActive].items.size() - 1;
				PMSaveGroups();
				InvalidateRect(hWnd, NULL, TRUE);
			} else if (id == 5) {   // 删除程序项
				if (g_pmSel < 0 || g_pmSel >= (int)g_pmGroups[g_pmActive].items.size()) {
					MessageBoxA(hWnd, "请先选中一个程序项。", "程序管理器", MB_OK | MB_ICONINFORMATION);
					break;
				}
				g_pmGroups[g_pmActive].items.erase(g_pmGroups[g_pmActive].items.begin() + g_pmSel);
				g_pmSel = -1;
				PMSaveGroups();
				InvalidateRect(hWnd, NULL, TRUE);

			} else if (id == 8) {   // 程序项属性（#12 换成专用对话框）
				if (g_pmSel < 0 || g_pmSel >= (int)g_pmGroups[g_pmActive].items.size()) {
					MessageBoxA(hWnd, "请先选中一个程序项，再打开属性。", "程序管理器", MB_OK | MB_ICONINFORMATION);
					break;
				}
				W31ShowItemProperties(g_pmActive, g_pmSel);
				break;
			} else if (id == 88) {   // 旧的逐项询问流程（保留给脚本/降级）
				if (g_pmSel < 0 || g_pmSel >= (int)g_pmGroups[g_pmActive].items.size()) {
					MessageBoxA(hWnd, "请先选中一个程序项，再打开属性。", "程序管理器", MB_OK | MB_ICONINFORMATION);
					break;
				}
				PMItem& it = g_pmGroups[g_pmActive].items[g_pmSel];
				if (!InputDlgAsk(hWnd, "程序项属性：名称", it.name.c_str())) break;
				if (g_inputResult[0]) it.name = g_inputResult;
				char defCmd[400];
				if (!it.exe.empty()) sprintf(defCmd, "%s", it.exe.c_str());
				else sprintf(defCmd, "%s", "（内置程序，留空不改）");
				if (!InputDlgAsk(hWnd, "程序项属性：命令行（.exe 路径 / 留空保留内置）", defCmd)) break;
				if (g_inputResult[0] && _strnicmp(g_inputResult, "（内置", 6) != 0) {
					int t = PMTypeOfName(g_inputResult);
					it.appType = t;
					if (t < 0) it.exe = g_inputResult;
				}
				if (PMAutoArrange) PMArrangeIcons();
				PMSaveGroups();
				InvalidateRect(hWnd, NULL, TRUE);
			} else if (id == 9) {      // 编辑图标：Win3.1 程序项属性里的 32x32 图标编辑区
				if (g_pmGroups.empty() || g_pmGroups[g_pmActive].items.empty()) {
					MessageBoxA(hWnd, "这个分组里还没有程序项。", "程序管理器", MB_OK | MB_ICONINFORMATION);
					break;
				}
				if (g_pmSel < 0 || g_pmSel >= (int)g_pmGroups[g_pmActive].items.size()) g_pmSel = 0;
				IconEdOpen(hWnd, g_pmActive, g_pmGroups[g_pmActive].items[g_pmSel].name.c_str());
			} else if (id == 15) {
				g_pmMinFullScreen = !g_pmMinFullScreen;
				CheckMenuItem(GetMenu(hWnd), 15, MF_BYCOMMAND | (g_pmMinFullScreen ? MF_CHECKED : MF_UNCHECKED));
			} else if (id >= 11 && id <= 14) {
				if (id == 14) {
					if (PMAutoArrange && g_pmActive >= 0 && g_pmActive < (int)g_pmGroups.size()) {
						// 关掉自动排列前先把当前格点固化，图标不会跳位置
						RECT w = PMGwRectOf(g_pmActive);
						std::vector<PMItem>& v = g_pmGroups[g_pmActive].items;
						for (size_t k = 0; k < v.size(); k++) {
							RECT cr = PMCellRectIn(g_pmActive, k);
							v[k].px = cr.left - w.left;
							v[k].py = cr.top - w.top - PM_GW_TITLE;
						}
					}
					PMAutoArrange = !PMAutoArrange;
					if (PMAutoArrange) PMArrangeIcons();
					IniSetInt("progman", "AutoArrange", PMAutoArrange ? 1 : 0);
				}
				else { PMSortMode = id - 11; PMArrangeIcons(); g_pmSel = -1; }
				PMSyncArrangeChecks(hWnd);
				PMSaveGroups();
				InvalidateRect(hWnd, NULL, TRUE);
			} else if (id == 6) {
				OpenShutdownDialog();      // Win3.1 的「退出 Windows」是程序管理器文件菜单项
			} else if (id == 31) {         // 文件 → 运行（Win3.1 的肌肉记忆入口）
				RECT dr;
				GetWindowRect(hWnd, &dr);
				CreateWindowExA(0, "Win31RunDlg", "运行",
							   WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
							   dr.left + (dr.right - dr.left - 360) / 2,
							   dr.top + (dr.bottom - dr.top - 130) / 2,
							   360, 130, hWnd, NULL, g_hInst, NULL);
			} else if (id == 7) {
				MessageBoxA(hWnd, "程序管理器 - Windows 3.1 模拟器\n\n"
					"· 每组一个组窗口，可拖动标题栏移动，点窗口即置顶\n"
					"· 窗口菜单：层叠 / 平铺 重新排列组窗口\n"
					"· 双击图标启动程序\n"
					"· 底部为分组图标，单击切换分组，双击切换\n"
					"· 拖动图标可重新排序\n"
					"· 文件菜单可新建 / 删除 / 重命名分组和程序项\n"
					"· 分组配置与组窗口位置保存在 WIN.INI 的 [progman] 段",
					"关于程序管理器", MB_OK | MB_ICONINFORMATION);
			}
			break;
		}
		case WM_SIZE:
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		case WM_DESTROY:
			g_pmWnd = NULL;
			if (GetMenu(hWnd)) SetMenu(hWnd, NULL);
			break;
		default:
			return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// ======================== 富格式剪贴板 ========================
// 同时放 CF_TEXT / CF_UNICODETEXT / Rich Text Format / HTML Format / Win31Rich
// 这样写字板复制出去的带样式文本，粘到 Word/浏览器/本程序剪贴板查看器都还有样式
static UINT FmtRTFId(void) {
	static UINT f = 0;
	if (!f) f = RegisterClipboardFormatA("Rich Text Format");
	return f;
}
static UINT FmtHTMLId(void) {
	static UINT f = 0;
	if (!f) f = RegisterClipboardFormatA("HTML Format");
	return f;
}
static UINT FmtRichId(void) {
	static UINT f = 0;
	if (!f) f = RegisterClipboardFormatA("Win31Rich");
	return f;
}

static void ClipPutBytes(UINT fmt, const void* data, size_t bytes) {
	if (!fmt || !data) return;
	HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, bytes + 1);
	if (!h) return;
	void* p = GlobalLock(h);
	if (!p) { GlobalFree(h); return; }
	memcpy(p, data, bytes);
	((char*)p)[bytes] = 0;
	GlobalUnlock(h);
	if (!SetClipboardData(fmt, h)) GlobalFree(h);
}

// RTF 里中文必须写成 \uNNNN，否则粘到别的软件是乱码
static std::string RtfEscape(const std::string& in) {
	std::wstring w;
	int wlen = MultiByteToWideChar(936, 0, in.c_str(), (int)in.size(), NULL, 0);
	if (wlen > 0) {
		w.resize(wlen);
		MultiByteToWideChar(936, 0, in.c_str(), (int)in.size(), &w[0], wlen);
	}
	std::string out;
	for (size_t i = 0; i < w.size(); i++) {
		WCHAR c = w[i];
		if (c == L'\r') continue;
		if (c == L'\n') { out += "\\par\r\n"; continue; }
		if (c == L'\\' || c == L'{' || c == L'}') { out += '\\'; out += (char)c; continue; }
		if (c < 128) { out += (char)c; continue; }
		char b[32];
		sprintf(b, "\\u%d?", (int)c);
		out += b;
	}
	return out;
}

static std::string MakeRtf(const std::string& plain, bool bold, const char* face, int px) {
	std::string r = "{\\rtf1\\ansi\\ansicpg936\\deff0{\\fonttbl{\\f0\\fswiss ";
	r += (face && *face) ? face : "MS Sans Serif";
	r += ";}}\r\n\\viewkind4\\uc1\\pard";
	if (bold) r += "\\b";
	char sz[64];
	sprintf(sz, "\\f0\\fs%d ", px * 2);
	r += sz;
	r += RtfEscape(plain);
	r += "\\par}\r\n";
	return r;
}

// 完整的 CF_HTML 片段格式（带 StartHTML/EndHTML/StartFragment/EndFragment 头）
static std::string MakeHtml(const std::string& plain) {
	std::string frag = "<pre style=\"font-family:Consolas,monospace;font-size:12pt\">";
	for (size_t i = 0; i < plain.size(); i++) {
		char c = plain[i];
		if (c == '&') frag += "&amp;";
		else if (c == '<') frag += "&lt;";
		else if (c == '>') frag += "&gt;";
		else frag += c;
	}
	frag += "</pre>";
	std::string pre = "<html><body>";
	std::string post = "</body></html>";
	char hdr[256];
	int hl = sprintf(hdr, "Version:0.9\r\nStartHTML:%08d\r\nEndHTML:%08d\r\nStartFragment:%08d\r\nEndFragment:%08d\r\n", 0, 0, 0, 0);
	int startHtml = hl;
	int startFrag = startHtml + (int)pre.size();
	int endFrag = startFrag + (int)frag.size();
	int endHtml = endFrag + (int)post.size();
	sprintf(hdr, "Version:0.9\r\nStartHTML:%08d\r\nEndHTML:%08d\r\nStartFragment:%08d\r\nEndFragment:%08d\r\n",
			startHtml, endHtml, startFrag, endFrag);
	return std::string(hdr) + pre + frag + post;
}

// 自定义 Win31Rich：头部是样式描述，空行之后是正文，查看器按这个头还原样式信息
static std::string MakeRichPayload(const char* face, int px, bool bold, bool italic,
								   COLORREF color, const std::string& text) {
	char head[512];
	sprintf(head, "Win31Rich/1\r\nfont=%s\r\nsize=%d\r\nbold=%d\r\nitalic=%d\r\ncolor=%06lX\r\nchars=%d\r\n\r\n",
			(face && *face) ? face : "MS Sans Serif", px, bold ? 1 : 0, italic ? 1 : 0,
			(unsigned long)color, (int)text.size());
	std::string s = head;
	s += text;
	return s;
}

static void RichClipSet(HWND hWnd, const char* plainGbk, const char* rtf,
						const char* html, const char* rich) {
	if (!OpenClipboard(hWnd)) return;
	EmptyClipboard();
	std::string plain = plainGbk ? plainGbk : "";
	ClipPutBytes(CF_TEXT, plain.c_str(), plain.size());
	int wlen = MultiByteToWideChar(936, 0, plain.c_str(), (int)plain.size(), NULL, 0);
	if (wlen > 0) {
		std::wstring w;
		w.resize(wlen);
		MultiByteToWideChar(936, 0, plain.c_str(), (int)plain.size(), &w[0], wlen);
		ClipPutBytes(CF_UNICODETEXT, w.c_str(), (size_t)w.size() * sizeof(WCHAR));
	}
	if (rtf && *rtf) ClipPutBytes(FmtRTFId(), rtf, strlen(rtf));
	if (html && *html) ClipPutBytes(FmtHTMLId(), html, strlen(html));
	if (rich && *rich) ClipPutBytes(FmtRichId(), rich, strlen(rich));
	CloseClipboard();
}

// 记事本 / 任意纯文本窗口用：按纯文本生成全套格式
static void RichClipSetPlain(HWND hWnd, const char* text, bool bold, const char* face, int px) {
	std::string plain = text ? text : "";
	std::string rtf = MakeRtf(plain, bold, face, px);
	std::string html = MakeHtml(plain);
	std::string rich = MakeRichPayload(face, px, bold, false, RGB(0, 0, 0), plain);
	RichClipSet(hWnd, plain.c_str(), rtf.c_str(), html.c_str(), rich.c_str());
}

// ======================== 记事本程序（多文档：SysTabControl32 标签页） ========================
struct NpDoc {
	HWND hEdit;
	std::string name;
	bool mod;
};
static std::vector<NpDoc> g_npDocs;
static int g_npActive = 0;
static HWND g_npTab = NULL;
static int g_npModLock = 0;   // 程序化改文本时屏蔽 EN_CHANGE，避免“新建/清空”被记成已修改
static bool g_npWrap = false;   // 编辑 → 自动换行
static WNDPROC g_npEditOldProc = NULL;

// F5 插入时间/日期（Win3.1 记事本的行为："HH:MM YYYY/M/D"）
static void NpInsertTime(HWND hEdit) {
	if (!hEdit) return;
	SYSTEMTIME st;
	Win31Now(&st);
	char ts[64];
	sprintf(ts, "%02d:%02d %04d/%d/%d", st.wHour, st.wMinute, st.wYear, st.wMonth, st.wDay);
	SendMessageA(hEdit, EM_REPLACESEL, TRUE, (LPARAM)ts);
}

// 编辑框子类：焦点在 EDIT 里时也能接 F5
static LRESULT CALLBACK NpEditSubProc(HWND h, UINT m, WPARAM w, LPARAM l) {
	if (m == WM_KEYDOWN && w == VK_F5) { NpInsertTime(h); return 0; }
	return CallWindowProcA(g_npEditOldProc, h, m, w, l);
}


static HWND NpActiveEdit(void) {
	if (g_npActive < 0 || g_npActive >= (int)g_npDocs.size()) return NULL;
	return g_npDocs[g_npActive].hEdit;
}

static void NpSetTitle(HWND hWnd) {
	char t[400];
	std::string name = "无标题";
	if (g_npActive >= 0 && g_npActive < (int)g_npDocs.size() && !g_npDocs[g_npActive].name.empty())
		name = g_npDocs[g_npActive].name;
	sprintf(t, "记事本 - %s%s [%d/%d 个文档]", name.c_str(),
			(g_npActive >= 0 && g_npActive < (int)g_npDocs.size() && g_npDocs[g_npActive].mod) ? " *" : "",
			(int)g_npDocs.size() ? g_npActive + 1 : 0, (int)g_npDocs.size());
	SetWindowTextA(hWnd, t);
	// 自绘标题栏：SetWindowText 不会触发非客户区重画，这里主动刷一次，否则标题还显示上一篇文档名
	RedrawWindow(hWnd, NULL, NULL, RDW_INVALIDATE | RDW_FRAME | RDW_UPDATENOW);
}

static void NpRefreshTabs(HWND hWnd) {
	if (!g_npTab) return;
	// 选中的标签必须跟“当前文档”一致：以前是回填 TCM_GETCURSEL 的旧值，
	// 新建/切换文档后标签停在旧页，界面和内容对不上。
	int cur = g_npActive;
	SendMessageA(g_npTab, TCM_DELETEALLITEMS, 0, 0);
	for (size_t i = 0; i < g_npDocs.size(); i++) {
		std::string nm = g_npDocs[i].name.empty() ? "无标题" : g_npDocs[i].name;
		size_t slash = nm.find_last_of("\\/");
		if (slash != std::string::npos) nm = nm.substr(slash + 1);
		char label[300];
		sprintf(label, "%d. %s%s", (int)i + 1, nm.c_str(), g_npDocs[i].mod ? " *" : "");
		TCITEMA it = {};
		it.mask = TCIF_TEXT;
		it.pszText = label;
		SendMessageA(g_npTab, TCM_INSERTITEM, (WPARAM)i, (LPARAM)&it);
	}
	if (cur >= 0 && cur < (int)g_npDocs.size())
		SendMessageA(g_npTab, TCM_SETCURSEL, cur, 0);
	NpSetTitle(hWnd);
}

static void NpLayout(HWND hWnd) {
	RECT cr;
	GetClientRect(hWnd, &cr);
	int tabH = 28;
	if (g_npTab) MoveWindow(g_npTab, 0, 0, cr.right, tabH, TRUE);
	for (size_t i = 0; i < g_npDocs.size(); i++) {
		HWND e = g_npDocs[i].hEdit;
		MoveWindow(e, 0, tabH, cr.right, cr.bottom - tabH, TRUE);
		ShowWindow(e, (int)i == g_npActive ? SW_SHOW : SW_HIDE);
	}
}

static void NpActivate(HWND hWnd, int idx) {
	if (idx < 0 || idx >= (int)g_npDocs.size()) return;
	// 切走前把当前文档的名字/修改标记保存下来
	g_npActive = idx;
	SendMessageA(g_npTab, TCM_SETCURSEL, idx, 0);
	NpLayout(hWnd);
	SetFocus(g_npDocs[idx].hEdit);
	NpRefreshTabs(hWnd);
	NpSetTitle(hWnd);          // 新建/切换标签后标题栏跟着换，不留上一篇的名字
}

static HWND NpCreateEdit(HWND hWnd, const char* text, bool wrap) {
	// ES_AUTOHSCROLL / WS_HSCROLL 是创建期样式，SetWindowLong 改不动，只能重建控件
	DWORD style = WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_NOHIDESEL;
	if (wrap) style |= WS_VSCROLL;
	else style |= ES_AUTOHSCROLL | WS_HSCROLL;
	HWND e = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", text, style,
						 0, 28, 100, 100, hWnd, NULL, g_hInst, NULL);
	if (!e) return NULL;
	if (!g_npEditOldProc) g_npEditOldProc = (WNDPROC)GetWindowLongPtrA(e, GWLP_WNDPROC);
	SetWindowLongPtrA(e, GWLP_WNDPROC, (LONG_PTR)NpEditSubProc);
	HFONT hFont = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
							 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
							 CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
							 FIXED_PITCH | FF_MODERN, "Consolas");
	SendMessageA(e, WM_SETFONT, (WPARAM)hFont, TRUE);
	ShowWindow(e, SW_HIDE);
	return e;
}

static HWND NpMakeEdit(HWND hWnd, const char* text) {
	return NpCreateEdit(hWnd, text, g_npWrap);
}

static void NpNewDoc(HWND hWnd, const char* path, const char* text) {
	NpDoc d;
	d.hEdit = NpMakeEdit(hWnd, text ? text : "");
	d.name = path ? path : "";
	d.mod = false;
	g_npDocs.push_back(d);
	RECT cr;
	GetClientRect(hWnd, &cr);
	MoveWindow(d.hEdit, 0, 28, cr.right, cr.bottom - 28, TRUE);
	g_npActive = (int)g_npDocs.size() - 1;
	NpActivate(hWnd, g_npActive);
}

// 切换自动换行：逐个重建编辑框，保留文本/选区/显示状态
static void NpRelayoutWrap(HWND hWnd) {
	if (g_npDocs.empty()) return;
	g_npModLock++;
	RECT cr;
	GetClientRect(hWnd, &cr);
	for (size_t i = 0; i < g_npDocs.size(); i++) {
		HWND old = g_npDocs[i].hEdit;
		DWORD selS = 0, selE = 0;
		SendMessageA(old, EM_GETSEL, (WPARAM)&selS, (LPARAM)&selE);
		int len = GetWindowTextLengthA(old);
		std::string text;
		text.resize(len + 1);
		if (len > 0) GetWindowTextA(old, &text[0], len + 1);
		text.resize(len);
		HWND neu = NpCreateEdit(hWnd, text.c_str(), g_npWrap);
		if (!neu) continue;
		MoveWindow(neu, 0, 28, cr.right, cr.bottom - 28, TRUE);
		ShowWindow(neu, (int)i == g_npActive ? SW_SHOW : SW_HIDE);
		g_npDocs[i].hEdit = neu;
		SendMessageA(neu, EM_SETSEL, selS, selE);
		DestroyWindow(old);
	}
	g_npModLock--;
	SetFocus(NpActiveEdit());
}

static void NpCloseDoc(HWND hWnd) {
	if (g_npDocs.empty()) return;
	if (g_npDocs.size() == 1) {
		// 只剩一个就清空它，窗口不关
		g_npModLock++;   // 程序化清空，别记成用户修改
		SetWindowTextA(g_npDocs[0].hEdit, "");
		g_npModLock--;
		g_npDocs[0].name.clear();
		g_npDocs[0].mod = false;
		NpRefreshTabs(hWnd);
		return;
	}
	int idx = g_npActive;
	DestroyWindow(g_npDocs[idx].hEdit);
	g_npDocs.erase(g_npDocs.begin() + idx);
	if (g_npActive >= (int)g_npDocs.size()) g_npActive = (int)g_npDocs.size() - 1;
	NpActivate(hWnd, g_npActive);
}

LRESULT CALLBACK NotepadWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	char fileName[MAX_PATH] = "";
	bool isModified = false;
	HWND hEdit = NpActiveEdit();
	if (hEdit) {
		strcpy(fileName, g_npDocs[g_npActive].name.c_str());
		isModified = g_npDocs[g_npActive].mod;
	}
	
	switch (msg) {
		case WM_CREATE: {
		HMENU hMenu = CreateMenu();
		HMENU hFileMenu = CreatePopupMenu();
		HMENU hEditMenu = CreatePopupMenu();
		HMENU hHelpMenu = CreatePopupMenu();
		
		AppendMenu(hFileMenu, MF_STRING, 1001, "新建标签页(&N)");
		AppendMenu(hFileMenu, MF_STRING, 1002, "打开(&O)...");
		AppendMenu(hFileMenu, MF_STRING, 1010, "关闭当前标签页(&W)");
		AppendMenu(hFileMenu, MF_STRING, 1003, "保存(&S)");
		AppendMenu(hFileMenu, MF_STRING, 1004, "另存为(&A)...");
		AppendMenu(hFileMenu, MF_STRING, 1007, "打印(&P)...");
		AppendMenu(hFileMenu, MF_STRING, 1009, "打印预览(&V)...");
		AppendMenu(hFileMenu, MF_STRING, 1008, "打印机队列(&Q)...");
		AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hFileMenu, MF_STRING, 1005, "退出(&X)");
		
		AppendMenu(hEditMenu, MF_STRING, 2001, "撤销(&U)");
		AppendMenu(hEditMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hEditMenu, MF_STRING, 2002, "剪切(&T)");
		AppendMenu(hEditMenu, MF_STRING, 2003, "复制(&C)");
		AppendMenu(hEditMenu, MF_STRING, 2004, "粘贴(&P)");
		AppendMenu(hEditMenu, MF_STRING, 2005, "删除(&L)");
		AppendMenu(hEditMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hEditMenu, MF_STRING, 2006, "全选(&S)");
		AppendMenu(hEditMenu, MF_STRING, 2007, "查找(&F)...");
AppendMenu(hEditMenu, MF_SEPARATOR, 0, NULL);
AppendMenu(hEditMenu, MF_STRING, 2008, "自动换行(&W)");
AppendMenu(hEditMenu, MF_STRING, 2009, "时间/日期(&D)\tF5");
		
		AppendMenu(hHelpMenu, MF_STRING, 3001, "关于记事本(&A)");
		
		AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFileMenu, "文件(&F)");
		AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hEditMenu, "编辑(&E)");
		AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hHelpMenu, "帮助(&H)");
		
		SetMenu(hWnd, hMenu);
		
		// 标签页容器
		g_npTab = CreateWindowExA(0, "SysTabControl32", "",
								  WS_CHILD | WS_VISIBLE | TCS_FOCUSNEVER | TCS_HOTTRACK,
								  0, 0, 100, 28, hWnd, (HMENU)400, g_hInst, NULL);
		SendMessageA(g_npTab, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
		g_npDocs.clear();
		g_npActive = 0;
		// 第一个文档；若命令行 / 关联双击 / 拖放带了文件就直接读进来
		if (g_openDocPath[0]) {
			std::string content = ReadTextFileAuto(g_openDocPath);
			NpNewDoc(hWnd, g_openDocPath, content.c_str());
			g_openDocPath[0] = 0;
		} else {
			NpNewDoc(hWnd, "", "");
		}
		NpLayout(hWnd);
		NpRefreshTabs(hWnd);
		break;
	}
		
		case WM_NOTIFY: {
			LPNMHDR nh = (LPNMHDR)lParam;
			if (nh && nh->hwndFrom == g_npTab && nh->code == TCN_SELCHANGE) {
				int idx = (int)SendMessageA(g_npTab, TCM_GETCURSEL, 0, 0);
				NpActivate(hWnd, idx);
			}
			break;
		}
		case WM_SIZE: {
			NpLayout(hWnd);
			break;
		}
		
		case WM_COMMAND: {
			int cmd = LOWORD(wParam);
			// 编辑框没有 id：ID 为 0 的 EN_CHANGE 就是当前标签页的内容变化
			if (cmd == 0 && HIWORD(wParam) == EN_CHANGE) {
				if (g_npModLock == 0 && g_npActive >= 0 && g_npActive < (int)g_npDocs.size() &&
					!g_npDocs[g_npActive].mod) {
					g_npDocs[g_npActive].mod = true;
					NpSetTitle(hWnd);
				}
				break;
			}
			if (cmd == 2008) {           // 自动换行：切 ES_AUTOHSCROLL / WS_HSCROLL
				g_npWrap = !g_npWrap;
				NpRelayoutWrap(hWnd);
				CheckMenuItem(GetMenu(hWnd), 2008, MF_BYCOMMAND | (g_npWrap ? MF_CHECKED : MF_UNCHECKED));
				break;
			}
			if (cmd == 2009) {           // 时间/日期
				NpInsertTime(NpActiveEdit());
				break;
			}
			if (cmd == 1001) {           // 新建：开一个新标签
				NpNewDoc(hWnd, "", "");
				NpRefreshTabs(hWnd);
				break;
			}
			if (cmd == 1010) {           // 关闭当前标签
				NpCloseDoc(hWnd);
				break;
			}
			if (cmd == 1201) {           // 拖放 / 关联双击带进来的文件：开新标签
				if (g_openDocPath[0]) {
					std::string content = ReadTextFileAuto(g_openDocPath);
					NpNewDoc(hWnd, g_openDocPath, content.c_str());
					g_openDocPath[0] = 0;
					NpRefreshTabs(hWnd);
				}

				break;
			}
			switch(cmd) {
				case 1002: {
					OPENFILENAME ofn = {};
					char file[MAX_PATH] = "";
					ofn.lStructSize = sizeof(OPENFILENAME);
					ofn.hwndOwner = hWnd;
					ofn.lpstrFilter = "文本文件\0*.txt\0所有文件\0*.*\0";
					ofn.lpstrFile = file;
					ofn.nMaxFile = MAX_PATH;
					ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
					
					if (GetOpenFileName(&ofn)) {     // 打开：新开一个标签装这个文件
						std::string content = ReadTextFileAuto(file);
						NpNewDoc(hWnd, file, content.c_str());
						NpRefreshTabs(hWnd);
					}
					break;
				}
				case 1003: {
					if (strlen(fileName) == 0) {
						SendMessage(hWnd, WM_COMMAND, 1004, 0);
					} else {
						int len = GetWindowTextLength(hEdit) + 1;
						char* content = new char[len];
						GetWindowText(hEdit, content, len);
						std::string text(content, len - 1);
						if (WriteTextFileUtf8(fileName, text)) {
							isModified = false;
							// 顺手把文档记录里的修改标记也清掉，否则标题和标签上的 * 不消失
							if (g_npActive >= 0 && g_npActive < (int)g_npDocs.size()) g_npDocs[g_npActive].mod = false;
							NpSetTitle(hWnd);
						}
						delete[] content;
					}
					break;
				}
				case 1007: {          // 打印到虚拟打印机
					int len = GetWindowTextLength(hEdit) + 1;
					char* content = new char[len];
					GetWindowText(hEdit, content, len);
					PrintDocToPrn(hWnd, "记事本", content, fileName);
					delete[] content;
					break;
				}
				case 1008: {          // 查看打印队列
					char q[MAX_PATH * 2];
					sprintf(q, "D:\\win3.1\\PRINT\\QUEUE.TXT");
					ShellExecuteA(hWnd, "open", q, NULL, NULL, SW_SHOWNORMAL);
					break;
				}
				case 1009: {          // 打印预览（与打印共用同一份分页）
					int len = GetWindowTextLength(hEdit) + 1;
					char* content = new char[len];
					GetWindowText(hEdit, content, len);
					PrintPreviewOpen(hWnd, "记事本", content, fileName);
					delete[] content;
					break;
				}
				case 1004: {
					OPENFILENAME ofn = {};
					char file[MAX_PATH] = "";
					strcpy(file, fileName);
					ofn.lStructSize = sizeof(OPENFILENAME);
					ofn.hwndOwner = hWnd;
					ofn.lpstrFilter = "文本文件\0*.txt\0所有文件\0*.*\0";
					ofn.lpstrFile = file;
					ofn.nMaxFile = MAX_PATH;
					ofn.lpstrDefExt = "txt";
					ofn.Flags = OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY;
					
					if (GetSaveFileName(&ofn)) {
						int len = GetWindowTextLength(hEdit) + 1;
						char* content = new char[len];
						GetWindowText(hEdit, content, len);
						std::string text(content, len - 1);
						if (WriteTextFileUtf8(file, text)) {
							strcpy(fileName, file);
							isModified = false;
							if (g_npActive >= 0 && g_npActive < (int)g_npDocs.size()) {
								g_npDocs[g_npActive].name = fileName;
								g_npDocs[g_npActive].mod = false;
							}
							NpSetTitle(hWnd);
						}
						delete[] content;
					}
					break;
				}
			case 1005:
				DestroyWindow(hWnd);
				break;
				case 2001: SendMessage(hEdit, EM_UNDO, 0, 0); break;
				case 2002: SendMessage(hEdit, WM_CUT, 0, 0); break;
				case 2003: {          // 复制：纯文本 + RTF + HTML + Win31Rich 一起放
					int selStart = 0, selEnd = 0;
					SendMessageA(hEdit, EM_GETSEL, (WPARAM)&selStart, (LPARAM)&selEnd);
					int tlen = GetWindowTextLengthA(hEdit) + 1;
					std::string all;
					all.resize(tlen > 1 ? tlen : 1);
					if (tlen > 1) GetWindowTextA(hEdit, &all[0], tlen);
					all.resize(strlen(all.c_str()));
					std::string part = all;
					if (selEnd > selStart && selStart >= 0 && (size_t)selEnd <= all.size())
						part = all.substr(selStart, selEnd - selStart);
					RichClipSetPlain(hWnd, part.c_str(), false, "Consolas", 8);
					break;
				}
				case 2004: SendMessage(hEdit, WM_PASTE, 0, 0); break;
				case 2005: SendMessage(hEdit, WM_CLEAR, 0, 0); break;
				case 2006: SendMessage(hEdit, EM_SETSEL, 0, -1); break;
			case 2007: {
				// 打开增强查找/替换对话框（下一个、上一个、区分大小写、全字匹配、正则、全部替换）
				FindReplaceOpen(hWnd, hEdit);
				HWND dlg = FindWindowA("Win31FindDlg", NULL);
				if (dlg) {
					int s = 0, e = 0;
					SendMessageA(hEdit, EM_GETSEL, (WPARAM)&s, (LPARAM)&e);
					if (e > s && e - s < 200) {          // 先带着当前选中的词进去
						char sel[220] = "";
						SendMessageA(hEdit, EM_GETSELTEXT, 0, (LPARAM)sel);
						SetDlgItemTextA(dlg, 20, sel);
					}
				}
				break;
			}
			case 3001:
				MessageBox(hWnd, "Windows 3.1 记事本\n模拟程序（多文档标签页版）", "关于记事本", MB_OK);
				break;
			}
			// 把当前文档的名字 / 修改标记写回标签数据，刷新标签与标题
			// 注意：本消息处理过程中可能新建或打开了标签（g_npActive 已经换了），
			// 这时不能拿进入消息时的旧 fileName 覆盖新文档，否则标签名会被写坏。
			{
				HWND cur = NpActiveEdit();
				if (cur && g_npActive >= 0 && g_npActive < (int)g_npDocs.size()) {
					if (cur == hEdit) {                 // 还是同一条文档：写回
						g_npDocs[g_npActive].name = fileName;
						g_npDocs[g_npActive].mod = isModified;
					} else {                            // 已切到新文档：以新文档自己的记录为准
						strcpy(fileName, g_npDocs[g_npActive].name.c_str());
						isModified = g_npDocs[g_npActive].mod;
					}
					NpRefreshTabs(hWnd);
				}
			}
			break;
		}
		
		case WM_DESTROY: {
			for (size_t i = 0; i < g_npDocs.size(); i++)
				if (g_npDocs[i].hEdit) DestroyWindow(g_npDocs[i].hEdit);
			g_npDocs.clear();
			g_npActive = 0;
			g_npTab = NULL;
			for (auto it = g_appWindows.begin(); it != g_appWindows.end(); ++it) {
				if (*it == hWnd) { g_appWindows.erase(it); break; }
			}
			break;
		}
		
	default:
		return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// ======================== 计算器程序 ========================
// 计算器：每个窗口一份状态（原来全是 static，开第二个窗口会共用同一份数字）
struct CalcState {
	double currentValue = 0, memoryValue = 0, newValue = 0;
	char operation = 0;
	bool newNumber = true;
	HWND hDisplay = NULL;
	bool sci = false;          // 查看 → 科学型
	int base = 10;             // 10 / 16 / 8 / 2
	HFONT hFont = NULL;         // 显示框 24px 粗体，关窗口必须 DeleteObject
};
static std::map<HWND, CalcState*> g_calcStates;
static CalcState* CalcOf(HWND h, UINT msg) {
	if (msg == WM_CREATE) {
		CalcState* s = new CalcState(); StateReg(h, "计算器");
		g_calcStates[h] = s;
		return s;
	}
	std::map<HWND, CalcState*>::iterator it = g_calcStates.find(h);
	return it == g_calcStates.end() ? NULL : it->second;
}
static void CalcFree(HWND h) {
	std::map<HWND, CalcState*>::iterator it = g_calcStates.find(h);
	if (it != g_calcStates.end()) {
		if (it->second->hFont) DeleteObject(it->second->hFont);   // 原来每次 CreateFont 却从不删
		StateUnreg(it->first); delete it->second;
		g_calcStates.erase(it);
	}
}
static void CalcShowBase(HWND hDisplay, double v, int base) {
	char buf[64];
	if (base == 10) { sprintf(buf, "%g", v); }
	else if (base == 16) { sprintf(buf, "%llX", (long long)v); }
	else if (base == 8) { sprintf(buf, "%llo", (long long)v); }
	else {
		unsigned long long iv = (unsigned long long)(v < 0 ? -v : v);
		char bits[80]; int bp = 0;
		if (iv == 0) bits[bp++] = '0';
		while (iv && bp < 76) { bits[bp++] = (char)('0' + (iv & 1)); iv >>= 1; }
		int p = 0;
		if (v < 0) buf[p++] = '-';
		for (int q = bp - 1; q >= 0; q--) buf[p++] = bits[q];
		buf[p] = 0;
	}
	SetWindowTextA(hDisplay, buf);
}

static double CalcFact(double v) {
	int n = (int)v;
	if (n < 0 || n > 170) return 0;
	double r = 1;
	for (int i = 2; i <= n; i++) r *= i;
	return r;
}

LRESULT CALLBACK CalculatorWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	CalcState* S = CalcOf(hWnd, msg);
	if (!S) return DefWindowProcA(hWnd, msg, wParam, lParam);
	double& currentValue = S->currentValue;
	double& memoryValue = S->memoryValue;
	double& newValue = S->newValue;
	char& operation = S->operation;
	bool& newNumber = S->newNumber;
	HWND& hDisplay = S->hDisplay;
	static const char* buttonLabels[] = {
		"MC", "MR", "MS", "M+",
		"退格", "CE", "C", "/",
		"7", "8", "9", "*",
		"4", "5", "6", "-",
		"1", "2", "3", "+",
		"+/-", "0", ".", "sqrt", "="
	};
	static const int buttonIds[] = {
		100, 101, 102, 103, 104, 105, 106, 107,
		108, 109, 110, 111, 112, 113, 114, 115,
		116, 117, 118, 119, 120, 121, 122, 123, 124
	};
	
	switch (msg) {
		case WM_CREATE: {
		RECT rect;
		GetClientRect(hWnd, &rect);
		hDisplay = CreateWindowEx(WS_EX_CLIENTEDGE, "STATIC", "0",
								  WS_CHILD | WS_VISIBLE | SS_RIGHT | SS_SUNKEN,
								  10, 10, rect.right - 20, 40, hWnd, NULL, g_hInst, NULL);
		S->hFont = CreateFont(24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
								 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
								 CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
								 DEFAULT_PITCH | FF_DONTCARE, "Arial");
		SendMessage(hDisplay, WM_SETFONT, (WPARAM)S->hFont, TRUE);
		
		int btnWidth = 45, btnHeight = 35;
		int x = 10, y = 65;
		int col = 0;
		
		for (int i = 0; i < 25; i++) {
			CreateWindow("BUTTON", buttonLabels[i],
						 WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
						 x + col * (btnWidth + 5), y + (i/4) * (btnHeight + 5),
						 btnWidth, btnHeight,
						 hWnd, (HMENU)(INT_PTR)buttonIds[i], g_hInst, NULL);
			col++;
			if (col > 3) col = 0;
		}
		// “科学型”开关（命令 126）
		CreateWindowA("BUTTON", "科学型", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
					  10, 345, 190, 28, hWnd, (HMENU)126, g_hInst, NULL);
		SendMessageA(GetDlgItem(hWnd, 126), WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
		// 科学键：sin cos tan log / ln x^y n! π / e 十六 十 八 / 二 AND OR NOT
		{
			struct { const char* lab; int id; } sb[16] = {
				{ "sin", 130 }, { "cos", 131 }, { "tan", 132 }, { "log", 133 },
				{ "ln", 134 }, { "x^y", 135 }, { "n!", 136 }, { "π", 137 },
				{ "e", 138 }, { "十六进制", 143 }, { "十进制", 144 }, { "八进制", 145 },
				{ "二进制", 146 }, { "AND", 139 }, { "OR", 140 }, { "NOT", 142 }
			};
			for (int i = 0; i < 16; i++) {
				HWND b = CreateWindowA("BUTTON", sb[i].lab, WS_CHILD | BS_PUSHBUTTON,
									  10 + (i % 4) * 50, 380 + (i / 4) * 38, 45, 32,
									  hWnd, (HMENU)(INT_PTR)sb[i].id, g_hInst, NULL);
				SendMessageA(b, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			}
		}
		break;
	}
		
		case WM_CHAR: {
			// 键盘输入：0-9 . + - * / 回车(=) Esc(C) 退格，直接转成对应按钮的 WM_COMMAND
			int kid = 0;
			char ch = (char)wParam;
			switch (ch) {
				case '0': kid = 121; break;
				case '1': kid = 116; break;
				case '2': kid = 117; break;
				case '3': kid = 118; break;
				case '4': kid = 112; break;
				case '5': kid = 113; break;
				case '6': kid = 114; break;
				case '7': kid = 108; break;
				case '8': kid = 109; break;
				case '9': kid = 110; break;
				case '.': kid = 122; break;
				case '+': kid = 119; break;
				case '-': kid = 115; break;
				case '*': kid = 111; break;
				case '/': kid = 107; break;
				case '\r': case '=': kid = 124; break;
				case 0x1b: kid = 106; break;
				case '\b': kid = 104; break;
			}
			if (kid) { SendMessageA(hWnd, WM_COMMAND, kid, 0); return 0; }
			break;
		}

		case WM_COMMAND: {
			SetFocus(hWnd);   // 点完按钮把键盘焦点交回主窗口，后续按键才进 WM_CHAR
			int id = LOWORD(wParam);
			char display[64];
			GetWindowText(hDisplay, display, 64);
			
			if (id >= 108 && id <= 110) {
				if (newNumber) {
					SetWindowText(hDisplay, buttonLabels[id - 108 + 8]);
					newNumber = false;
				} else {
					char newText[64];
					sprintf(newText, "%s%s", display, buttonLabels[id - 108 + 8]);
					SetWindowText(hDisplay, newText);
				}
			}
			else if (id >= 112 && id <= 114) {
				if (newNumber) {
					SetWindowText(hDisplay, buttonLabels[id - 112 + 12]);
					newNumber = false;
				} else {
					char newText[64];
					sprintf(newText, "%s%s", display, buttonLabels[id - 112 + 12]);
					SetWindowText(hDisplay, newText);
				}
			}
			else if (id >= 116 && id <= 118) {
				if (newNumber) {
					SetWindowText(hDisplay, buttonLabels[id - 116 + 16]);
					newNumber = false;
				} else {
					char newText[64];
					sprintf(newText, "%s%s", display, buttonLabels[id - 116 + 16]);
					SetWindowText(hDisplay, newText);
				}
			}
			else if (id == 121) {
				if (newNumber) {
					SetWindowText(hDisplay, "0");
					newNumber = false;
				} else {
					char newText[64];
					sprintf(newText, "%s0", display);
					SetWindowText(hDisplay, newText);
				}
			}
			else if (id == 122) {
				char* ptr = display;
				while (*ptr) { if (*ptr == '.') break; ptr++; }
				if (*ptr == '\0') { strcat(display, "."); SetWindowText(hDisplay, display); }
			}
			else if (id == 105) { SetWindowText(hDisplay, "0"); newNumber = true; }
			else if (id == 106) {
				currentValue = 0; newValue = 0; operation = 0;
				SetWindowText(hDisplay, "0"); newNumber = true;
			}
			else if (id == 107 || id == 111 || id == 115 || id == 119) {
				currentValue = atof(display);
				operation = (id == 107) ? '/' : (id == 111) ? '*' : (id == 115) ? '-' : '+';
				newNumber = true;
			}
			else if (id == 124) {
				newValue = atof(display);
				double result = 0;
				switch(operation) {
					case '+': result = currentValue + newValue; break;
					case '-': result = currentValue - newValue; break;
					case '*': result = currentValue * newValue; break;
					case '/': result = (newValue != 0) ? currentValue / newValue : 0; break;
					case '^': result = pow(currentValue, newValue); break;
					case '&': result = (double)((long long)currentValue & (long long)newValue); break;
					case '|': result = (double)((long long)currentValue | (long long)newValue); break;
					case 'X': result = (double)((long long)currentValue ^ (long long)newValue); break;
					default: result = newValue;
				}
				char resultStr[64];
				if (S->base != 10) { CalcShowBase(hDisplay, result, S->base); }
				else { sprintf(resultStr, "%g", result); SetWindowText(hDisplay, resultStr); }
				currentValue = result;
				newNumber = true;
			}
			else if (id == 120) {
				if (display[0] == '-') {
					SetWindowText(hDisplay, display + 1);
				} else {
					char newText[64];
					sprintf(newText, "-%s", display);
					SetWindowText(hDisplay, newText);
				}
			}
			else if (id == 123) {
				double val = atof(display);
				if (val >= 0) {
					char resultStr[64];
					sprintf(resultStr, "%g", sqrt(val));
					SetWindowText(hDisplay, resultStr);
				} else {
					SetWindowText(hDisplay, "错误");
				}
				newNumber = true;
			}
			else if (id == 104) {
				char text[64];
				GetWindowText(hDisplay, text, 64);
				int len = strlen(text);
				if (len > 1) { text[len - 1] = '\0'; SetWindowText(hDisplay, text); }
				else { SetWindowText(hDisplay, "0"); newNumber = true; }
			}
			else if (id == 100) memoryValue = 0;
			else if (id == 101) {
				char memStr[64];
				sprintf(memStr, "%g", memoryValue);
				SetWindowText(hDisplay, memStr);
				newNumber = true;
			}
			else if (id == 102) memoryValue = atof(display);
			else if (id == 103) memoryValue += atof(display);
			else if (id == 126) {                    // 科学型 / 标准型切换
				S->sci = !S->sci;
				RECT wr, cr;
				GetWindowRect(hWnd, &wr);
				GetClientRect(hWnd, &cr);
				int dw = (wr.right - wr.left) - cr.right, dh = (wr.bottom - wr.top) - cr.bottom;
				SetWindowPos(hWnd, NULL, 0, 0, 220 + dw, (S->sci ? 545 : 380) + dh,
							 SWP_NOMOVE | SWP_NOZORDER);
				for (int k = 130; k <= 146; k++)
					ShowWindow(GetDlgItem(hWnd, k), S->sci ? SW_SHOW : SW_HIDE);
				SetWindowTextA(GetDlgItem(hWnd, 126), S->sci ? "标准型" : "科学型");
			}
			else if (id >= 130 && id <= 132) {       // sin / cos / tan（角度制）
				double v = atof(display) * 3.14159265358979 / 180.0;
				double r = (id == 130) ? sin(v) : (id == 131) ? cos(v) : tan(v);
				CalcShowBase(hDisplay, r, S->base);
				newNumber = true;
			}
			else if (id == 133 || id == 134) {       // log10 / ln
				double v = atof(display);
				double r = (v > 0) ? ((id == 133) ? log10(v) : log(v)) : 0;
				CalcShowBase(hDisplay, r, S->base);
				newNumber = true;
			}
			else if (id == 135) {                    // x^y
				currentValue = atof(display);
				operation = '^';
				newNumber = true;
			}
			else if (id == 136) {                    // n!
				CalcShowBase(hDisplay, CalcFact(atof(display)), S->base);
				newNumber = true;
			}
			else if (id == 137) { SetWindowTextA(hDisplay, "3.14159265358979"); newNumber = false; }
			else if (id == 138) { SetWindowTextA(hDisplay, "2.71828182845905"); newNumber = false; }
			else if (id == 139) { currentValue = (double)(long long)atof(display); operation = '&'; newNumber = true; }
			else if (id == 140) { currentValue = (double)(long long)atof(display); operation = '|'; newNumber = true; }
			else if (id == 141) { currentValue = (double)(long long)atof(display); operation = 'X'; newNumber = true; }
			else if (id == 142) {                    // NOT，按 32 位取反
				long long v = (long long)atof(display);
				CalcShowBase(hDisplay, (double)(~v & 0xFFFFFFFF), S->base);
				newNumber = true;
			}
			else if (id >= 143 && id <= 146) {       // 进制切换
				S->base = (id == 143) ? 16 : (id == 144) ? 10 : (id == 145) ? 8 : 2;
				CalcShowBase(hDisplay, atof(display), S->base);
				newNumber = true;
			}
			break;
		}
		
		case WM_NCDESTROY:
			CalcFree(hWnd);   // 关掉这个计算器就把它自己那份状态释放掉
			break;
		case WM_DESTROY: {
			for (auto it = g_appWindows.begin(); it != g_appWindows.end(); ++it) {
				if (*it == hWnd) { g_appWindows.erase(it); break; }
			}
			break;
		}
		
	default:
		return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// 随机种子只种一次：以前每开一局都 srand(time(NULL))，同一秒连开两局牌序 / 雷区完全一样
static void SeedGameRandomOnce() {
	static bool done = false;
	if (done) return;
	done = true;
	LARGE_INTEGER qc;
	QueryPerformanceCounter(&qc);
	srand((unsigned int)(time(NULL) ^ GetTickCount() ^ (unsigned int)qc.LowPart));
}

// ======================== 纸牌游戏 ========================
// ======================== 纸牌游戏（完整接龙） ========================
// 牌表示: 0..51; 点数 rank = c%13 (0=A .. 12=K); 花色 suit = c/13 (0=梅花,1=方块,2=红桃,3=黑桃)
static const int SCW = 60, SCH = 85;      // 牌尺寸
static const int SCX = 12, SCY = 18;      // 牌堆位置
static const int SDX = 68;                // 列间距

static int SolRank(int c) { return c % 13; }
static int SolSuit(int c) { return c / 13; }
static bool SolRed(int c) { int s = SolSuit(c); return s == 1 || s == 2; }

static const char* SolRankChar(int r) {
	static const char* chars = "A23456789TJQK";
	return chars + r;
}
static const char* SolSuitChar(int s) {
	static const char* suits = "\x03\x04\x05\x06";  // ♣ ♦ ♥ ♠
	return suits + s;
}

static int g_solBackPattern = 0;

static void DrawSolitaireCard(HDC hdc, int x, int y, int card, bool faceUp, bool selected) {
	RECT r = {x, y, x + SCW, y + SCH};

	if (!faceUp) {
		HBRUSH hb = CreateSolidBrush(RGB(0, 0, 160));
		FillRect(hdc, &r, hb);
		DeleteObject(hb);
		HPEN pen = CreatePen(PS_SOLID, 1, RGB(0, 0, 220));
		HPEN old = (HPEN)SelectObject(hdc, pen);
		if (g_solBackPattern == 0) {
			int k;
			for (k = 4; k < SCW + SCH - 4; k += 12) {
				MoveToEx(hdc, x + 4, y + SCH - k, NULL);
				LineTo(hdc, x + (SCW - 4 < k ? SCW - 4 : k), y + (k > SCH - 4 ? SCH - 4 : SCH - k));
			}
			MoveToEx(hdc, x + 4, y + SCH - 4, NULL);   LineTo(hdc, x + SCW - 4, y + 4);
			MoveToEx(hdc, x + 4, y + SCH - 16, NULL);  LineTo(hdc, x + SCW - 16, y + 4);
			MoveToEx(hdc, x + 16, y + SCH - 4, NULL);  LineTo(hdc, x + SCW - 4, y + 16);
		} else if (g_solBackPattern == 1) {
			for (int gx = x + 6; gx < x + SCW - 4; gx += 8) {
				MoveToEx(hdc, gx, y + 4, NULL); LineTo(hdc, gx, y + SCH - 4);
			}
			for (int gy = y + 6; gy < y + SCH - 4; gy += 8) {
				MoveToEx(hdc, x + 4, gy, NULL); LineTo(hdc, x + SCW - 4, gy);
			}
		} else if (g_solBackPattern == 2) {
			for (int gy = y + 9; gy < y + SCH - 6; gy += 9)
				for (int gx = x + 9; gx < x + SCW - 6; gx += 9) {
					MoveToEx(hdc, gx, gy, NULL); LineTo(hdc, gx + 3, gy);
				}
		} else {
			for (int k = 4; k < SCW; k += 10) {
				MoveToEx(hdc, x + k, y + 4, NULL); LineTo(hdc, x + 4, y + SCW - k < y + 4 ? y + 4 : y + k);
				MoveToEx(hdc, x + k, y + SCH - 4, NULL); LineTo(hdc, x + SCW - 4, y + SCH - k);
			}
		}
		SelectObject(hdc, old);
		DeleteObject(pen);
		FrameRect(hdc, &r, (HBRUSH)GetStockObject(WHITE_BRUSH));
	} else {
		HBRUSH hb = CreateSolidBrush(RGB(255, 255, 255));
		FillRect(hdc, &r, hb);
		DeleteObject(hb);
		FrameRect(hdc, &r, (HBRUSH)GetStockObject(BLACK_BRUSH));
		RECT inner = {x + 2, y + 2, x + SCW - 2, y + SCH - 2};
		FrameRect(hdc, &inner, (HBRUSH)GetStockObject(GRAY_BRUSH));
		
		SetBkMode(hdc, TRANSPARENT);
		int rk = SolRank(card), st = SolSuit(card);
		SetTextColor(hdc, SolRed(card) ? RGB(200, 0, 0) : RGB(0, 0, 0));
		
		HFONT hF = CreateFont(16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
							  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
							  CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
							  DEFAULT_PITCH | FF_DONTCARE, "Arial");
		HFONT hOld = (HFONT)SelectObject(hdc, hF);
		RECT cr = {x + 3, y + 3, x + 26, y + 30};
		DrawTextA(hdc, SolRankChar(rk), -1, &cr, DT_LEFT | DT_TOP);
		cr.top += 15;
		DrawTextA(hdc, SolSuitChar(st), -1, &cr, DT_LEFT | DT_TOP);
		
		HFONT hBig = CreateFont(30, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
								DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
								CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
								DEFAULT_PITCH | FF_DONTCARE, "Arial");
		SelectObject(hdc, hBig);
		RECT cr2 = {x, y, x + SCW, y + SCH};
		DrawTextA(hdc, SolSuitChar(st), -1, &cr2, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
		SelectObject(hdc, hOld);
		DeleteObject(hF);
		DeleteObject(hBig);
	}
	if (selected) {
		HBRUSH hb = CreateSolidBrush(RGB(255, 0, 0));
		FrameRect(hdc, &r, hb);
		DeleteObject(hb);
	}
}

// 纸牌：牌局状态从 static 搬进每个窗口自己的一份
struct SolState {
	int score = 0, moves = 0;
	int stock[52] = {0}, stockCount = 0;
	int waste[52] = {0}, wasteCount = 0;
	int foundation[4][13] = {{0}}, foundationCount[4] = {0};
	int tableau[7][19] = {{0}}, tableauCount[7] = {0};
	bool faceUp[7][19] = {{false}};
	bool selActive = false;
	int selSrc = 0, selCol = 0, selIdx = 0;
	bool won = false;          // 通关动画进行中

	int flyStep = 0;
	int back = 0;              // 0 斜纹 1 方格 2 圆点 3 交叉
	int scoring = 0;           // 0 标准 1 维加斯
	int drawCount = 3;         // 点一次发牌堆翻几张
};

static std::map<HWND, SolState*> g_solStates;
static std::map<HWND, std::vector<SolState> > g_solUndo;   // 撤销快照
static SolState* SolOf(HWND h, UINT msg) {
	if (msg == WM_CREATE) {
		SolState* s = new SolState(); StateReg(h, "纸牌");
		g_solStates[h] = s;
		return s;
	}
	std::map<HWND, SolState*>::iterator it = g_solStates.find(h);
	return it == g_solStates.end() ? NULL : it->second;
}
static void SolFree(HWND h) {
	std::map<HWND, SolState*>::iterator it = g_solStates.find(h);
	if (it != g_solStates.end()) { StateUnreg(it->first); delete it->second; g_solStates.erase(it); }
}
LRESULT CALLBACK SolitaireWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	SolState* S = SolOf(hWnd, msg);
	if (!S) return DefWindowProcA(hWnd, msg, wParam, lParam);
	int& score = S->score;
	int& moves = S->moves;
	int (&stock)[52] = S->stock;
	int& stockCount = S->stockCount;
	int (&waste)[52] = S->waste;
	int& wasteCount = S->wasteCount;
	int (&foundation)[4][13] = S->foundation;
	int (&foundationCount)[4] = S->foundationCount;
	int (&tableau)[7][19] = S->tableau;
	int (&tableauCount)[7] = S->tableauCount;
	bool (&faceUp)[7][19] = S->faceUp;
	bool& selActive = S->selActive;
	int& selSrc = S->selSrc;
	int& selCol = S->selCol;
	int& selIdx = S->selIdx;
	
	auto NewGame = [&]() {
		for (int c = 0; c < 7; c++) tableauCount[c] = 0;
		for (int i = 0; i < 4; i++) foundationCount[i] = 0;
		wasteCount = 0;
		selActive = false;
		
		int deck[52];
		for (int i = 0; i < 52; i++) deck[i] = i;
		for (int i = 51; i > 0; i--) {
			int j = rand() % (i + 1);
			int t = deck[i]; deck[i] = deck[j]; deck[j] = t;
		}
		int p = 0;
		for (int c = 0; c < 7; c++) {
			for (int k = 0; k <= c; k++) {
				tableau[c][tableauCount[c]] = deck[p++];
				faceUp[c][tableauCount[c]] = (k == c);
				tableauCount[c]++;
			}
		}
		stockCount = 0;
		for (; p < 52; p++) stock[stockCount++] = deck[p];

		score = (S->scoring == 1 ? -52 : 0); moves = 0;
		g_solUndo[hWnd].clear();
		GameStatAdd("solitaire", "Games", 1);
		InvalidateRect(hWnd, NULL, TRUE);
	};
	
	// 牌列上从 idx 到顶是否构成可移动的递减异色序列
	auto ValidRun = [&](int col, int idx) -> bool {
		if (!faceUp[col][idx]) return false;
		for (int k = idx; k < tableauCount[col] - 1; k++) {
			if (SolRank(tableau[col][k]) != SolRank(tableau[col][k + 1]) + 1) return false;
			if (SolRed(tableau[col][k]) == SolRed(tableau[col][k + 1])) return false;
		}
		return true;
	};
	
	auto CanOnTableau = [&](int card, int col) -> bool {
		if (tableauCount[col] == 0) return SolRank(card) == 12;
		int top = tableau[col][tableauCount[col] - 1];
		return SolRank(card) == SolRank(top) - 1 && SolRed(card) != SolRed(top);
	};
	
	auto CanOnFoundation = [&](int card, int f) -> bool {
		if (foundationCount[f] == 0) return SolRank(card) == 0;
		int top = foundation[f][foundationCount[f] - 1];
		return SolSuit(card) == SolSuit(top) && SolRank(card) == SolRank(top) + 1;
	};
	
	// 执行移动: 把源的一整段(从 idx 到列顶/单张)放到目标; target: 'T'列 'F'基础堆
	auto DoMove = [&](int fromSrc, int fromCol, int fromIdx, int count, char target, int toCol) -> bool {
		if (count < 1) return false;
		int card = (fromSrc == 0) ? waste[wasteCount - 1]
				  : (fromSrc == 1) ? foundation[fromCol][foundationCount[fromCol] - 1]
				  : tableau[fromCol][fromIdx];
		
		if (target == 'T') {
			if (!CanOnTableau(card, toCol)) return false;
		} else if (target == 'F') {
			if (!CanOnFoundation(card, toCol)) return false;
		} else return false;
		

		// 撤销快照（成功走完这一步才有效，失败回滚在下面丢栈时处理）
		{
			std::vector<SolState>& u = g_solUndo[hWnd];
			if (u.size() >= 30) u.erase(u.begin());
			u.push_back(*S);
		}
		// 从源移除
		if (fromSrc == 0) {
			wasteCount--;
		} else if (fromSrc == 1) {
			foundationCount[fromCol]--;
		} else {
			int removed = count;
			for (int k = fromIdx; k < tableauCount[fromCol]; k++)
				tableau[fromCol][k - fromIdx] = tableau[fromCol][k];
			tableauCount[fromCol] -= removed;
			// 翻出下一张
			if (tableauCount[fromCol] > 0 && !faceUp[fromCol][tableauCount[fromCol] - 1]) {
				faceUp[fromCol][tableauCount[fromCol] - 1] = true;
				score += 5;
			}
		}
		
		// 加入目标
		if (target == 'T') {
			if (fromSrc == 2) {
				for (int k = 0; k < count; k++)
					tableau[toCol][tableauCount[toCol] + k] = tableau[fromCol][k];
				tableauCount[toCol] += count;
			} else {
				tableau[toCol][tableauCount[toCol]] = card;
				tableauCount[toCol]++;
			}
		} else if (target == 'F') {
			foundation[toCol][foundationCount[toCol]] = card;
			foundationCount[toCol]++;
			score += (fromSrc == 2 ? 10 : 10);
		}
		
		moves++;
		selActive = false;
		InvalidateRect(hWnd, NULL, TRUE);
		
		// 胜利判定
		bool win = true;
		for (int i = 0; i < 4; i++) if (foundationCount[i] != 13) { win = false; break; }
		if (win) {
			GameStatAdd("solitaire", "Wins", 1);
			int oldHigh = GameStatGet("solitaire", "HighScore");
			bool newHigh = (score > oldHigh);
			if (newHigh) IniSetInt("solitaire", "HighScore", score);
			int games = GameStatGet("solitaire", "Games");
			int wins = GameStatGet("solitaire", "Wins");
			char wmsg[400];
			sprintf(wmsg, "恭喜！你赢了！\n本局得分：%d%s\n累计：%d 局 / %d 胜（胜率 %.1f%%）",
					score, newHigh ? "（新最高分！）" : "", games, wins,
					games > 0 ? 100.0 * wins / games : 0.0);
			MessageBox(hWnd, wmsg, "纸牌", MB_OK | MB_ICONINFORMATION);
			NewGame();
		}
		return true;
	};
	
	auto CardX = [&](int col) { return SCX + col * SDX; };
	
	// 命中检测
	auto HitTableau = [&](int x, int y, int* col, int* idx) -> bool {
		for (int c = 0; c < 7; c++) {
			int cx = CardX(c);
			if (x < cx || x > cx + SCW) continue;
			int topY = SCY + 100;
			if (tableauCount[c] == 0) {
				if (y >= topY && y <= topY + SCH) { *col = c; *idx = -1; return true; }
				continue;
			}
			// 计算每张牌位置
			for (int k = 0; k < tableauCount[c]; k++) {
				int ky = topY + k * (faceUp[c][k] ? 20 : 12);
				if (y >= ky && y <= ky + SCH) { *col = c; *idx = k; return true; }
			}
		}
		return false;
	};
	
	switch (msg) {
		case WM_CREATE: {
		SeedGameRandomOnce();
		HMENU hMenu = CreateMenu();
		HMENU hGameMenu = CreatePopupMenu();

		AppendMenu(hGameMenu, MF_STRING, 100, "发牌");
		AppendMenu(hGameMenu, MF_STRING, 102, "撤销上一步(&U)");
		AppendMenu(hGameMenu, MF_SEPARATOR, 0, NULL);
		HMENU hBackMenu = CreatePopupMenu();
		AppendMenu(hBackMenu, MF_STRING, 110, "斜纹");
		AppendMenu(hBackMenu, MF_STRING, 111, "方格");
		AppendMenu(hBackMenu, MF_STRING, 112, "圆点");
		AppendMenu(hBackMenu, MF_STRING, 113, "交叉");
		AppendMenu(hGameMenu, MF_POPUP, (UINT_PTR)hBackMenu, "牌背图案(&B)");
		HMENU hScoreMenu = CreatePopupMenu();
		AppendMenu(hScoreMenu, MF_STRING, 120, "标准");
		AppendMenu(hScoreMenu, MF_STRING, 121, "维加斯");
		AppendMenu(hGameMenu, MF_POPUP, (UINT_PTR)hScoreMenu, "记分方式(&S)");
		HMENU hDrawMenu = CreatePopupMenu();
		AppendMenu(hDrawMenu, MF_STRING, 131, "翻一张");
		AppendMenu(hDrawMenu, MF_STRING, 132, "翻三张");
		AppendMenu(hGameMenu, MF_POPUP, (UINT_PTR)hDrawMenu, "发牌选项(&D)");
		AppendMenu(hGameMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hGameMenu, MF_STRING, 101, "退出");
		AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hGameMenu, "游戏");
		SetMenu(hWnd, hMenu);
		CheckMenuItem(hMenu, 110, MF_BYCOMMAND | MF_CHECKED);
		CheckMenuItem(hMenu, 120, MF_BYCOMMAND | MF_CHECKED);
		CheckMenuItem(hMenu, 132, MF_BYCOMMAND | MF_CHECKED);
		SetMenu(hWnd, hMenu);
		NewGame();
		break;
	}
		
		case WM_PAINT: {
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(hWnd, &ps);
		RECT rect;
		GetClientRect(hWnd, &rect);

		g_solBackPattern = S->back;
		HBRUSH hb = CreateSolidBrush(RGB(0, 128, 0));
		FillRect(hdc, &rect, hb);
		if (!S->won) {
			bool allDone = true;
			for (int f = 0; f < 4; f++) if (foundationCount[f] != 13) allDone = false;
			if (allDone) { S->won = true; S->flyStep = 0; SetTimer(hWnd, 3, 30, NULL); }
		}
		if (S->won) {
			int step = S->flyStep;
			for (int i = 0; i < 52; i++) {
				int tt = step - i * 2;
				if (tt < 0) continue;
				double ph = (double)(tt % 40) / 40.0;
				int x = 24 + (i % 13) * 42 + (int)(sin(ph * 3.14159) * 46);
				int y = 60 + (i / 13) * 30 + (int)((1.0 - ph) * (rect.bottom - 190));
				DrawSolitaireCard(hdc, x, y, i, true, false);
			}
			SetBkMode(hdc, TRANSPARENT);
			SetTextColor(hdc, RGB(255, 255, 0));
			HFONT fb = GetCachedFont(28, FW_BOLD, false, "Arial");
			HGDIOBJ ofb = SelectObject(hdc, fb);
			DrawTextA(hdc, "恭喜通关！", -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
			SelectObject(hdc, ofb);
			EndPaint(hWnd, &ps);
			break;
		}
		DeleteObject(hb);
		
		// 牌堆（背面）
		for (int i = 0; i < stockCount && i < 4; i++)
			DrawSolitaireCard(hdc, SCX + i * 2, SCY + i * 2, 0, false, false);
		if (stockCount == 0) {
			RECT r = {SCX, SCY, SCX + SCW, SCY + SCH};
			FrameRect(hdc, &r, (HBRUSH)GetStockObject(WHITE_BRUSH));
		}
		
		// 弃牌
		if (wasteCount > 0)
			DrawSolitaireCard(hdc, SCX + SDX, SCY, waste[wasteCount - 1], true, selActive && selSrc == 0);
		
		// 基础堆
		for (int f = 0; f < 4; f++) {
			int fx = SCX + 3 * SDX + f * SDX;
			if (foundationCount[f] == 0) {
				RECT r = {fx, SCY, fx + SCW, SCY + SCH};
				FrameRect(hdc, &r, (HBRUSH)GetStockObject(WHITE_BRUSH));
			} else {
				DrawSolitaireCard(hdc, fx, SCY, foundation[f][foundationCount[f] - 1], true,
								  selActive && selSrc == 1 && selCol == f);
			}
		}
		
		// 牌列
		for (int c = 0; c < 7; c++) {
			int cx = CardX(c);
			if (tableauCount[c] == 0) {
				RECT r = {cx, SCY + 100, cx + SCW, SCY + 100 + SCH};
				FrameRect(hdc, &r, (HBRUSH)GetStockObject(WHITE_BRUSH));
			} else {
				int topY = SCY + 100;
				for (int k = 0; k < tableauCount[c]; k++) {
					bool sel = selActive && selSrc == 2 && selCol == c && selIdx == k;
					DrawSolitaireCard(hdc, cx, topY, tableau[c][k], faceUp[c][k], sel);
					topY += faceUp[c][k] ? 20 : 12;
				}
			}
		}
		
		char info[64];
		sprintf(info, "得分: %d    步数: %d    %s", score, moves, S->scoring == 1 ? "维加斯" : "标准");
		SetBkMode(hdc, TRANSPARENT);
		SetTextColor(hdc, RGB(255, 255, 255));
		DrawTextA(hdc, info, -1, &rect, DT_LEFT | DT_BOTTOM);
		
		EndPaint(hWnd, &ps);
		break;
	}
		
		case WM_TIMER: {
			if (wParam == 3) {
				S->flyStep += 3;
				if (S->flyStep > 170) KillTimer(hWnd, 3);
				InvalidateRect(hWnd, NULL, FALSE);
			}
			break;
		}
		case WM_LBUTTONDOWN: {
		int x = LOWORD(lParam), y = HIWORD(lParam);
		
		// 牌堆：翻 3 张
		if (x >= SCX && x <= SCX + SCW && y >= SCY && y <= SCY + SCH) {
			selActive = false;
			if (stockCount == 0) {
				// 回收弃牌
				for (int i = wasteCount - 1; i >= 0; i--)
					stock[stockCount++] = waste[i];
				wasteCount = 0;
			} else {
				int take = stockCount > S->drawCount ? S->drawCount : stockCount;
				for (int i = 0; i < take; i++)
					waste[wasteCount++] = stock[--stockCount];
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		
		// 弃牌顶
		if (wasteCount > 0 && x >= SCX + SDX && x <= SCX + SDX + SCW && y >= SCY && y <= SCY + SCH) {
			if (selActive && selSrc == 0) { selActive = false; }
			else { selActive = true; selSrc = 0; selCol = selIdx = 0; }
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		
		// 基础堆
		for (int f = 0; f < 4; f++) {
			int fx = SCX + 3 * SDX + f * SDX;
			if (x >= fx && x <= fx + SCW && y >= SCY && y <= SCY + SCH) {
				if (selActive) {
					// 尝试把选中牌放到该基础堆
					if (selSrc == 0) DoMove(0, 0, 0, 1, 'F', f);
					else if (selSrc == 1) {
						if (selCol == f) { selActive = false; InvalidateRect(hWnd, NULL, TRUE); }
						else if (CanOnFoundation(foundation[selCol][foundationCount[selCol] - 1], f))
							DoMove(1, selCol, 0, 1, 'F', f);
						else { selActive = false; InvalidateRect(hWnd, NULL, TRUE); }
					} else if (selSrc == 2) {
						if (!DoMove(2, selCol, selIdx, tableauCount[selCol] - selIdx, 'F', f))
							{ selActive = false; InvalidateRect(hWnd, NULL, TRUE); }
					}
				} else if (foundationCount[f] > 0) {
					selActive = true; selSrc = 1; selCol = f; selIdx = 0;
					InvalidateRect(hWnd, NULL, TRUE);
				}
				break;
			}
		}
		
		// 牌列
		int hc, hi;
		if (HitTableau(x, y, &hc, &hi)) {
			if (selActive) {
				// 尝试移动选中牌到该列
				if (selSrc == 0) { if (!DoMove(0, 0, 0, 1, 'T', hc)) { selActive = false; InvalidateRect(hWnd, NULL, TRUE); } }
				else if (selSrc == 1) { if (!DoMove(1, selCol, 0, 1, 'T', hc)) { selActive = false; InvalidateRect(hWnd, NULL, TRUE); } }
				else {
					if (selCol == hc) { selActive = false; InvalidateRect(hWnd, NULL, TRUE); }
					else if (!DoMove(2, selCol, selIdx, tableauCount[selCol] - selIdx, 'T', hc)) { selActive = false; InvalidateRect(hWnd, NULL, TRUE); }
				}
			} else if (hi >= 0 && ValidRun(hc, hi)) {
				selActive = true; selSrc = 2; selCol = hc; selIdx = hi;
				InvalidateRect(hWnd, NULL, TRUE);
			}
		}
		break;
	}
		
		case WM_COMMAND: {

			int c = LOWORD(wParam);
			if (c == 100) NewGame();
			else if (c == 102) {
				std::vector<SolState>& u = g_solUndo[hWnd];
				if (u.empty()) MessageBoxA(hWnd, "没有可撤销的步数。", "纸牌", MB_OK | MB_ICONINFORMATION);
				else {
					*S = u.back();
					u.pop_back();
					S->won = false;
					InvalidateRect(hWnd, NULL, TRUE);
				}
			} else if (c >= 110 && c <= 113) {
				S->back = c - 110;
				g_solBackPattern = S->back;
				for (int i = 0; i < 4; i++)
					CheckMenuItem(GetMenu(hWnd), 110 + i, MF_BYCOMMAND | (S->back == i ? MF_CHECKED : MF_UNCHECKED));
				InvalidateRect(hWnd, NULL, TRUE);
			} else if (c == 131 || c == 132) {
				S->drawCount = (c == 131) ? 1 : 3;
				CheckMenuItem(GetMenu(hWnd), 131, MF_BYCOMMAND | (S->drawCount == 1 ? MF_CHECKED : MF_UNCHECKED));
				CheckMenuItem(GetMenu(hWnd), 132, MF_BYCOMMAND | (S->drawCount == 3 ? MF_CHECKED : MF_UNCHECKED));
			} else if (c == 120 || c == 121) {
				S->scoring = c - 120;
				CheckMenuItem(GetMenu(hWnd), 120, MF_BYCOMMAND | (S->scoring == 0 ? MF_CHECKED : MF_UNCHECKED));
				CheckMenuItem(GetMenu(hWnd), 121, MF_BYCOMMAND | (S->scoring == 1 ? MF_CHECKED : MF_UNCHECKED));
				InvalidateRect(hWnd, NULL, TRUE);
			} else if (c == 101) DestroyWindow(hWnd);
			break;
		}
		
		case WM_SIZE: {
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		
		case WM_NCDESTROY:
			SolFree(hWnd);
			break;
		case WM_DESTROY: {
			for (auto it = g_appWindows.begin(); it != g_appWindows.end(); ++it) {
				if (*it == hWnd) { g_appWindows.erase(it); break; }
			}
			break;
		}
		
	default:
		return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// ======================== 14. 游戏统计（扫雷 / 纸牌 / 黑白棋） ========================
static int GameStatGet(const char* sec, const char* key) {
	return IniGetInt(sec, key, 0);
}
static void GameStatAdd(const char* sec, const char* key, int delta) {
	IniSetInt(sec, key, GameStatGet(sec, key) + delta);
}
// 越小越好的纪录；0 表示还没有成绩
static bool GameStatBest(const char* sec, const char* key, int val) {
	int old = GameStatGet(sec, key);
	if (old <= 0 || val < old) { IniSetInt(sec, key, val); return true; }
	return false;
}

// ======================== 扫雷游戏（初级 9×9/10 雷、中级 16×16/40 雷、高级 30×16/99 雷） ========================
static const int MS_LEVELS[3][4] = {
	{9, 9, 10, 28},
	{16, 16, 40, 22},
	{30, 16, 99, 18}
};
static const char* MS_LEVEL_CN[3] = {"初级", "中级", "高级"};

struct MsState {
	int level;
	int cols, rows, mineCount, cell;
	std::vector<int> mine;
	std::vector<unsigned char> rev, flag;
	bool firstClick, gameOver, won;
	int flags, remaining, elapsed;
	int boomX, boomY;
	bool cheat;          // 输入 xyzzy 后开启：鼠标指到雷上会有小点
	int hoverX, hoverY;  // 当前悬停的格子（-1 表示没有）
	char kbuf[8];        // xyzzy 连打缓冲
	int klen;
};

static MsState* MsOf(HWND hWnd) {
	return (MsState*)GetWindowLongPtrA(hWnd, GWLP_USERDATA);
}

static void MsResizeToLevel(HWND hWnd, MsState* S) {
	int cw = 40 + S->cols * S->cell;
	int ch = 60 + S->rows * S->cell + 44;
	RECT wr, cr;
	GetWindowRect(hWnd, &wr);
	GetClientRect(hWnd, &cr);
	int dw = (wr.right - wr.left) - cr.right;
	int dh = (wr.bottom - wr.top) - cr.bottom;
	SetWindowPos(hWnd, NULL, 0, 0, cw + dw, ch + dh, SWP_NOMOVE | SWP_NOZORDER);
}

static void MsReset(HWND hWnd, MsState* S) {
	int n = S->cols * S->rows;
	S->mine.assign(n, 0);
	S->rev.assign(n, 0);
	S->flag.assign(n, 0);
	S->firstClick = true;
	S->gameOver = false;
	S->won = false;
	S->flags = 0;
	S->remaining = n;
	S->elapsed = 0;
	S->boomX = S->boomY = -1;
	S->cheat = false;
	S->hoverX = S->hoverY = -1;
	S->klen = 0;
	SetTimer(hWnd, 1, 1000, NULL);
	InvalidateRect(hWnd, NULL, TRUE);
}

static void MsPlaceMines(MsState* S, int ex, int ey) {
	SeedGameRandomOnce();
	int placed = 0;
	while (placed < S->mineCount) {
		int rx = rand() % S->cols, ry = rand() % S->rows;
		if (S->mine[ry * S->cols + rx] == -1) continue;
		if (abs(rx - ex) <= 1 && abs(ry - ey) <= 1) continue;   // 首击安全区
		S->mine[ry * S->cols + rx] = -1;
		placed++;
	}
	for (int y = 0; y < S->rows; y++)
		for (int x = 0; x < S->cols; x++) {
			if (S->mine[y * S->cols + x] == -1) continue;
			int count = 0;
			for (int di = -1; di <= 1; di++)
				for (int dj = -1; dj <= 1; dj++) {
					int ni = x + di, nj = y + dj;
					if (ni >= 0 && ni < S->cols && nj >= 0 && nj < S->rows &&
						S->mine[nj * S->cols + ni] == -1)
						count++;
				}
			S->mine[y * S->cols + x] = count;
		}
}

static void MsFloodReveal(MsState* S, int x, int y) {
	std::vector<std::pair<int, int> > stack;
	stack.push_back(std::make_pair(x, y));
	while (!stack.empty()) {
		int cx = stack.back().first, cy = stack.back().second;
		stack.pop_back();
		if (cx < 0 || cx >= S->cols || cy < 0 || cy >= S->rows) continue;
		int i = cy * S->cols + cx;
		if (S->rev[i] || S->flag[i]) continue;
		S->rev[i] = 1;
		if (S->mine[i] == 0) {
			for (int di = -1; di <= 1; di++)
				for (int dj = -1; dj <= 1; dj++)
					if (di != 0 || dj != 0)
						stack.push_back(std::make_pair(cx + di, cy + dj));
		}
	}
}

static int MsCountRemaining(MsState* S) {
	int n = 0;
	for (int i = 0; i < S->cols * S->rows; i++)
		if (S->mine[i] != -1 && !S->rev[i]) n++;
	return n;
}

LRESULT CALLBACK MinesweeperWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	MsState* S = MsOf(hWnd);
	switch (msg) {
		case WM_CREATE: {
			S = new MsState(); StateReg(hWnd, "扫雷");
			int lv = IniGetInt("minesweeper", "Level", 0);
			if (lv < 0 || lv > 2) lv = 0;
			S->level = lv;
			S->cols = MS_LEVELS[lv][0];
			S->rows = MS_LEVELS[lv][1];
			S->mineCount = MS_LEVELS[lv][2];
			S->cell = MS_LEVELS[lv][3];
			SetWindowLongPtrA(hWnd, GWLP_USERDATA, (LONG_PTR)S);
			HMENU m = CreateMenu();
			HMENU g = CreatePopupMenu();
			AppendMenuA(g, MF_STRING, 100, "初级（9×9，10 雷）");
			AppendMenuA(g, MF_STRING, 101, "中级（16×16，40 雷）");
			AppendMenuA(g, MF_STRING, 102, "高级（30×16，99 雷）");
			AppendMenuA(g, MF_SEPARATOR, 0, NULL);
			AppendMenuA(g, MF_STRING, 103, "游戏统计 / 排行榜…");
			AppendMenuA(g, MF_SEPARATOR, 0, NULL);
			AppendMenuA(g, MF_STRING, 104, "退出");
			AppendMenu(m, MF_POPUP, (UINT_PTR)g, "游戏(&G)");
			SetMenu(hWnd, m);
			MsResizeToLevel(hWnd, S);
			MsReset(hWnd, S);
			break;
		}

		case WM_KEYDOWN: {
			if (!S) break;
			char c = 0;
			if (wParam >= 'A' && wParam <= 'Z') c = (char)(wParam - 'A' + 'a');
			if (c == 'x' || c == 'y' || c == 'z') {
				if (S->klen < 6) S->kbuf[S->klen++] = c;
				S->kbuf[S->klen] = 0;
				if (strcmp(S->kbuf, "xyzzy") == 0) {
					S->cheat = !S->cheat;
					S->klen = 0;
					MessageBeep(S->cheat ? MB_OK : MB_ICONHAND);
					InvalidateRect(hWnd, NULL, TRUE);
				}
			} else {
				S->klen = 0;
			}
			break;
		}
		case WM_MOUSEMOVE: {
			if (!S) break;
			int mx = GET_X_LPARAM(lParam), my = GET_Y_LPARAM(lParam);
			int hx = (mx - 20) / S->cell, hy = (my - 60) / S->cell;
			if (mx >= 20 && my >= 60 && hx >= 0 && hx < S->cols && hy >= 0 && hy < S->rows) {
				S->hoverX = hx; S->hoverY = hy;
			} else { S->hoverX = S->hoverY = -1; }
			if (S->cheat) InvalidateRect(hWnd, NULL, FALSE);
			break;
		}
		case WM_COMMAND: {
			int id = LOWORD(wParam);
			if (!S) break;
			if (id == 104) { DestroyWindow(hWnd); break; }
			if (id == 103) { GameStatsOpen(); break; }
			if (id == 100 || id == 101 || id == 102) {
				int lv = id - 100;
				if (lv == S->level) { MsReset(hWnd, S); break; }
				S->level = lv;
				S->cols = MS_LEVELS[lv][0];
				S->rows = MS_LEVELS[lv][1];
				S->mineCount = MS_LEVELS[lv][2];
				S->cell = MS_LEVELS[lv][3];
				IniSetInt("minesweeper", "Level", lv);
				MsResizeToLevel(hWnd, S);
				MsReset(hWnd, S);
			}
			break;
		}

		case WM_PAINT: {
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hWnd, &ps);
			if (!S) { EndPaint(hWnd, &ps); break; }
			RECT rect;
			GetClientRect(hWnd, &rect);
			int BX = 20, BY = 60;
			HBRUSH hb = CreateSolidBrush(RGB(192, 192, 192));
			FillRect(hdc, &rect, hb);
			DeleteObject(hb);

			SetBkMode(hdc, TRANSPARENT);
			HFONT hFont = CreateFont(16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
									 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
									 CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
									 DEFAULT_PITCH | FF_DONTCARE, "Arial");
			HFONT hOld = (HFONT)SelectObject(hdc, hFont);

			// 顶部面板：剩余地雷 | 笑脸 | 用时
			char buf[96];
			SetTextColor(hdc, RGB(0, 0, 0));
			sprintf(buf, "剩余: %d", S->mineCount - S->flags);
			RECT lr = {BX, 10, BX + 120, 36};
			DrawTextA(hdc, buf, -1, &lr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
			sprintf(buf, "用时: %d  %s", S->elapsed, MS_LEVEL_CN[S->level]);
			RECT rr = {rect.right - 190, 10, rect.right - BX, 36};
			DrawTextA(hdc, buf, -1, &rr, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

			// 笑脸按钮
			int faceCX = (rect.left + rect.right) / 2;
			RECT face = {faceCX - 16, 4, faceCX + 16, 36};
			Draw3DRect(hdc, &face, true);
			Ellipse(hdc, faceCX - 10, 8, faceCX + 10, 32);
			Ellipse(hdc, faceCX - 6, 13, faceCX - 2, 17);
			Ellipse(hdc, faceCX + 2, 13, faceCX + 6, 17);
			if (S->gameOver && !S->won) {
				MoveToEx(hdc, faceCX - 7, 12, NULL); LineTo(hdc, faceCX - 1, 18);
				MoveToEx(hdc, faceCX - 7, 18, NULL); LineTo(hdc, faceCX - 1, 12);
				MoveToEx(hdc, faceCX + 1, 12, NULL); LineTo(hdc, faceCX + 7, 18);
				MoveToEx(hdc, faceCX + 1, 18, NULL); LineTo(hdc, faceCX + 7, 12);
				MoveToEx(hdc, faceCX - 8, 27, NULL); LineTo(hdc, faceCX + 8, 27);
			} else if (S->won) {
				MoveToEx(hdc, faceCX - 6, 23, NULL); LineTo(hdc, faceCX, 28);
				LineTo(hdc, faceCX + 6, 23);
			} else {
				MoveToEx(hdc, faceCX - 6, 23, NULL); LineTo(hdc, faceCX, 27);
				LineTo(hdc, faceCX + 6, 23);
			}

			// 棋盘
			int CELL = S->cell;
			for (int y = 0; y < S->rows; y++) {
				for (int x = 0; x < S->cols; x++) {
					int i = y * S->cols + x;
					RECT cell = {BX + x * CELL, BY + y * CELL, BX + x * CELL + CELL, BY + y * CELL + CELL};
					if (S->rev[i]) {
						HBRUSH hg = CreateSolidBrush(x == S->boomX && y == S->boomY ? RGB(255, 0, 0) : RGB(192, 192, 192));
						FillRect(hdc, &cell, hg);
						DeleteObject(hg);
						Draw3DRect(hdc, &cell, false);
						if (S->mine[i] == -1) {
							int cx = cell.left + CELL / 2, cy = cell.top + CELL / 2;
							HBRUSH hblack = CreateSolidBrush(RGB(0, 0, 0));
							HBRUSH holdb = (HBRUSH)SelectObject(hdc, hblack);
							int r = CELL / 4 + 1;
							Ellipse(hdc, cx - r, cy - r, cx + r, cy + r);
							SelectObject(hdc, holdb);
							DeleteObject(hblack);
						} else if (S->mine[i] > 0) {
							static const COLORREF numColors[9] = {
								RGB(0,0,0), RGB(0,0,255), RGB(0,128,0), RGB(255,0,0), RGB(0,0,128),
								RGB(128,0,0), RGB(0,128,128), RGB(0,0,0), RGB(128,128,128)};
							SetTextColor(hdc, numColors[S->mine[i] & 7]);
							char num[2];
							sprintf(num, "%d", S->mine[i]);
							DrawTextA(hdc, num, -1, &cell, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
						}
					} else {
						HBRUSH hg = CreateSolidBrush(RGB(192, 192, 192));
						FillRect(hdc, &cell, hg);
						DeleteObject(hg);
						Draw3DRect(hdc, &cell, true);
						if (S->cheat && S->hoverX == x && S->hoverY == y && S->mine[i] == -1) {
							int cx = cell.left + CELL / 2, cy = cell.top + CELL / 2;
							HBRUSH hdot = CreateSolidBrush(RGB(0, 0, 0));
							HBRUSH holdd = (HBRUSH)SelectObject(hdc, hdot);
							Ellipse(hdc, cx - 3, cy - 3, cx + 3, cy + 3);
							SelectObject(hdc, holdd);
							DeleteObject(hdot);
						}
						if (S->flag[i] == 1) {
							int cx = cell.left + CELL / 2, cy = cell.top + CELL / 2;
							HPEN hpen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));
							HPEN holdp = (HPEN)SelectObject(hdc, hpen);
							MoveToEx(hdc, cx - 3, cy + CELL / 3, NULL);
							LineTo(hdc, cx - 3, cy - CELL / 3);
							SelectObject(hdc, holdp);
							DeleteObject(hpen);
							HBRUSH hred = CreateSolidBrush(RGB(255, 0, 0));
							HBRUSH hsave = (HBRUSH)SelectObject(hdc, hred);
							POINT tri[3] = {{cx - 3, cy - CELL / 3}, {cx + CELL / 3, cy - CELL / 6},
											{cx - 3, cy}};
							Polygon(hdc, tri, 3);
							SelectObject(hdc, hsave);
							DeleteObject(hred);
						} else if (S->flag[i] == 2) {
							// 问号标记
							SetTextColor(hdc, RGB(0, 0, 0));
							DrawTextA(hdc, "?", -1, &cell, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
						}
					}
				}
			}

			SelectObject(hdc, hOld);
			DeleteObject(hFont);

			if (S->gameOver) {
				SetTextColor(hdc, S->won ? RGB(0, 128, 0) : RGB(200, 0, 0));
				HFONT hMsg = CreateFont(18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
										DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
										CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
										DEFAULT_PITCH | FF_DONTCARE, "SimSun");
				SelectObject(hdc, hMsg);
				RECT mr = {BX, BY + S->rows * CELL + 6, rect.right - BX, rect.bottom};
				DrawTextA(hdc, S->won ? "你赢了！点击笑脸再来一局" : "踩到地雷！点击笑脸重来",
						  -1, &mr, DT_CENTER | DT_TOP);
				SelectObject(hdc, hOld);
				DeleteObject(hMsg);
			}
			EndPaint(hWnd, &ps);
			break;
		}

		case WM_TIMER: {
			if (S && !S->gameOver && !S->won) {
				S->elapsed++;
				InvalidateRect(hWnd, NULL, TRUE);
			}
			break;
		}

		case WM_LBUTTONDOWN: {
			if (!S) break;
			POINT pt;
			GetCursorPos(&pt);
			ScreenToClient(hWnd, &pt);
			RECT rect;
			GetClientRect(hWnd, &rect);
			int faceCX = (rect.left + rect.right) / 2;
			if (pt.x >= faceCX - 16 && pt.x <= faceCX + 16 && pt.y >= 4 && pt.y <= 36) {
				MsReset(hWnd, S);
				break;
			}
			if (S->gameOver || S->won) break;
			int BX = 20, BY = 60;
			int x = (pt.x - BX) / S->cell;
			int y = (pt.y - BY) / S->cell;
			if (x < 0 || x >= S->cols || y < 0 || y >= S->rows) break;
			int i = y * S->cols + x;
			if (S->flag[i] || S->rev[i]) break;
			if (S->firstClick) {
				MsPlaceMines(S, x, y);
				S->firstClick = false;
			}
			if (S->mine[i] == -1) {
				S->boomX = x; S->boomY = y;
				S->gameOver = true;
				for (int k = 0; k < S->cols * S->rows; k++)
					if (S->mine[k] == -1) S->rev[k] = 1;
				GameStatAdd("minesweeper", "Games", 1);
			} else {
				MsFloodReveal(S, x, y);
				S->remaining = MsCountRemaining(S);
				if (S->remaining == 0) {
					S->won = true;
					S->gameOver = true;
					for (int k = 0; k < S->cols * S->rows; k++)
						if (S->mine[k] == -1) S->flag[k] = 1;
					GameStatAdd("minesweeper", "Games", 1);
					GameStatAdd("minesweeper", "Wins", 1);
					char key[32];
					sprintf(key, "Best%d", S->level);
					bool rec = GameStatBest("minesweeper", key, S->elapsed);
					int best = GameStatGet("minesweeper", key);
					char msg[300];
					if (rec)
						sprintf(msg, "新纪录！%s用时 %d 秒，已写进排行榜。", MS_LEVEL_CN[S->level], S->elapsed);
					else
						sprintf(msg, "%s完成，用时 %d 秒（本项目最快 %d 秒）。",
								MS_LEVEL_CN[S->level], S->elapsed, best);
					MessageBoxA(hWnd, msg, "扫雷 - 排行榜", MB_OK | MB_ICONINFORMATION);
				}
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}

		case WM_RBUTTONDOWN: {
			if (!S || S->gameOver || S->won) break;
			POINT pt;
			GetCursorPos(&pt);
			ScreenToClient(hWnd, &pt);
			int BX = 20, BY = 60;
			int x = (pt.x - BX) / S->cell;
			int y = (pt.y - BY) / S->cell;
			if (x < 0 || x >= S->cols || y < 0 || y >= S->rows) break;
			int i = y * S->cols + x;
			if (!S->rev[i]) {
				// Win3.1 的右键是「未翻开 → 旗 → 问号 → 未翻开」三态循环，问号不算进雷数
				if (S->flag[i] == 0) { S->flag[i] = 1; S->flags++; }
				else if (S->flag[i] == 1) { S->flag[i] = 2; S->flags--; }
				else { S->flag[i] = 0; }
				InvalidateRect(hWnd, NULL, TRUE);
			}
			break;
		}

		case WM_NCDESTROY: {
			KillTimer(hWnd, 1);
			if (S) { SetWindowLongPtrA(hWnd, GWLP_USERDATA, 0); StateUnreg(hWnd); delete S; }
			for (auto it = g_appWindows.begin(); it != g_appWindows.end(); ++it) {
				if (*it == hWnd) { g_appWindows.erase(it); break; }
			}
			return DefWindowProcA(hWnd, msg, wParam, lParam);
		}

		default:
			return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// ======================== 关于Windows对话框 ========================
static int g_aboutScrollY = 0;
static bool g_aboutScrolling = false;
static const char* ABOUT_CREDITS[] = {
	"",
	"Microsoft Windows 3.1",
	"图形环境 · 中文版界面",
	"",
	"—— 制作人员 ——",
	"",
	"程序设计",
	"Win32 API / GDI 单文件实现",
	"",
	"界面设计",
	"3D 边框 · 波浪旗 · 程序管理器图标",
	"",
	"内置应用",
	"记事本 写字板 画图 计算器 纸牌 扫雷",
	"文件管理器 控制面板 打印管理器 媒体播放器",
	"",
	"特别感谢",
	"1992 年的那套 256 色配色方案",
	"",
	"（点一下窗口就停下来）"
};
static const int ABOUT_CREDIT_COUNT = (int)(sizeof(ABOUT_CREDITS) / sizeof(ABOUT_CREDITS[0]));

LRESULT CALLBACK WinVerWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_PAINT: {
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(hWnd, &ps);
		RECT rect;
		GetClientRect(hWnd, &rect);
		
		HBRUSH hBrush = CreateSolidBrush(RGB(0, 0, 128));
		FillRect(hdc, &rect, hBrush);
		DeleteObject(hBrush);
		
		SetBkMode(hdc, TRANSPARENT);
		SetTextColor(hdc, RGB(255, 255, 255));
		
		HFONT hTitleFont = CreateFont(48, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
									  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
									  CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
									  DEFAULT_PITCH | FF_DONTCARE, "Times New Roman");
		HFONT hOldFont = (HFONT)SelectObject(hdc, hTitleFont);
		
		RECT titleRect = rect;
		titleRect.top = 12;
		SetTextColor(hdc, RGB(255, 200, 0));
		DrawText(hdc, "Microsoft", -1, &titleRect, DT_CENTER | DT_TOP);
		
		SetTextColor(hdc, RGB(255, 255, 255));
		HFONT hWinFont = CreateFont(52, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
									DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
									CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
									DEFAULT_PITCH | FF_DONTCARE, "Times New Roman");
		SelectObject(hdc, hWinFont);
		titleRect.top += 85;
		DrawText(hdc, "Windows", -1, &titleRect, DT_CENTER | DT_TOP);
		
		SelectObject(hdc, hOldFont);
		DeleteObject(hTitleFont);
		DeleteObject(hWinFont);
		
		HFONT hVerFont = CreateFont(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
									DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
									CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
									DEFAULT_PITCH | FF_DONTCARE, "Arial");
		hOldFont = (HFONT)SelectObject(hdc, hVerFont);
		
		RECT verRect = rect;
		verRect.top = 172;
		SetTextColor(hdc, RGB(255, 255, 255));
		DrawText(hdc, "版本 3.1", -1, &verRect, DT_CENTER | DT_TOP);
		verRect.top += 26;
		DrawText(hdc, "(c) 1992 Microsoft Corporation", -1, &verRect, DT_CENTER | DT_TOP);
		
		SelectObject(hdc, hOldFont);
		DeleteObject(hVerFont);
		
		RECT btnRect = {rect.right/2 - 40, rect.bottom - 50, rect.right/2 + 40, rect.bottom - 15};
		Draw3DRect(hdc, &btnRect, true);
		SetTextColor(hdc, RGB(0, 0, 0));
		DrawText(hdc, "确定", -1, &btnRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
		

		// 彩蛋：点左上角 Logo 开始滚制作人员名单（Win3.1 的 About 就有这出）
		if (g_aboutScrolling) {
			HFONT cf = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
								  OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
								  DEFAULT_PITCH | FF_DONTCARE, "SimSun");
			HGDIOBJ oldc = SelectObject(hdc, cf);
			SetTextColor(hdc, RGB(255, 255, 255));
			for (int i = 0; i < ABOUT_CREDIT_COUNT; i++) {
				int yy = g_aboutScrollY + i * 20;
				if (yy < -20 || yy > rect.bottom) continue;
				RECT lr = { 10, yy, rect.right - 10, yy + 20 };
				DrawTextA(hdc, ABOUT_CREDITS[i], -1, &lr, DT_CENTER | DT_TOP | DT_SINGLELINE);
			}
			SelectObject(hdc, oldc);
			DeleteObject(cf);
		}
				EndPaint(hWnd, &ps);
		break;
	}
		
		case WM_LBUTTONDOWN: {
			POINT pt;
			GetCursorPos(&pt);
			ScreenToClient(hWnd, &pt);
			
			RECT rect;
			GetClientRect(hWnd, &rect);
			RECT btnRect = {rect.right/2 - 40, rect.bottom - 50, rect.right/2 + 40, rect.bottom - 15};
			
			if (pt.x >= btnRect.left && pt.x <= btnRect.right &&
				pt.y >= btnRect.top && pt.y <= btnRect.bottom) {
				DestroyWindow(hWnd);
			}
			if (!g_aboutScrolling && pt.x < 170 && pt.y < 170) {
				g_aboutScrolling = true;
				g_aboutScrollY = rect.bottom;
				SetTimer(hWnd, 9, 40, NULL);
			} else if (g_aboutScrolling) {
				g_aboutScrolling = false;
				KillTimer(hWnd, 9);
				InvalidateRect(hWnd, NULL, TRUE);
			}
			break;
		}
		
		case WM_TIMER: {
			if (wParam == 9) {
				g_aboutScrollY -= 5;
				if (g_aboutScrollY < -ABOUT_CREDIT_COUNT * 20 - 30) {
					g_aboutScrolling = false;
					KillTimer(hWnd, 9);
				}
				InvalidateRect(hWnd, NULL, FALSE);
			}
			break;
		}
		
		case WM_DESTROY: {
			for (auto it = g_appWindows.begin(); it != g_appWindows.end(); ++it) {
				if (*it == hWnd) { g_appWindows.erase(it); break; }
			}
			break;
		}
		
	default:
		return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// ======================== 任务管理器 ========================
static void TaskManRefresh(HWND hList, HWND hStatus) {
	SendMessage(hList, LB_RESETCONTENT, 0, 0);
	int count = 0;
	for (size_t i = 0; i < g_appWindows.size(); i++) {
		HWND hw = g_appWindows[i];
		if (!IsWindow(hw)) continue;
		char title[256] = "";
		GetWindowTextA(hw, title, 256);
		if (strlen(title) == 0) continue;
		int idx = (int)SendMessageA(hList, LB_ADDSTRING, 0, (LPARAM)title);
		SendMessage(hList, LB_SETITEMDATA, idx, (LPARAM)hw);
		count++;
	}
	char st[64];
	sprintf(st, "总计: %d 个运行任务", count);
	SetWindowTextA(hStatus, st);
}

// 任务列表：控件句柄不再共用
struct TmState { HWND hList = NULL; HWND hStatus = NULL; };
static std::map<HWND, TmState*> g_tmStates;
static TmState* TmOf(HWND h, UINT msg) {
	if (msg == WM_CREATE) {
		TmState* s = new TmState(); StateReg(h, "任务管理器");
		g_tmStates[h] = s;
		return s;
	}
	std::map<HWND, TmState*>::iterator it = g_tmStates.find(h);
	return it == g_tmStates.end() ? NULL : it->second;
}
static void TmFree(HWND h) {
	std::map<HWND, TmState*>::iterator it = g_tmStates.find(h);
	if (it != g_tmStates.end()) { StateUnreg(it->first); delete it->second; g_tmStates.erase(it); }
}
LRESULT CALLBACK TaskManWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	TmState* S = TmOf(hWnd, msg);
	if (!S) return DefWindowProcA(hWnd, msg, wParam, lParam);
	HWND& hList = S->hList;
	HWND& hStatus = S->hStatus;
	
	switch (msg) {
		case WM_CREATE: {
		RECT rect;
		GetClientRect(hWnd, &rect);
		
		hList = CreateWindowEx(WS_EX_CLIENTEDGE, "LISTBOX", "",
							   WS_CHILD | WS_VISIBLE | LBS_STANDARD | WS_VSCROLL,
							   10, 10, rect.right - 20, rect.bottom - 100, hWnd, (HMENU)10, g_hInst, NULL);
		
		hStatus = CreateWindow("STATIC", "",
							   WS_CHILD | WS_VISIBLE | SS_SUNKEN,
							   10, rect.bottom - 45, rect.right - 20, 30, hWnd, NULL, g_hInst, NULL);
		
		CreateWindow("BUTTON", "切换到",
					 WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
					 10, rect.bottom - 85, 70, 30, hWnd, (HMENU)1, g_hInst, NULL);
		CreateWindow("BUTTON", "结束任务",
					 WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
					 90, rect.bottom - 85, 70, 30, hWnd, (HMENU)2, g_hInst, NULL);
		CreateWindow("BUTTON", "刷新",
					 WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
					 170, rect.bottom - 85, 70, 30, hWnd, (HMENU)3, g_hInst, NULL);
		// #19 协作式多任务：挂起 = 禁止该窗口接收输入（等价于程序不再取消息），恢复 = EnableWindow 打开
		CreateWindow("BUTTON", "挂起",
					 WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
					 250, rect.bottom - 85, 66, 30, hWnd, (HMENU)5, g_hInst, NULL);
		CreateWindow("BUTTON", "恢复",
					 WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
					 322, rect.bottom - 85, 66, 30, hWnd, (HMENU)6, g_hInst, NULL);
		CreateWindow("BUTTON", "关闭",
					 WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
					 rect.right - 90, rect.bottom - 85, 70, 30, hWnd, (HMENU)4, g_hInst, NULL);
		
		TaskManRefresh(hList, hStatus);  // 打开即显示真实窗口
		break;
	}
		
		case WM_ACTIVATE:
			if (LOWORD(wParam) != WA_INACTIVE && hList) TaskManRefresh(hList, hStatus);
			break;
		
		case WM_SIZE: {
			RECT rect;
			GetClientRect(hWnd, &rect);
			if (hList) SetWindowPos(hList, NULL, 10, 10, rect.right - 20, rect.bottom - 100, SWP_NOZORDER);
			if (hStatus) SetWindowPos(hStatus, NULL, 10, rect.bottom - 45, rect.right - 20, 30, SWP_NOZORDER);
			break;
		}
		
		case WM_COMMAND: {
			int cmd = LOWORD(wParam);
			if (cmd == 10 && HIWORD(wParam) == LBN_DBLCLK) cmd = 1;  // 双击 = 切换
			if (cmd == 4) {
				DestroyWindow(hWnd);
			} else if (cmd == 1) {
				int sel = (int)SendMessage(hList, LB_GETCURSEL, 0, 0);
				if (sel != LB_ERR) {
					HWND target = (HWND)SendMessage(hList, LB_GETITEMDATA, sel, 0);
					if (IsWindow(target)) {
						ShowWindow(target, SW_RESTORE);
						SetForegroundWindow(target);
					}
				}
			} else if (cmd == 5 || cmd == 6) {
				// #19 协作式多任务：挂起/恢复（EnableWindow 让窗口不再接收输入）
				int sel = (int)SendMessage(hList, LB_GETCURSEL, 0, 0);
				if (sel != LB_ERR) {
					HWND target = (HWND)SendMessage(hList, LB_GETITEMDATA, sel, 0);
					if (IsWindow(target)) {
						if (target == hWnd) {
							MessageBox(hWnd, "不能挂起任务管理器自身。", "任务管理器", MB_OK);
						} else {
							EnableWindow(target, cmd == 6);
							SetWindowTextA(hStatus, cmd == 6 ? "已恢复：该任务重新开始接收输入。"
															 : "已挂起：该任务不再接收输入，相当于 Win3.1 里程序不取消息。");
						}
					}
				}
			} else if (cmd == 2) {
				int sel = (int)SendMessage(hList, LB_GETCURSEL, 0, 0);
				if (sel != LB_ERR) {
					HWND target = (HWND)SendMessage(hList, LB_GETITEMDATA, sel, 0);
					char title[256] = "";
					SendMessageA(hList, LB_GETTEXT, sel, (LPARAM)title);
					if (target == hWnd) {
						MessageBox(hWnd, "不能结束任务管理器自身。", "任务管理器", MB_OK);
					} else if (IsWindow(target)) {
						char q[320];
						sprintf(q, "结束任务 \"%s\"？", title);
						if (MessageBox(hWnd, q, "结束任务", MB_YESNO | MB_ICONQUESTION) == IDYES) {
							DestroyWindow(target);   // 真正销毁窗口，进程内程序随之退出
							TaskManRefresh(hList, hStatus);
						}
					} else {
						MessageBox(hWnd, "该窗口已不存在。", "任务管理器", MB_OK);
						TaskManRefresh(hList, hStatus);
					}
				}
			} else if (cmd == 3) {
				TaskManRefresh(hList, hStatus);
			}
			break;
		}
		
		case WM_NCDESTROY:
			TmFree(hWnd);
			break;
		case WM_DESTROY: {
			for (auto it = g_appWindows.begin(); it != g_appWindows.end(); ++it) {
				if (*it == hWnd) { g_appWindows.erase(it); break; }
			}
			break;
		}
		
	default:
		return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// ======================== 关于模拟器对话框 ========================
LRESULT CALLBACK AboutWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_PAINT: {
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(hWnd, &ps);
		RECT rect;
		GetClientRect(hWnd, &rect);
		
		HBRUSH hBrush = CreateSolidBrush(COLOR_BUTTON_FACE);
		FillRect(hdc, &rect, hBrush);
		DeleteObject(hBrush);
		
		SetBkMode(hdc, TRANSPARENT);
		SetTextColor(hdc, RGB(0, 0, 0));
		
		HFONT hFont = CreateFont(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
								 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
								 CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
								 DEFAULT_PITCH | FF_DONTCARE, "Arial");
		HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
		
		RECT titleRect = rect;
		titleRect.top = 20;
		DrawText(hdc, "Windows 3.1 桌面模拟器", -1, &titleRect, DT_CENTER);
		
		SelectObject(hdc, hOldFont);
		DeleteObject(hFont);
		
		HFONT hInfoFont = CreateFont(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
									 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
									 CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
									 DEFAULT_PITCH | FF_DONTCARE, "SimSun");
		hOldFont = (HFONT)SelectObject(hdc, hInfoFont);
		
		RECT infoRect = rect;
		infoRect.top = 58;
		DrawText(hdc, "使用 C++ 和 Win32 API 编写", -1, &infoRect, DT_CENTER);
		infoRect.top += 22;
		DrawText(hdc, "包含: 程序管理器 | 时钟 | 记事本", -1, &infoRect, DT_CENTER);
		infoRect.top += 22;
		DrawText(hdc, "计算器 | 纸牌 | 扫雷", -1, &infoRect, DT_CENTER);
		infoRect.top += 22;
		DrawText(hdc, "任务管理器 | 文件管理器 | 写字板 | 画图", -1, &infoRect, DT_CENTER);
		infoRect.top += 22;
		DrawText(hdc, "终端 | 关于 Windows 3.1", -1, &infoRect, DT_CENTER);
		infoRect.top += 22;
		DrawText(hdc, "(c) 2026 模拟程序", -1, &infoRect, DT_CENTER);
		
		SelectObject(hdc, hOldFont);
		DeleteObject(hInfoFont);
		
		RECT btnRect = {rect.right/2 - 40, rect.bottom - 45, rect.right/2 + 40, rect.bottom - 10};
		Draw3DRect(hdc, &btnRect, true);
		DrawText(hdc, "确定", -1, &btnRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
		
		EndPaint(hWnd, &ps);
		break;
	}
		
		case WM_LBUTTONDOWN: {
			POINT pt;
			GetCursorPos(&pt);
			ScreenToClient(hWnd, &pt);
			
			RECT rect;
			GetClientRect(hWnd, &rect);
			RECT btnRect = {rect.right/2 - 40, rect.bottom - 45, rect.right/2 + 40, rect.bottom - 10};
			
			if (pt.x >= btnRect.left && pt.x <= btnRect.right &&
				pt.y >= btnRect.top && pt.y <= btnRect.bottom) {
				DestroyWindow(hWnd);
			}
			break;
		}
		
		case WM_DESTROY: {
			for (auto it = g_appWindows.begin(); it != g_appWindows.end(); ++it) {
				if (*it == hWnd) { g_appWindows.erase(it); break; }
			}
			break;
		}
		
	default:
		return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}


// ======================== 程序项图标编辑器（32x32 十六色网格）========================
static unsigned char g_ieBits[1024];
static int g_ieColor = 1;
static int g_ieGi = 0;
static char g_ieItem[160] = "";

static void IconEdOpen(HWND owner, int gi, const char* item) {
	g_ieGi = gi;
	strncpy(g_ieItem, item ? item : "", sizeof(g_ieItem) - 1);
	g_ieItem[sizeof(g_ieItem) - 1] = 0;
	memset(g_ieBits, 0, sizeof(g_ieBits));
	PmIconLoad(gi, g_ieItem, g_ieBits);
	RECT dr;
	GetWindowRect(owner, &dr);
	CreateWindowExA(0, "Win31IconEd", "程序项图标编辑器",
					WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
					dr.left + 40, dr.top + 24, 466, 646, owner, NULL, g_hInst, NULL);
}

LRESULT CALLBACK IconEdWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE: {
			struct { const char* t; int id; int x; } btns[] = {
				{"清空", 20, 16}, {"填充", 21, 96}, {"确定", 22, 250}, {"取消", 23, 340}
			};
			for (int i = 0; i < 4; i++) {
				HWND b = CreateWindowA("BUTTON", btns[i].t, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
									   btns[i].x, 556, 82, 30, hWnd, (HMENU)(INT_PTR)btns[i].id, g_hInst, NULL);
				SendMessageA(b, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			}
			return 0;
		}
		case WM_PAINT: {
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hWnd, &ps);
			RECT cr;
			GetClientRect(hWnd, &cr);
			HBRUSH hb = CreateSolidBrush(RGB(192, 192, 192));
			FillRect(hdc, &cr, hb);
			DeleteObject(hb);
			HFONT f = GetCachedFont(14, FW_NORMAL, false, "SimSun");
			HGDIOBJ old = SelectObject(hdc, f);
			SetBkMode(hdc, TRANSPARENT);
			SetTextColor(hdc, RGB(0, 0, 0));
			const char* tip = "用 32x32 网格画图标（点右边色块换颜色，框住的是当前色）：";
			TextOutA(hdc, 16, 12, tip, (int)strlen(tip));
			// 网格
			for (int y = 0; y < 32; y++)
				for (int x = 0; x < 32; x++) {
					RECT c = {16 + x * 12, 36 + y * 12, 16 + x * 12 + 12, 36 + y * 12 + 12};
					HBRUSH b = CreateSolidBrush(PM_ICON_PAL[g_ieBits[y * 32 + x] & 15]);
					FillRect(hdc, &c, b);
					DeleteObject(b);
				}
			for (int i = 0; i <= 32; i++) {
				HPEN p = CreatePen(PS_SOLID, 1, RGB(160, 160, 160));
				HGDIOBJ op = SelectObject(hdc, p);
				MoveToEx(hdc, 16 + i * 12, 36, NULL);
				LineTo(hdc, 16 + i * 12, 36 + 384);
				MoveToEx(hdc, 16, 36 + i * 12, NULL);
				LineTo(hdc, 16 + 384, 36 + i * 12);
				SelectObject(hdc, op);
				DeleteObject(p);
			}
			// 色板（2x8，跟 Win3.1 图标编辑器一致）
			TextOutA(hdc, 14, 424, "颜色", 2);
			for (int i = 0; i < 16; i++) {
				int col = i % 8, row = i / 8;
				RECT s = {70 + col * 40, 446 + row * 40, 70 + col * 40 + 32, 446 + row * 40 + 32};
				HBRUSH b = CreateSolidBrush(PM_ICON_PAL[i]);
				FillRect(hdc, &s, b);
				DeleteObject(b);
				FrameRect(hdc, &s, (HBRUSH)GetStockObject(BLACK_BRUSH));
				if (i == g_ieColor) {
					RECT r2 = {s.left - 3, s.top - 3, s.right + 3, s.bottom + 3};
					FrameRect(hdc, &r2, (HBRUSH)GetStockObject(WHITE_BRUSH));
					FrameRect(hdc, &r2, (HBRUSH)GetStockObject(BLACK_BRUSH));
				}
			}
			char st[200];
			sprintf(st, "当前：%s　（保存后程序管理器里的图标会立刻换成这个）", g_ieItem);
			TextOutA(hdc, 16, 524, st, (int)strlen(st));
			SelectObject(hdc, old);
			DeleteObject(f);
			EndPaint(hWnd, &ps);
			return 0;
		}
		case WM_LBUTTONDOWN: {
			POINT pt = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
			int gx = (pt.x - 16) / 12, gy = (pt.y - 36) / 12;
			if (pt.x >= 16 && pt.y >= 36 && gx >= 0 && gx < 32 && gy >= 0 && gy < 32) {
				g_ieBits[gy * 32 + gx] = (unsigned char)g_ieColor;
				InvalidateRect(hWnd, NULL, FALSE);
				return 0;
			}
			for (int i = 0; i < 16; i++) {
				int col = i % 8, row = i / 8;
				RECT s = {70 + col * 40, 446 + row * 40, 70 + col * 40 + 32, 446 + row * 40 + 32};
				if (PtInRect(&s, pt)) {
					g_ieColor = i;
					InvalidateRect(hWnd, NULL, FALSE);
					return 0;
				}
			}
			return 0;
		}
		case WM_COMMAND: {
			int id = LOWORD(wParam);
			if (id == 20) { memset(g_ieBits, 0, sizeof(g_ieBits)); InvalidateRect(hWnd, NULL, FALSE); }
			else if (id == 21) { for (int i = 0; i < 1024; i++) g_ieBits[i] = (unsigned char)g_ieColor; InvalidateRect(hWnd, NULL, FALSE); }
			else if (id == 22) {
				PmIconSave(g_ieGi, g_ieItem, g_ieBits);
				if (g_pmWnd) InvalidateRect(g_pmWnd, NULL, TRUE);
				DestroyWindow(hWnd);
			} else if (id == 23) {
				DestroyWindow(hWnd);
			}
			return 0;
		}
		case WM_CLOSE:
			DestroyWindow(hWnd);
			return 0;
		default:
			return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// ============================================================================
// part03.inc
// ============================================================================
// ======================== 输入对话框（新建文件/文件夹用） ========================
static WNDPROC g_oldInputEditProc = NULL;

LRESULT CALLBACK InputEditSubProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	if (msg == WM_KEYDOWN && wParam == VK_RETURN) {
		SendMessage(GetParent(hWnd), WM_COMMAND, 1, 0);
		return 0;
	}
	if (msg == WM_KEYDOWN && wParam == VK_ESCAPE) {
		SendMessage(GetParent(hWnd), WM_COMMAND, 2, 0);
		return 0;
	}
	return CallWindowProc(g_oldInputEditProc, hWnd, msg, wParam, lParam);
}

LRESULT CALLBACK InputDlgWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE: {
			RECT rect;
			GetClientRect(hWnd, &rect);
			CreateWindow("STATIC", "名称:", WS_CHILD | WS_VISIBLE,
						 10, 20, 60, 20, hWnd, NULL, g_hInst, NULL);
			HWND hEdit = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", g_inputResult,
										WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
										75, 18, rect.right - 85, 24, hWnd, (HMENU)100, g_hInst, NULL);
			SendMessage(hEdit, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			g_oldInputEditProc = (WNDPROC)SetWindowLongPtr(hEdit, GWLP_WNDPROC, (LONG_PTR)InputEditSubProc);
			CreateWindow("BUTTON", "确定", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
						 rect.right - 170, 55, 70, 28, hWnd, (HMENU)1, g_hInst, NULL);
			CreateWindow("BUTTON", "取消", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
						 rect.right - 90, 55, 70, 28, hWnd, (HMENU)2, g_hInst, NULL);
			SetFocus(hEdit);
			break;
		}
		case WM_COMMAND: {
			int id = LOWORD(wParam);
			if (id == 1) {
				GetWindowTextA(GetDlgItem(hWnd, 100), g_inputResult, MAX_PATH);
				DestroyWindow(hWnd);
			} else if (id == 2) {
				g_inputResult[0] = 0;
				DestroyWindow(hWnd);
			}
			break;
		}
		case WM_CTLCOLORSTATIC:
			return (LRESULT)GetStockObject(WHITE_BRUSH);
		default:
			return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// 弹出输入框，返回 true 表示用户点了确定，结果在 g_inputResult
static bool InputDlgAsk(HWND owner, const char* title, const char* defValue) {
	g_inputResult[0] = 0;
	if (defValue) strcpy(g_inputResult, defValue);
	int cx = GetSystemMetrics(SM_CXSCREEN);
	int cy = GetSystemMetrics(SM_CYSCREEN);
	HWND dlg = CreateWindowEx(WS_EX_DLGMODALFRAME, "Win31InputDlg", title,
							  WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
							  (cx - 360) / 2, (cy - 130) / 2, 360, 130,
							  owner, NULL, g_hInst, NULL);
	if (!dlg) return false;
	// 简单模态循环
	MSG msg;
	while (IsWindow(dlg) && GetMessage(&msg, NULL, 0, 0)) {
		if (IsDialogMessage(dlg, &msg)) continue;
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
	return g_inputResult[0] != 0;
}

// 屏保退出闸门：设了密码就必须输对，否则退回屏保继续跑
static bool SaverPasswordGate(HWND hWnd) {
	if (!g_saverPassword[0]) return true;
	static bool busy = false;
	if (busy) return false;                 // 上一次密码框还开着，别叠第二个
	busy = true;
	if (!InputDlgAsk(hWnd, "屏幕保护程序 - 请输入密码", "")) {
		AppBeep(MB_ICONHAND);
		return false;
	}
	if (strcmp(g_inputResult, g_saverPassword) != 0) {
		busy = false;
		AppBeep(MB_ICONHAND);
		return false;
	}
	busy = false;
	return true;
}

// ======================== 文件管理器 ========================
static std::vector<std::string> g_filemanItems;  // 与 hList2 条目一一对应的完整路径

// 判断路径是否在虚拟 C 盘（D:\win3.1）内
static bool FileManInRoot(const char* path) {
	size_t n = strlen(g_virtualRoot);
	if (_strnicmp(path, g_virtualRoot, n) != 0) return false;
	if (path[n] == 0) return true;
	if (path[n] == '\\') return true;
	return false;
}

static void FileManFillDrives(HWND hList) {
	SendMessage(hList, LB_RESETCONTENT, 0, 0);
	// 虚拟 C 盘：只显示一个 [C:\]
	SendMessage(hList, LB_ADDSTRING, 0, (LPARAM)"[C:\\]");
}

static int g_fmSort = 0;              // 0 名称 1 类型 2 大小 3 日期
static bool g_fmShowHidden = false;
static std::vector<char> g_fmDriveLetters;

static void FileManFillDir(HWND hList, const char* path) {
	SendMessage(hList, LB_RESETCONTENT, 0, 0);
	g_filemanItems.clear();

	struct FmEnt { bool dir; std::string name; unsigned long size; FILETIME ft; std::string ext; };
	std::vector<FmEnt> entries;

	char pattern[MAX_PATH * 2];
	sprintf(pattern, "%s\\*", path);
	WIN32_FIND_DATAA fd;
	HANDLE hFind = FindFirstFileA(pattern, &fd);
	if (hFind == INVALID_HANDLE_VALUE) return;
	do {
		if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0) continue;
		if (!g_fmShowHidden && (fd.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN)) continue;
		FmEnt e;
		e.dir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
		e.name = fd.cFileName;
		e.size = fd.nFileSizeLow;
		e.ft = fd.ftLastWriteTime;
		const char* dot = strrchr(fd.cFileName, '.');
		e.ext = (dot && !e.dir) ? dot + 1 : "";
		entries.push_back(e);
	} while (FindNextFileA(hFind, &fd));
	FindClose(hFind);

	// 上级目录（根目录不显示）
	if (_stricmp(path, g_virtualRoot) != 0) {
		char parent[MAX_PATH * 2];
		strcpy(parent, path);
		char* slash = strrchr(parent, '\\');
		if (slash) *slash = 0;
		if (_strnicmp(parent, g_virtualRoot, strlen(g_virtualRoot)) != 0)
			strcpy(parent, g_virtualRoot);
		g_filemanItems.push_back(parent);
		SendMessage(hList, LB_ADDSTRING, 0, (LPARAM)"<DIR>  ..");
	}
	if (_stricmp(path, g_virtualRoot) == 0) {
		g_filemanItems.push_back("::RECYCLED");
		SendMessage(hList, LB_ADDSTRING, 0, (LPARAM)"<DIR>  [回收站]");
	}

	// 目录永远在前，再按 名称/类型/大小/日期 排
	std::sort(entries.begin(), entries.end(), [](const FmEnt& a, const FmEnt& b) {
		if (a.dir != b.dir) return a.dir;
		if (g_fmSort == 0) return _stricmp(a.name.c_str(), b.name.c_str()) < 0;
		if (g_fmSort == 1) {
			int c = _stricmp(a.ext.c_str(), b.ext.c_str());
			if (c != 0) return c < 0;
			return _stricmp(a.name.c_str(), b.name.c_str()) < 0;
		}
		if (g_fmSort == 2) {
			if (a.size != b.size) return a.size < b.size;
			return _stricmp(a.name.c_str(), b.name.c_str()) < 0;
		}
		FILETIME x = a.ft, y = b.ft;
		return CompareFileTime(&x, &y) < 0;
	});

	for (size_t i = 0; i < entries.size(); i++) {
		char full[MAX_PATH * 2];
		sprintf(full, "%s\\%s", path, entries[i].name.c_str());
		g_filemanItems.push_back(full);
		char item[MAX_PATH + 64];
		if (entries[i].dir) sprintf(item, "<DIR>  %s", entries[i].name.c_str());
		else sprintf(item, "      %s  (%lu 字节)", entries[i].name.c_str(), entries[i].size);
		SendMessage(hList, LB_ADDSTRING, 0, (LPARAM)item);
	}
}

// 打开当前选中项：目录则进入（限制在虚拟 C 盘内），.cpp/.py 用内置编辑器打开，其余用系统打开
static int AssocLookup(const char* path);
static void FmShowStatus(HWND st, const char* dir);
static void FileManOpenSelected(HWND hWnd, HWND hList2, HWND hStatus, char* currentDir) {
	LRESULT sel = SendMessage(hList2, LB_GETCURSEL, 0, 0);
	if (sel == LB_ERR || (size_t)sel >= g_filemanItems.size()) return;
	const char* path = g_filemanItems[sel].c_str();
	if (!strcmp(path, "::RECYCLED")) {
		CreateDirectoryA("D:\\win3.1\\RECYCLED", NULL);
		strcpy(currentDir, "D:\\win3.1\\RECYCLED");
		FileManFillDir(hList2, currentDir);
		if (hStatus) FmShowStatus(hStatus, currentDir);
		return;
	}
	DWORD attr = GetFileAttributesA(path);
	if (attr == INVALID_FILE_ATTRIBUTES) return;
	if (attr & FILE_ATTRIBUTE_DIRECTORY) {
		// 只允许进入虚拟盘内的目录，防止越界
		if (FileManInRoot(path)) {
			strcpy(currentDir, path);
			FileManFillDir(hList2, currentDir);
			FmShowStatus(hStatus, currentDir);
		}
	} else {
		const char* ext = strrchr(path, '.');
		bool isCpp = false, isPy = false;
		if (ext) {
			if (_stricmp(ext, ".cpp") == 0 || _stricmp(ext, ".cc") == 0 ||
				_stricmp(ext, ".cxx") == 0 || _stricmp(ext, ".c") == 0 ||
				_stricmp(ext, ".h") == 0 || _stricmp(ext, ".hpp") == 0) isCpp = true;
			if (_stricmp(ext, ".py") == 0) isPy = true;
		}
		if (isCpp) {
			RECT dr;
			GetWindowRect(hWnd, &dr);
			strcpy(g_openCppPath, path);
			CreateApplication(APP_CPPEDIT, hWnd, dr.left, dr.top + 30, 640, 460);
		} else if (isPy) {
			RECT dr;
			GetWindowRect(hWnd, &dr);
			strcpy(g_openPyPath, path);
			CreateApplication(APP_PYEDIT, hWnd, dr.left, dr.top + 30, 640, 460);
		} else {
			RecentAdd(path);
			int assoc = AssocLookup(path);
			if (assoc) {
				// 关联表命中：命令号决定开哪个程序，文件路径必须另走全局变量，
				// 因为 WM_COMMAND 的 lParam 传不进窗口过程（桌面只吃 wParam 命令号）
				if (assoc == 202) strcpy(g_openDocPath, path);      // 记事本
				else if (assoc == 211) strcpy(g_openWritePath, path);  // 写字板
				else if (assoc == 212) strcpy(g_openBmpPath, path);    // 画图
				else if (assoc == 234) strcpy(g_openMediaPath, path);  // 媒体播放器
				else if (assoc == 215) strcpy(g_openCppPath, path);
				else if (assoc == 216) strcpy(g_openPyPath, path);
				PostMessageA(g_hDesktop, WM_COMMAND, assoc, 0);   // 命中关联表 → 用内置程序打开
			} else {
				ShellExecuteA(hWnd, "open", path, NULL, NULL, SW_SHOWNORMAL);   // 未命中才交给系统
			}
		}
	}
}

// ---- 文件关联：[associations] 段，扩展名 → 内置程序命令号 ----
static int AssocLookup(const char* path) {
	const char* dot = strrchr(path, '.');
	if (!dot) return 0;
	std::string ext = dot;
	for (size_t i = 0; i < ext.size(); i++) ext[i] = (char)tolower((unsigned char)ext[i]);

	// 先读 INI 覆盖（[associations] .md=211）
	char key[64], val[64];
	snprintf(key, sizeof(key), "%s", ext.c_str());
	GetPrivateProfileStringA("associations", key, "", val, sizeof(val), "D:\\win3.1\\WIN.INI");
	if (val[0]) return atoi(val);

	// 内置默认表
	if (ext == ".txt" || ext == ".log" || ext == ".ini" || ext == ".bat") return 202;   // 记事本
	if (ext == ".md" || ext == ".rtf" || ext == ".wri") return 211;                     // 写字板
	if (ext == ".bmp" || ext == ".jpg" || ext == ".jpeg" || ext == ".png" || ext == ".gif" || ext == ".pcx") return 212;
	if (ext == ".wav" || ext == ".mid" || ext == ".avi") return 234;                    // 媒体播放器
	if (ext == ".crd") return 232;                                                      // 卡片文件
	if (ext == ".cal") return 233;                                                      // 日历
	if (ext == ".pif") return 236;
	if (ext == ".pkg") return 237;
	if (ext == ".cpp" || ext == ".h") return 215;
	if (ext == ".py") return 216;
	return 0;                                                                            // 未命中 → ShellExecute
}

// ---- 文件管理器的复制/剪切/粘贴/删除/重命名/属性 ----
static std::vector<std::string> g_fmClip;
static bool g_fmClipCut = false;

static void FmCollectSelected(HWND hList, std::vector<std::string>& out) {
	int cnt = (int)SendMessage(hList, LB_GETSELCOUNT, 0, 0);
	if (cnt <= 0) {
		LRESULT sel = SendMessage(hList, LB_GETCURSEL, 0, 0);
		if (sel != LB_ERR && (size_t)sel < g_filemanItems.size()) out.push_back(g_filemanItems[sel]);
		return;
	}
	int* idx = new int[cnt];
	SendMessage(hList, LB_GETSELITEMS, cnt, (LPARAM)idx);
	for (int i = 0; i < cnt; i++)
		if ((size_t)idx[i] < g_filemanItems.size()) out.push_back(g_filemanItems[idx[i]]);
	delete[] idx;
}

static void FmDeleteRecursive(const char* path) {
	DWORD attr = GetFileAttributesA(path);
	if (attr == INVALID_FILE_ATTRIBUTES) return;
	if (attr & FILE_ATTRIBUTE_DIRECTORY) {
		char pattern[MAX_PATH * 2];
		sprintf(pattern, "%s\\*", path);
		WIN32_FIND_DATAA fd;
		HANDLE h = FindFirstFileA(pattern, &fd);
		if (h != INVALID_HANDLE_VALUE) {
			do {
				if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0) continue;
				char sub[MAX_PATH * 2];
				sprintf(sub, "%s\\%s", path, fd.cFileName);
				FmDeleteRecursive(sub);
			} while (FindNextFileA(h, &fd));
			FindClose(h);
		}
		RemoveDirectoryA(path);
	} else {
		SetFileAttributesA(path, FILE_ATTRIBUTE_NORMAL);
		DeleteFileA(path);
	}
}

static bool FmIsDir(const char* path) {
	DWORD a = GetFileAttributesA(path);
	return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

static void FmCopyOne(const char* src, const char* dst) {
	if (FmIsDir(src)) {
		CreateDirectoryA(dst, NULL);
		char pattern[MAX_PATH * 2];
		sprintf(pattern, "%s\\*", src);
		WIN32_FIND_DATAA fd;
		HANDLE h = FindFirstFileA(pattern, &fd);
		if (h != INVALID_HANDLE_VALUE) {
			do {
				if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0) continue;
				char s2[MAX_PATH * 2], d2[MAX_PATH * 2];
				sprintf(s2, "%s\\%s", src, fd.cFileName);
				sprintf(d2, "%s\\%s", dst, fd.cFileName);
				FmCopyOne(s2, d2);
			} while (FindNextFileA(h, &fd));
			FindClose(h);
		}
	} else {
		CopyFileA(src, dst, FALSE);
	}
}

static void FmPaste(HWND hWnd, const char* currentDir) {
	if (g_fmClip.empty()) {
		MessageBoxA(hWnd, "剪贴板里没有文件。", "文件管理器", MB_OK | MB_ICONINFORMATION);
		return;
	}
	int done = 0;
	for (size_t i = 0; i < g_fmClip.size(); i++) {
		const char* src = g_fmClip[i].c_str();
		const char* base = strrchr(src, '\\');
		base = base ? base + 1 : src;
		char dst[MAX_PATH * 2];
		sprintf(dst, "%s\\%s", currentDir, base);
		if (GetFileAttributesA(dst) != INVALID_FILE_ATTRIBUTES) {
			char stem[MAX_PATH], ext[64] = "";
			strcpy(stem, base);
			char* dot = strrchr(stem, '.');
			if (dot) { strcpy(ext, dot); *dot = 0; }
			for (int n = 1; n < 1000; n++) {
				sprintf(dst, "%s\\%s 副本%d%s", currentDir, stem, n, ext);
				if (GetFileAttributesA(dst) == INVALID_FILE_ATTRIBUTES) break;
			}
		}
		if (g_fmClipCut) {
			if (MoveFileA(src, dst)) done++;
		} else {
			FmCopyOne(src, dst);
			done++;
		}
	}
	g_fmClip.clear();
	g_fmClipCut = false;
	char msg[128];
	sprintf(msg, "已粘贴 %d 项。", done);
	MessageBoxA(hWnd, msg, "文件管理器", MB_OK | MB_ICONINFORMATION);
}

// 名称合法性检查（去掉盘符/路径分隔符等非法字符）
static bool FileManValidName(const char* name) {
	if (name[0] == 0) return false;
	for (const char* p = name; *p; p++) {
		char c = *p;
		if (c == '\\' || c == '/' || c == ':' || c == '*' || c == '?' ||
			c == '"' || c == '<' || c == '>' || c == '|') return false;
	}
	return true;
}

static void FileManNewFolder(HWND hWnd, HWND hList2, HWND hStatus, char* currentDir) {
	if (!InputDlgAsk(hWnd, "新建文件夹", "新建文件夹")) return;
	if (!FileManValidName(g_inputResult)) {
		MessageBox(hWnd, "名称包含非法字符或为空！", "错误", MB_OK | MB_ICONERROR);
		return;
	}
	char full[MAX_PATH * 2];
	sprintf(full, "%s\\%s", currentDir, g_inputResult);
	if (CreateDirectoryA(full, NULL)) {
		FileManFillDir(hList2, currentDir);
		SetWindowText(hStatus, "已创建文件夹");
	} else {
		MessageBox(hWnd, "创建失败（可能已存在或名称非法）", "错误", MB_OK | MB_ICONERROR);
	}
}

static void FileManNewSourceFile(HWND hWnd, HWND hList2, HWND hStatus, char* currentDir,
								 const char* ext, const char* defName, const char* title) {
	if (!InputDlgAsk(hWnd, title, defName)) return;
	char name[MAX_PATH];
	strcpy(name, g_inputResult);
	// 若用户没填扩展名则补上
	if (strrchr(name, '.') == NULL) strcat(name, ext);
	if (!FileManValidName(name)) {
		MessageBox(hWnd, "名称包含非法字符或为空！", "错误", MB_OK | MB_ICONERROR);
		return;
	}
	char full[MAX_PATH * 2];
	sprintf(full, "%s\\%s", currentDir, name);
	// 已存在则自动改名：新建文件1.cpp、新建文件2.cpp ...
	char candidate[MAX_PATH * 2];
	strcpy(candidate, full);
	int idx = 1;
	while (GetFileAttributesA(candidate) != INVALID_FILE_ATTRIBUTES) {
		char base[MAX_PATH];
		strcpy(base, name);
		char* dot = strrchr(base, '.');
		char stem[128] = "";
		if (dot) { strncpy(stem, base, dot - base); stem[dot - base] = 0; }
		else strcpy(stem, base);
		if (dot) sprintf(candidate, "%s\\%s%d%s", currentDir, stem, idx, dot);
		else sprintf(candidate, "%s\\%s%d", currentDir, stem, idx);
		idx++;
	}
	HANDLE hFile = CreateFileA(candidate, GENERIC_WRITE, 0, NULL, CREATE_NEW,
							   FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile == INVALID_HANDLE_VALUE) {
		MessageBox(hWnd, "创建文件失败！", "错误", MB_OK | MB_ICONERROR);
		return;
	}
	CloseHandle(hFile);
	FileManFillDir(hList2, currentDir);
	SetWindowText(hStatus, candidate);
	// 创建后直接用对应编辑器打开
	if (_stricmp(ext, ".py") == 0) {
		strcpy(g_openPyPath, candidate);
		CreateApplication(APP_PYEDIT, hWnd, 60, 60, 640, 460);
	} else {
		strcpy(g_openCppPath, candidate);
		CreateApplication(APP_CPPEDIT, hWnd, 60, 60, 640, 460);
	}
}

// 每个文件管理器窗口一份控件句柄与当前目录。
// 原来这四个是函数内 static：开第二个窗口会覆盖第一份句柄，之后第一个窗口的列表通知、
// 双击打开都派发到第二个窗口的控件上（外观正常但操作全错窗口）。
struct FmState {
	HWND hList1 = NULL, hList2 = NULL, hStatus = NULL, hTree = NULL;
	char dir[MAX_PATH] = "";
};
static std::map<HWND, FmState*> g_fmStates;
static FmState* FmOf(HWND h, UINT msg) {
	if (msg == WM_CREATE) {
		FmState* s = new FmState(); StateReg(h, "文件管理器");
		g_fmStates[h] = s;
		return s;
	}
	std::map<HWND, FmState*>::iterator it = g_fmStates.find(h);
	return it == g_fmStates.end() ? NULL : it->second;
}
static void FmFree(HWND h) {
	std::map<HWND, FmState*>::iterator it = g_fmStates.find(h);
	if (it != g_fmStates.end()) { StateUnreg(it->first); delete it->second; g_fmStates.erase(it); }
}

static void FmTreeFill(HWND tv, HTREEITEM parent, const char* path, int depth) {
	char pat[MAX_PATH * 2];
	sprintf(pat, "%s\\*", path);
	WIN32_FIND_DATAA fd;
	HANDLE h = FindFirstFileA(pat, &fd);
	if (h == INVALID_HANDLE_VALUE) return;
	do {
		if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
		if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0) continue;
		TVINSERTSTRUCTA it;
		memset(&it, 0, sizeof(it));
		it.hParent = parent;
		it.hInsertAfter = TVI_LAST;
		it.item.mask = TVIF_TEXT;
		it.item.pszText = fd.cFileName;
		HTREEITEM child = (HTREEITEM)SendMessageA(tv, TVM_INSERTITEM, 0, (LPARAM)&it);
		if (depth > 1) {
			char full[MAX_PATH * 2];
			sprintf(full, "%s\\%s", path, fd.cFileName);
			FmTreeFill(tv, child, full, depth - 1);
		}
	} while (FindNextFileA(h, &fd));
	FindClose(h);
}

static void FmTreeInit(HWND tv) {
	SendMessageA(tv, TVM_DELETEITEM, 0, (LPARAM)TVI_ROOT);
	TVINSERTSTRUCTA it;
	memset(&it, 0, sizeof(it));
	it.hParent = TVI_ROOT;
	it.hInsertAfter = TVI_LAST;
	it.item.mask = TVIF_TEXT;
	it.item.pszText = (LPSTR)"C:\\";
	HTREEITEM root = (HTREEITEM)SendMessageA(tv, TVM_INSERTITEM, 0, (LPARAM)&it);
	FmTreeFill(tv, root, g_virtualRoot, 3);
	SendMessageA(tv, TVM_EXPAND, TVE_EXPAND, (LPARAM)root);
}

static bool FmTreeItemPath(HWND tv, HTREEITEM item, char* out) {
	std::vector<std::string> segs;
	HTREEITEM cur = item;
	while (cur) {
		char buf[260];
		TVITEM t;
		memset(&t, 0, sizeof(t));
		t.mask = TVIF_TEXT | TVIF_HANDLE;
		t.hItem = cur;
		t.pszText = buf;
		t.cchTextMax = 260;
		buf[0] = 0;
		SendMessageA(tv, TVM_GETITEM, 0, (LPARAM)&t);
		segs.push_back(buf);
		cur = (HTREEITEM)SendMessageA(tv, TVM_GETNEXTITEM, TVGN_PARENT, (LPARAM)cur);
	}
	if (segs.empty()) return false;
	std::string p = g_virtualRoot;
	for (int i = (int)segs.size() - 2; i >= 0; i--) p += "\\" + segs[i];
	strcpy(out, p.c_str());
	return true;
}

// ======================== 卷标（虚拟磁盘的“格式化/卷标”）========================
// Win3.1 文件管理器的磁盘菜单：格式化 / 复制磁盘 / 设置卷标。
// 这里把卷标存进 INI [volumes]，虚拟 C 盘再额外落一个 D:\win3.1\.VOL，
// 这样不依赖 INI 也能看出“这张盘有卷标”。
static void FmVolGet(char letter, char* out, int n) {
	char key[8] = {letter, 0};
	out[0] = 0;
	IniGetStr("volumes", key, "", out, n);
	if (!out[0] && (letter == 'C' || letter == 'c')) {
		FILE* f = fopen("D:\\win3.1\\.VOL", "rb");
		if (f) {
			if (fgets(out, n, f)) {
				int l = (int)strlen(out);
				while (l > 0 && (out[l - 1] == '\r' || out[l - 1] == '\n')) out[--l] = 0;
			}
			fclose(f);
		}
	}
}

static void FmVolSet(char letter, const char* label) {
	char key[8] = {letter, 0};
	IniSetStr("volumes", key, label);
	if (letter == 'C' || letter == 'c') {
		FILE* f = fopen("D:\\win3.1\\.VOL", "wb");
		if (f) { fprintf(f, "%s\n", label); fclose(f); }
	}
}

static char FmDriveOfPath(const char* path) {
	if (path && path[0] && path[1] == ':') {
		char c = path[0];
		if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
		return c;
	}
	return 'C';
}

// 网络驱动器：\\SERVER\SHARE 映射成 F: 之类，实际落在 D:\win3.1\NET\SERVER\SHARE
static bool FmNetDrivePath(char letter, char* out, int n) {
	char key[4] = {letter, 0};
	IniGetStr("netdrive", key, "", out, n);
	return out[0] != 0;
}

static void FmNetDriveLabel(char letter, char* out, int n) {
	char path[MAX_PATH];
	if (!FmNetDrivePath(letter, path, MAX_PATH)) { out[0] = 0; return; }
	// 卷标取共享名的最后一段，像 Win3.1 网络连接里的名字
	const char* p = strrchr(path, '\\');
	snprintf(out, n, "%s", p ? p + 1 : path);
}

static void FmShowStatus(HWND st, const char* dir) {
	char lab[64];
	FmVolGet(FmDriveOfPath(dir), lab, sizeof(lab));
	char s[MAX_PATH + 96];
	if (lab[0]) sprintf(s, "%s    [卷标 %s]", dir, lab);
	else sprintf(s, "%s", dir);
	SetWindowTextA(st, s);
}

// ======================== 搜索文件（Find File）========================
struct FmFindHit { std::string path; long long size; };
static std::vector<FmFindHit> g_fmFindHits;
static char g_fmFindPat[128] = "*.*";
static char g_fmFindRoot[MAX_PATH] = "";

static void FmFindScan(const std::string& dir, const char* pat, bool recurse, int depth, int* budget) {
	if (*budget <= 0 || depth > 8) return;
	WIN32_FIND_DATAA fd;
	std::string q = dir + "\\" + pat;
	HANDLE h = FindFirstFileA(q.c_str(), &fd);
	if (h != INVALID_HANDLE_VALUE) {
		do {
			if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0) continue;
			if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
			FmFindHit hit;
			hit.path = dir + "\\" + fd.cFileName;
			hit.size = ((long long)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
			g_fmFindHits.push_back(hit);
			if (--(*budget) <= 0) break;
		} while (FindNextFileA(h, &fd));
		FindClose(h);
	}
	if (!recurse || *budget <= 0) return;
	q = dir + "\\*";
	h = FindFirstFileA(q.c_str(), &fd);
	if (h != INVALID_HANDLE_VALUE) {
		do {
			if (strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0) continue;
			if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
				!(fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
				FmFindScan(dir + "\\" + fd.cFileName, pat, recurse, depth + 1, budget);
			if (*budget <= 0) break;
		} while (FindNextFileA(h, &fd));
		FindClose(h);
	}
}

static HWND CtrlEdit(HWND p, const char* text, int x, int y, int w, int ht, int id) {
	HWND h = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
							 x, y, w, ht, p, (HMENU)(INT_PTR)id, g_hInst, NULL);
	SendMessageA(h, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
	return h;
}

static HWND FdStatic(HWND p, const char* text, int x, int y, int w, int ht, int id) {
	HWND h = CreateWindowA("STATIC", text, WS_CHILD | WS_VISIBLE, x, y, w, ht, p, (HMENU)(INT_PTR)id, g_hInst, NULL);
	SendMessageA(h, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
	return h;
}
static HWND FdButton(HWND p, const char* text, int x, int y, int w, int ht, int id) {
	HWND h = CreateWindowA("BUTTON", text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, x, y, w, ht, p, (HMENU)(INT_PTR)id, g_hInst, NULL);
	SendMessageA(h, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
	return h;
}
static HWND FdCheck(HWND p, const char* text, int x, int y, int w, int ht, int id, bool checked) {
	HWND h = CreateWindowA("BUTTON", text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, x, y, w, ht, p, (HMENU)(INT_PTR)id, g_hInst, NULL);
	SendMessageA(h, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
	SendMessageA(h, BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0);
	return h;
}

LRESULT CALLBACK FindDlgWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	static HWND hRes = NULL, hSta = NULL;
	switch (msg) {
		case WM_CREATE: {
			FdStatic(hWnd, "文件名（可用 * 和 ?）：", 14, 12, 180, 20, 100);
			CtrlEdit(hWnd, g_fmFindPat, 14, 34, 240, 24, 1);
			FdStatic(hWnd, "起始目录：", 14, 66, 180, 20, 101);
			CtrlEdit(hWnd, g_fmFindRoot[0] ? g_fmFindRoot : g_virtualRoot, 14, 88, 380, 24, 2);
			FdCheck(hWnd, "搜索子目录", 14, 122, 140, 24, 3, true);
			FdButton(hWnd, "开始查找", 190, 118, 96, 28, 10);
			hRes = CreateWindowA("LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | LBS_NOTIFY,
								 14, 158, 408, 190, hWnd, (HMENU)11, g_hInst, NULL);
			SendMessageA(hRes, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			FdStatic(hWnd, "在结果里双击可直接打开文件。", 14, 354, 300, 20, 102);
			hSta = FdStatic(hWnd, "", 14, 374, 300, 20, 103);
			FdButton(hWnd, "关闭", 330, 356, 92, 28, 13);
			return 0;
		}
		case WM_COMMAND: {
			int id = LOWORD(wParam);
			if (id == 10) {
				GetDlgItemTextA(hWnd, 1, g_fmFindPat, sizeof(g_fmFindPat));
				GetDlgItemTextA(hWnd, 2, g_fmFindRoot, sizeof(g_fmFindRoot));
				if (!g_fmFindPat[0]) strcpy(g_fmFindPat, "*.*");
				bool rec = SendMessageA(GetDlgItem(hWnd, 3), BM_GETCHECK, 0, 0) == BST_CHECKED;
				SendMessageA(hRes, LB_RESETCONTENT, 0, 0);
				g_fmFindHits.clear();
				int budget = 500;
				FmFindScan(g_fmFindRoot, g_fmFindPat, rec, 0, &budget);
				for (size_t i = 0; i < g_fmFindHits.size(); i++) {
					char line[MAX_PATH * 2 + 40];
					sprintf(line, "%s    (%lld KB)", g_fmFindHits[i].path.c_str(), g_fmFindHits[i].size / 1024);
					SendMessageA(hRes, LB_ADDSTRING, 0, (LPARAM)line);
				}
				char st[128];
				sprintf(st, "共 %d 个匹配%s", (int)g_fmFindHits.size(), budget <= 0 ? "（已截到 500 个）" : "");
				SetWindowTextA(hSta, st);
			} else if (id == 11 && HIWORD(wParam) == LBN_DBLCLK) {
				int sel = (int)SendMessageA(hRes, LB_GETCURSEL, 0, 0);
				if (sel >= 0 && sel < (int)g_fmFindHits.size())
					ShellExecuteA(hWnd, "open", g_fmFindHits[sel].path.c_str(), NULL, NULL, SW_SHOWNORMAL);
			} else if (id == 13) {
				DestroyWindow(hWnd);
			}
			break;
		}
		case WM_CLOSE:
			DestroyWindow(hWnd);
			return 0;
		default:
			return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}


LRESULT CALLBACK FileManWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	FmState* S = FmOf(hWnd, msg);
	if (!S) {
		if (msg == WM_NCDESTROY) FmFree(hWnd);
		return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	HWND& hList1 = S->hList1;
	HWND& hList2 = S->hList2;
	HWND& hStatus = S->hStatus;
	char (&currentDir)[MAX_PATH] = S->dir;
	
	switch (msg) {
		case WM_CREATE: {
		RECT rect;
		GetClientRect(hWnd, &rect);
		
		HMENU hMenu = CreateMenu();
		HMENU hFileMenu = CreatePopupMenu();
		HMENU hViewMenu = CreatePopupMenu();
		HMENU hDiskMenu = CreatePopupMenu();
		
		AppendMenu(hFileMenu, MF_STRING, 100, "打开");
		AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hFileMenu, MF_STRING, 140, "搜索文件(&F)...");

		AppendMenu(hFileMenu, MF_STRING, 101, "刷新");
		AppendMenu(hFileMenu, MF_STRING, 130, "发送到桌面快捷方式");
		AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hFileMenu, MF_STRING, 110, "新建文件夹");
		AppendMenu(hFileMenu, MF_STRING, 111, "新建 C++ 源文件");
		AppendMenu(hFileMenu, MF_STRING, 112, "新建 Python 源文件");
		AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hFileMenu, MF_STRING, 102, "退出");
		
		HMENU hEditMenu = CreatePopupMenu();
		AppendMenu(hEditMenu, MF_STRING, 120, "复制");
		AppendMenu(hEditMenu, MF_STRING, 121, "剪切");
		AppendMenu(hEditMenu, MF_STRING, 122, "粘贴");
		AppendMenu(hEditMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hEditMenu, MF_STRING, 123, "删除");
		AppendMenu(hEditMenu, MF_STRING, 124, "重命名");
		AppendMenu(hEditMenu, MF_STRING, 125, "属性");
		AppendMenu(hEditMenu, MF_STRING, 126, "全选");
		
		AppendMenu(hViewMenu, MF_STRING, 200, "详细信息");

		AppendMenu(hViewMenu, MF_STRING, 201, "列表");
		HMENU hSortMenu = CreatePopupMenu();
		AppendMenu(hSortMenu, MF_STRING, 210, "按名称");
		AppendMenu(hSortMenu, MF_STRING, 211, "按类型");
		AppendMenu(hSortMenu, MF_STRING, 212, "按大小");
		AppendMenu(hSortMenu, MF_STRING, 213, "按日期");
		AppendMenu(hViewMenu, MF_POPUP, (UINT_PTR)hSortMenu, "排序");
		AppendMenu(hViewMenu, MF_STRING, 214, "显示隐藏文件");
		CheckMenuItem(GetMenu(hWnd), 210, MF_BYCOMMAND | MF_CHECKED);
		
		AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFileMenu, "文件");
		AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hEditMenu, "编辑");
		AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hViewMenu, "查看");

		AppendMenu(hDiskMenu, MF_STRING, 300, "格式化磁盘(&O)...");
		AppendMenu(hDiskMenu, MF_STRING, 301, "复制磁盘(&C)...");
		AppendMenu(hDiskMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hDiskMenu, MF_STRING, 302, "设置卷标(&L)...");
		AppendMenu(hDiskMenu, MF_STRING, 303, "选择驱动器(&S)...");
		AppendMenu(hDiskMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hDiskMenu, MF_STRING, 304, "连接网络驱动器(&N)...");
		AppendMenu(hDiskMenu, MF_STRING, 305, "断开网络驱动器(&D)...");
		AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hDiskMenu, "磁盘");
		SetMenu(hWnd, hMenu);
		
		hList1 = CreateWindowEx(WS_EX_CLIENTEDGE, "LISTBOX", "",
								WS_CHILD | WS_VISIBLE | LBS_NOTIFY | WS_VSCROLL | WS_BORDER,
								10, 66, rect.right/2 - 15, 64, hWnd, (HMENU)100, g_hInst, NULL);
		SendMessage(hList1, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
		
		hList2 = CreateWindowEx(WS_EX_CLIENTEDGE, "LISTBOX", "",
								WS_CHILD | WS_VISIBLE | LBS_NOTIFY | WS_VSCROLL | WS_BORDER | LBS_EXTENDEDSEL,
								rect.right/2 + 5, 66, rect.right/2 - 15, rect.bottom - 112, hWnd, (HMENU)101, g_hInst, NULL);
		SendMessage(hList2, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
		
		hStatus = CreateWindow("STATIC", "就绪",
							   WS_CHILD | WS_VISIBLE | SS_SUNKEN,
							   10, rect.bottom - 40, rect.right - 20, 30, hWnd, NULL, g_hInst, NULL);
		SendMessage(hStatus, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);

		S->hTree = CreateWindowA("SysTreeView32", "",
							 WS_CHILD | WS_VISIBLE | WS_BORDER | TVS_HASBUTTONS | TVS_HASLINES |
							 TVS_LINESATROOT | TVS_SHOWSELALWAYS,
							 10, 140, rect.right/2 - 15, rect.bottom - 185, hWnd, (HMENU)104, g_hInst, NULL);
		SendMessage(S->hTree, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);

		// 工具栏（7 个按钮，命令号 150-156 转发到原有菜单命令）
		{
			struct { const char* lab; int id; } tb[] = {
				{"打开", 150}, {"复制", 151}, {"移动", 152}, {"删除", 153},
				{"属性", 154}, {"重命名", 155}, {"新建", 156}
			};
			for (int i = 0; i < 7; i++) {
				HWND b = CreateWindowA("BUTTON", tb[i].lab, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
								  8 + i * 62, 6, 58, 26, hWnd, (HMENU)(INT_PTR)tb[i].id, g_hInst, NULL);
				SendMessageA(b, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			}
		}
		// 驱动器按钮条：虚拟 C 盘 + 本机存在的其它盘
		{
			g_fmDriveLetters.clear();
			DWORD mask = GetLogicalDrives();
			int bx = 8;
			for (int i = 0; i < 26; i++) {
				if (!(mask & (1 << i))) continue;
				char letter = (char)('A' + i);
				char root[8];
				sprintf(root, "%c:\\", letter);
				if (letter != 'C' && GetDriveTypeA(root) == DRIVE_NO_ROOT_DIR) continue;
				g_fmDriveLetters.push_back(letter);
				char lab[8];
				sprintf(lab, "%c:", letter);
				HWND b = CreateWindowA("BUTTON", lab, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
								  bx, 36, 36, 22, hWnd, (HMENU)(INT_PTR)(160 + (int)g_fmDriveLetters.size() - 1), g_hInst, NULL);
				SendMessageA(b, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
				bx += 40;
			}
			// 网络驱动器（[netdrive] 里映射过的盘符）
			for (int i = 0; i < 26; i++) {
				char letter = (char)('A' + i);
				char path[MAX_PATH];
				if (!FmNetDrivePath(letter, path, MAX_PATH)) continue;
				bool dup = false;
				for (size_t k = 0; k < g_fmDriveLetters.size(); k++)
					if (g_fmDriveLetters[k] == letter) dup = true;
				if (dup) continue;
				g_fmDriveLetters.push_back(letter);
				char lab[8];
				sprintf(lab, "%c:", letter);
				HWND b = CreateWindowA("BUTTON", lab, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
									  bx, 36, 36, 22, hWnd, (HMENU)(INT_PTR)(160 + (int)g_fmDriveLetters.size() - 1), g_hInst, NULL);
				SendMessageA(b, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
				bx += 40;
			}
		}
		// 列表内拖拽：把文件拖到另一个目录条目上就搬过去
		FmListDragInstall(hList2);
		
		// 虚拟 C 盘：默认根目录就是 D:\win3.1
		strcpy(currentDir, g_virtualRoot);
		FileManFillDrives(hList1);
		FmTreeInit(S->hTree);
		SendMessage(hList1, LB_SETCURSEL, 0, 0);
		FileManFillDir(hList2, currentDir);
		FmShowStatus(hStatus, currentDir);
		
		SetFocus(hList1);
		break;
	}
		
		case WM_SIZE: {
			RECT rect;
			GetClientRect(hWnd, &rect);
			if (hList1) SetWindowPos(hList1, NULL, 10, 66, rect.right/2 - 15, 64, SWP_NOZORDER);
			if (hList2) SetWindowPos(hList2, NULL, rect.right/2 + 5, 66, rect.right/2 - 15, rect.bottom - 112, SWP_NOZORDER);
			if (S->hTree) SetWindowPos(S->hTree, NULL, 10, 140, rect.right/2 - 15, rect.bottom - 185, SWP_NOZORDER);
			if (hStatus) SetWindowPos(hStatus, NULL, 10, rect.bottom - 40, rect.right - 20, 30, SWP_NOZORDER);
			break;
		}

		case WM_NOTIFY: {
			NMHDR* nh = (NMHDR*)lParam;
			if (nh && nh->idFrom == 104 && nh->code == NM_DBLCLK) {
				HWND tv = S->hTree;
				HTREEITEM sel = (HTREEITEM)SendMessageA(tv, TVM_GETNEXTITEM, TVGN_CARET, 0);
				char path[MAX_PATH * 2];
				if (sel && FmTreeItemPath(tv, sel, path)) {
					strcpy(currentDir, path);
					FileManFillDir(hList2, currentDir);
					char st[420];
					sprintf(st, "目录 %s（%d 项）", currentDir, (int)g_filemanItems.size());
					SetWindowTextA(hStatus, st);
				}
			}
			break;
		}
		
		case WM_COMMAND: {
			int cmd = LOWORD(wParam);
			int notif = HIWORD(wParam);
			// 控件通知（notif != 0）与菜单命令共用 ID 空间，必须分开处理，
			// 否则选中列表项会误触发「打开/刷新」等菜单命令
			if (notif != 0) {
				if (notif == LBN_DBLCLK) {
					if (cmd == 100) {
						// 双击 [C:\]：回到虚拟 C 盘根目录
						strcpy(currentDir, g_virtualRoot);
						FileManFillDir(hList2, currentDir);
						FmShowStatus(hStatus, currentDir);
					} else if (cmd == 101) {
						FileManOpenSelected(hWnd, hList2, hStatus, currentDir);
					}
				}
				break;
			}
			if (cmd >= 150 && cmd <= 156) {
				int mapTo[] = {100, 120, 121, 123, 125, 124, 110};
				SendMessageA(hWnd, WM_COMMAND, (WPARAM)mapTo[cmd - 150], 0);
				break;
			}
			if (cmd >= 160 && cmd < 160 + (int)g_fmDriveLetters.size()) {
				char letter = g_fmDriveLetters[cmd - 160];
				char netp[MAX_PATH];
				if (letter == 'C') strcpy(currentDir, g_virtualRoot);
				else if (FmNetDrivePath(letter, netp, MAX_PATH)) strcpy(currentDir, netp);
				else sprintf(currentDir, "%c:\\", letter);
				FileManFillDir(hList2, currentDir);
				FmShowStatus(hStatus, currentDir);
				break;
			}

			if (cmd == 130) {
				std::vector<std::string> sel;
				FmCollectSelected(hList2, sel);
				if (sel.empty()) { SetWindowText(hStatus, "请先选中文件"); break; }
				int made = 0;
				for (size_t i = 0; i < sel.size(); i++)
					if (DeskLinkCreateFromPath(sel[i].c_str(), NULL)) made++;
				DeskLinksLoad();
				if (g_hDesktop) InvalidateRect(g_hDesktop, NULL, TRUE);
				char msg[200];
				sprintf(msg, "已发送 %d 个快捷方式到桌面", made);
				SetWindowText(hStatus, msg);
				break;
			}
			if (cmd >= 210 && cmd <= 214) {
				HMENU hm = GetMenu(hWnd);
				if (cmd == 214) {
					g_fmShowHidden = !g_fmShowHidden;
					CheckMenuItem(hm, 214, MF_BYCOMMAND | (g_fmShowHidden ? MF_CHECKED : MF_UNCHECKED));
				} else {
					g_fmSort = cmd - 210;
					for (int i = 0; i < 4; i++)
						CheckMenuItem(hm, 210 + i, MF_BYCOMMAND | (g_fmSort == i ? MF_CHECKED : MF_UNCHECKED));
				}
				FileManFillDir(hList2, currentDir);
				SetWindowText(hStatus, cmd == 214 ?
					(g_fmShowHidden ? "显示隐藏文件" : "不显示隐藏文件") : "已按新规则排序");
				break;
			}
			if (cmd == 140) {          // 搜索文件
				if (!g_fmFindRoot[0]) strcpy(g_fmFindRoot, currentDir);
				RECT wr;
				GetWindowRect(hWnd, &wr);
				CreateWindowExA(0, "Win31FindDlg", "搜索文件",
							   WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
							   wr.left + ((wr.right - wr.left) - 450) / 2,
							   wr.top + ((wr.bottom - wr.top) - 420) / 2,
							   450, 420, hWnd, NULL, g_hInst, NULL);
				break;
			}
			if (cmd >= 300 && cmd <= 305) {
				char letter = FmDriveOfPath(currentDir);
				if (cmd == 300) {      // 格式化磁盘（模拟，不真删）
					char msg[300];
					sprintf(msg, "格式化 %c: ?\n\n本程序为模拟实现：只写卷标记录，不会真的清空磁盘。", letter);
					if (MessageBoxA(hWnd, msg, "格式化磁盘", MB_YESNO | MB_ICONWARNING) == IDYES) {
						if (!InputDlgAsk(hWnd, "格式化：卷标", "输入卷标（可留空）")) break;
						FmVolSet(letter, g_inputResult);
						FileManFillDir(hList2, currentDir);
						FmShowStatus(hStatus, currentDir);
						MessageBoxA(hWnd, "格式化完成（模拟）。", "格式化磁盘", MB_OK | MB_ICONINFORMATION);
					}
					break;
				}
				if (cmd == 301) {      // 复制磁盘
					MessageBoxA(hWnd, "请把源磁盘放入 A:，再把目标磁盘放入 A:。\n\n（模拟：本程序没有软驱，只演示流程）",
								"复制磁盘", MB_OK | MB_ICONINFORMATION);
					break;
				}
				if (cmd == 302) {      // 设置卷标
					char cur[64];
					FmVolGet(letter, cur, sizeof(cur));
					char prompt[96];
					sprintf(prompt, "卷标（当前：%s，最多 11 个字符）", cur[0] ? cur : "无");
					if (!InputDlgAsk(hWnd, "设置卷标", prompt)) break;
					FmVolSet(letter, g_inputResult);
					FmShowStatus(hStatus, currentDir);
					break;
				}
				if (cmd == 303) {      // 选择驱动器
					SetFocus(hList1);
					FmShowStatus(hStatus, currentDir);
					break;
				}
				if (cmd == 304) {      // 连接网络驱动器（模拟成 D:\win3.1\NET\...）
					if (!InputDlgAsk(hWnd, "连接网络驱动器", "\\\\服务器\\共享名（例：\\\\WIN31\\PUBLIC）")) break;
					std::string unc = g_inputResult;
					if (unc.size() < 4 || unc[0] != '\\' || unc[1] != '\\') {
						MessageBoxA(hWnd, "格式应为 \\\\服务器\\共享名", "连接网络驱动器", MB_OK | MB_ICONERROR);
						break;
					}
					if (!InputDlgAsk(hWnd, "连接网络驱动器：盘符", "F（可选 F 到 Z）")) break;
					char L = g_inputResult[0];
					if (L >= 'a' && L <= 'z') L = (char)(L - 'a' + 'A');
					if (L < 'F' || L > 'Z') {
						MessageBoxA(hWnd, "盘符要选 F 到 Z。", "连接网络驱动器", MB_OK | MB_ICONERROR);
						break;
					}
					char key[4] = {L, 0};
					char exist[MAX_PATH];
					IniGetStr("netdrive", key, "", exist, MAX_PATH);
					if (exist[0]) {
						MessageBoxA(hWnd, "这个盘符已经被占用了。", "连接网络驱动器", MB_OK | MB_ICONWARNING);
						break;
					}
					// 把 \\SERVER\SHARE 铺成目录
					std::string rel = unc.substr(2);
					for (size_t k = 0; k < rel.size(); k++)
						if (rel[k] == '/') rel[k] = '\\';
					std::string full = std::string("D:\\win3.1\\NET\\") + rel;
					std::string acc = "D:\\win3.1\\NET";
					CreateDirectoryA(acc.c_str(), NULL);
					size_t pos = 0;
					while ((pos = rel.find('\\', pos)) != std::string::npos) {
						acc = std::string("D:\\win3.1\\NET\\") + rel.substr(0, pos);
						CreateDirectoryA(acc.c_str(), NULL);
						pos++;
					}
					CreateDirectoryA(full.c_str(), NULL);
					IniSetStr("netdrive", key, full.c_str());
					// 立即在驱动器条上加一个按钮
					bool dup = false;
					for (size_t k = 0; k < g_fmDriveLetters.size(); k++)
						if (g_fmDriveLetters[k] == L) dup = true;
					if (!dup) {
						g_fmDriveLetters.push_back(L);
						int idx = (int)g_fmDriveLetters.size() - 1;
						char lab[8];
						sprintf(lab, "%c:", L);
						HWND b = CreateWindowA("BUTTON", lab, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
											   8 + idx * 40, 36, 36, 22, hWnd,
											   (HMENU)(INT_PTR)(160 + idx), g_hInst, NULL);
						SendMessageA(b, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
					}
					strcpy(currentDir, full.c_str());
					FileManFillDir(hList2, currentDir);
					FmShowStatus(hStatus, currentDir);
					MessageBoxA(hWnd, "已连接（模拟）。目录落在 D:\\win3.1\\NET 下。", "连接网络驱动器", MB_OK | MB_ICONINFORMATION);
					break;
				}
				if (cmd == 305) {      // 断开网络驱动器
					if (!InputDlgAsk(hWnd, "断开网络驱动器", "要断开的盘符（F 到 Z）")) break;
					char L = g_inputResult[0];
					if (L >= 'a' && L <= 'z') L = (char)(L - 'a' + 'A');
					char key[4] = {L, 0};
					char path[MAX_PATH];
					IniGetStr("netdrive", key, "", path, MAX_PATH);
					if (!path[0]) {
						MessageBoxA(hWnd, "这个盘符没有连接网络驱动器。", "断开网络驱动器", MB_OK | MB_ICONINFORMATION);
						break;
					}
					IniSetStr("netdrive", key, "");
					int idx = -1;
					for (size_t k = 0; k < g_fmDriveLetters.size(); k++)
						if (g_fmDriveLetters[k] == L) idx = (int)k;
					if (idx >= 0) {
						HWND b = GetDlgItem(hWnd, 160 + idx);
						if (b) DestroyWindow(b);
						g_fmDriveLetters.erase(g_fmDriveLetters.begin() + idx);
						// 后面的按钮整体前移，编号也跟着改
						for (size_t k = idx; k < g_fmDriveLetters.size(); k++) {
							HWND nb = GetDlgItem(hWnd, 160 + (int)k + 1);
							if (nb) {
								SetWindowLongPtrA(nb, GWLP_ID, 160 + (int)k);
								SetWindowPos(nb, NULL, 8 + (int)k * 40, 36, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
							}
						}
					}
					if (strstr(currentDir, "\\NET\\")) strcpy(currentDir, g_virtualRoot);
					FileManFillDir(hList2, currentDir);
					FmShowStatus(hStatus, currentDir);
					break;
				}
			}
			switch(cmd) {
			case 1200:          // 拖进来的目录：导航过去
				if (g_openDirPath[0]) {
					strcpy(currentDir, g_openDirPath);
					g_openDirPath[0] = 0;
					FileManFillDir(hList2, currentDir);
					FmShowStatus(hStatus, currentDir);
				}
				break;
			case 100:
				FileManOpenSelected(hWnd, hList2, hStatus, currentDir);
				break;
			case 101:
				FileManFillDir(hList2, currentDir);
				FmShowStatus(hStatus, currentDir);
				break;
			case 110:
				FileManNewFolder(hWnd, hList2, hStatus, currentDir);
				break;
			case 111:
				FileManNewSourceFile(hWnd, hList2, hStatus, currentDir, ".cpp", "新建文件.cpp", "新建 C++ 源文件");
				break;
			case 112:
				FileManNewSourceFile(hWnd, hList2, hStatus, currentDir, ".py", "新建文件.py", "新建 Python 源文件");
				break;
			case 102:
				DestroyWindow(hWnd);
				break;
			case 200:
				SetWindowText(hStatus, "详细信息视图");
				break;
			case 201:
				SetWindowText(hStatus, "列表视图");
				break;
			case 120: case 121: {
				std::vector<std::string> sel;
				FmCollectSelected(hList2, sel);
				if (sel.empty()) {
					SetWindowText(hStatus, "请先选中文件");
					break;
				}
				g_fmClip = sel;
				g_fmClipCut = (cmd == 121);
				char msg[160];
				sprintf(msg, "%s了 %d 项，可到目标目录粘贴", g_fmClipCut ? "剪切" : "复制", (int)sel.size());
				SetWindowText(hStatus, msg);
				break;
			}
			case 122:
				FmPaste(hWnd, currentDir);
				FileManFillDir(hList2, currentDir);
				FmShowStatus(hStatus, currentDir);
				break;
			case 123: {
				std::vector<std::string> sel;
				FmCollectSelected(hList2, sel);
				if (sel.empty()) break;
				char msg[256];
				sprintf(msg, "确定要把这 %d 项移入回收站吗？（在回收站里再删才是永久删除）", (int)sel.size());
				if (MessageBoxA(hWnd, msg, "移入回收站", MB_YESNO | MB_ICONWARNING) == IDYES) {
					for (size_t i = 0; i < sel.size(); i++) FmSendToBin(sel[i].c_str());
					FileManFillDir(hList2, currentDir);
					SetWindowText(hStatus, "已移入回收站");
				}
				break;
			}
			case 124: {
				LRESULT sel = SendMessage(hList2, LB_GETCURSEL, 0, 0);
				if (sel == LB_ERR || (size_t)sel >= g_filemanItems.size()) break;
				const char* src = g_filemanItems[sel].c_str();
				const char* base = strrchr(src, '\\');
				base = base ? base + 1 : src;
				if (!InputDlgAsk(hWnd, "重命名", base)) break;
				if (!FileManValidName(g_inputResult)) {
					MessageBoxA(hWnd, "名称包含非法字符或为空！", "错误", MB_OK | MB_ICONERROR);
					break;
				}
				char dst[MAX_PATH * 2];
				sprintf(dst, "%s\\%s", currentDir, g_inputResult);
				if (MoveFileA(src, dst)) {
					FileManFillDir(hList2, currentDir);
					SetWindowText(hStatus, dst);
				} else {
					MessageBoxA(hWnd, "重命名失败（目标可能已存在）", "错误", MB_OK | MB_ICONERROR);
				}
				break;
			}
			case 125: {
				LRESULT sel = SendMessage(hList2, LB_GETCURSEL, 0, 0);
				if (sel == LB_ERR || (size_t)sel >= g_filemanItems.size()) break;
				const char* p = g_filemanItems[sel].c_str();
				WIN32_FIND_DATAA fd;
				HANDLE h = FindFirstFileA(p, &fd);
				char info[512];
				if (h != INVALID_HANDLE_VALUE) {
					FindClose(h);
					SYSTEMTIME st;
					FileTimeToSystemTime(&fd.ftLastWriteTime, &st);
					sprintf(info, "名称：%s\r\n类型：%s\r\n大小：%lu 字节\r\n修改时间：%04d-%02d-%02d %02d:%02d",
							fd.cFileName,
							(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? "文件夹" : "文件",
							(unsigned long)fd.nFileSizeLow,
							st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
				} else {
					sprintf(info, "无法读取属性：%s", p);
				}
				MessageBoxA(hWnd, info, "属性", MB_OK | MB_ICONINFORMATION);
				break;
			}
			case 126: {
				int n = (int)SendMessage(hList2, LB_GETCOUNT, 0, 0);
				for (int i = 0; i < n; i++) SendMessage(hList2, LB_SETSEL, TRUE, i);
				SetWindowText(hStatus, "已全选");
				break;
			}
			}
			break;
		}
		
		case WM_DESTROY: {
			for (auto it = g_appWindows.begin(); it != g_appWindows.end(); ++it) {
				if (*it == hWnd) { g_appWindows.erase(it); break; }
			}
			break;
		}
		
		case WM_NCDESTROY:
			FmFree(hWnd);   // 关掉这个文件管理器就释放它自己那份状态
			break;
	default:
		return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// ======================== 写字板 ========================
// ======================== 写字板（Markdown 编辑器） ========================
struct MdFmt {
	int start;
	int len;
	int heightTwips;
	bool bold;
	COLORREF color;
	bool code;
};

static void MdPushFmt(std::vector<MdFmt>& fmts, int start, int len, int h, bool bold, COLORREF c, bool code) {
	if (len <= 0) return;
	MdFmt f;
	f.start = start; f.len = len; f.heightTwips = h; f.bold = bold; f.color = c; f.code = code;
	fmts.push_back(f);
}

static void MdProcessLine(std::string& plain, std::vector<MdFmt>& fmts, const std::string& raw) {
	int height = 220;
	bool bold = false;
	COLORREF color = RGB(30, 30, 30);
	std::string content = raw;
	if (raw.size() >= 2 && raw.compare(0, 2, "# ") == 0) { content = raw.substr(2); height = 460; bold = true; color = RGB(0, 0, 120); }
	else if (raw.size() >= 3 && raw.compare(0, 3, "## ") == 0) { content = raw.substr(3); height = 360; bold = true; color = RGB(0, 0, 120); }
	else if (raw.size() >= 4 && raw.compare(0, 4, "### ") == 0) { content = raw.substr(4); height = 300; bold = true; color = RGB(0, 0, 120); }
	else if (raw.size() >= 2 && (raw.compare(0, 2, "- ") == 0 || raw.compare(0, 2, "* ") == 0)) { content = "  * " + raw.substr(2); color = RGB(40, 40, 40); }
	else if (raw.size() >= 2 && raw.compare(0, 2, "> ") == 0) { content = raw.substr(2); color = RGB(100, 100, 100); }
	else if (raw.size() >= 3 && raw.compare(0, 3, "---") == 0) { content = std::string(60, '-'); color = RGB(150, 150, 150); }
	
	// #15 插入对象 / 图片在预览里的表现：链接显示为蓝色文本，图片显示为蓝色占位行
	bool linkLine = false;
	if (content.size() > 3 && content.compare(0, 2, "![") == 0) {
		size_t close = content.find(']');
		size_t lp = content.find('(', close == std::string::npos ? 0 : close);
		if (close != std::string::npos && lp != std::string::npos) {
			std::string p = content.substr(lp + 1);
			if (!p.empty() && p[p.size() - 1] == ')') p.erase(p.size() - 1);
			const char* sl = strrchr(p.c_str(), '/');
			std::string name = sl ? sl + 1 : p;
			if (name.empty()) name = p;
			content = "■ 图片：" + name;
			color = RGB(0, 0, 150);
			linkLine = true;
		}
	} else if (content.size() > 3 && content[0] == '[') {
		size_t close = content.find(']');
		size_t lp = content.find('(', close == std::string::npos ? 0 : close);
		if (close != std::string::npos && lp != std::string::npos && lp > close) {
			std::string label = content.substr(1, close - 1);
			content = label;
			color = RGB(0, 0, 150);
			linkLine = true;
		}
	}
	int lineStart = (int)plain.size();
	std::vector<MdFmt> inlineFmts;   // 行内片段先收集，整行样式后应用
	size_t i = 0;
	while (i < content.size()) {
		if (content[i] == '*' && i + 1 < content.size() && content[i + 1] == '*') {
			size_t endp = content.find("**", i + 2);
			if (endp != std::string::npos) {
				std::string t = content.substr(i + 2, endp - i - 2);
				MdPushFmt(inlineFmts, (int)plain.size(), (int)t.size(), height, true, color, false);
				plain += t;
				i = endp + 2;
				continue;
			}
		}
		if (content[i] == '`') {
			size_t endp = content.find("`", i + 1);
			if (endp != std::string::npos) {
				std::string t = content.substr(i + 1, endp - i - 1);
				MdPushFmt(inlineFmts, (int)plain.size(), (int)t.size(), 200, false, RGB(160, 40, 40), true);
				plain += t;
				i = endp + 1;
				continue;
			}
		}
		plain += content[i];
		i++;
	}
	int lineLen = (int)plain.size() - lineStart;
	if (bold || height != 220 || color != RGB(30, 30, 30) || linkLine)
		MdPushFmt(fmts, lineStart, lineLen, height, bold, color, false);  // 整行样式在前
	for (size_t k = 0; k < inlineFmts.size(); k++) fmts.push_back(inlineFmts[k]);  // 行内样式覆盖整行
	plain += "\r\n";
}

static void MdBuildPlain(std::string& plain, std::vector<MdFmt>& fmts, const std::string& md) {
	plain.clear();
	fmts.clear();
	size_t p = 0;
	bool inCode = false;
	while (p <= md.size()) {
		size_t e = md.find('\n', p);
		std::string raw = (e == std::string::npos) ? md.substr(p) : md.substr(p, e - p);
		if (!raw.empty() && raw[raw.size() - 1] == '\r') raw.erase(raw.size() - 1);
		if (e == std::string::npos) p = md.size() + 1; else p = e + 1;
		
		if (raw.size() >= 3 && raw.compare(0, 3, "```") == 0) { inCode = !inCode; continue; }
		if (inCode) {
			MdPushFmt(fmts, (int)plain.size(), (int)raw.size(), 200, false, RGB(60, 60, 60), true);
			plain += raw;
			plain += "\r\n";
			continue;
		}
		if (raw.empty()) { plain += "\r\n"; continue; }
		MdProcessLine(plain, fmts, raw);
	}
}

// ---------- 写字板多文档（标签页） ----------
struct WrDoc {
	std::string md;
	std::string name;
	bool mod;
};
static std::vector<WrDoc> g_wrDocs;
static int g_wrActive = 0;
static HWND g_wrTab = NULL;

// #14 写字板标尺与页眉页脚；#13 预览段落对齐
static bool g_wrRuler = true;
static char g_wrHeader[160] = "";       // 支持 &f 文件名 &p 页码 &d 日期 &t 时间
static char g_wrFooter[160] = "";
static int g_wrAlign = 0;               // 0 左 1 中 2 右 3 两端
// #13 行距 / 首行缩进 / 制表位
static int g_wrLineSpac = 0;            // 0 单倍 1 1.5 倍 2 双倍
static int g_wrFirstIndent = 0;         // 首行缩进（twips）
static char g_wrTabs[160] = "1.0,2.0,3.0";   // 制表位（厘米，逗号分隔）
// #14 纸张 / 方向 / 页边距
static char g_wrPaper[16] = "A4";       // A4 / Letter
static int g_wrOrient = 0;              // 0 纵向 1 横向
static char g_wrMargins[64] = "2.5,2.5,2.5,2.5";  // 左,右,上,下（厘米）

static int WrTopOffset() { return g_wrRuler ? 52 : 28; }

static void WrRefreshTabs(HWND hWnd) {
	(void)hWnd;
	if (!g_wrTab) return;
	// 跟“当前文档”对齐，别回填空标签的旧值：新建标签后标签条会停在上一页，
	// 用户点同一个标签也不再触发 TCN_SELCHANGE，看起来像“点标签不切换”。
	int cur = g_wrActive;
	SendMessageA(g_wrTab, TCM_DELETEALLITEMS, 0, 0);
	for (size_t i = 0; i < g_wrDocs.size(); i++) {
		std::string nm = g_wrDocs[i].name.empty() ? "无标题" : g_wrDocs[i].name;
		size_t slash = nm.find_last_of("\\/");
		if (slash != std::string::npos && slash + 1 < nm.size()) nm = nm.substr(slash + 1);
		char label[300];
		sprintf(label, "%d. %s%s", (int)i + 1, nm.c_str(), g_wrDocs[i].mod ? " *" : "");
		TCITEMA it = {};
		it.mask = TCIF_TEXT;
		it.pszText = label;
		SendMessageA(g_wrTab, TCM_INSERTITEM, (WPARAM)i, (LPARAM)&it);
	}
	if (cur >= 0 && cur < (int)g_wrDocs.size())
		SendMessageA(g_wrTab, TCM_SETCURSEL, cur, 0);
}

// Markdown 样式 → RTF（标题字号/加粗都保留），供写字板复制带格式文本使用
static std::string MakeRtfRuns(const std::string& plain, const std::vector<MdFmt>& fmts) {
	struct St { bool bold; int h; };
	std::vector<St> st(plain.size());
	for (size_t i = 0; i < st.size(); i++) { st[i].bold = false; st[i].h = 220; }
	for (size_t k = 0; k < fmts.size(); k++) {
		int s = fmts[k].start, e = fmts[k].start + fmts[k].len;
		if (s < 0) s = 0;
		if (e > (int)plain.size()) e = (int)plain.size();
		for (int i = s; i < e; i++) { st[i].bold = fmts[k].bold; if (fmts[k].heightTwips > 0) st[i].h = fmts[k].heightTwips; }
	}
	std::string r = "{\\rtf1\\ansi\\ansicpg936\\deff0{\\fonttbl{\\f0\\fmodern Consolas;}}\r\n\\viewkind4\\uc1";
	size_t i = 0;
	while (i < plain.size()) {
		size_t j = i;
		while (j < plain.size() && st[j].bold == st[i].bold && st[j].h == st[i].h) j++;
		std::string seg = plain.substr(i, j - i);
		r += "\\pard";
		if (st[i].bold) r += "\\b";
		char sz[64];
		sprintf(sz, "\\f0\\fs%d ", st[i].h);
		r += sz;
		r += RtfEscape(seg);
		i = j;
	}
	r += "\\par}\r\n";
	return r;
}

typedef struct { std::string* out; } RtfStreamCtx;
static DWORD CALLBACK RtfStreamOut(DWORD_PTR cookie, LPBYTE buf, LONG cb, LONG* pcb) {
	RtfStreamCtx* c = (RtfStreamCtx*)cookie;
	if (c && c->out && buf && cb > 0) c->out->append((char*)buf, (size_t)cb);
	if (pcb) *pcb = cb;
	return 0;
}
static std::string RichEditStreamOut(HWND hRich, DWORD sf) {
	std::string out;
	RtfStreamCtx c;
	c.out = &out;
	EDITSTREAM es = {};
	es.dwCookie = (DWORD_PTR)&c;
	es.pfnCallback = RtfStreamOut;
	SendMessageA(hRich, EM_STREAMOUT, sf, (LPARAM)&es);
	return out;
}

LRESULT CALLBACK WriteWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	static HWND hEdit = NULL;
	static HWND hView = NULL;
	static char fileName[MAX_PATH] = "";
	static bool isModified = false;
	static bool previewMode = false;
	
	auto GetEditText = [&]() -> std::string {
		int len = GetWindowTextLengthA(hEdit) + 1;
		std::string text;
		text.resize(len > 1 ? len : 1);
		if (len > 1) GetWindowTextA(hEdit, &text[0], len);
		text.resize(strlen(text.c_str()));
		return text;
	};
	
	auto SetDocTitle = [&]() {
		char t[400];
		if (fileName[0]) sprintf(t, "写字板(Markdown) - %s", fileName);
		else sprintf(t, "写字板(Markdown) - 无标题");
		char t2[480];
		sprintf(t2, "%s [%d/%d 个文档]", t, (int)g_wrDocs.size() ? g_wrActive + 1 : 0, (int)g_wrDocs.size());
		SetWindowTextA(hWnd, t2);
		RedrawWindow(hWnd, NULL, NULL, RDW_INVALIDATE | RDW_FRAME | RDW_UPDATENOW);
	};
	
	auto ApplyPreview = [&]() {
		std::string md = GetEditText();
		std::string plain;
		std::vector<MdFmt> fmts;
		MdBuildPlain(plain, fmts, md);
		SetWindowTextA(hView, plain.c_str());
		for (size_t i = 0; i < fmts.size(); i++) {
			MdFmt& f = fmts[i];
			SendMessageA(hView, EM_SETSEL, (WPARAM)f.start, (LPARAM)(f.start + f.len));
			CHARFORMAT2A cf = {};
			cf.cbSize = sizeof(cf);
			cf.dwMask = CFM_COLOR | CFM_BOLD;
			cf.dwEffects = f.bold ? CFE_BOLD : 0;
			cf.crTextColor = f.color;
			if (f.heightTwips > 0) { cf.dwMask |= CFM_SIZE; cf.yHeight = f.heightTwips; }
			if (f.code) { cf.dwMask |= CFM_FACE; strcpy(cf.szFaceName, "Consolas"); }
			SendMessageA(hView, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);
		}
		SendMessageA(hView, EM_SETSEL, 0, 0);
		// #13 段落对齐 + 行距 + 首行缩进 + 制表位（预览里生效，刷新渲染后仍保持）
		PARAFORMAT2 pf = {};
		pf.cbSize = sizeof(pf);
		pf.dwMask = PFM_ALIGNMENT | PFM_LINESPACING | PFM_OFFSET;
		pf.wAlignment = g_wrAlign == 1 ? PFA_CENTER : (g_wrAlign == 2 ? PFA_RIGHT :
					   (g_wrAlign == 3 ? PFA_JUSTIFY : PFA_LEFT));
		pf.bLineSpacingRule = (BYTE)g_wrLineSpac;      // 0 单倍 / 1 1.5 倍 / 2 双倍
		pf.dyLineSpacing = 0;
		pf.dxOffset = g_wrFirstIndent;                 // >0 = 首行向右缩进
		SendMessageA(hView, EM_SETSEL, 0, -1);
		SendMessageA(hView, EM_SETPARAFORMAT, 0, (LPARAM)&pf);
		SendMessageA(hView, EM_SETSEL, 0, 0);
		// 制表位：把 "1.0,2.0,3.0"（厘米）换成 twips 数组后交给 EM_SETTABSTOPS
		{
			int tabs[16], n = 0;
			const char* p = g_wrTabs;
			while (*p && n < 16) {
				while (*p == ' ' || *p == ',') p++;
				if (!*p) break;
				double v = atof(p);
				if (v > 0.2 && v < 40.0) tabs[n++] = (int)(v * 567.0);
				while (*p && *p != ',') p++;
			}
			if (n > 0) SendMessageA(hView, EM_SETTABSTOPS, (WPARAM)n, (LPARAM)tabs);
		}
	};
	
	auto LoadMdFile = [&](const char* path) -> bool {
		FILE* f = fopen(path, "rb");
		if (!f) return false;
		std::string content;
		char chunk[4097];
		size_t n;
		while ((n = fread(chunk, 1, 4096, f)) > 0) { chunk[n] = 0; content += chunk; }
		fclose(f);
		// 自动识别 UTF-8（含 BOM）并转 GBK 显示，避免打开常见 md 文件乱码
		bool utf8 = false;
		if (content.size() >= 3 && (unsigned char)content[0] == 0xEF &&
			(unsigned char)content[1] == 0xBB && (unsigned char)content[2] == 0xBF) {
			content = content.substr(3);
			utf8 = true;
		} else {
			size_t i = 0;
			bool multi = false, ok = true;
			while (i < content.size()) {
				unsigned char c = (unsigned char)content[i];
				if (c < 0x80) { i++; continue; }
				int extra = ((c & 0xE0) == 0xC0) ? 1 : ((c & 0xF0) == 0xE0) ? 2 : ((c & 0xF8) == 0xF0) ? 3 : -1;
				if (extra < 0 || i + (size_t)extra >= content.size()) { ok = false; break; }
				for (int k = 1; k <= extra; k++)
					if (((unsigned char)content[i + k] & 0xC0) != 0x80) { ok = false; break; }
				if (!ok) break;
				multi = true;
				i += extra + 1;
			}
			utf8 = ok && multi;
		}
		if (utf8) {
			int wlen = MultiByteToWideChar(CP_UTF8, 0, content.c_str(), (int)content.size(), NULL, 0);
			if (wlen > 0) {
				std::wstring w;
				w.resize(wlen);
				MultiByteToWideChar(CP_UTF8, 0, content.c_str(), (int)content.size(), &w[0], wlen);
				int glen = WideCharToMultiByte(936, 0, w.c_str(), wlen, NULL, 0, NULL, NULL);
				if (glen > 0) {
					std::string g;
					g.resize(glen);
					WideCharToMultiByte(936, 0, w.c_str(), wlen, &g[0], glen, NULL, NULL);
					content = g;
				}
			}
		}
		SetWindowTextA(hEdit, content.c_str());
		strcpy(fileName, path);
		isModified = false;
		SetDocTitle();
		if (previewMode) ApplyPreview();
		return true;
	};
	
	auto SaveMdFile = [&](const char* path) -> bool {
		FILE* f = fopen(path, "wb");
		if (!f) return false;
		std::string text = GetEditText();
		// 存为 UTF-8，方便在 VS Code / 记事本 / GitHub 里继续用
		std::string out = text;
		int wlen = MultiByteToWideChar(936, 0, text.c_str(), (int)text.size(), NULL, 0);
		if (wlen > 0) {
			std::wstring w;
			w.resize(wlen);
			MultiByteToWideChar(936, 0, text.c_str(), (int)text.size(), &w[0], wlen);
			int ulen = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), wlen, NULL, 0, NULL, NULL);
			if (ulen > 0) {
				out.resize(ulen);
				WideCharToMultiByte(CP_UTF8, 0, w.c_str(), wlen, &out[0], ulen, NULL, NULL);
				out.resize(strlen(out.c_str()));
			}
		}
		fwrite(out.c_str(), 1, out.size(), f);
		fclose(f);
		strcpy(fileName, path);
		isModified = false;
		SetDocTitle();
		return true;
	};
	
	switch (msg) {
		case WM_CREATE: {
		HMENU hMenu = CreateMenu();
		HMENU hFileMenu = CreatePopupMenu();
		HMENU hViewMenu = CreatePopupMenu();
		HMENU hHelpMenu = CreatePopupMenu();
		
		AppendMenu(hFileMenu, MF_STRING, 1001, "新建标签页");
		AppendMenu(hFileMenu, MF_STRING, 1002, "打开 Markdown...");
		AppendMenu(hFileMenu, MF_STRING, 1010, "关闭当前标签页");
		AppendMenu(hFileMenu, MF_STRING, 1003, "保存");
		AppendMenu(hFileMenu, MF_STRING, 1004, "另存为...");
		AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hFileMenu, MF_STRING, 1012, "页面设置（页眉/页脚）...");
		AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hFileMenu, MF_STRING, 1007, "打印...");
		AppendMenu(hFileMenu, MF_STRING, 1008, "打印预览...");
		AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hFileMenu, MF_STRING, 1009, "导出 HTML...");
		AppendMenu(hFileMenu, MF_STRING, 1011, "导出 PDF...");
		AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hFileMenu, MF_STRING, 1005, "退出");
		
		AppendMenu(hViewMenu, MF_STRING, 2001, "编辑模式");
		AppendMenu(hViewMenu, MF_STRING, 2002, "预览模式（渲染 Markdown）");
		AppendMenu(hViewMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hViewMenu, MF_STRING, 2003, "显示标尺");
		if (g_wrRuler) CheckMenuItem(hViewMenu, 2003, MF_BYCOMMAND | MF_CHECKED);
		AppendMenu(hViewMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hViewMenu, MF_STRING, 2010, "段落：左对齐");
		AppendMenu(hViewMenu, MF_STRING, 2011, "段落：居中");
		AppendMenu(hViewMenu, MF_STRING, 2012, "段落：右对齐");
		AppendMenu(hViewMenu, MF_STRING, 2013, "段落：两端对齐");
		AppendMenu(hViewMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hViewMenu, MF_STRING, 2020, "行距：单倍");
		AppendMenu(hViewMenu, MF_STRING, 2021, "行距：1.5 倍");
		AppendMenu(hViewMenu, MF_STRING, 2022, "行距：双倍");
		AppendMenu(hViewMenu, MF_STRING, 2023, "首行缩进 2 字符");
		AppendMenu(hViewMenu, MF_STRING, 2024, "制表位...");
		AppendMenu(hViewMenu, MF_STRING, 2025, "恢复默认段落格式");
		
		HMENU hEditMenu2 = CreatePopupMenu();
		AppendMenu(hEditMenu2, MF_STRING, 1101, "复制（保留样式）");
		AppendMenu(hEditMenu2, MF_STRING, 1102, "粘贴");
		AppendMenu(hEditMenu2, MF_SEPARATOR, 0, NULL);
		AppendMenu(hEditMenu2, MF_STRING, 1103, "剪贴板里有什么？");
		AppendMenu(hEditMenu2, MF_SEPARATOR, 0, NULL);
		AppendMenu(hEditMenu2, MF_STRING, 1104, "插入对象...（文件）");
		
		AppendMenu(hHelpMenu, MF_STRING, 3001, "Markdown 语法提示");
		AppendMenu(hHelpMenu, MF_STRING, 3002, "关于写字板");
		
		AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFileMenu, "文件");
		AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hEditMenu2, "编辑");
		AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hViewMenu, "视图");
		AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hHelpMenu, "帮助");
		SetMenu(hWnd, hMenu);
		
		RECT rect;
		GetClientRect(hWnd, &rect);
		hEdit = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "",
							   WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL |
							   WS_HSCROLL | ES_NOHIDESEL | ES_WANTRETURN,
							   0, 0, rect.right, rect.bottom, hWnd, (HMENU)300, g_hInst, NULL);
		{
			// #29 GDI RAII：字体做成进程级缓存，开 30 个写字板窗口也只占一个字体对象
			static HFONT s_editFont = NULL;
			if (!s_editFont)
				s_editFont = CreateFont(17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
										DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
										CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
										FIXED_PITCH | FF_MODERN, "Consolas");
			SendMessage(hEdit, WM_SETFONT, (WPARAM)s_editFont, TRUE);
		}
		
		hView = CreateWindowEx(WS_EX_CLIENTEDGE, "RichEdit20A", "",
							   WS_CHILD | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL |
							   ES_READONLY | ES_NOHIDESEL,
							   0, 0, rect.right, rect.bottom, hWnd, (HMENU)301, g_hInst, NULL);
		
		g_wrRuler = IniGetInt("write", "Ruler", 1) != 0;
		IniGetStr("write", "Header", "", g_wrHeader, sizeof(g_wrHeader));
		IniGetStr("write", "Footer", "", g_wrFooter, sizeof(g_wrFooter));
		g_wrAlign = 0;              // 对齐是每篇文档的临时状态，不跨窗口继承
		g_wrLineSpac = IniGetInt("write", "LineSpac", 0);
		g_wrFirstIndent = IniGetInt("write", "FirstIndent", 0);
		IniGetStr("write", "Tabs", "1.0,2.0,3.0", g_wrTabs, sizeof(g_wrTabs));
		IniGetStr("write", "Paper", "A4", g_wrPaper, sizeof(g_wrPaper));
		g_wrOrient = IniGetInt("write", "Orient", 0);
		IniGetStr("write", "Margins", "2.5,2.5,2.5,2.5", g_wrMargins, sizeof(g_wrMargins));
		SetDocTitle();
		// 关联双击 / 拖放带过来的 Markdown 文件
		if (g_openWritePath[0]) {
			std::string p = g_openWritePath;
			g_openWritePath[0] = 0;
			LoadMdFile(p.c_str());
		}
		// 标签页容器（多文档）
		g_wrTab = CreateWindowExA(0, "SysTabControl32", "",
								  WS_CHILD | WS_VISIBLE | TCS_FOCUSNEVER | TCS_HOTTRACK,
								  0, 0, 100, 28, hWnd, (HMENU)310, g_hInst, NULL);
		SendMessageA(g_wrTab, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
		g_wrDocs.clear();
		{
			WrDoc d;
			d.md = GetEditText();
			d.name = fileName;
			d.mod = false;
			g_wrDocs.push_back(d);
		}
		g_wrActive = 0;
		SendMessageA(g_wrTab, TCM_SETCURSEL, 0, 0);
		WrRefreshTabs(hWnd);
		SetDocTitle();
		break;
	}
		
		case WM_NOTIFY: {
			LPNMHDR nh = (LPNMHDR)lParam;
			if (nh && nh->hwndFrom == g_wrTab && nh->code == TCN_SELCHANGE) {
				int idx = (int)SendMessageA(g_wrTab, TCM_GETCURSEL, 0, 0);
				if (idx >= 0 && idx < (int)g_wrDocs.size() && idx != g_wrActive) {
					// 先存当前文档
					g_wrDocs[g_wrActive].md = GetEditText();
					g_wrDocs[g_wrActive].name = fileName;
					g_wrDocs[g_wrActive].mod = isModified;
					g_wrActive = idx;
					SetWindowTextA(hEdit, g_wrDocs[idx].md.c_str());
					strcpy(fileName, g_wrDocs[idx].name.c_str());
					isModified = g_wrDocs[idx].mod;
					if (previewMode) ApplyPreview();
					SetDocTitle();
					WrRefreshTabs(hWnd);
				}
			}
			break;
		}
		
		case WM_SIZE: {
			RECT rect;
			GetClientRect(hWnd, &rect);
			if (g_wrTab) MoveWindow(g_wrTab, 0, 0, rect.right, 28, TRUE);
			int top = WrTopOffset();
			if (hEdit) MoveWindow(hEdit, 0, top, rect.right, rect.bottom - top, TRUE);
			if (hView) MoveWindow(hView, 0, top, rect.right, rect.bottom - top, TRUE);
			break;
		}
		case WM_PAINT: {
			// #14 标尺条：厘米刻度 + 左右页边距标记，窗口变宽自动重排
			PAINTSTRUCT ps;
			HDC dc = BeginPaint(hWnd, &ps);
			if (g_wrRuler) {
				RECT cr;
				GetClientRect(hWnd, &cr);
				int top = 28, hgt = 24;
				RECT bar = { 0, top, cr.right, top + hgt };
				HBRUSH bb = CreateSolidBrush(RGB(0xC0, 0xC0, 0xC0));
				FillRect(dc, &bar, bb);
				DeleteObject(bb);
				Draw3DRect(dc, &bar, false);
				// 页边距区域按页面设置里的左右边距（厘米）压暗
				int dpi0 = GetDeviceCaps(dc, LOGPIXELSX);
				double mlp = 2.5, mrp = 2.5;
				sscanf(g_wrMargins, "%lf,%lf", &mlp, &mrp);
				int m = (int)(mlp * dpi0 / 2.54);
				int m2 = (int)(mrp * dpi0 / 2.54);
				if (m < 20) m = 20;
				if (m2 < 20) m2 = 20;
				RECT lm = { 0, top, m, top + hgt }, rm = { cr.right - m2, top, cr.right, top + hgt };
				HBRUSH mb = CreateSolidBrush(RGB(170, 170, 170));
				FillRect(dc, &lm, mb);
				FillRect(dc, &rm, mb);
				DeleteObject(mb);
				SetBkMode(dc, TRANSPARENT);
				SetTextColor(dc, RGB(0, 0, 0));
				HPEN tp = CreatePen(PS_SOLID, 1, RGB(80, 80, 80));
				HGDIOBJ op = SelectObject(dc, tp);
				int dpi = GetDeviceCaps(dc, LOGPIXELSX);
				int cm = MulDiv(dpi, 10, 254) * 10;   // 1cm 像素
				for (int x = m, k = 0; x < cr.right - m2; x += cm, k++) {
					MoveToEx(dc, x, top + 4, NULL);
					LineTo(dc, x, top + (k % 5 == 0 ? hgt - 2 : hgt - 6));
					if (k % 5 == 0) {
						char num[8];
						sprintf(num, "%d", k);
						TextOutA(dc, x + 2, top + 2, num, (int)strlen(num));
					}
				}
				// 半厘米小刻度
				for (int x = m; x < cr.right - m2; x += cm / 2) {
					MoveToEx(dc, x, top + hgt - 4, NULL);
					LineTo(dc, x, top + hgt - 2);
				}
				SelectObject(dc, op);
				DeleteObject(tp);
			}
			EndPaint(hWnd, &ps);
			return 0;
		}
		
		case WM_COMMAND: {
			int cmd = LOWORD(wParam);
			int notif = HIWORD(wParam);
			if (cmd == 300 && notif == EN_CHANGE) { isModified = true; break; }
			if (cmd == 1010) {       // 关闭当前标签
				if (g_wrDocs.size() <= 1) {
					SetWindowTextA(hEdit, "");
					fileName[0] = 0;
					isModified = false;
					g_wrDocs[0].name.clear();
					g_wrDocs[0].mod = false;
					g_wrDocs[0].md.clear();
				} else {
					g_wrDocs.erase(g_wrDocs.begin() + g_wrActive);
					if (g_wrActive >= (int)g_wrDocs.size()) g_wrActive = (int)g_wrDocs.size() - 1;
					SetWindowTextA(hEdit, g_wrDocs[g_wrActive].md.c_str());
					strcpy(fileName, g_wrDocs[g_wrActive].name.c_str());
					isModified = g_wrDocs[g_wrActive].mod;
				}
				if (previewMode) ApplyPreview();
				SendMessageA(g_wrTab, TCM_SETCURSEL, g_wrActive, 0);
				WrRefreshTabs(hWnd);
				SetDocTitle();
				break;
			}
			switch (cmd) {
			case 1001: {         // 新建标签页
				g_wrDocs[g_wrActive].md = GetEditText();
				g_wrDocs[g_wrActive].name = fileName;
				g_wrDocs[g_wrActive].mod = isModified;
				WrDoc d;
				d.mod = false;
				g_wrDocs.push_back(d);
				g_wrActive = (int)g_wrDocs.size() - 1;
				SetWindowTextA(hEdit, "");
				fileName[0] = 0;
				isModified = false;
				if (previewMode) ApplyPreview();
				SendMessageA(g_wrTab, TCM_SETCURSEL, g_wrActive, 0);
				WrRefreshTabs(hWnd);
				SetDocTitle();
				break;
			}
			case 1002: {
				OPENFILENAME ofn = {};
				char file[MAX_PATH] = "";
				ofn.lStructSize = sizeof(OPENFILENAME);
				ofn.hwndOwner = hWnd;
				ofn.lpstrFilter = "Markdown 文件\0*.md;*.markdown\0文本文件\0*.txt\0所有文件\0*.*\0";
				ofn.lpstrFile = file;
				ofn.nMaxFile = MAX_PATH;
				ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
				if (GetOpenFileNameA(&ofn)) {     // 打开也开新标签
					g_wrDocs[g_wrActive].md = GetEditText();
					g_wrDocs[g_wrActive].name = fileName;
					g_wrDocs[g_wrActive].mod = isModified;
					WrDoc d;
					d.mod = false;
					g_wrDocs.push_back(d);
					g_wrActive = (int)g_wrDocs.size() - 1;
					SetWindowTextA(hEdit, "");
					fileName[0] = 0;
					isModified = false;
					LoadMdFile(file);
					g_wrDocs[g_wrActive].name = fileName;
					g_wrDocs[g_wrActive].mod = isModified;
					g_wrDocs[g_wrActive].md = GetEditText();
					SendMessageA(g_wrTab, TCM_SETCURSEL, g_wrActive, 0);
					WrRefreshTabs(hWnd);
				}
				break;
			}
			case 1003:
				if (fileName[0] == 0) {
					SendMessage(hWnd, WM_COMMAND, 1004, 0);
				} else {
					SaveMdFile(fileName);
					g_wrDocs[g_wrActive].name = fileName;
					g_wrDocs[g_wrActive].mod = isModified;
					WrRefreshTabs(hWnd);
				}
				break;
			case 1004: {
				OPENFILENAME ofn = {};
				char file[MAX_PATH] = "";
				if (fileName[0]) strcpy(file, fileName);
				ofn.lStructSize = sizeof(OPENFILENAME);
				ofn.hwndOwner = hWnd;
				ofn.lpstrFilter = "Markdown 文件\0*.md\0所有文件\0*.*\0";
				ofn.lpstrFile = file;
				ofn.nMaxFile = MAX_PATH;
				ofn.lpstrDefExt = "md";
				ofn.Flags = OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY;
				if (GetSaveFileNameA(&ofn)) {
					SaveMdFile(file);          // SaveMdFile 里已经把 fileName / isModified 更新好了
					g_wrDocs[g_wrActive].name = fileName;
					g_wrDocs[g_wrActive].mod = isModified;
					WrRefreshTabs(hWnd);
				}
				break;
			}
			case 1005:
				DestroyWindow(hWnd);
				break;
			case 1007: {          // 打印
				std::string text = GetEditText();
				PrintDocToPrn(hWnd, "写字板", text.c_str(), fileName);
				break;
			}
			case 1008: {          // 打印预览
				std::string text = GetEditText();
				PrintPreviewOpen(hWnd, "写字板", text.c_str(), fileName);
				break;
			}
			case 1009: {          // 导出 HTML
				std::string raw = GetEditText();
				OPENFILENAME ofn = {};
				char file[MAX_PATH];
				if (fileName[0]) {
					strcpy(file, fileName);
					char* dot = strrchr(file, '.');
					if (dot) strcpy(dot, ".html");
					else strcat(file, ".html");
				} else strcpy(file, "document.html");
				ofn.lStructSize = sizeof(OPENFILENAME);
				ofn.hwndOwner = hWnd;
				ofn.lpstrFilter = "网页文件\0*.html;*.htm\0";
				ofn.lpstrFile = file;
				ofn.nMaxFile = MAX_PATH;
				ofn.lpstrDefExt = "html";
				ofn.Flags = OFN_OVERWRITEPROMPT;
				if (GetSaveFileNameA(&ofn)) {
					char title[128] = "文档";
					if (fileName[0]) {
						strcpy(title, fileName);
						char* dot = strrchr(title, '.');
						if (dot) *dot = 0;
					}
					std::string html = IEMdToHtml(raw, title);
					FILE* fp = fopen(file, "wb");
					if (fp) {
						if (!html.empty()) fwrite(html.data(), 1, html.size(), fp);
						fclose(fp);
						char msg[300];
						sprintf(msg, "已导出网页：%s", file);
						MessageBoxA(hWnd, msg, "写字板", MB_OK);
					} else MessageBoxA(hWnd, "写文件失败。", "写字板", MB_ICONHAND);
				}
				break;
			}
			case 1011: {          // 导出 PDF
				std::string raw = GetEditText();
				OPENFILENAME ofn = {};
				char file[MAX_PATH];
				if (fileName[0]) {
					strcpy(file, fileName);
					char* dot = strrchr(file, '.');
					if (dot) strcpy(dot, ".pdf");
					else strcat(file, ".pdf");
				} else strcpy(file, "document.pdf");
				ofn.lStructSize = sizeof(OPENFILENAME);
				ofn.hwndOwner = hWnd;
				ofn.lpstrFilter = "PDF 文件\0*.pdf\0";
				ofn.lpstrFile = file;
				ofn.nMaxFile = MAX_PATH;
				ofn.lpstrDefExt = "pdf";
				ofn.Flags = OFN_OVERWRITEPROMPT;
				if (GetSaveFileNameA(&ofn)) {
					if (WritePdfExport(file, raw)) {
						char msg[300];
						sprintf(msg, "已导出 PDF：%s", file);
						MessageBoxA(hWnd, msg, "写字板", MB_OK);
					} else MessageBoxA(hWnd, "导出 PDF 失败。", "写字板", MB_ICONHAND);
				}
				break;
			}
			case 1101: {          // 复制：把带样式的文本按 RTF/HTML/Win31Rich 一起放进剪贴板
				HWND focus = GetFocus();
				std::string plain, rtf;
				if (focus == hView) {
					plain = RichEditStreamOut(hView, SF_TEXT);
					rtf = RichEditStreamOut(hView, SF_RTF);
					if (rtf.empty() || rtf.find("\\rtf1") == std::string::npos)
						rtf = MakeRtf(plain, false, "Consolas", 9);
				} else {
					std::string md = GetEditText();
					std::string rendered;
					std::vector<MdFmt> fmts;
					MdBuildPlain(rendered, fmts, md);
					plain = rendered;
					rtf = MakeRtfRuns(rendered, fmts);
				}
				std::string html = MakeHtml(plain);
				std::string rich = MakeRichPayload("Consolas", 9, false, false, RGB(0, 0, 0), plain);
				RichClipSet(hWnd, plain.c_str(), rtf.c_str(), html.c_str(), rich.c_str());
				break;
			}
			case 1102: {          // 粘贴：有 RTF 就按富文本粘进预览控件，否则走默认纯文本
				HWND target = (GetFocus() == hView) ? hView : hEdit;
				if (target == hView && IsClipboardFormatAvailable(FmtRTFId())) {
					SendMessageA(hView, WM_PASTE, 0, 0);
				} else if (target == hEdit) {
					SendMessageA(hEdit, WM_PASTE, 0, 0);
				} else {
					SendMessageA(hView, WM_PASTE, 0, 0);
				}
				if (previewMode) ApplyPreview();
				break;
			}
			case 1103: {          // 列出剪贴板里现有的格式，顺手说明富格式在不在
				std::string info = "剪贴板格式：\r\n";
				if (OpenClipboard(hWnd)) {
					UINT f = EnumClipboardFormats(0);
					while (f) {
						char nm[128];
						if (f >= 0xC000) GetClipboardFormatNameA(f, nm, sizeof(nm));
						else sprintf(nm, "标准格式 #%u", f);
						char line[256];
						sprintf(line, "  %s  (id=%u)\r\n", nm, f);
						info += line;
						f = EnumClipboardFormats(f);
					}
					CloseClipboard();
				}
				info += "\r\n富格式检查：\r\n";
				char chk[256];
				sprintf(chk, "  Rich Text Format : %s\r\n  HTML Format      : %s\r\n  Win31Rich        : %s\r\n",
						IsClipboardFormatAvailable(FmtRTFId()) ? "有" : "无",
						IsClipboardFormatAvailable(FmtHTMLId()) ? "有" : "无",
						IsClipboardFormatAvailable(FmtRichId()) ? "有" : "无");
				info += chk;
				MessageBoxA(hWnd, info.c_str(), "剪贴板内容", MB_OK);
				break;
			}
			case 1104: {          // #15 插入对象：文件复制进 OBJECTS，同时生成对象包装器的 .PKG
				char file[MAX_PATH * 2] = "";
				OPENFILENAMEA ofn;
				memset(&ofn, 0, sizeof(ofn));
				ofn.lStructSize = sizeof(ofn);
				ofn.hwndOwner = hWnd;
				ofn.lpstrFilter = "所有文件\0*.*\0图片\0*.bmp;*.png;*.jpg;*.jpeg;*.gif\0\0";
				ofn.lpstrFile = file;
				ofn.nMaxFile = sizeof(file);
				ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
				if (!GetOpenFileNameA(&ofn)) break;
				CreateDirectoryA("D:\\win3.1\\OBJECTS", NULL);
				const char* bs = strrchr(file, '\\');
				std::string nm = bs ? bs + 1 : file;
				std::string dst = std::string("D:\\win3.1\\OBJECTS\\") + nm;
				if (GetFileAttributesA(dst.c_str()) != INVALID_FILE_ATTRIBUTES) {
					std::string base = nm, ext;
					size_t dot = nm.find_last_of('.');
					if (dot != std::string::npos) { base = nm.substr(0, dot); ext = nm.substr(dot); }
					for (int i = 2; i < 100; i++) {
						char cand[MAX_PATH * 2];
						sprintf(cand, "D:\\win3.1\\OBJECTS\\%s_%d%s", base.c_str(), i, ext.c_str());
						if (GetFileAttributesA(cand) == INVALID_FILE_ATTRIBUTES) { dst = cand; break; }
					}
				}
				if (!CopyFileA(file, dst.c_str(), FALSE)) {
					MessageBoxA(hWnd, "对象文件复制失败（源文件可能被占用）。", "插入对象", MB_ICONHAND);
					break;
				}
				// 生成 .PKG，对象包装器（命令 237）可以直接打开同一个目标
				{
					std::string base = nm, pkg;
					size_t dot = nm.find_last_of('.');
					if (dot != std::string::npos) base = nm.substr(0, dot);
					pkg = std::string("D:\\win3.1\\OBJECTS\\") + base + ".PKG";
					FILE* pf = fopen(pkg.c_str(), "wb");
					if (pf) {
						fprintf(pf, "WIN31PKG 1\nTarget=%s\nLabel=%s\n", dst.c_str(), base.c_str());
						fclose(pf);
					}
				}
				// 清单：谁在什么时候插入了什么对象
				{
					SYSTEMTIME st;
					Win31Now(&st);
					FILE* idx = fopen("D:\\win3.1\\OBJECTS\\INDEX.TXT", "ab");
					if (idx) {
						fprintf(idx, "%04d-%02d-%02d %02d:%02d:%02d\t%s\r\n",
								st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, dst.c_str());
						fclose(idx);
					}
				}
				const char* leaf = strrchr(dst.c_str(), '\\');
				std::string leafName = leaf ? leaf + 1 : dst;
				bool isImg = false;
				{
					std::string low = leafName;
					for (size_t q = 0; q < low.size(); q++) low[q] = (char)tolower((unsigned char)low[q]);
					if (low.size() > 4 && (low.substr(low.size() - 4) == ".png" || low.substr(low.size() - 4) == ".jpg" ||
						low.substr(low.size() - 4) == ".bmp" || low.substr(low.size() - 4) == ".gif"))
						isImg = true;
					if (low.size() > 5 && low.substr(low.size() - 5) == ".jpeg") isImg = true;
				}
				std::string ins;
				if (isImg) ins = "\r\n![](OBJECTS/" + leafName + ")\r\n";
				else ins = "\r\n[对象：" + leafName + "](OBJECTS/" + leafName + ")\r\n";
				SendMessageA(hEdit, EM_REPLACESEL, TRUE, (LPARAM)ins.c_str());
				isModified = true;
				if (previewMode) ApplyPreview();
				char msg[600];
				sprintf(msg, "已插入对象：%s\n\n副本：%s\n对象包装：D:\\win3.1\\OBJECTS\\%s.PKG",
						nm.c_str(), dst.c_str(), leafName.c_str());
				MessageBoxA(hWnd, msg, "插入对象", MB_OK | MB_ICONINFORMATION);
				break;
			}
			case 1201:            // 拖进来的文件：开新标签直接读入
				if (g_openWritePath[0]) {
					std::string p = g_openWritePath;
					g_openWritePath[0] = 0;
					g_wrDocs[g_wrActive].md = GetEditText();
					g_wrDocs[g_wrActive].name = fileName;
					g_wrDocs[g_wrActive].mod = isModified;
					WrDoc d;
					d.mod = false;
					g_wrDocs.push_back(d);
					g_wrActive = (int)g_wrDocs.size() - 1;
					SetWindowTextA(hEdit, "");
					fileName[0] = 0;
					isModified = false;
					LoadMdFile(p.c_str());
					g_wrDocs[g_wrActive].name = fileName;
					g_wrDocs[g_wrActive].mod = isModified;
					g_wrDocs[g_wrActive].md = GetEditText();
					SendMessageA(g_wrTab, TCM_SETCURSEL, g_wrActive, 0);
					WrRefreshTabs(hWnd);
				}
				break;
			case 2001:
				if (previewMode) {
					previewMode = false;
					ShowWindow(hView, SW_HIDE);
					ShowWindow(hEdit, SW_SHOW);
					SetFocus(hEdit);
				}
				break;
			case 2002:
				if (!previewMode) {
					previewMode = true;
					ApplyPreview();
					ShowWindow(hEdit, SW_HIDE);
					ShowWindow(hView, SW_SHOW);
					SetFocus(hView);
				} else {
					ApplyPreview();  // 再点一次刷新渲染
				}
				break;
			case 1012: {          // #14 页面设置：页眉 / 页脚（支持 &f 文件名 &p 页码 &d 日期 &t 时间）
				if (!InputDlgAsk(hWnd, "页面设置 - 页眉（支持 &f &p &d &t）", g_wrHeader)) break;
				strcpy(g_wrHeader, g_inputResult);
				IniSetStr("write", "Header", g_wrHeader);
				if (!InputDlgAsk(hWnd, "页面设置 - 页脚（支持 &f &p &d &t）", g_wrFooter)) break;
				strcpy(g_wrFooter, g_inputResult);
				IniSetStr("write", "Footer", g_wrFooter);
				char paper[64] = "";
				sprintf(paper, "%s", g_wrPaper);
				if (InputDlgAsk(hWnd, "纸张：输入 A4 或 Letter", paper)) {
					if (_stricmp(g_inputResult, "Letter") == 0) strcpy(g_wrPaper, "Letter");
					else strcpy(g_wrPaper, "A4");
					IniSetStr("write", "Paper", g_wrPaper);
				}
				char orient[32] = "";
				sprintf(orient, "%s", g_wrOrient ? "横向" : "纵向");
				if (InputDlgAsk(hWnd, "方向：输入 纵向 或 横向", orient)) {
					g_wrOrient = (strstr(g_inputResult, "横") != NULL) ? 1 : 0;
					IniSetInt("write", "Orient", g_wrOrient);
				}
				if (InputDlgAsk(hWnd, "页边距（左,右,上,下，厘米）", g_wrMargins)) {
					strncpy(g_wrMargins, g_inputResult, sizeof(g_wrMargins) - 1);
					IniSetStr("write", "Margins", g_wrMargins);
				}
				char msg[400];
				sprintf(msg, "页面设置已保存：\n纸张：%s %s\n页边距(左/右/上/下)：%s cm\n页眉：%s\n页脚：%s\n\n打印与打印预览都会套用。",
						g_wrPaper, g_wrOrient ? "横向" : "纵向", g_wrMargins,
						g_wrHeader[0] ? g_wrHeader : "(无)", g_wrFooter[0] ? g_wrFooter : "(无)");
				MessageBoxA(hWnd, msg, "页面设置", MB_OK | MB_ICONINFORMATION);
				break;
			}
			case 2003:            // #14 标尺开关
				g_wrRuler = !g_wrRuler;
				IniSetInt("write", "Ruler", g_wrRuler ? 1 : 0);
				CheckMenuItem(GetMenu(hWnd), 2003, MF_BYCOMMAND | (g_wrRuler ? MF_CHECKED : MF_UNCHECKED));
				{
					RECT rc;
					GetClientRect(hWnd, &rc);
					int top = WrTopOffset();
					if (hEdit) MoveWindow(hEdit, 0, top, rc.right, rc.bottom - top, TRUE);
					if (hView) MoveWindow(hView, 0, top, rc.right, rc.bottom - top, TRUE);
					InvalidateRect(hWnd, NULL, TRUE);
				}
				break;
			case 2010: case 2011: case 2012: case 2013: {   // #13 段落对齐（预览）
				g_wrAlign = cmd - 2010;
				if (!previewMode) {
					previewMode = true;
					ApplyPreview();
					ShowWindow(hEdit, SW_HIDE);
					ShowWindow(hView, SW_SHOW);
					SetFocus(hView);
				} else ApplyPreview();
				break;
			}
			case 2020: case 2021: case 2022: {   // #13 行距
				g_wrLineSpac = cmd - 2020;
				IniSetInt("write", "LineSpac", g_wrLineSpac);
				if (!previewMode) {
					previewMode = true;
					ApplyPreview();
					ShowWindow(hEdit, SW_HIDE);
					ShowWindow(hView, SW_SHOW);
				} else ApplyPreview();
				break;
			}
			case 2023: {   // #13 首行缩进 2 字符（约 2×5 号字宽 ≈ 480 twips）
				g_wrFirstIndent = g_wrFirstIndent ? 0 : 480;
				IniSetInt("write", "FirstIndent", g_wrFirstIndent);
				CheckMenuItem(GetMenu(hWnd), 2023,
							  MF_BYCOMMAND | (g_wrFirstIndent ? MF_CHECKED : MF_UNCHECKED));
				if (!previewMode) {
					previewMode = true;
					ApplyPreview();
					ShowWindow(hEdit, SW_HIDE);
					ShowWindow(hView, SW_SHOW);
				} else ApplyPreview();
				break;
			}
			case 2024: {   // #13 制表位：厘米列表
				if (InputDlgAsk(hWnd, "制表位（厘米，逗号分隔，如 1.0,2.0,3.0）", g_wrTabs)) {
					strncpy(g_wrTabs, g_inputResult, sizeof(g_wrTabs) - 1);
					IniSetStr("write", "Tabs", g_wrTabs);
					char m[200];
					sprintf(m, "制表位已设为：%s cm", g_wrTabs);
					MessageBoxA(hWnd, m, "制表位", MB_OK | MB_ICONINFORMATION);
					if (!previewMode) {
						previewMode = true;
						ShowWindow(hEdit, SW_HIDE);
						ShowWindow(hView, SW_SHOW);
					}
					ApplyPreview();
				}
				break;
			}
			case 2025: {   // #13 恢复默认段落格式
				g_wrAlign = 0; g_wrLineSpac = 0; g_wrFirstIndent = 0;
				strcpy(g_wrTabs, "1.0,2.0,3.0");
				IniSetInt("write", "LineSpac", 0);
				IniSetInt("write", "FirstIndent", 0);
				IniSetStr("write", "Tabs", g_wrTabs);
				CheckMenuItem(GetMenu(hWnd), 2023, MF_BYCOMMAND | MF_UNCHECKED);
				if (!previewMode) {
					previewMode = true;
					ShowWindow(hEdit, SW_HIDE);
					ShowWindow(hView, SW_SHOW);
				}
				ApplyPreview();
				break;
			}
			case 3001:
				MessageBoxA(hWnd,
					"Markdown 语法：\n"
					"# 一级标题     ## 二级     ### 三级\n"
					"- 列表项\n"
					"> 引用\n"
					"```     代码块（成对）\n"
					"**粗体**    `行内代码`\n"
					"\n视图菜单 → 预览模式 可查看渲染效果",
					"Markdown 语法", MB_OK);
				break;
			case 3002:
				MessageBox(hWnd, "Windows 3.1 写字板（Markdown 编辑器）\n支持编辑与渲染预览", "关于写字板", MB_OK);
				break;
			}
			break;
		}
		
		case WM_DESTROY: {
			for (auto it = g_appWindows.begin(); it != g_appWindows.end(); ++it) {
				if (*it == hWnd) { g_appWindows.erase(it); break; }
			}
			break;
		}
		
	default:
		return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// ---- 画图：文字输入小对话框 ----
static char g_tiBuf[256];
static bool g_tiOk = false;

static LRESULT CALLBACK PaintTextInputProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE: {
			CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
						  12, 12, 296, 26, hWnd, (HMENU)1, g_hInst, NULL);
			SendMessageA(GetDlgItem(hWnd, 1), WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			CreateWindowA("BUTTON", "确定", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
						  150, 50, 76, 28, hWnd, (HMENU)2, g_hInst, NULL);
			CreateWindowA("BUTTON", "取消", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
						  232, 50, 76, 28, hWnd, (HMENU)3, g_hInst, NULL);
			SetFocus(GetDlgItem(hWnd, 1));
			break;
		}
		case WM_COMMAND:
			if (LOWORD(wParam) == 2) {
				GetDlgItemTextA(hWnd, 1, g_tiBuf, sizeof(g_tiBuf));
				g_tiOk = true;
				DestroyWindow(hWnd);
			} else if (LOWORD(wParam) == 3) {
				DestroyWindow(hWnd);
			}
			break;
		case WM_CLOSE:
			DestroyWindow(hWnd);
			break;
		default:
			return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

static bool AskPaintText(HWND owner, char* out, int cap) {
	static bool reg = false;
	if (!reg) {
		WNDCLASSA wc = {};
		wc.lpfnWndProc = PaintTextInputProc;
		wc.hInstance = g_hInst;
		wc.hCursor = LoadCursor(NULL, IDC_ARROW);
		wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
		wc.lpszClassName = "Win31TextInput";
		RegisterClassA(&wc);
		reg = true;
	}
	g_tiOk = false;
	g_tiBuf[0] = 0;
	HWND h = CreateWindowExA(WS_EX_TOPMOST, "Win31TextInput", "输入文字",
							 WS_POPUP | WS_CAPTION | WS_SYSMENU,
							 CW_USEDEFAULT, CW_USEDEFAULT, 330, 130,
							 owner, NULL, g_hInst, NULL);
	ShowWindow(h, SW_SHOW);
	SetForegroundWindow(h);
	MSG m;
	while (IsWindow(h) && GetMessage(&m, NULL, 0, 0)) {
		TranslateMessage(&m);
		DispatchMessage(&m);
	}
	if (g_tiOk) {
		strncpy(out, g_tiBuf, cap - 1);
		out[cap - 1] = 0;
		return true;
	}
	return false;
}

// ======================== 画图 ========================
static const int kPalW = 196;  // 左侧调色板 + 工具格
static const int kSwatch = 18;
// Win3.1 画图的原版调色板：28 色，两列（每列 14 个）
static COLORREF g_paintColors[28] = {
	RGB(0,0,0),        RGB(255,255,255),
	RGB(128,0,0),      RGB(0,255,255),
	RGB(0,128,0),      RGB(255,0,255),
	RGB(128,128,0),    RGB(0,0,255),
	RGB(0,0,128),      RGB(255,255,0),
	RGB(128,0,128),    RGB(0,255,0),
	RGB(0,128,128),    RGB(255,0,0),
	RGB(192,192,192),  RGB(128,128,128),
	RGB(255,251,240),  RGB(160,160,164),
	RGB(160,0,0),      RGB(0,160,0),
	RGB(0,0,160),      RGB(160,160,0),
	RGB(160,0,160),    RGB(0,160,160),
	RGB(224,224,224),  RGB(128,128,255),
	RGB(255,128,0),    RGB(0,64,128)
};
static int g_paintPalSel = 0;   // 当前选中的色板格（编辑颜色就改它）

// 色板持久化：一行 "r,g,b|r,g,b|..."，28 组
static void PaintPalSave(void) {
	std::string s;
	char one[40];
	for (int i = 0; i < 28; i++) {
		sprintf(one, "%d,%d,%d", (int)GetRValue(g_paintColors[i]), (int)GetGValue(g_paintColors[i]),
				(int)GetBValue(g_paintColors[i]));
		if (i) s += "|";
		s += one;
	}
	IniSetStr("paint", "Palette", s.c_str());
}
static void PaintPalLoad(void) {
	char buf[1024] = "";
	IniGetStr("paint", "Palette", "", buf, sizeof(buf));
	if (strlen(buf) < 20) return;
	int idx = 0;
	char* p = buf;
	while (p && *p && idx < 28) {
		int r = 0, gg = 0, b = 0;
		if (sscanf(p, "%d,%d,%d", &r, &gg, &b) == 3) g_paintColors[idx++] = RGB(r, gg, b);
		p = strchr(p, '|');
		if (p) p++;
	}
}

static void PaintFloodFill(HDC hdc, HBITMAP hBmp, int x, int y, int w, int h, COLORREF color) {
	if (!hBmp || x < 0 || y < 0 || x >= w || y >= h) return;
	BITMAPINFO bi = {};
	bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bi.bmiHeader.biWidth = w;
	bi.bmiHeader.biHeight = h;          // bottom-up
	bi.bmiHeader.biPlanes = 1;
	bi.bmiHeader.biBitCount = 32;
	bi.bmiHeader.biCompression = BI_RGB;
	DWORD* bits = new DWORD[(size_t)w * h];
	if (!GetDIBits(hdc, hBmp, 0, h, bits, &bi, DIB_RGB_COLORS)) { delete[] bits; return; }
	DWORD seed = bits[(size_t)(h - 1 - y) * w + x] & 0x00FFFFFF;
	DWORD fill = color & 0x00FFFFFF;
	if (seed == fill) { delete[] bits; return; }
	std::vector<POINT> stack;
	POINT p0 = {x, y};
	stack.push_back(p0);
	while (!stack.empty()) {
		POINT p = stack.back();
		stack.pop_back();
		if (p.x < 0 || p.y < 0 || p.x >= w || p.y >= h) continue;
		DWORD* line = bits + (size_t)(h - 1 - p.y) * w;
		if ((line[p.x] & 0x00FFFFFF) != seed) continue;
		int xl = p.x, xr = p.x;
		while (xl > 0 && ((line[xl - 1] & 0x00FFFFFF) == seed)) xl--;
		while (xr < w - 1 && ((line[xr + 1] & 0x00FFFFFF) == seed)) xr++;
		for (int i = xl; i <= xr; i++) line[i] = fill | 0xFF000000;
		for (int ny = p.y - 1; ny <= p.y + 1; ny += 2) {
			if (ny < 0 || ny >= h) continue;
			DWORD* nline = bits + (size_t)(h - 1 - ny) * w;
			for (int i = xl; i <= xr; i++) {
				if ((nline[i] & 0x00FFFFFF) == seed) {
					POINT np = {i, ny};
					stack.push_back(np);
					while (i <= xr && ((nline[i] & 0x00FFFFFF) == seed)) i++;
				}
			}
		}
	}
	SetDIBits(hdc, hBmp, 0, h, bits, &bi, DIB_RGB_COLORS);
	delete[] bits;
}

static bool PaintSaveBmp(const char* path, HBITMAP hBmp, HDC hdcRef, int w, int h) {
	if (!hBmp || w <= 0 || h <= 0) return false;
	BITMAPINFOHEADER ih = {};
	ih.biSize = sizeof(BITMAPINFOHEADER);
	ih.biWidth = w;
	ih.biHeight = h;
	ih.biPlanes = 1;
	ih.biBitCount = 24;
	ih.biCompression = BI_RGB;
	int stride = ((w * 3 + 3) / 4) * 4;
	int imgSize = stride * h;
	BYTE* bits = new BYTE[imgSize];
	BITMAPINFO bi = {};
	bi.bmiHeader = ih;
	GetDIBits(hdcRef, hBmp, 0, h, bits, &bi, DIB_RGB_COLORS);
	BITMAPFILEHEADER fh = {};
	fh.bfType = 0x4D42;
	fh.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
	fh.bfSize = fh.bfOffBits + imgSize;
	FILE* f = fopen(path, "wb");
	if (!f) { delete[] bits; return false; }
	fwrite(&fh, sizeof(fh), 1, f);
	fwrite(&ih, sizeof(ih), 1, f);
	fwrite(bits, 1, imgSize, f);
	fclose(f);
	delete[] bits;
	return true;
}

static bool ImgSaveHBITMAP(HBITMAP hBmp, const char* path, const char* mime) {
	using namespace Gdiplus;
	if (!hBmp) return false;
	// 固定 CLSID，避免枚举编码器（某些环境下枚举会崩）
	static const CLSID kPng = { 0x557cf406, 0x1a04, 0x11d3, { 0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e } };
	static const CLSID kJpg = { 0x557cf401, 0x1a04, 0x11d3, { 0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e } };
	CLSID clsid = kPng;
	if (strstr(mime, "jpeg") != NULL || strstr(mime, "jpg") != NULL) clsid = kJpg;
	Bitmap* bmp = Bitmap::FromHBITMAP(hBmp, NULL);
	if (!bmp) return false;
	wchar_t wpath[MAX_PATH * 2];
	MultiByteToWideChar(CP_ACP, 0, path, -1, wpath, MAX_PATH * 2);
	Status st = bmp->Save(wpath, &clsid, NULL);
	delete bmp;
	return st == Ok;
}

LRESULT CALLBACK PaintWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	static bool isDrawing = false;
	static POINT lastPoint = {0, 0};
	static HDC hdcMem = NULL;
	static HBITMAP hBitmap = NULL;
	static int canvasW = 400, canvasH = 300;
	static COLORREF curColor = RGB(0, 0, 0);
	static int curTool = 0;   // 0 铅笔 1 画笔 2 填充 3 橡皮 4 直线 5 矩形 6 椭圆 7 文字 8 曲线 9 选区/移动
	static LOGFONT paintLf = {};
	static HFONT paintFont = NULL;
	static std::vector<HBITMAP> undoStack, redoStack;
	static HBITMAP shapeBackup = NULL;
	static POINT shapeStart = {0, 0};
	static bool shapeDrag = false;
	static bool haveSaved = false;
	// 曲线：先拉两点成弦，再点第三点定弯曲
	static bool curveDrag = false;
	static int curvePhase = 0;            // 0 空闲 1 等弯曲点
	static POINT curveA = {0, 0}, curveB = {0, 0};
	static HBITMAP curveBackup = NULL;
	// 选区/移动
	static bool selBand = false, selActive = false, selMoving = false;
	static POINT selStart = {0, 0}, selGrab = {0, 0}, selOffset = {0, 0};
	static RECT selRect = {0, 0, 0, 0};
	static HBITMAP selBmp = NULL;
	// 多边形
	static std::vector<POINT> polyPts;
	static bool polyActive = false;
	static HBITMAP polyBackup = NULL;
	// 放大镜
	static bool magOn = false;
	static int magZoom = 4;
	static POINT magPt = {100, 100};
	static int zoom = 1;                      // 1 / 2 / 4 / 6 / 8 倍显示
	static bool gridOn = false;               // 放大时显示像素网格
	static COLORREF bgColor = RGB(255, 255, 255);   // 右键取色 = 背景色
	
	auto RebuildCanvas = [&](int w, int h, bool keep) {
		HDC hdc = GetDC(hWnd);
		HDC hNew = CreateCompatibleDC(hdc);
		HBITMAP hNewBmp = CreateCompatibleBitmap(hdc, w > 0 ? w : 1, h > 0 ? h : 1);
		SelectObject(hNew, hNewBmp);
		HBRUSH hWhite = CreateSolidBrush(RGB(255, 255, 255));
		RECT r = {0, 0, w, h};
		FillRect(hNew, &r, hWhite);
		DeleteObject(hWhite);
		if (keep && hdcMem && hBitmap) BitBlt(hNew, 0, 0, w, h, hdcMem, 0, 0, SRCCOPY);
		ReleaseDC(hWnd, hdc);
		if (hdcMem) DeleteDC(hdcMem);
		if (hBitmap) DeleteObject(hBitmap);
		hdcMem = hNew;
		hBitmap = hNewBmp;
		canvasW = w;
		canvasH = h;
	};
	
	auto CopyCanvas = [&]() -> HBITMAP {
		if (!hdcMem) return NULL;
		HBITMAP b = CreateCompatibleBitmap(hdcMem, canvasW, canvasH);
		HDC d = CreateCompatibleDC(hdcMem);
		HGDIOBJ o = SelectObject(d, b);
		BitBlt(d, 0, 0, canvasW, canvasH, hdcMem, 0, 0, SRCCOPY);
		SelectObject(d, o);
		DeleteDC(d);
		return b;
	};
	auto PushUndo = [&]() {
		HBITMAP b = CopyCanvas();
		if (!b) return;
		undoStack.push_back(b);
		if (undoStack.size() > 20) {
			DeleteObject(undoStack.front());
			undoStack.erase(undoStack.begin());
		}
		for (size_t i = 0; i < redoStack.size(); i++) DeleteObject(redoStack[i]);
		redoStack.clear();
	};
	auto BlitInto = [&](HBITMAP b) {
		if (!b || !hdcMem) return;
		HDC d = CreateCompatibleDC(hdcMem);
		HGDIOBJ o = SelectObject(d, b);
		BitBlt(hdcMem, 0, 0, canvasW, canvasH, d, 0, 0, SRCCOPY);
		SelectObject(d, o);
		DeleteDC(d);
	};
	auto DrawShape = [&](int x0, int y0, int x1, int y1) {
		if (!hdcMem) return;
		// #35 形状描边走 GDI+ 抗锯齿：直线/矩形/椭圆的边缘不再是台阶，放大到 400% 也平滑
		if (curTool == 4 || curTool == 5 || curTool == 6 || curTool == 10) {
			Gdiplus::Graphics gfx(hdcMem);
			gfx.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
			gfx.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
			Gdiplus::Color col(255, GetRValue(curColor), GetGValue(curColor), GetBValue(curColor));
			Gdiplus::Pen pen(col, 2.0f);
			if (curTool == 4) {
				gfx.DrawLine(&pen, (float)x0, (float)y0, (float)x1, (float)y1);
			} else if (curTool == 5) {
				int l = x0 < x1 ? x0 : x1, t = y0 < y1 ? y0 : y1;
				int w = (x0 < x1 ? x1 - x0 : x0 - x1), h = (y0 < y1 ? y1 - y0 : y0 - y1);
				if (w > 0 && h > 0) gfx.DrawRectangle(&pen, l, t, w, h);
			} else if (curTool == 6) {
				int l = x0 < x1 ? x0 : x1, t = y0 < y1 ? y0 : y1;
				int w = (x0 < x1 ? x1 - x0 : x0 - x1), h = (y0 < y1 ? y1 - y0 : y0 - y1);
				if (w > 0 && h > 0) gfx.DrawEllipse(&pen, l, t, w, h);
			} else {
				// 圆角矩形同样走 GDI+：四段圆弧拼成闭合路径，圆角处不再有锯齿
				int l = x0 < x1 ? x0 : x1, t = y0 < y1 ? y0 : y1;
				int w = (x0 < x1 ? x1 - x0 : x0 - x1), h = (y0 < y1 ? y1 - y0 : y0 - y1);
				if (w > 0 && h > 0) {
					float rad = 8.0f;
					if (rad > w / 2.0f) rad = (float)w / 2.0f;
					if (rad > h / 2.0f) rad = (float)h / 2.0f;
					float d2 = rad * 2.0f;
					Gdiplus::GraphicsPath path;
					path.AddArc((float)l, (float)t, d2, d2, 180.0f, 90.0f);
					path.AddArc((float)(l + w) - d2, (float)t, d2, d2, 270.0f, 90.0f);
					path.AddArc((float)(l + w) - d2, (float)(t + h) - d2, d2, d2, 0.0f, 90.0f);
					path.AddArc((float)l, (float)(t + h) - d2, d2, d2, 90.0f, 90.0f);
					path.CloseFigure();
					gfx.DrawPath(&pen, &path);
				}
			}
			return;
		}
		HPEN p = GetCachedPen(curColor, 2);
		HGDIOBJ op = SelectObject(hdcMem, p);
		HGDIOBJ ob = SelectObject(hdcMem, GetStockObject(NULL_BRUSH));
		if (curTool == 10) {
			RoundRect(hdcMem, x0, y0, x1, y1, 16, 16);
		} else {
			Ellipse(hdcMem, x0, y0, x1, y1);
		}
		SelectObject(hdcMem, ob);
		SelectObject(hdcMem, op);
	};
	auto CropCanvas = [&](RECT r) -> HBITMAP {
		int w = r.right - r.left, h = r.bottom - r.top;
		if (!hdcMem || w <= 0 || h <= 0) return NULL;
		HBITMAP b = CreateCompatibleBitmap(hdcMem, w, h);
		HDC d = CreateCompatibleDC(hdcMem);
		HGDIOBJ o = SelectObject(d, b);
		BitBlt(d, 0, 0, w, h, hdcMem, r.left, r.top, SRCCOPY);
		SelectObject(d, o);
		DeleteDC(d);
		return b;
	};
	auto PasteBmp = [&](HBITMAP b, int x, int y, int w, int h) {
		if (!b || !hdcMem) return;
		HDC d = CreateCompatibleDC(hdcMem);
		HGDIOBJ o = SelectObject(d, b);
		BitBlt(hdcMem, x, y, w, h, d, 0, 0, SRCCOPY);
		SelectObject(d, o);
		DeleteDC(d);
	};
	auto CurveThrough = [&](int x0, int y0, int x1, int y1, int cx, int cy) {
		POINT pts[4];
		pts[0].x = x0; pts[0].y = y0;
		pts[1].x = x0 + (cx - x0) * 2 / 3; pts[1].y = y0 + (cy - y0) * 2 / 3;
		pts[2].x = x1 + (cx - x1) * 2 / 3; pts[2].y = y1 + (cy - y1) * 2 / 3;
		pts[3].x = x1; pts[3].y = y1;
		HPEN p = GetCachedPen(curColor, 2);
		HGDIOBJ op = SelectObject(hdcMem, p);
		PolyBezier(hdcMem, pts, 4);
		SelectObject(hdcMem, op);
	};
	auto SprayAt = [&](int cx, int cy) {
		if (!hdcMem) return;
		HBRUSH b = GetCachedBrush(curColor);
		for (int i = 0; i < 36; i++) {
			int dx = (rand() % 17) - 8, dy = (rand() % 17) - 8;
			if (dx * dx + dy * dy > 64) continue;      // 圆斑范围内
			RECT r = {cx + dx, cy + dy, cx + dx + 1, cy + dy + 1};
			FillRect(hdcMem, &r, b);
		}
	};
	
auto ReadRegion = [&](HBITMAP srcBmp, int w, int h, std::vector<unsigned char>& px) -> bool {
		if (!srcBmp || w <= 0 || h <= 0) return false;
		BITMAPINFO bi;
		ZeroMemory(&bi, sizeof(bi));
		bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
		bi.bmiHeader.biWidth = w;
		bi.bmiHeader.biHeight = -h;
		bi.bmiHeader.biPlanes = 1;
		bi.bmiHeader.biBitCount = 32;
		bi.bmiHeader.biCompression = BI_RGB;
		px.assign((size_t)w * h * 4, 0);
		HDC d = CreateCompatibleDC(hdcMem);
		HGDIOBJ o = SelectObject(d, srcBmp);
		GetDIBits(d, srcBmp, 0, h, px.data(), &bi, DIB_RGB_COLORS);
		SelectObject(d, o);
		DeleteDC(d);
		return true;
	};

auto FlipSel = [&](bool horiz) {
		if (!hdcMem) return;
		RECT rr = selActive ? selRect : RECT{ 0, 0, canvasW, canvasH };
		int w = rr.right - rr.left, h = rr.bottom - rr.top;
		if (w <= 0 || h <= 0) return;
		PushUndo();
		HBITMAP src = CropCanvas(rr);
		std::vector<unsigned char> px, out;
		if (!ReadRegion(src, w, h, px)) { if (src) DeleteObject(src); return; }
		out.assign(px.size(), 0);
		for (int y = 0; y < h; y++)
			for (int x = 0; x < w; x++) {
				int sx = horiz ? (w - 1 - x) : x;
				int sy = horiz ? y : (h - 1 - y);
				memcpy(&out[(y * w + x) * 4], &px[(sy * w + sx) * 4], 4);
			}
		BITMAPINFO bi;
		ZeroMemory(&bi, sizeof(bi));
		bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
		bi.bmiHeader.biWidth = w;
		bi.bmiHeader.biHeight = -h;
		bi.bmiHeader.biPlanes = 1;
		bi.bmiHeader.biBitCount = 32;
		bi.bmiHeader.biCompression = BI_RGB;
		SetDIBitsToDevice(hdcMem, rr.left, rr.top, w, h, 0, 0, 0, h, out.data(), &bi, DIB_RGB_COLORS);
		if (src) DeleteObject(src);
		InvalidateRect(hWnd, NULL, TRUE);
	};

auto InvertSel = [&]() {
		if (!hdcMem) return;
		RECT rr = selActive ? selRect : RECT{ 0, 0, canvasW, canvasH };
		int w = rr.right - rr.left, h = rr.bottom - rr.top;
		if (w <= 0 || h <= 0) return;
		PushUndo();
		PatBlt(hdcMem, rr.left, rr.top, w, h, DSTINVERT);
		InvalidateRect(hWnd, NULL, TRUE);
	};

auto TransparentPaste = [&]() {
		if (!hdcMem) return;
		// 真·透明粘贴：从剪贴板取位图，背景色当透明键抠掉再贴到画布
		int w = 0, h = 0;
		std::vector<unsigned char> px;
		if (OpenClipboard(hWnd)) {
			HBITMAP src = (HBITMAP)GetClipboardData(CF_BITMAP);
			if (src) {
				BITMAP bm;
				if (GetObject(src, sizeof(BITMAP), &bm) == sizeof(BITMAP)) {
					w = bm.bmWidth; h = bm.bmHeight;
				}
				if (w > 0 && h > 0) ReadRegion(src, w, h, px);
			} else {
				HANDLE hdib = GetClipboardData(CF_DIB);
				if (hdib) {
					BITMAPINFOHEADER* bi = (BITMAPINFOHEADER*)GlobalLock(hdib);
					if (bi && bi->biBitCount >= 24 && bi->biWidth > 0 && bi->biHeight != 0) {
						w = bi->biWidth;
						h = abs(bi->biHeight);
						int stride = ((w * bi->biBitCount / 8 + 3) / 4) * 4;
						px.assign((size_t)w * h * 4, 0);
						BYTE* bits = (BYTE*)bi + bi->biSize;
						for (int y = 0; y < h; y++) {
							int sy = (bi->biHeight > 0) ? (h - 1 - y) : y;
							BYTE* row = bits + (size_t)sy * stride;
							for (int x = 0; x < w; x++) {
								BYTE* q = &px[((size_t)y * w + x) * 4];
								q[0] = row[x * (bi->biBitCount / 8) + 0];
								q[1] = row[x * (bi->biBitCount / 8) + 1];
								q[2] = row[x * (bi->biBitCount / 8) + 2];
								q[3] = 255;
							}
						}
					}
					GlobalUnlock(hdib);
				}
			}
			CloseClipboard();
		}
		if (w <= 0 || h <= 0 || px.empty()) {
			MessageBoxA(hWnd, "剪贴板里没有位图。先复制一张图，再用透明粘贴。", "画图", MB_OK | MB_ICONINFORMATION);
			return;
		}
		int dx = selActive ? selRect.left : 20;
		int dy = selActive ? selRect.top : 20;
		if (dx + w > canvasW) dx = (canvasW > w) ? canvasW - w : 0;
		if (dy + h > canvasH) dy = (canvasH > h) ? canvasH - h : 0;
		PushUndo();
		for (int y = 0; y < h; y++)
			for (int x = 0; x < w; x++) {
				unsigned char* p = &px[((size_t)y * w + x) * 4];
				COLORREF c = RGB(p[2], p[1], p[0]);
				if (c == bgColor) continue;              // 背景色当透明键抠掉
				SetPixelV(hdcMem, dx + x, dy + y, c);
			}
		InvalidateRect(hWnd, NULL, TRUE);
	};

auto TransformSel = [&](int mode) {   // 0 放大 1 缩小 2 旋转 90°(顺时针)
		if (!hdcMem || !selActive) return;
		int w = selRect.right - selRect.left, h = selRect.bottom - selRect.top;
		if (w < 2 || h < 2) return;
		HBITMAP src = selBmp ? selBmp : CropCanvas(selRect);
		if (!src) return;
		PushUndo();
		int nw = w, nh = h;
		if (mode == 0) { nw = w * 2; nh = h * 2; }
		else if (mode == 1) { nw = w / 2 > 1 ? w / 2 : 1; nh = h / 2 > 1 ? h / 2 : 1; }
		else { nw = h; nh = w; }
		if (nw > canvasW) nw = canvasW;
		if (nh > canvasH) nh = canvasH;
		HDC sdc = CreateCompatibleDC(hdcMem);
		HGDIOBJ so = SelectObject(sdc, src);
		HDC ddc = CreateCompatibleDC(hdcMem);
		HBITMAP dst = CreateCompatibleBitmap(hdcMem, nw, nh);
		HGDIOBJ dob = SelectObject(ddc, dst);
		HBRUSH wb = CreateSolidBrush(RGB(255, 255, 255));
		RECT dr = {0, 0, nw, nh};
		FillRect(ddc, &dr, wb);
		DeleteObject(wb);
		if (mode == 2) {
			for (int y = 0; y < h && y < nh; y++)
				for (int x = 0; x < w && x < nw; x++)
					BitBlt(ddc, y, x, 1, 1, sdc, x, y, SRCCOPY);
		} else {
			SetStretchBltMode(ddc, HALFTONE);
			SetBrushOrgEx(ddc, 0, 0, NULL);
			StretchBlt(ddc, 0, 0, nw, nh, sdc, 0, 0, w, h, SRCCOPY);
		}
		SelectObject(ddc, dob);
		DeleteDC(ddc);
		SelectObject(sdc, so);
		DeleteDC(sdc);
		if (selBmp) { DeleteObject(selBmp); selBmp = NULL; }
		else { HBRUSH wb2 = GetCachedBrush(RGB(255, 255, 255)); FillRect(hdcMem, &selRect, wb2); }
		PasteBmp(dst, selRect.left, selRect.top, nw, nh);
		DeleteObject(dst);
		if (src && src != selBmp) DeleteObject(src);
		selRect.right = selRect.left + nw;
		selRect.bottom = selRect.top + nh;
		if (selRect.right > canvasW) selRect.right = canvasW;
		if (selRect.bottom > canvasH) selRect.bottom = canvasH;
		InvalidateRect(hWnd, NULL, TRUE);
	};

	switch (msg) {
		case WM_CREATE: {
		HMENU hMenu = CreateMenu();
		HMENU hFileMenu = CreatePopupMenu();
		HMENU hToolMenu = CreatePopupMenu();
		HMENU hHelpMenu = CreatePopupMenu();
		
		AppendMenu(hFileMenu, MF_STRING, 1001, "新建");
		AppendMenu(hFileMenu, MF_STRING, 1002, "打开 BMP...");
		AppendMenu(hFileMenu, MF_STRING, 1003, "保存为 BMP...");
		AppendMenu(hFileMenu, MF_STRING, 1005, "导出 PNG...");
		AppendMenu(hFileMenu, MF_STRING, 1006, "导出 JPG...");
		AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hFileMenu, MF_STRING, 1008, "打印...（按页面设置出页）");
		AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hFileMenu, MF_STRING, 1004, "退出");
		
		HMENU hEditMenu = CreatePopupMenu();
		AppendMenu(hEditMenu, MF_STRING, 2101, "撤销\tCtrl+Z");
		AppendMenu(hEditMenu, MF_STRING, 2102, "重做\tCtrl+Y");
		AppendMenu(hEditMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hEditMenu, MF_STRING, 2110, "透明粘贴（以背景色抠掉）");
		AppendMenu(hEditMenu, MF_STRING, 2111, "水平翻转");
		AppendMenu(hEditMenu, MF_STRING, 2112, "垂直翻转");
		AppendMenu(hEditMenu, MF_STRING, 2113, "反色");
		
		AppendMenu(hToolMenu, MF_STRING | MF_CHECKED, 2001, "铅笔");
		AppendMenu(hToolMenu, MF_STRING, 2002, "画笔（粗）");
		AppendMenu(hToolMenu, MF_STRING, 2003, "填充");
		AppendMenu(hToolMenu, MF_STRING, 2004, "橡皮");
		AppendMenu(hToolMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hToolMenu, MF_STRING, 2006, "直线");
		AppendMenu(hToolMenu, MF_STRING, 2007, "矩形");
		AppendMenu(hToolMenu, MF_STRING, 2008, "椭圆");
		AppendMenu(hToolMenu, MF_STRING, 2009, "文字");
		AppendMenu(hToolMenu, MF_STRING, 2010, "曲线");
		AppendMenu(hToolMenu, MF_STRING, 2011, "选区/移动");
		AppendMenu(hToolMenu, MF_STRING, 2012, "圆角矩形");
		AppendMenu(hToolMenu, MF_STRING, 2013, "喷枪");
		AppendMenu(hToolMenu, MF_STRING, 2014, "吸管（取色）");
		AppendMenu(hToolMenu, MF_STRING, 2026, "编辑颜色...");
		AppendMenu(hToolMenu, MF_STRING, 2015, "多边形");
		AppendMenu(hToolMenu, MF_STRING, 2016, "放大镜");
		AppendMenu(hToolMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hToolMenu, MF_STRING, 2020, "渐变填充（线性）");
		AppendMenu(hToolMenu, MF_STRING, 2021, "渐变填充（径向）");
		AppendMenu(hToolMenu, MF_STRING, 2022, "文字字体…");
		AppendMenu(hToolMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hToolMenu, MF_STRING, 2023, "选区放大 200%");
		AppendMenu(hToolMenu, MF_STRING, 2024, "选区缩小 50%");
		AppendMenu(hToolMenu, MF_STRING, 2025, "选区旋转 90°");
		AppendMenu(hToolMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hToolMenu, MF_STRING, 2005, "清除画布");
		
		AppendMenu(hHelpMenu, MF_STRING, 3001, "关于画图");
		
		AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFileMenu, "文件");
		AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hEditMenu, "编辑");
		AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hToolMenu, "工具");
		HMENU hViewMenu = CreatePopupMenu();
		HMENU hZoomMenu = CreatePopupMenu();
		AppendMenu(hZoomMenu, MF_STRING, 8601, "100%（实际大小）");
		AppendMenu(hZoomMenu, MF_STRING, 8602, "200%");
		AppendMenu(hZoomMenu, MF_STRING, 8604, "400%");
		AppendMenu(hZoomMenu, MF_STRING, 8606, "600%");
		AppendMenu(hZoomMenu, MF_STRING, 8608, "800%");
		AppendMenu(hViewMenu, MF_POPUP, (UINT_PTR)hZoomMenu, "缩放(&Z)");
		AppendMenu(hViewMenu, MF_STRING, 8610, "显示网格(&G)");
		CheckMenuItem(hViewMenu, 8601, MF_BYCOMMAND | MF_CHECKED);
		AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hViewMenu, "查看");
		AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hHelpMenu, "帮助");
		SetMenu(hWnd, hMenu);
		
		if (!paintLf.lfHeight) {
			paintLf.lfHeight = -20;
			paintLf.lfWeight = FW_NORMAL;
			paintLf.lfCharSet = GB2312_CHARSET;
			lstrcpyA(paintLf.lfFaceName, "SimSun");
		}
		RECT rect;
		GetClientRect(hWnd, &rect);
		PaintPalLoad();
		curColor = g_paintColors[0];
		RebuildCanvas(rect.right - kPalW, rect.bottom, false);
		break;
	}
		
		case WM_SIZE: {
			int w = LOWORD(lParam) - kPalW;
			int h = HIWORD(lParam);
			if (w > 0 && h > 0 && (w != canvasW || h != canvasH)) RebuildCanvas(w, h, true);
			break;
		}
		
		case WM_PAINT: {
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hWnd, &ps);
			RECT rect;
			GetClientRect(hWnd, &rect);
			
			// 画调色板
			HBRUSH hPalBg = CreateSolidBrush(RGB(192, 192, 192));
			RECT pr = {0, 0, kPalW, rect.bottom};
			FillRect(hdc, &pr, hPalBg);
			DeleteObject(hPalBg);
			for (int i = 0; i < 28; i++) {
				int col = i % 2, row = i / 2;
				int x = 4 + col * 22, y = 4 + row * 20;
				HBRUSH b = CreateSolidBrush(g_paintColors[i]);
				RECT r = {x, y, x + kSwatch, y + kSwatch};
				FillRect(hdc, &r, b);
				DeleteObject(b);
				FrameRect(hdc, &r, (HBRUSH)GetStockObject(GRAY_BRUSH));
				if (i == g_paintPalSel)
					FrameRect(hdc, &r, (HBRUSH)GetStockObject(BLACK_BRUSH));
			}
			// 当前颜色预览
			int px = 52, py = 4;
			HBRUSH cb = CreateSolidBrush(curColor);
			RECT cr = {px, py, px + 24, py + 24};
			FillRect(hdc, &cr, cb);
			DeleteObject(cb);
			FrameRect(hdc, &cr, (HBRUSH)GetStockObject(BLACK_BRUSH));

			// 18 个工具格（2 列 × 9 行），点一下切工具
			{
				static const char* lab[18] = { "铅笔", "画笔", "填充", "橡皮", "直线", "曲线", "矩形", "椭圆",
										   "圆角", "多边", "文字", "喷枪", "吸管", "放大", "选区", "渐变",
										   "径向", "清除" };
				static const int tidx[18] = { 0, 1, 2, 3, 4, 8, 5, 6, 10, 13, 7, 11, 12, 14, 9, -1, -1, -1 };
				HGDIOBJ oldF = SelectObject(hdc, GetStockObject(DEFAULT_GUI_FONT));
				SetBkMode(hdc, TRANSPARENT);
				for (int i = 0; i < 18; i++) {
					int col = i / 9, row = i % 9;
					RECT tr = { 78 + col * 58, 4 + row * 22, 78 + col * 58 + 54, 4 + row * 22 + 20 };
					bool on = (tidx[i] >= 0 && curTool == tidx[i]);
					FillRect(hdc, &tr, GetCachedBrush(on ? RGB(0, 0, 128) : RGB(192, 192, 192)));
					FrameRect(hdc, &tr, GetCachedBrush(on ? RGB(255, 255, 255) : RGB(128, 128, 128)));
					SetTextColor(hdc, on ? RGB(255, 255, 255) : RGB(0, 0, 0));
					TextOutA(hdc, tr.left + 13, tr.top + 3, lab[i], (int)strlen(lab[i]));
				}
				TextOutA(hdc, 4, 306, "线宽：", 6);
				for (int k = 0; k < 4; k++) {
					RECT lr = { 78 + k * 28, 304, 78 + k * 28 + 24, 322 };
					FillRect(hdc, &lr, GetCachedBrush(RGB(192, 192, 192)));
					FrameRect(hdc, &lr, GetCachedBrush(RGB(128, 128, 128)));
					HPEN p = GetCachedPen(curColor, 1 + k * 2);
					HGDIOBJ op = SelectObject(hdc, p);
					MoveToEx(hdc, lr.left + 3, (lr.top + lr.bottom) / 2, NULL);
					LineTo(hdc, lr.right - 3, (lr.top + lr.bottom) / 2);
					SelectObject(hdc, op);
				}
				RECT fg = { 4, 330, 32, 358 }, bg = { 18, 344, 46, 372 };
				FillRect(hdc, &bg, GetCachedBrush(bgColor));
				FrameRect(hdc, &bg, GetCachedBrush(RGB(0, 0, 0)));
				FillRect(hdc, &fg, GetCachedBrush(curColor));
				FrameRect(hdc, &fg, GetCachedBrush(RGB(0, 0, 0)));
				TextOutA(hdc, 52, 350, "前景/背景（右键取背景色）", 24);
				SelectObject(hdc, oldF);
			}

			if (hdcMem) {
				SetStretchBltMode(hdc, COLORONCOLOR);
				if (zoom == 1) BitBlt(hdc, kPalW, 0, rect.right - kPalW, rect.bottom, hdcMem, 0, 0, SRCCOPY);
				else StretchBlt(hdc, kPalW, 0, canvasW * zoom, canvasH * zoom, hdcMem, 0, 0, canvasW, canvasH, SRCCOPY);
				if (gridOn && zoom >= 4) {
					HPEN gp = CreatePen(PS_SOLID, 1, RGB(170, 170, 170));
					HGDIOBJ og = SelectObject(hdc, gp);
					for (int gx = 0; gx <= canvasW; gx++) {
						MoveToEx(hdc, kPalW + gx * zoom, 0, NULL);
						LineTo(hdc, kPalW + gx * zoom, canvasH * zoom);
					}
					for (int gy = 0; gy <= canvasH; gy++) {
						MoveToEx(hdc, kPalW, gy * zoom, NULL);
						LineTo(hdc, kPalW + canvasW * zoom, gy * zoom);
					}
					SelectObject(hdc, og);
					DeleteObject(gp);
				}
			}
			// 选区虚线框 / 正在拖动的浮动选区
			if (curTool == 9 && (selActive || selBand || selMoving)) {
				int ox = selMoving ? selOffset.x : 0, oy = selMoving ? selOffset.y : 0;
				int x0 = (selRect.left + ox) * zoom, y0 = (selRect.top + oy) * zoom;
				int x1 = (selRect.right + ox) * zoom, y1 = (selRect.bottom + oy) * zoom;
				if (selMoving && selBmp) {
					HDC d = CreateCompatibleDC(hdc);
					HGDIOBJ o = SelectObject(d, selBmp);
					BitBlt(hdc, kPalW + x0, y0, x1 - x0, y1 - y0, d, 0, 0, SRCCOPY);
					SelectObject(d, o);
					DeleteDC(d);
				}
				HPEN dash = CreatePen(PS_DOT, 1, RGB(0, 0, 0));
				HGDIOBJ op = SelectObject(hdc, dash);
				SetBkMode(hdc, TRANSPARENT);
				Rectangle(hdc, kPalW + x0, y0, kPalW + x1, y1);
				SelectObject(hdc, op);
				DeleteObject(dash);
			}
			// 放大镜：右上角开一个镜筒，实时放大鼠标附近
			if (curTool == 14 && magOn && hdcMem) {
				int lw = 200, lh = 160;
				int lx = rect.right - lw - 12, ly = 12;
				if (lx > kPalW + 8) {
					int sw = lw / magZoom, sh = lh / magZoom;
					int sx = magPt.x - sw / 2, sy = magPt.y - sh / 2;
					SetStretchBltMode(hdc, COLORONCOLOR);
					StretchBlt(hdc, lx, ly, lw, lh, hdcMem, sx, sy, sw, sh, SRCCOPY);
					RECT lr1 = {lx - 1, ly - 1, lx + lw + 1, ly + lh + 1};
					RECT lr2 = {lx, ly, lx + lw, ly + lh};
					FrameRect(hdc, &lr1, GetCachedBrush(RGB(0, 0, 0)));
					FrameRect(hdc, &lr2, GetCachedBrush(RGB(255, 255, 255)));
					char zb[32];
					sprintf(zb, "%dx", magZoom);
					SetBkMode(hdc, TRANSPARENT);
					SetTextColor(hdc, RGB(0, 0, 0));
					TextOutA(hdc, lx + 6, ly + lh + 4, zb, (int)strlen(zb));
				}
			}
			EndPaint(hWnd, &ps);
			break;
		}
		
		case WM_LBUTTONDOWN: {
			int mx = (int)LOWORD(lParam), my = (int)HIWORD(lParam);
			if (mx < kPalW) {
				if (mx >= 78 && my >= 4 && my <= 202) {         // 工具格
					int tcol = (mx - 78) / 58, trow = (my - 4) / 22;
					if (tcol >= 0 && tcol < 2 && trow >= 0 && trow < 9) {
						static const int tcmd[18] = { 2001, 2002, 2003, 2004, 2006, 2010, 2007, 2008,
											  2012, 2015, 2009, 2013, 2014, 2016, 2011, 2020, 2021, 2005 };
						int ti = tcol * 9 + trow;          // 格子按“列内 9 行”排，不是按行排
						if (ti >= 0 && ti < 18) PostMessageA(hWnd, WM_COMMAND, tcmd[ti], 0);
					}
					break;
				}
				int col = (mx - 4) / 22, row = (my - 4) / 20;
				if (col >= 0 && col < 2 && row >= 0 && row < 14) {
					int idx = row * 2 + col;
					if (idx >= 0 && idx < 28) {
						curColor = g_paintColors[idx];
						g_paintPalSel = idx;
						InvalidateRect(hWnd, NULL, TRUE);
					}
				}
				break;
			}
			int cx = (mx - kPalW) / zoom, cy = my / zoom;
			if (curTool == 2) {
				PushUndo();
				if (hdcMem) PaintFloodFill(hdcMem, hBitmap, cx, cy, canvasW, canvasH, curColor);
				InvalidateRect(hWnd, NULL, FALSE);
				break;
			}
			if ((curTool >= 4 && curTool <= 6) || curTool == 10) {   // 直线/矩形/椭圆/圆角矩形：拖拽预览
				if (!hdcMem) break;
				PushUndo();
				if (shapeBackup) DeleteObject(shapeBackup);
				shapeBackup = CopyCanvas();
				shapeStart.x = cx;
				shapeStart.y = cy;
				shapeDrag = true;
				break;
			}
			if (curTool == 7) {                       // 文字
				char buf[256] = "";
				if (!AskPaintText(hWnd, buf, sizeof(buf))) break;
				if (!buf[0] || !hdcMem) break;
				PushUndo();
				if (!paintFont) paintFont = CreateFontIndirectA(&paintLf);
				HGDIOBJ of = SelectObject(hdcMem, paintFont ? paintFont : GetCachedFont(20, FW_NORMAL, false, "SimSun"));
				SetBkMode(hdcMem, TRANSPARENT);
				COLORREF oldTc = SetTextColor(hdcMem, curColor);
				TextOutA(hdcMem, cx, cy, buf, (int)strlen(buf));
				SetTextColor(hdcMem, oldTc);
				SelectObject(hdcMem, of);
				InvalidateRect(hWnd, NULL, FALSE);
				break;
			}
			if (curTool == 8) {                       // 曲线：第一次拖出弦，第二次点定弯曲
				if (!hdcMem) break;
				if (curvePhase == 1) {
					CurveThrough(curveA.x, curveA.y, curveB.x, curveB.y, cx, cy);
					curvePhase = 0;
					if (curveBackup) { DeleteObject(curveBackup); curveBackup = NULL; }
					InvalidateRect(hWnd, NULL, FALSE);
					break;
				}
				PushUndo();
				curveA.x = cx; curveA.y = cy;
				curveB.x = cx; curveB.y = cy;
				if (curveBackup) DeleteObject(curveBackup);
				curveBackup = CopyCanvas();
				curveDrag = true;
				break;
			}
			if (curTool == 9) {                       // 选区 / 移动
				if (!hdcMem) break;
				if (selActive && cx >= selRect.left && cx < selRect.right &&
					cy >= selRect.top && cy < selRect.bottom) {
					PushUndo();
					if (selBmp) DeleteObject(selBmp);
					selBmp = CropCanvas(selRect);
					HBRUSH wb = GetCachedBrush(RGB(255, 255, 255));
					FillRect(hdcMem, &selRect, wb);       // 挖走原位置
					selMoving = true;
					selGrab.x = cx; selGrab.y = cy;
					selOffset.x = 0; selOffset.y = 0;
					InvalidateRect(hWnd, NULL, FALSE);
				} else {
					selActive = false;
					selBand = true;
					selStart.x = cx; selStart.y = cy;
					selRect.left = selRect.right = cx;
					selRect.top = selRect.bottom = cy;
				}
				break;
			}
			if (curTool == 11) {                      // 喷枪：按住时持续喷点
				if (!hdcMem) break;
				PushUndo();
				isDrawing = true;
				lastPoint.x = cx;
				lastPoint.y = cy;
				SprayAt(cx, cy);
				InvalidateRect(hWnd, NULL, FALSE);
				break;
			}
			if (curTool == 12) {                      // 吸管：把画布上的颜色取成当前色
				if (!hdcMem) break;
				COLORREF pc = GetPixel(hdcMem, cx, cy);
				if (pc != CLR_INVALID) {
					curColor = pc;
					InvalidateRect(hWnd, NULL, TRUE);
				}
				break;
			}
			if (curTool == 13) {                      // 多边形：逐点点击，回到起点或双击闭合
				if (!hdcMem) break;
				if (polyPts.size() >= 3 &&
					abs((int)polyPts[0].x - cx) < 7 && abs((int)polyPts[0].y - cy) < 7) {
					BlitInto(polyBackup);
					HPEN pn = GetCachedPen(curColor, 2);
					HGDIOBJ op = SelectObject(hdcMem, pn);
					Polygon(hdcMem, &polyPts[0], (int)polyPts.size());
					SelectObject(hdcMem, op);
					polyPts.clear();
					polyActive = false;
					if (polyBackup) { DeleteObject(polyBackup); polyBackup = NULL; }
					InvalidateRect(hWnd, NULL, FALSE);
					break;
				}
				if (!polyActive) {
					PushUndo();
					polyActive = true;
					if (polyBackup) DeleteObject(polyBackup);
					polyBackup = CopyCanvas();
					polyPts.clear();
				}
				POINT pt = {cx, cy};
				polyPts.push_back(pt);
				InvalidateRect(hWnd, NULL, FALSE);
				break;
			}
			if (curTool == 14) {                      // 放大镜：点一下切换 2x/4x/8x
				magOn = !magOn;
				if (magOn) magZoom = (magZoom == 2) ? 4 : (magZoom == 4 ? 8 : 2);
				InvalidateRect(hWnd, NULL, FALSE);
				break;
			}
			PushUndo();
			isDrawing = true;
			lastPoint.x = cx;
			lastPoint.y = cy;
			// 点一下也留痕
			if (hdcMem) {
				HPEN hPen = GetCachedPen(curTool == 3 ? RGB(255, 255, 255) : curColor,
										 curTool == 1 ? 6 : (curTool == 3 ? 10 : 2));
				HPEN hOld = (HPEN)SelectObject(hdcMem, hPen);
				MoveToEx(hdcMem, cx, cy, NULL);
				LineTo(hdcMem, cx, cy);
				SelectObject(hdcMem, hOld);
				InvalidateRect(hWnd, NULL, FALSE);
			}
			break;
		}
		
		case WM_MOUSEMOVE: {
			if (curTool == 14 && magOn) {
				magPt.x = (int)LOWORD(lParam) - kPalW;
				magPt.y = (int)HIWORD(lParam);
				InvalidateRect(hWnd, NULL, FALSE);
				break;
			}
			if (curTool == 13 && polyActive && hdcMem) {
				int mx = (int)LOWORD(lParam), my = (int)HIWORD(lParam);
				BlitInto(polyBackup);
				HPEN pn = GetCachedPen(curColor, 2);
				HGDIOBJ op = SelectObject(hdcMem, pn);
				MoveToEx(hdcMem, polyPts[0].x, polyPts[0].y, NULL);
				for (size_t i = 1; i < polyPts.size(); i++) LineTo(hdcMem, polyPts[i].x, polyPts[i].y);
				LineTo(hdcMem, mx - kPalW, my);
				SelectObject(hdcMem, op);
				InvalidateRect(hWnd, NULL, FALSE);
				break;
			}
			if (selBand || selMoving) {
				int mx = (int)LOWORD(lParam), my = (int)HIWORD(lParam);
				int cx = mx - kPalW, cy = my;
				if (selBand) {
					selRect.left = selStart.x < cx ? selStart.x : cx;
					selRect.right = selStart.x < cx ? cx : selStart.x;
					selRect.top = selStart.y < cy ? selStart.y : cy;
					selRect.bottom = selStart.y < cy ? cy : selStart.y;
				} else {
					selOffset.x = cx - selGrab.x;
					selOffset.y = cy - selGrab.y;
				}
				InvalidateRect(hWnd, NULL, FALSE);
				break;
			}
			if (curveDrag && hdcMem) {
				int mx = (int)LOWORD(lParam), my = (int)HIWORD(lParam);
				BlitInto(curveBackup);
				HPEN p = GetCachedPen(curColor, 2);
				HGDIOBJ op = SelectObject(hdcMem, p);
				MoveToEx(hdcMem, curveA.x, curveA.y, NULL);
				LineTo(hdcMem, mx - kPalW, my);
				SelectObject(hdcMem, op);
				curveB.x = mx - kPalW; curveB.y = my;
				InvalidateRect(hWnd, NULL, FALSE);
				break;
			}
			if (curvePhase == 1 && hdcMem) {
				int mx = (int)LOWORD(lParam), my = (int)HIWORD(lParam);
				BlitInto(curveBackup);
				CurveThrough(curveA.x, curveA.y, curveB.x, curveB.y, mx - kPalW, my);
				InvalidateRect(hWnd, NULL, FALSE);
				break;
			}
			if (shapeDrag && hdcMem) {
				int mx = (int)LOWORD(lParam), my = (int)HIWORD(lParam);
				int cx = mx - kPalW, cy = my;
				BlitInto(shapeBackup);
				DrawShape(shapeStart.x, shapeStart.y, cx, cy);
				InvalidateRect(hWnd, NULL, FALSE);
				break;
			}
			if (isDrawing && curTool == 11 && hdcMem) {
				int mx = (int)LOWORD(lParam), my = (int)HIWORD(lParam);
				SprayAt(mx - kPalW, my);
				InvalidateRect(hWnd, NULL, FALSE);
				break;
			}
			if (isDrawing && hdcMem) {
				int mx = (int)LOWORD(lParam), my = (int)HIWORD(lParam);
				int cx = mx - kPalW, cy = my;
				HPEN hPen = GetCachedPen(curTool == 3 ? RGB(255, 255, 255) : curColor,
										 curTool == 1 ? 6 : (curTool == 3 ? 10 : 2));
				HPEN hOld = (HPEN)SelectObject(hdcMem, hPen);
				MoveToEx(hdcMem, lastPoint.x, lastPoint.y, NULL);
				LineTo(hdcMem, cx, cy);
				SelectObject(hdcMem, hOld);
				lastPoint.x = cx;
				lastPoint.y = cy;
				InvalidateRect(hWnd, NULL, FALSE);
			}
			break;
		}
		
		case WM_LBUTTONDBLCLK: {
			if (curTool == 13 && polyActive && hdcMem && polyPts.size() >= 3) {
				BlitInto(polyBackup);
				HPEN pn = GetCachedPen(curColor, 2);
				HGDIOBJ op = SelectObject(hdcMem, pn);
				Polygon(hdcMem, &polyPts[0], (int)polyPts.size());
				SelectObject(hdcMem, op);
				polyPts.clear();
				polyActive = false;
				if (polyBackup) { DeleteObject(polyBackup); polyBackup = NULL; }
				InvalidateRect(hWnd, NULL, FALSE);
			}
			break;
		}
		
			case WM_RBUTTONDOWN: {
				int mx = (int)LOWORD(lParam), my = (int)HIWORD(lParam);
				if (mx < 78) {
					int col = (mx - 4) / 34, row = (my - 4) / 34;
					if (col >= 0 && col < 2 && row >= 0 && row < 8) {
						int idx = row * 2 + col;
						if (idx >= 0 && idx < 28) { bgColor = g_paintColors[idx]; InvalidateRect(hWnd, NULL, TRUE); }
					}
				}
				break;
			}

			case WM_LBUTTONUP: {
				if (curveDrag) {
				curveDrag = false;
				if (hdcMem) BlitInto(curveBackup);      // 抹掉拖出来的弦，等弯曲点
				curvePhase = 1;
				InvalidateRect(hWnd, NULL, FALSE);
				break;
			}
			if (selBand) {
				selBand = false;
				if (selRect.right - selRect.left > 2 && selRect.bottom - selRect.top > 2) selActive = true;
				InvalidateRect(hWnd, NULL, FALSE);
				break;
			}
			if (selMoving) {
				selMoving = false;
				int w = selRect.right - selRect.left, h = selRect.bottom - selRect.top;
				PasteBmp(selBmp, selRect.left + selOffset.x, selRect.top + selOffset.y, w, h);
				OffsetRect(&selRect, selOffset.x, selOffset.y);
				selOffset.x = selOffset.y = 0;
				if (selBmp) { DeleteObject(selBmp); selBmp = NULL; }
				selActive = false;
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			}
			if (shapeDrag) {
				shapeDrag = false;
				if (shapeBackup) { DeleteObject(shapeBackup); shapeBackup = NULL; }
				InvalidateRect(hWnd, NULL, FALSE);
			}
			isDrawing = false;
			break;
		}
		
		case WM_COMMAND: {
			int cmd = LOWORD(wParam);
			switch (cmd) {
			case 1001:
				PushUndo();
				if (hdcMem) {
					HBRUSH hWhite = GetCachedBrush(RGB(255, 255, 255));
					RECT r = {0, 0, canvasW, canvasH};
					FillRect(hdcMem, &r, hWhite);
					InvalidateRect(hWnd, NULL, TRUE);
				}
				haveSaved = false;
				break;
			case 1002: {
				OPENFILENAME ofn = {};
				char file[MAX_PATH] = "";
				ofn.lStructSize = sizeof(OPENFILENAME);
				ofn.hwndOwner = hWnd;
				ofn.lpstrFilter = "位图文件\0*.bmp\0所有文件\0*.*\0";
				ofn.lpstrFile = file;
				ofn.nMaxFile = MAX_PATH;
				ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
				if (GetOpenFileNameA(&ofn)) {
					HBITMAP hSrc = (HBITMAP)LoadImageA(NULL, file, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE | LR_CREATEDIBSECTION);
					if (hSrc && hdcMem) {
						HDC hTmp = CreateCompatibleDC(hdcMem);
						HGDIOBJ old = SelectObject(hTmp, hSrc);
						BITMAP bm;
						GetObject(hSrc, sizeof(bm), &bm);
						int w = bm.bmWidth < canvasW ? bm.bmWidth : canvasW;
						int hh = bm.bmHeight < canvasH ? bm.bmHeight : canvasH;
						BitBlt(hdcMem, 0, 0, w, hh, hTmp, 0, 0, SRCCOPY);
						SelectObject(hTmp, old);
						DeleteDC(hTmp);
						DeleteObject(hSrc);
						InvalidateRect(hWnd, NULL, TRUE);
					} else if (hSrc) {
						DeleteObject(hSrc);
					}
				}
				break;
			}
			case 1201: {          // 拖放 / 关联进来的图片
				if (!g_openBmpPath[0]) break;
				HBITMAP hSrc = (HBITMAP)LoadImageA(NULL, g_openBmpPath, IMAGE_BITMAP, 0, 0,
												   LR_LOADFROMFILE | LR_CREATEDIBSECTION);
				if (hSrc && hdcMem) {
					HDC hTmp = CreateCompatibleDC(hdcMem);
					HGDIOBJ old = SelectObject(hTmp, hSrc);
					BITMAP bm;
					GetObject(hSrc, sizeof(bm), &bm);
					PushUndo();
					int w = bm.bmWidth < canvasW ? bm.bmWidth : canvasW;
					int hh = bm.bmHeight < canvasH ? bm.bmHeight : canvasH;
					BitBlt(hdcMem, 0, 0, w, hh, hTmp, 0, 0, SRCCOPY);
					SelectObject(hTmp, old);
					DeleteDC(hTmp);
					DeleteObject(hSrc);
					char t[400];
					sprintf(t, "画图 - %s", g_openBmpPath);
					SetWindowTextA(hWnd, t);
					InvalidateRect(hWnd, NULL, TRUE);
				}
				g_openBmpPath[0] = 0;
				break;
			}
			case 1003: {
				OPENFILENAME ofn = {};
				char file[MAX_PATH] = "drawing.bmp";
				ofn.lStructSize = sizeof(OPENFILENAME);
				ofn.hwndOwner = hWnd;
				ofn.lpstrFilter = "位图文件\0*.bmp\0";
				ofn.lpstrFile = file;
				ofn.nMaxFile = MAX_PATH;
				ofn.lpstrDefExt = "bmp";
				ofn.Flags = OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY;
				if (GetSaveFileNameA(&ofn)) {
					if (PaintSaveBmp(file, hBitmap, hdcMem, canvasW, canvasH)) haveSaved = true;
				}
				break;
			}
			case 1008: {   // #16 画图打印：按页面设置把画布排到纸上，送虚拟打印机
				CreateDirectoryA("D:\\win3.1\\PRINT", NULL);
				double pw = 21.0, ph = 29.7;
				if (_stricmp(g_wrPaper, "Letter") == 0) { pw = 21.59; ph = 27.94; }
				if (g_wrOrient) { double t = pw; pw = ph; ph = t; }
				double ml = 2.5, mr = 2.5, mt = 2.5, mb = 2.5;
				sscanf(g_wrMargins, "%lf,%lf,%lf,%lf", &ml, &mr, &mt, &mb);
				int dpi = 96;
				int pageW = (int)((pw - ml - mr) * dpi / 2.54);
				int pageH = (int)((ph - mt - mb) * dpi / 2.54);
				if (pageW < 100) pageW = 100;
				if (pageH < 100) pageH = 100;
				// 页面位图
				HDC wdc = GetDC(hWnd);
				HDC pdc = CreateCompatibleDC(wdc);
				HBITMAP pbmp = CreateCompatibleBitmap(wdc, pageW, pageH);
				HGDIOBJ oldP = SelectObject(pdc, pbmp);
				RECT pr = { 0, 0, pageW, pageH };
				FillRect(pdc, &pr, GetCachedBrush(RGB(255, 255, 255)));
				// 等比缩放画布，居中放置，上方留 40px 给标题
				int availH = pageH - 70;
				double sx = (double)pageW / canvasW, sy = (double)availH / canvasH;
				double sc = sx < sy ? sx : sy;
				int dw = (int)(canvasW * sc), dh = (int)(canvasH * sc);
				int dx = (pageW - dw) / 2, dy = 50 + (availH - dh) / 2;
				SetStretchBltMode(pdc, HALFTONE);
				StretchBlt(pdc, dx, dy, dw, dh, hdcMem, 0, 0, canvasW, canvasH, SRCCOPY);
				// 画布边框 + 标题 + 尺寸说明
				HPEN bp = CreatePen(PS_SOLID, 1, RGB(120, 120, 120));
				HGDIOBJ obp = SelectObject(pdc, bp);
				Rectangle(pdc, dx - 1, dy - 1, dx + dw + 1, dy + dh + 1);
				SelectObject(pdc, obp);
				DeleteObject(bp);
				SetBkMode(pdc, TRANSPARENT);
				SetTextColor(pdc, RGB(0, 0, 0));
				char head[200];
				sprintf(head, "画图打印  %dx%d 像素  纸张 %s %s", canvasW, canvasH,
						g_wrPaper, g_wrOrient ? "横向" : "纵向");
				TextOutA(pdc, 10, 12, head, (int)strlen(head));
				char foot[200];
				sprintf(foot, "页边距 左%.1f 右%.1f 上%.1f 下%.1f cm", ml, mr, mt, mb);
				TextOutA(pdc, 10, pageH - 26, foot, (int)strlen(foot));
				SelectObject(pdc, oldP);
				DeleteDC(pdc);
				ReleaseDC(hWnd, wdc);
				// 存成 BMP 进打印目录
				int seq = 0;
				WIN32_FIND_DATAA fd;
				HANDLE hf = FindFirstFileA("D:\\win3.1\\PRINT\\PRINT_*.BMP", &fd);
				if (hf != INVALID_HANDLE_VALUE) {
					do { seq++; } while (FindNextFileA(hf, &fd));
					FindClose(hf);
				}
				char path[MAX_PATH * 2];
				sprintf(path, "D:\\win3.1\\PRINT\\PRINT_%03d.BMP", seq + 1);
				bool ok = false;
				{
					HDC sdc = CreateCompatibleDC(NULL);
					HGDIOBJ ob2 = SelectObject(sdc, pbmp);
					ok = PaintSaveBmp(path, pbmp, sdc, pageW, pageH);
					SelectObject(sdc, ob2);
					DeleteDC(sdc);
				}
				DeleteObject(pbmp);
				if (ok) {
					SYSTEMTIME st;
					Win31Now(&st);
					FILE* q = fopen("D:\\win3.1\\PRINT\\QUEUE.TXT", "ab");
					if (q) {
						fprintf(q, "%04d-%02d-%02d %02d:%02d:%02d\t画图\t%s\r\n",
								st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, path);
						fclose(q);
					}
					char msg[400];
					sprintf(msg, "已送往虚拟打印机（图片页）：\n%s\n页面 %dx%d 像素\n\n可在文件管理器里双击这个 BMP 看打印结果。",
							path, pageW, pageH);
					MessageBoxA(hWnd, msg, "打印", MB_OK | MB_ICONINFORMATION);
				} else MessageBoxA(hWnd, "写打印文件失败。", "打印", MB_ICONHAND);
				break;
			}
			case 1005: case 1006: {
				OPENFILENAME ofn = {};
				char file[MAX_PATH];
				sprintf(file, "drawing.%s", cmd == 1005 ? "png" : "jpg");
				ofn.lStructSize = sizeof(OPENFILENAME);
				ofn.hwndOwner = hWnd;
				ofn.lpstrFilter = cmd == 1005 ? "PNG 图片\0*.png\0" : "JPEG 图片\0*.jpg;*.jpeg\0";
				ofn.lpstrFile = file;
				ofn.nMaxFile = MAX_PATH;
				ofn.lpstrDefExt = cmd == 1005 ? "png" : "jpg";
				ofn.Flags = OFN_OVERWRITEPROMPT;
				if (GetSaveFileNameA(&ofn)) {
					if (ImgSaveHBITMAP(hBitmap, file, cmd == 1005 ? "image/png" : "image/jpeg")) {
						haveSaved = true;
						char msg[300];
						sprintf(msg, "已导出到 %s", file);
						MessageBoxA(hWnd, msg, "画图", MB_OK);
					} else MessageBoxA(hWnd, "导出失败：图片编码器不可用。", "画图", MB_ICONHAND);
				}
				break;
			}
			case 1004:
				DestroyWindow(hWnd);
				break;
			case 2001: case 2002: case 2003: case 2004:
			case 2006: case 2007: case 2008: case 2009: case 2010: case 2011:
			case 2012: case 2013: case 2014: case 2015: case 2016: {
				int map[] = {2001, 2002, 2003, 2004, 2006, 2007, 2008, 2009, 2010, 2011, 2012, 2013, 2014, 2015, 2016};
				int tool[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14};
				for (int i = 0; i < 15; i++)
					if (cmd == map[i]) curTool = tool[i];
				for (int i = 0; i < 15; i++)
					CheckMenuItem(GetMenu(hWnd), map[i], (cmd == map[i]) ? MF_CHECKED : MF_UNCHECKED);
				InvalidateRect(hWnd, NULL, TRUE);     // 左面板工具格高亮要立刻跟着变
				break;
			}
			case 2026: {   // 编辑颜色：改当前选中的色板格
				COLORREF nc = PickColor(hWnd, g_paintColors[g_paintPalSel]);
				g_paintColors[g_paintPalSel] = nc;
				curColor = nc;
				PaintPalSave();
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			}
			case 2101:   // 撤销
				if (!undoStack.empty()) {
					HBITMAP b = undoStack.back();
					undoStack.pop_back();
					HBITMAP cur = CopyCanvas();
					if (cur) redoStack.push_back(cur);
					BlitInto(b);
					DeleteObject(b);
					InvalidateRect(hWnd, NULL, FALSE);
				}
				break;
			case 2102:   // 重做
				if (!redoStack.empty()) {
					HBITMAP b = redoStack.back();
					redoStack.pop_back();
					HBITMAP cur = CopyCanvas();
					if (cur) undoStack.push_back(cur);
					BlitInto(b);
					DeleteObject(b);
					InvalidateRect(hWnd, NULL, FALSE);
				}
				break;
			case 2020:
			case 2021: {              // 渐变填充：线性（上→下）/ 径向（中心→四周）
				if (!hdcMem) break;
				PushUndo();
				RECT g = {0, 0, canvasW, canvasH};
				if (selActive) g = selRect;
				if (g.right <= g.left || g.bottom <= g.top) break;
				COLORREF c1 = curColor, c2 = RGB(255, 255, 255);
				int save = SaveDC(hdcMem);
				IntersectClipRect(hdcMem, g.left, g.top, g.right, g.bottom);
				if (cmd == 2020) {
					int nh = g.bottom - g.top;
					for (int y = 0; y < nh; y++) {
						int k = (nh > 1) ? (y * 255 / (nh - 1)) : 0;
						COLORREF c = RGB(GetRValue(c1) + (GetRValue(c2) - GetRValue(c1)) * k / 255,
										 GetGValue(c1) + (GetGValue(c2) - GetGValue(c1)) * k / 255,
										 GetBValue(c1) + (GetBValue(c2) - GetBValue(c1)) * k / 255);
						HBRUSH b = CreateSolidBrush(c);
						RECT r = {g.left, g.top + y, g.right, g.top + y + 1};
						FillRect(hdcMem, &r, b);
						DeleteObject(b);
					}
				} else {
					int cxx = (g.left + g.right) / 2, cyy = (g.top + g.bottom) / 2;
					int rx = (g.right - g.left) / 2, ry = (g.bottom - g.top) / 2;
					int steps = rx > ry ? rx : ry;
					if (steps < 1) steps = 1;
					HGDIOBJ opn = SelectObject(hdcMem, GetStockObject(NULL_PEN));
					for (int i = steps; i >= 0; i--) {
						int k = i * 255 / steps;
						COLORREF c = RGB(GetRValue(c1) + (GetRValue(c2) - GetRValue(c1)) * k / 255,
										 GetGValue(c1) + (GetGValue(c2) - GetGValue(c1)) * k / 255,
										 GetBValue(c1) + (GetBValue(c2) - GetBValue(c1)) * k / 255);
						HBRUSH b = CreateSolidBrush(c);
						HGDIOBJ ob = SelectObject(hdcMem, b);
						Ellipse(hdcMem, cxx - i, cyy - (ry * i / steps), cxx + i, cyy + (ry * i / steps));
						SelectObject(hdcMem, ob);
						DeleteObject(b);
					}
					SelectObject(hdcMem, opn);
				}
				RestoreDC(hdcMem, save);
				InvalidateRect(hWnd, NULL, FALSE);
				break;
			}
			case 2022: {              // 文字字体：字体 / 字号 / 粗斜体 / 颜色
				CHOOSEFONTA cf;
				ZeroMemory(&cf, sizeof(cf));
				cf.lStructSize = sizeof(cf);
				cf.hwndOwner = hWnd;
				cf.lpLogFont = &paintLf;
				cf.Flags = CF_SCREENFONTS | CF_INITTOLOGFONTSTRUCT | CF_EFFECTS;
				cf.rgbColors = curColor;
				if (ChooseFontA(&cf)) {
					if (paintFont) { DeleteObject(paintFont); paintFont = NULL; }
					if (cf.rgbColors != curColor) curColor = cf.rgbColors;
					InvalidateRect(hWnd, NULL, FALSE);
				}
				break;
			}
			case 2023: TransformSel(0); break;
			case 2024: TransformSel(1); break;
			case 2025: TransformSel(2); break;
			case 2110: TransparentPaste(); break;
			case 2111: FlipSel(true); break;
			case 2112: FlipSel(false); break;
			case 2113: InvertSel(); break;
			case 8601: case 8602: case 8604: case 8606: case 8608: {
				zoom = (cmd == 8601) ? 1 : (cmd == 8602) ? 2 : (cmd == 8604) ? 4 : (cmd == 8606) ? 6 : 8;
				int ids[5] = { 8601, 8602, 8604, 8606, 8608 };
				for (int i = 0; i < 5; i++)
					CheckMenuItem(GetMenu(hWnd), ids[i], MF_BYCOMMAND | (ids[i] == cmd ? MF_CHECKED : MF_UNCHECKED));
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			}
			case 8610:
				gridOn = !gridOn;
				CheckMenuItem(GetMenu(hWnd), 8610, MF_BYCOMMAND | (gridOn ? MF_CHECKED : MF_UNCHECKED));
				InvalidateRect(hWnd, NULL, TRUE);
				break;
			case 2005:
				PushUndo();
				if (hdcMem) {
					HBRUSH hWhite = GetCachedBrush(RGB(255, 255, 255));
					RECT r = {0, 0, canvasW, canvasH};
					FillRect(hdcMem, &r, hWhite);
					InvalidateRect(hWnd, NULL, TRUE);
				}
				break;
			case 3001:
				MessageBoxA(hWnd, "Windows 3.1 画图\n左侧色块点一下换色；工具：铅笔 / 画笔 / 填充 / 橡皮 / 直线 / 矩形 / 椭圆 / 文字\n编辑菜单可撤销、重做（最多 20 步）。", "关于画图", MB_OK);
				break;
			}
			break;
		}
		
		case WM_DESTROY: {
			if (hBitmap) DeleteObject(hBitmap);
			if (hdcMem) DeleteDC(hdcMem);
			for (size_t i = 0; i < undoStack.size(); i++) DeleteObject(undoStack[i]);
			for (size_t i = 0; i < redoStack.size(); i++) DeleteObject(redoStack[i]);
			undoStack.clear(); redoStack.clear();
			if (shapeBackup) { DeleteObject(shapeBackup); shapeBackup = NULL; }
			if (curveBackup) { DeleteObject(curveBackup); curveBackup = NULL; }
			if (selBmp) { DeleteObject(selBmp); selBmp = NULL; }
			if (polyBackup) { DeleteObject(polyBackup); polyBackup = NULL; }
			for (auto it = g_appWindows.begin(); it != g_appWindows.end(); ++it) {
				if (*it == hWnd) { g_appWindows.erase(it); break; }
			}
			break;
		}
		
	default:
		return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// ============================================================================
// part04.inc
// ============================================================================
// ======================== 终端 ========================
// ======================== 终端命令执行辅助 ========================
static std::string RunCmdCapture(const char* cmd) {
	std::string out;
	SECURITY_ATTRIBUTES sa = {sizeof(SECURITY_ATTRIBUTES), NULL, TRUE};
	HANDLE hRead, hWrite;
	if (!CreatePipe(&hRead, &hWrite, &sa, 0)) {
		out = "无法创建管道\r\n";
		return out;
	}
	SetHandleInformation(hRead, HANDLE_FLAG_INHERIT, 0);
	STARTUPINFOA si = {};
	si.cb = sizeof(si);
	si.dwFlags = STARTF_USESTDHANDLES;
	si.hStdOutput = hWrite;
	si.hStdError = hWrite;
	si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
	PROCESS_INFORMATION pi = {};
	char cmdline[2048];
	// 命令以引号开头（如编译命令 g++ 路径带空格）时，直接交给 CreateProcess 解析
	// （CreateProcess 的 CommandLineToArgv 规则正确处理带引号的路径参数，
	//   若再用 cmd /c 包一层双重引号，cmd 会把整串当成程序名导致
	//   "文件名、目录名或卷标语法不正确"）；
	// 普通命令（ping/dir 等 cmd 内建命令）才走 cmd.exe /c 拼接
	if (cmd[0] == '"')
		sprintf(cmdline, "%s", cmd);
	else
		sprintf(cmdline, "cmd.exe /c %s", cmd);
	if (CreateProcessA(NULL, cmdline, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
		CloseHandle(hWrite);
		char buf[4096];
		DWORD n;
		DWORD t0 = GetTickCount();
		// 轮询读管道，避免 ReadFile 永久阻塞；超过 15 秒强制结束
		while (true) {
			DWORD avail = 0;
			if (!PeekNamedPipe(hRead, NULL, 0, NULL, &avail, NULL)) break;
			if (avail > 0) {
				n = 0;
				if (!ReadFile(hRead, buf, sizeof(buf) - 1, &n, NULL) || n == 0) break;
				buf[n] = 0;
				out += buf;
				continue;
			}
			if (WaitForSingleObject(pi.hProcess, 50) == WAIT_OBJECT_0) {
				while (PeekNamedPipe(hRead, NULL, 0, NULL, &avail, NULL) && avail > 0) {
					n = 0;
					if (!ReadFile(hRead, buf, sizeof(buf) - 1, &n, NULL) || n == 0) break;
					buf[n] = 0;
					out += buf;
				}
				break;
			}
			if (GetTickCount() - t0 > 15000) {
				TerminateProcess(pi.hProcess, 1);
				out += "\r\n[命令超时 15 秒，进程已被终止]\r\n";
				break;
			}
		}
		CloseHandle(pi.hProcess);
		CloseHandle(pi.hThread);
	} else {
		CloseHandle(hWrite);
		char err[128];
		sprintf(err, "无法启动命令 (错误码 %lu)\r\n", (unsigned long)GetLastError());
		out = err;
	}
	CloseHandle(hRead);
	return out;
}

// 经典终端配色表（与 cmd color 命令一致）
static COLORREF TermColors[16] = {
	RGB(0, 0, 0), RGB(0, 0, 128), RGB(0, 128, 0), RGB(0, 128, 128),
	RGB(128, 0, 0), RGB(128, 0, 128), RGB(128, 128, 0), RGB(192, 192, 192),
	RGB(128, 128, 128), RGB(0, 0, 255), RGB(0, 255, 0), RGB(0, 255, 255),
	RGB(255, 0, 0), RGB(255, 0, 255), RGB(255, 255, 0), RGB(255, 255, 255)
};

static int HexNibble(char c) {
	if (c >= '0' && c <= '9') return c - '0';
	if (c >= 'a' && c <= 'f') return c - 'a' + 10;
	if (c >= 'A' && c <= 'F') return c - 'A' + 10;
	return -1;
}

// ======================== 终端（命令提示符 / PowerShell 共用） ========================
#define WM_CONSOLE_DONE (WM_APP + 10)

static std::string RunPSCommand(const char* cmd);   // 定义在本段之后

struct ConsoleData {
	HWND hEdit;
	bool isPS;
	bool busy;
	char dir[MAX_PATH];
	COLORREF fg;
	COLORREF bgColor;
	HBRUSH bg;
	HFONT font;
	WNDPROC oldEditProc;
	int promptPos;
};

struct ConsoleJob {
	HWND hWnd;
	std::string cmd;
	bool isPS;
};

static DWORD WINAPI ConsoleJobThread(LPVOID p) {
	ConsoleJob* job = (ConsoleJob*)p;
	std::string out;
	if (job->isPS) out = RunPSCommand(job->cmd.c_str());
	else out = RunCmdCapture(job->cmd.c_str());
	std::string* res = new std::string(out);
	if (!PostMessageA(job->hWnd, WM_CONSOLE_DONE, 0, (LPARAM)res)) delete res;
	delete job;
	return 0;
}

static void ConsoleLog(const char* fmt, ...);

static void ConsoleAppend(HWND hEdit, const char* text) {
	SendMessageA(hEdit, EM_SETSEL, (WPARAM)-1, (LPARAM)-1);
	SendMessageA(hEdit, EM_REPLACESEL, FALSE, (LPARAM)text);
	int l2 = GetWindowTextLengthA(hEdit);
	ConsoleLog("APPEND hEdit=%p len=%d text=%s\n", (void*)hEdit, l2, text);
	SendMessageA(hEdit, EM_SETSEL, (WPARAM)-1, (LPARAM)-1);
	SendMessageA(hEdit, EM_SCROLLCARET, 0, 0);
}

static void ConsolePrompt(ConsoleData* d) {
	char line[800];
	if (d->isPS) sprintf(line, "PS %s> ", d->dir);
	else sprintf(line, "%s> ", d->dir);
	ConsoleAppend(d->hEdit, line);
	int len = GetWindowTextLengthA(d->hEdit);
	d->promptPos = len;
}

static LRESULT CALLBACK ConsoleEditProc(HWND hEdit, UINT msg, WPARAM wParam, LPARAM lParam);
static WNDPROC g_consoleOldEditProc = NULL;

// ---- 终端彩蛋：AT 调制解调器 + 本地 BBS 仿真 ----
static int g_termSimMode = 0;        // 0=普通 cmd，1=AT 命令态，2=BBS 联机态
static int g_termBbsState = 0;       // BBS 内部状态：0=命令行 1=等标题 2=等正文
static std::string g_termBbsTitle;
static const char* g_bbsFile = "D:\\win3.1\\BBS.TXT";

static std::string ToUpperStr(const std::string& s) {
	std::string r = s;
	for (size_t i = 0; i < r.size(); i++) r[i] = (char)toupper((unsigned char)r[i]);
	return r;
}

static void BbsPrintAll(HWND hEdit) {
	FILE* f = fopen(g_bbsFile, "rb");
	if (!f) {
		ConsoleAppend(hEdit, "[留言板为空，输入 W 发表第一条留言]\r\n");
		return;
	}
	char line[1024];
	int n = 0;
	ConsoleAppend(hEdit, "---- 留言板 ----\r\n");
	while (fgets(line, sizeof(line), f)) {
		line[strcspn(line, "\r\n")] = 0;
		if (!line[0]) continue;
		n++;
		char buf[1100];
		sprintf(buf, "%d. %s\r\n", n, line);
		ConsoleAppend(hEdit, buf);
	}
	fclose(f);
	if (n == 0) ConsoleAppend(hEdit, "[留言板为空，输入 W 发表第一条留言]\r\n");
	char cnt[64];
	sprintf(cnt, "---- 共 %d 条 ----\r\n", n);
	ConsoleAppend(hEdit, cnt);
}

static void BbsSaveMessage(const std::string& title, const std::string& body) {
	FILE* f = fopen(g_bbsFile, "ab");
	if (!f) return;
	std::string rec = std::string("GUEST|") + title + "|" + body + "\r\n";
	fwrite(rec.c_str(), 1, rec.size(), f);
	fclose(f);
}

static void BbsBanner(HWND hEdit) {
	ConsoleAppend(hEdit,
		"\r\n"
		"+==================================================+\r\n"
		"|       C O M P U T E R   B U L L E T I N          |\r\n"
		"|            Win3.1 BBS  --  Node 1                |\r\n"
		"+==================================================+\r\n"
		"  欢迎光临！本站运行于 Windows 3.1 Terminal\r\n\r\n"
		"  H 帮助   L 留言板   R 读留言   W 写留言   Q 挂断\r\n\r\n");
}

// 返回 true 表示这条输入已被彩蛋逻辑消费
static void SimPrompt(ConsoleData* d, const char* p) {
	ConsoleAppend(d->hEdit, p);
	int len = GetWindowTextLengthA(d->hEdit);
	d->promptPos = len;   // 仿真态每行都重设输入起点，否则下一行会把前面的命令一起带上
}

// 返回 true 表示这条输入已被彩蛋逻辑消费
static bool TermEasterEgg(HWND hWnd, ConsoleData* d, const std::string& cmd) {
	std::string up = ToUpperStr(cmd);
	
	if (g_termSimMode == 2) {              // ------- BBS 联机态 -------
		if (g_termBbsState == 1) {         // 等标题
			g_termBbsTitle = cmd.empty() ? "无标题" : cmd;
			g_termBbsState = 2;
			SimPrompt(d, "正文：");
			return true;
		}
		if (g_termBbsState == 2) {         // 等正文
			BbsSaveMessage(g_termBbsTitle, cmd);
			g_termBbsState = 0;
			ConsoleAppend(d->hEdit, "\r\n[留言已发表]\r\n");
			BbsPrintAll(d->hEdit);
			SimPrompt(d, "\r\nBBS> ");
			return true;
		}
		if (up == "Q") {
			g_termSimMode = 0;
			ConsoleAppend(d->hEdit, "\r\nNO CARRIER\r\n\r\n");
			ConsolePrompt(d);
			return true;
		}
		if (up == "H" || up == "?") {
			ConsoleAppend(d->hEdit,
				"L 留言板说明   R 读取全部留言   W 发表留言\r\n"
				"Q 挂断（回到 AT 命令态）\r\n");
			SimPrompt(d, "BBS> ");
			return true;
		}
		if (up == "L") {
			ConsoleAppend(d->hEdit, "留言板：本机 D:\\win3.1\\BBS.TXT，所有留言永久保存\r\n");
			SimPrompt(d, "BBS> ");
			return true;
		}
		if (up == "R") {
			BbsPrintAll(d->hEdit);
			SimPrompt(d, "BBS> ");
			return true;
		}
		if (up == "W") {
			g_termBbsState = 1;
			SimPrompt(d, "标题：");
			return true;
		}
		ConsoleAppend(d->hEdit, "未知命令，按 H 查看帮助\r\n");
		SimPrompt(d, "BBS> ");
		return true;
	}
	
	if (g_termSimMode == 1) {              // ------- AT 命令态 -------
		if (up == "ATH" || up == "ATH0") {
			g_termSimMode = 0;
			ConsoleAppend(d->hEdit, "\r\nOK\r\n\r\n");
			ConsolePrompt(d);
			return true;
		}
		if (up.compare(0, 4, "ATDT") == 0) {
			std::string num = cmd.substr(4);
			while (!num.empty() && num[0] == ' ') num.erase(0, 1);
			ConsoleAppend(d->hEdit, "\r\n拨号中...\r\n");
			char b[256];
			sprintf(b, "ATDT%s\r\n", num.c_str());
			ConsoleAppend(d->hEdit, b);
			ConsoleAppend(d->hEdit, "CONNECT 14400/ARQ/V32/LAPM\r\n");
			g_termSimMode = 2;
			g_termBbsState = 0;
			BbsBanner(d->hEdit);
			SimPrompt(d, "BBS> ");
			return true;
		}
		if (up == "ATI" || up == "ATI0" || up == "ATI4") {
			ConsoleAppend(d->hEdit,
				"\r\nWin3.1 Modem 14400\r\n"
				"Firmware 1.01  (c) 1992 Microsoft\r\n"
				"Serial 000-W31-BBS\r\n"
				"OK\r\n");
			SimPrompt(d, "AT> ");
			return true;
		}
		if (up == "ATZ") {
			ConsoleAppend(d->hEdit, "OK\r\n");
			SimPrompt(d, "AT> ");
			return true;
		}
		if (up == "AT" || up.compare(0, 2, "AT") == 0) {
			ConsoleAppend(d->hEdit, "OK\r\n");
			SimPrompt(d, "AT> ");
			return true;
		}
		if (up == "HELP" || up == "?") {
			ConsoleAppend(d->hEdit,
				"AT 彩蛋（调制解调器仿真）：\r\n"
				"  AT            返回 OK\r\n"
				"  ATI4          查询调制解调器型号\r\n"
				"  ATDT<号码>    拨号并连上本地 BBS，如 atdt 555-0123\r\n"
				"  ATH           挂断，回到 cmd\r\n"
				"  exit          退出 AT 态\r\n");
			SimPrompt(d, "AT> ");
			return true;
		}
		if (up == "EXIT") {
			g_termSimMode = 0;
			ConsolePrompt(d);
			return true;
		}
		ConsoleAppend(d->hEdit, "未知 AT 命令：AT 测试，atdt 555-0123 拨号，help 看说明\r\n");
		SimPrompt(d, "AT> ");
		return true;
	}
	
	// ------- 普通 cmd 态：识别进入彩蛋的命令 -------
	if (up == "AT" || up == "ATZ" || up.compare(0, 4, "ATDT") == 0 || up == "ATI" || up == "ATI4") {
		ConsoleAppend(d->hEdit, "[调制解调器终端仿真，输入 ATH 挂断，help 查看全部]\r\n");
		g_termSimMode = 1;
		return TermEasterEgg(hWnd, d, cmd);
	}
	if (up == "BBS" || up == "DIAL") {
		ConsoleAppend(d->hEdit, "拨号中...\r\nCONNECT 14400/ARQ/V32/LAPM\r\n");
		g_termSimMode = 2;
		g_termBbsState = 0;
		BbsBanner(d->hEdit);
		SimPrompt(d, "BBS> ");
		return true;
	}
	return false;
}

static void ConsoleLog(const char* fmt, ...);

static void ConsoleDoEnter(HWND hWnd, ConsoleData* d) {
	if (d->busy) {
		ConsoleAppend(d->hEdit, "\r\n[上一条命令仍在执行，请稍候]\r\n");
		ConsolePrompt(d);
		return;
	}
	int len = GetWindowTextLengthA(d->hEdit);
	std::string text;
	text.resize(len + 1);
	GetWindowTextA(d->hEdit, &text[0], len + 1);
	text.resize(len);
	if (d->promptPos < 0 || d->promptPos > (int)text.size()) d->promptPos = len;
	std::string cmd = text.substr(d->promptPos);
	while (!cmd.empty() && (cmd[cmd.size() - 1] == '\r' || cmd[cmd.size() - 1] == '\n')) cmd.erase(cmd.size() - 1);
	size_t s = 0;
	while (s < cmd.size() && (cmd[s] == ' ' || cmd[s] == '\t')) s++;
	cmd = cmd.substr(s);
	while (!cmd.empty() && cmd[cmd.size() - 1] == ' ') cmd.erase(cmd.size() - 1);
	
	ConsoleAppend(d->hEdit, "\r\n");
	if (cmd.empty()) {
		ConsolePrompt(d);
		return;
	}
	
	// 终端彩蛋优先：AT 态 / BBS 联机态里的所有输入都归彩蛋处理
	if (!d->isPS && g_termSimMode != 0 && TermEasterEgg(hWnd, d, cmd)) return;
	if (cmd == "cls") {
		SetWindowTextA(d->hEdit, "");
		ConsolePrompt(d);
		return;
	}
	if (cmd == "exit") {
		DestroyWindow(hWnd);
		return;
	}
	if (cmd == "help") {
		if (d->isPS) {
			ConsoleAppend(d->hEdit, "可用命令：\r\n"
				"  help                 显示本帮助\r\n"
				"  cd <路径>            切换目录\r\n"
				"  cls                  清屏\r\n"
				"  exit                 关闭窗口\r\n"
				"  其余任意 PowerShell 命令可直接输入，如 Get-Process、Get-Date、ls\r\n");
		} else {
			ConsoleAppend(d->hEdit, "可用命令：\r\n"
				"  help                 显示本帮助\r\n"
				"  dir                  列出当前目录\r\n"
				"  cd <路径>            切换目录\r\n"
				"  color <fg/hex>       设置前景色，如 color 0A（0-9A-F 两位十六进制）\r\n"
				"  cls                  清屏\r\n"
				"  exit                 关闭窗口\r\n"
				"  ping / ipconfig / 其他 cmd 命令可直接输入\r\n");
		}
		ConsolePrompt(d);
		return;
	}
	if (cmd.size() >= 2 && cmd.compare(0, 2, "cd") == 0 && (cmd.size() == 2 || cmd[2] == ' ' || cmd[2] == '\t')) {
		std::string path = cmd.size() > 2 ? cmd.substr(3) : "";
		size_t ps = 0;
		while (ps < path.size() && path[ps] == ' ') ps++;
		path = path.substr(ps);
		if (path.empty()) {
			ConsoleAppend(d->hEdit, d->dir);
			ConsoleAppend(d->hEdit, "\r\n");
		} else if (path == "..") {
			SetCurrentDirectoryA("..");
			GetCurrentDirectoryA(MAX_PATH, d->dir);
		} else if (SetCurrentDirectoryA(path.c_str())) {
			GetCurrentDirectoryA(MAX_PATH, d->dir);
		} else {
			ConsoleAppend(d->hEdit, "系统找不到指定的路径。\r\n");
		}
		ConsolePrompt(d);
		return;
	}
	if (!d->isPS && cmd.size() >= 5 && cmd.compare(0, 5, "color") == 0 && (cmd.size() == 5 || cmd[5] == ' ')) {
		std::string p = cmd.size() > 5 ? cmd.substr(6) : "";
		size_t ps2 = 0;
		while (ps2 < p.size() && p[ps2] == ' ') ps2++;
		p = p.substr(ps2);
		if (p.size() >= 2) {
			int bg = HexNibble(p[0]);
			int fg = HexNibble(p[1]);
			if (bg >= 0 && fg >= 0) {
				d->fg = TermColors[fg];
				d->bgColor = TermColors[bg];
				if (d->bg) DeleteObject(d->bg);
				d->bg = CreateSolidBrush(d->bgColor);
				InvalidateRect(d->hEdit, NULL, TRUE);
				ConsoleAppend(d->hEdit, "颜色已设置\r\n");
			} else {
				ConsoleAppend(d->hEdit, "无效的颜色参数\r\n");
			}
		} else if (p.empty()) {
			char cur[96];
			sprintf(cur, "当前颜色：背景/前景用 color XY 设置\r\n");
			ConsoleAppend(d->hEdit, cur);
		} else {
			ConsoleAppend(d->hEdit, "用法: color <背景><前景>，如 color 0A\r\n");
		}
		ConsolePrompt(d);
		return;
	}
	
	// 彩蛋入口：at / bbs / dial
	if (!d->isPS && TermEasterEgg(hWnd, d, cmd)) return;
	
	// 外部命令交给后台线程，界面不阻塞
	d->busy = true;
	ConsoleJob* job = new ConsoleJob;
	job->hWnd = hWnd;
	job->cmd = cmd;
	job->isPS = d->isPS;
	HANDLE th = CreateThread(NULL, 0, ConsoleJobThread, job, 0, NULL);
	if (th) CloseHandle(th);
	else { d->busy = false; ConsoleAppend(d->hEdit, "无法创建执行线程\r\n"); ConsolePrompt(d); }
}

static void ConsoleLog(const char* fmt, ...) {
	FILE* f = fopen("D:\\win3.1\\console_debug.log", "a");
	if (!f) return;
	va_list ap;
	va_start(ap, fmt);
	vfprintf(f, fmt, ap);
	va_end(ap);
	fclose(f);
}

static LRESULT CALLBACK ConsoleEditProc(HWND hEdit, UINT msg, WPARAM wParam, LPARAM lParam) {
	HWND hWnd = GetParent(hEdit);
	ConsoleData* d = (ConsoleData*)GetWindowLongPtrA(hWnd, GWLP_USERDATA);
	if (msg == WM_SETTEXT || msg == WM_GETTEXT || msg == WM_GETTEXTLENGTH)
		ConsoleLog("edit msg=%u d=%p old=%p\n", msg, (void*)d, (void*)g_consoleOldEditProc);
	switch (msg) {
		case WM_KEYDOWN:
			if (wParam == VK_RETURN) {
				if (d) ConsoleDoEnter(hWnd, d);
				return 0;
			}
			break;
		case WM_CHAR:
			if (wParam == '\r' || wParam == '\n') return 0;
			break;
	}
	if (!g_consoleOldEditProc) return DefWindowProcA(hEdit, msg, wParam, lParam);
	return CallWindowProcA(g_consoleOldEditProc, hEdit, msg, wParam, lParam);
}

static LRESULT CALLBACK ConsoleCommonProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, bool isPS) {
	ConsoleData* d = (ConsoleData*)GetWindowLongPtrA(hWnd, GWLP_USERDATA);
	
	switch (msg) {
		case WM_CREATE: {
			d = new ConsoleData;
			memset(d, 0, sizeof(ConsoleData));
			d->isPS = isPS;
			d->busy = false;
			d->fg = RGB(220, 220, 220);
			d->bgColor = RGB(0, 0, 0);
			d->bg = CreateSolidBrush(d->bgColor);
			d->font = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
								 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
								 CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, "Microsoft YaHei");
			GetCurrentDirectoryA(MAX_PATH, d->dir);
			SetWindowLongPtrA(hWnd, GWLP_USERDATA, (LONG_PTR)d);
			
			RECT rect;
			GetClientRect(hWnd, &rect);
			d->hEdit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
									   WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL |
									   WS_VSCROLL | ES_WANTRETURN | ES_NOHIDESEL,
									   4, 4, rect.right - 8, rect.bottom - 8, hWnd, (HMENU)100, g_hInst, NULL);
			SendMessage(d->hEdit, WM_SETFONT, (WPARAM)d->font, TRUE);
			g_consoleOldEditProc = (WNDPROC)SetWindowLongPtrA(d->hEdit, GWLP_WNDPROC, (LONG_PTR)ConsoleEditProc);
			d->oldEditProc = g_consoleOldEditProc;
			ConsoleLog("CREATE isPS=%d d=%p hEdit=%p old=%p\n", (int)isPS, (void*)d, (void*)d->hEdit, (void*)g_consoleOldEditProc);
			
			ConsoleAppend(d->hEdit, isPS
				? "Windows 3.1 PowerShell（真实引擎）\r\n直接在窗口里输入命令，按回车执行。help 查看帮助。\r\n\r\n"
				: "Windows 3.1 命令提示符（真实 cmd）\r\n直接在窗口里输入命令，按回车执行。help 查看帮助。\r\n\r\n");
			ConsolePrompt(d);
			SetFocus(d->hEdit);
			break;
		}
		
		case WM_SIZE: {
			RECT rect;
			GetClientRect(hWnd, &rect);
			if (d && d->hEdit) SetWindowPos(d->hEdit, NULL, 4, 4, rect.right - 8, rect.bottom - 8, SWP_NOZORDER);
			break;
		}
		
		case WM_CTLCOLOREDIT: {
			if (d) {
				SetTextColor((HDC)wParam, d->fg);
				SetBkColor((HDC)wParam, d->bgColor);
				return (LRESULT)d->bg;
			}
			return (LRESULT)GetStockObject(BLACK_BRUSH);
		}
		
		case WM_CTLCOLORSTATIC: {
			if (d) {
				SetTextColor((HDC)wParam, d->fg);
				SetBkColor((HDC)wParam, d->bgColor);
				return (LRESULT)d->bg;
			}
			return (LRESULT)GetStockObject(BLACK_BRUSH);
		}
		
		case WM_CONSOLE_DONE: {
			std::string* res = (std::string*)lParam;
			if (d && res) {
				std::string out = *res;
				delete res;
				if (out.empty()) out = "(命令已执行，无输出)\r\n";
				ConsoleAppend(d->hEdit, out.c_str());
				if (out.size() < 2 || (out[out.size() - 1] != '\n')) ConsoleAppend(d->hEdit, "\r\n");
				d->busy = false;
				ConsolePrompt(d);
			} else if (res) {
				delete res;
			}
			break;
		}
		
		case WM_DESTROY: {
			if (d) {
				if (d->bg) DeleteObject(d->bg);
				if (d->font) DeleteObject(d->font);
				SetWindowLongPtrA(hWnd, GWLP_USERDATA, 0);
				delete d;
			}
			for (auto it = g_appWindows.begin(); it != g_appWindows.end(); ++it) {
				if (*it == hWnd) { g_appWindows.erase(it); break; }
			}
			break;
		}
		
	default:
		return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

LRESULT CALLBACK TerminalWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	return ConsoleCommonProc(hWnd, msg, wParam, lParam, false);
}

// ======================== PowerShell 模拟终端 ========================
static const char* g_powershellPath = "C:\\Windows\\System32\\WindowsPowerShell\\v1.0\\powershell.exe";
static const char* g_gppPath = "D:\\mingw64\\bin\\g++.exe";
static const char* g_pythonPath = "C:\\Users\\karry\\AppData\\Local\\Programs\\Python\\Python313\\python.exe";

static std::string RunPSCommand(const char* cmd) {
	std::string out;
	SECURITY_ATTRIBUTES sa = {sizeof(SECURITY_ATTRIBUTES), NULL, TRUE};
	HANDLE hRead, hWrite;
	if (!CreatePipe(&hRead, &hWrite, &sa, 0)) return out;
	SetHandleInformation(hRead, HANDLE_FLAG_INHERIT, 0);
	STARTUPINFOA si = {};
	si.cb = sizeof(si);
	si.dwFlags = STARTF_USESTDHANDLES;
	si.hStdOutput = hWrite;
	si.hStdError = hWrite;
	si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
	PROCESS_INFORMATION pi = {};
	char cmdline[2100];
	sprintf(cmdline, "\"%s\" -NoProfile -NonInteractive -Command \"%s\"", g_powershellPath, cmd);
	if (CreateProcessA(NULL, cmdline, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
		CloseHandle(hWrite);
		char buf[4096];
		DWORD n;
		DWORD t0 = GetTickCount();
		while (true) {
			DWORD avail = 0;
			if (!PeekNamedPipe(hRead, NULL, 0, NULL, &avail, NULL)) break;
			if (avail > 0) {
				n = 0;
				if (!ReadFile(hRead, buf, sizeof(buf) - 1, &n, NULL) || n == 0) break;
				buf[n] = 0;
				out += buf;
				continue;
			}
			if (WaitForSingleObject(pi.hProcess, 50) == WAIT_OBJECT_0) {
				while (PeekNamedPipe(hRead, NULL, 0, NULL, &avail, NULL) && avail > 0) {
					n = 0;
					if (!ReadFile(hRead, buf, sizeof(buf) - 1, &n, NULL) || n == 0) break;
					buf[n] = 0;
					out += buf;
				}
				break;
			}
			if (GetTickCount() - t0 > 15000) {
				TerminateProcess(pi.hProcess, 1);
				out += "\r\n[命令超时 15 秒，进程已被终止]\r\n";
				break;
			}
		}
		CloseHandle(pi.hProcess);
		CloseHandle(pi.hThread);
	} else {
		CloseHandle(hWrite);
		char err[128];
		sprintf(err, "无法启动 PowerShell (错误码 %lu)\r\n", (unsigned long)GetLastError());
		out = err;
	}
	CloseHandle(hRead);
	return out;
}

LRESULT CALLBACK PShellWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	return ConsoleCommonProc(hWnd, msg, wParam, lParam, true);
}

// ======================== 代码编辑器通用函数 ========================
static bool CodeEditSave(HWND hEdit, const char* fileName) {
	int len = GetWindowTextLength(hEdit) + 1;
	std::string text;
	text.resize(len > 1 ? len : 1);
	if (len > 1) GetWindowTextA(hEdit, &text[0], len);
	text.resize(strlen(text.c_str()));
	FILE* f = fopen(fileName, "wb");
	if (!f) return false;
	fwrite(text.c_str(), 1, text.size(), f);
	fclose(f);
	return true;
}

static bool CodeEditSaveAs(HWND hWnd, HWND hEdit, const char* filter, char* fileName) {
	char buf[MAX_PATH] = "";
	if (fileName[0]) strcpy(buf, fileName);
	OPENFILENAME ofn = {};
	ofn.lStructSize = sizeof(OPENFILENAME);
	ofn.hwndOwner = hWnd;
	ofn.lpstrFilter = filter;
	ofn.lpstrFile = buf;
	ofn.nMaxFile = MAX_PATH;
	ofn.Flags = OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY;
	if (!GetSaveFileName(&ofn)) return false;
	strcpy(fileName, buf);
	return CodeEditSave(hEdit, fileName);
}

static bool CodeEditOpen(HWND hWnd, HWND hEdit, const char* filter, char* fileName) {
	char buf[MAX_PATH] = "";
	OPENFILENAME ofn = {};
	ofn.lStructSize = sizeof(OPENFILENAME);
	ofn.hwndOwner = hWnd;
	ofn.lpstrFilter = filter;
	ofn.lpstrFile = buf;
	ofn.nMaxFile = MAX_PATH;
	ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
	if (!GetOpenFileName(&ofn)) return false;
	FILE* f = fopen(buf, "rb");
	if (!f) return false;
	std::string text;
	char chunk[4097];
	size_t r;
	while ((r = fread(chunk, 1, 4096, f)) > 0) {
		chunk[r] = 0;
		text += chunk;
	}
	fclose(f);
	SetWindowTextA(hEdit, text.c_str());
	strcpy(fileName, buf);
	return true;
}

// ======================== 代码高亮（RichEdit） ========================
static const char* g_cppKeywords[] = {
	"alignas","alignof","and","and_eq","asm","auto","bitand","bitor","bool","break",
	"case","catch","char","class","compl","const","constexpr","continue","default","delete",
	"do","double","else","enum","explicit","export","extern","false","float","for","friend",
	"goto","if","inline","int","long","mutable","namespace","new","noexcept","not","not_eq",
	"nullptr","operator","or","or_eq","private","protected","public","register","return",
	"short","signed","sizeof","static","static_assert","static_cast","struct","switch",
	"template","this","thread_local","throw","true","try","typedef","typeid","typename",
	"union","unsigned","using","virtual","void","volatile","while","xor","xor_eq", NULL
};

static const char* g_pyKeywords[] = {
	"False","None","True","and","as","assert","async","await","break","class","continue",
	"def","del","elif","else","except","finally","for","from","global","if","import","in",
	"is","lambda","nonlocal","not","or","pass","raise","return","try","while","with","yield", NULL
};

static bool IsWordKeyword(const char* word, const char* const* kws) {
	for (int i = 0; kws[i]; i++)
		if (strcmp(word, kws[i]) == 0) return true;
	return false;
}

static void RichColorRange(HWND hEdit, int start, int len, COLORREF color, bool bold) {
	if (len <= 0) return;
	CHARRANGE sel;
	sel.cpMin = start;
	sel.cpMax = start + len;
	SendMessage(hEdit, EM_EXSETSEL, 0, (LPARAM)&sel);
	CHARFORMAT2A cf = {};
	cf.cbSize = sizeof(cf);
	cf.dwMask = CFM_COLOR | CFM_BOLD | CFM_BACKCOLOR;
	cf.crTextColor = color;
	cf.crBackColor = RGB(255, 255, 255);  // 重高亮时同时清掉错误行背景
	cf.dwEffects = bold ? CFE_BOLD : 0;
	SendMessage(hEdit, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);
}

// 重置全部文本为默认黑色，并返回当前文本
static std::string RichResetAndGet(HWND hEdit) {
	int len = GetWindowTextLength(hEdit);
	std::string text;
	if (len > 0) {
		text.resize(len + 1);
		GetWindowTextA(hEdit, &text[0], len + 1);
		text.resize(len);
	}
	RichColorRange(hEdit, 0, len, RGB(0, 0, 0), false);
	return text;
}

static void HighlightCpp(HWND hEdit) {
	int len = GetWindowTextLength(hEdit);
	if (len > 200000) return;  // 大文件跳过高亮
	std::string text = RichResetAndGet(hEdit);
	const char* s = text.c_str();
	const char* p = s;
	while (*p) {
		// 预处理指令 #include ... 整行绿色
		if (*p == '#') {
			const char* e = strchr(p, '\n');
			int l = e ? (int)(e - p) : (int)strlen(p);
			RichColorRange(hEdit, (int)(p - s), l, RGB(0, 128, 0), false);
			p = e ? e : p + l;
			continue;
		}
		// 行注释 //
		if (p[0] == '/' && p[1] == '/') {
			const char* e = strchr(p, '\n');
			int l = e ? (int)(e - p) : (int)strlen(p);
			RichColorRange(hEdit, (int)(p - s), l, RGB(0, 128, 0), false);
			p = e ? e : p + l;
			continue;
		}
		// 块注释 /* */
		if (p[0] == '/' && p[1] == '*') {
			const char* e = strstr(p + 2, "*/");
			int l = e ? (int)(e + 2 - p) : (int)strlen(p);
			RichColorRange(hEdit, (int)(p - s), l, RGB(0, 128, 0), false);
			p += l;
			continue;
		}
		// 字符串 / 字符
		if (*p == '"' || *p == '\'') {
			char q = *p;
			const char* e = p + 1;
			while (*e && *e != q) {
				if (*e == '\\' && e[1]) e += 2;
				else e++;
			}
			if (*e) e++;
			RichColorRange(hEdit, (int)(p - s), (int)(e - p), RGB(192, 0, 0), false);
			p = e;
			continue;
		}
		// 数字（含十六进制、浮点后缀；+/- 仅允许跟在 e/E 指数后）
		if ((*p >= '0' && *p <= '9') || (*p == '.' && p[1] >= '0' && p[1] <= '9')) {
			const char* e = p;
			bool prevE = false;
			while (*e && (isdigit((unsigned char)*e) ||
						  (*e >= 'a' && *e <= 'f') || (*e >= 'A' && *e <= 'F') ||
						  *e == '.' || *e == 'x' || *e == 'X' || *e == 'e' || *e == 'E' ||
						  *e == 'u' || *e == 'U' || *e == 'l' || *e == 'L')) {
				if (*e == '+' || *e == '-') { if (!prevE) break; }
				prevE = (*e == 'e' || *e == 'E');
				e++;
			}
			RichColorRange(hEdit, (int)(p - s), (int)(e - p), RGB(128, 0, 128), false);
			p = e;
			continue;
		}
		// 标识符 / 关键字
		if (isalpha((unsigned char)*p) || *p == '_') {
			const char* e = p;
			while (isalnum((unsigned char)*e) || *e == '_') e++;
			int wl = (int)(e - p);
			if (wl < 64) {
				char word[64];
				memcpy(word, p, wl);
				word[wl] = 0;
				if (IsWordKeyword(word, g_cppKeywords))
					RichColorRange(hEdit, (int)(p - s), wl, RGB(0, 0, 192), true);
			}
			p = e;
			continue;
		}
		p++;
	}
}

static void HighlightPython(HWND hEdit) {
	int len = GetWindowTextLength(hEdit);
	if (len > 200000) return;
	std::string text = RichResetAndGet(hEdit);
	const char* s = text.c_str();
	const char* p = s;
	while (*p) {
		// 注释 #
		if (*p == '#') {
			const char* e = strchr(p, '\n');
			int l = e ? (int)(e - p) : (int)strlen(p);
			RichColorRange(hEdit, (int)(p - s), l, RGB(0, 128, 0), false);
			p = e ? e : p + l;
			continue;
		}
		// 字符串（含三引号）
		if (*p == '"' || *p == '\'') {
			char q = *p;
			bool triple = (p[1] == q && p[2] == q);
			const char* e = p + (triple ? 3 : 1);
			while (*e) {
				if (triple && e[0] == q && e[1] == q && e[2] == q) { e += 3; break; }
				if (!triple && *e == q) { e++; break; }
				if (*e == '\\' && e[1]) e += 2;
				else e++;
			}
			RichColorRange(hEdit, (int)(p - s), (int)(e - p), RGB(192, 0, 0), false);
			p = e;
			continue;
		}
		// 数字（+/- 仅允许跟在 e/E 指数后）
		if (*p >= '0' && *p <= '9') {
			const char* e = p;
			bool prevE = false;
			while (*e && (isdigit((unsigned char)*e) || *e == '.' || *e == '_' ||
						  (*e >= 'a' && *e <= 'f') || (*e >= 'A' && *e <= 'F') ||
						  *e == 'x' || *e == 'X' || *e == 'e' || *e == 'E' ||
						  *e == 'j' || *e == 'J')) {
				if (*e == '+' || *e == '-') { if (!prevE) break; }
				prevE = (*e == 'e' || *e == 'E');
				e++;
			}
			RichColorRange(hEdit, (int)(p - s), (int)(e - p), RGB(128, 0, 128), false);
			p = e;
			continue;
		}
		// 标识符 / 关键字
		if (isalpha((unsigned char)*p) || *p == '_') {
			const char* e = p;
			while (isalnum((unsigned char)*e) || *e == '_') e++;
			int wl = (int)(e - p);
			if (wl < 64) {
				char word[64];
				memcpy(word, p, wl);
				word[wl] = 0;
				if (IsWordKeyword(word, g_pyKeywords))
					RichColorRange(hEdit, (int)(p - s), wl, RGB(0, 0, 192), true);
			}
			p = e;
			continue;
		}
		p++;
	}
}

// 从编译/运行输出中解析错误行号（1 起始），0 表示未解析到；errMsg 存放错误信息
static int ParseErrorLine(const std::string& out, std::string& errMsg, bool isPython) {
	if (isPython) {
		// File "...", line N, in ...  取最后一个 "line N"（最内层调用帧）
		size_t errPos = out.find("Error");
		if (errPos == std::string::npos) return 0;
		int line = 0;
		size_t pos = out.find("line ");
		while (pos != std::string::npos && pos < errPos) {
			size_t d = pos + 5;
			if (d < out.size() && isdigit((unsigned char)out[d])) {
				int v = 0;
				while (d < out.size() && isdigit((unsigned char)out[d])) { v = v * 10 + (out[d] - '0'); d++; }
				line = v;
			}
			pos = out.find("line ", pos + 1);
		}
		// 取错误消息所在行文本
		size_t ls = out.rfind('\n', errPos);
		size_t le = out.find('\n', errPos);
		errMsg = out.substr(ls == std::string::npos ? 0 : ls + 1,
							le == std::string::npos ? std::string::npos : le - (ls == std::string::npos ? 0 : ls + 1));
		return line;
	}
	// g++: file.cpp:12:10: error: ... 或 file.cpp:12: error:
	size_t E = out.find(": error:");
	if (E == std::string::npos) E = out.find(": fatal error:");
	if (E == std::string::npos) return 0;
	int line = 0;
	size_t P1 = out.rfind(':', E - 1);
	size_t P2 = (P1 != std::string::npos) ? out.rfind(':', P1 - 1) : std::string::npos;
	if (P2 != std::string::npos && P1 > P2 + 1) {
		bool allNum = true;
		int val = 0;
		for (size_t k = P2 + 1; k < P1; k++) {
			if (!isdigit((unsigned char)out[k])) { allNum = false; break; }
			val = val * 10 + (out[k] - '0');
		}
		if (allNum) line = val;
	}
	size_t ls = out.rfind('\n', E);
	size_t le = out.find('\n', E);
	errMsg = out.substr(ls == std::string::npos ? 0 : ls + 1,
						le == std::string::npos ? std::string::npos : le - (ls == std::string::npos ? 0 : ls + 1));
	return line;
}

// 高亮指定行（浅红背景）并滚动到该行
static void HighlightErrorLine(HWND hEdit, int line) {
	if (line <= 0) return;
	int charIdx = (int)SendMessage(hEdit, EM_LINEINDEX, line - 1, 0);
	if (charIdx < 0) return;
	int lineLen = (int)SendMessage(hEdit, EM_LINELENGTH, line - 1, 0);
	CHARRANGE cr;
	SendMessage(hEdit, EM_EXGETSEL, 0, (LPARAM)&cr);  // 保存原选区
	CHARRANGE sel;
	sel.cpMin = charIdx;
	sel.cpMax = charIdx + lineLen;
	SendMessage(hEdit, EM_EXSETSEL, 0, (LPARAM)&sel);
	SendMessage(hEdit, EM_SCROLLCARET, 0, 0);
	CHARFORMAT2A cf = {};
	cf.cbSize = sizeof(cf);
	cf.dwMask = CFM_BACKCOLOR;
	cf.crBackColor = RGB(255, 235, 235);
	SendMessage(hEdit, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);
	SendMessage(hEdit, EM_EXSETSEL, 0, (LPARAM)&cr);  // 恢复原选区，避免选中蓝盖住背景
}

// 重新高亮并尽量恢复光标与滚动位置
static void RepaintHighlight(HWND hEdit, bool python) {
	CHARRANGE cr;
	SendMessage(hEdit, EM_EXGETSEL, 0, (LPARAM)&cr);
	int topLine = (int)SendMessage(hEdit, EM_GETFIRSTVISIBLELINE, 0, 0);
	if (python) HighlightPython(hEdit);
	else HighlightCpp(hEdit);
	SendMessage(hEdit, EM_EXSETSEL, 0, (LPARAM)&cr);
	int curTop = (int)SendMessage(hEdit, EM_GETFIRSTVISIBLELINE, 0, 0);
	SendMessage(hEdit, EM_LINESCROLL, 0, topLine - curTop);
}

// ======================== C++ 编辑器 ========================
LRESULT CALLBACK CppEditWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	static HWND hEdit = NULL;
	static HWND hOut = NULL;
	static HWND hStatus = NULL;
	static char fileName[MAX_PATH] = "";
	
	auto DoCompile = [&](bool runAfter) {
		if (fileName[0] == 0) {
			if (!CodeEditSaveAs(hWnd, hEdit, "C++ 源文件\0*.cpp;*.cc;*.cxx\0所有文件\0*.*\0", fileName)) {
				SetWindowText(hStatus, "已取消：请先保存文件");
				return;
			}
		} else {
			CodeEditSave(hEdit, fileName);
		}
		char exePath[MAX_PATH];
		strcpy(exePath, fileName);
		char* dot = strrchr(exePath, '.');
		if (dot) *dot = 0;
		strcat(exePath, ".exe");
		
		char cmd[2200];
		// -x c++ 强制按 C++ 编译，防止文件没有 .cpp 扩展名时被 ld 当成链接器脚本输入
		sprintf(cmd, "\"%s\" -x c++ \"%s\" -o \"%s\" -std=c++17 -Wall", g_gppPath, fileName, exePath);
		std::string result = RunCmdCapture(cmd);
		
		SetWindowTextA(hOut, result.c_str());
		if (result.find("error:") == std::string::npos) {
			char st[300];
			sprintf(st, "编译成功 -> %s", exePath);
			SetWindowText(hStatus, st);
			RepaintHighlight(hEdit, false);  // 清掉旧错误行背景
			if (runAfter) ShellExecuteA(hWnd, "open", exePath, NULL, NULL, SW_SHOWNORMAL);
		} else {
			std::string errMsg;
			int errLine = ParseErrorLine(result, errMsg, false);
			if (errLine > 0) {
				if (errMsg.length() > 80) { errMsg = errMsg.substr(0, 80); errMsg += "..."; }
				char st[420];
				sprintf(st, "第 %d 行出错：%s", errLine, errMsg.c_str());
				SetWindowText(hStatus, st);
				HighlightErrorLine(hEdit, errLine);
			} else {
				SetWindowText(hStatus, "编译失败，请查看下方错误信息");
			}
		}
	};
	
	switch (msg) {
		case WM_CREATE: {
		RECT rect;
		GetClientRect(hWnd, &rect);
		
		HMENU hMenu = CreateMenu();
		HMENU hFileMenu = CreatePopupMenu();
		AppendMenu(hFileMenu, MF_STRING, 100, "新建");
		AppendMenu(hFileMenu, MF_STRING, 101, "打开...");
		AppendMenu(hFileMenu, MF_STRING, 102, "保存");
		AppendMenu(hFileMenu, MF_STRING, 103, "另存为...");
		AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hFileMenu, MF_STRING, 104, "退出");
		HMENU hBuildMenu = CreatePopupMenu();
		AppendMenu(hBuildMenu, MF_STRING, 110, "编译");
		AppendMenu(hBuildMenu, MF_STRING, 111, "编译并运行");
		AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFileMenu, "文件");
		AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hBuildMenu, "编译");
		SetMenu(hWnd, hMenu);
		
		HFONT hCodeFont = CreateFont(17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
									 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
									 CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
									 DEFAULT_PITCH | FF_DONTCARE, "Consolas");
		
		hEdit = CreateWindowEx(WS_EX_CLIENTEDGE, "RichEdit20A", "",
							   WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL |
							   WS_VSCROLL | ES_AUTOHSCROLL | WS_HSCROLL,
							   10, 10, rect.right - 20, rect.bottom - 170, hWnd, (HMENU)200, g_hInst, NULL);
		SendMessage(hEdit, WM_SETFONT, (WPARAM)hCodeFont, TRUE);
		
		hOut = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "编译输出区",
							  WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL |
							  ES_READONLY | WS_VSCROLL,
							  10, rect.bottom - 155, rect.right - 20, 115, hWnd, NULL, g_hInst, NULL);
		SendMessage(hOut, WM_SETFONT, (WPARAM)hCodeFont, TRUE);
		
		hStatus = CreateWindow("STATIC", "就绪",
							   WS_CHILD | WS_VISIBLE | SS_SUNKEN,
							   10, rect.bottom - 32, rect.right - 20, 24, hWnd, NULL, g_hInst, NULL);
		SendMessage(hStatus, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
		
		// 文件管理器双击传入的 .cpp 直接载入
		if (g_openCppPath[0]) {
			FILE* f = fopen(g_openCppPath, "rb");
			if (f) {
				std::string text;
				char chunk[4097];
				size_t r;
				while ((r = fread(chunk, 1, 4096, f)) > 0) {
					chunk[r] = 0;
					text += chunk;
				}
				fclose(f);
				SetWindowTextA(hEdit, text.c_str());
				RepaintHighlight(hEdit, false);  // 载入后立即高亮
				strcpy(fileName, g_openCppPath);
				char t[400];
				sprintf(t, "C++ 编辑器 - %s", g_openCppPath);
				SetWindowText(hWnd, t);
				SetWindowText(hStatus, g_openCppPath);
			}
			g_openCppPath[0] = 0;
		}
		
		DeleteObject(hCodeFont);
		SetFocus(hEdit);
		break;
	}
		
		case WM_SIZE: {
			RECT rect;
			GetClientRect(hWnd, &rect);
			if (hEdit) SetWindowPos(hEdit, NULL, 10, 10, rect.right - 20, rect.bottom - 170, SWP_NOZORDER);
			if (hOut) SetWindowPos(hOut, NULL, 10, rect.bottom - 155, rect.right - 20, 115, SWP_NOZORDER);
			if (hStatus) SetWindowPos(hStatus, NULL, 10, rect.bottom - 32, rect.right - 20, 24, SWP_NOZORDER);
			break;
		}
		
		case WM_COMMAND: {
			int id = LOWORD(wParam);
			int notif = HIWORD(wParam);
			// 代码编辑区内容变化 → 重新高亮
			if (id == 200 && notif == EN_CHANGE) {
				RepaintHighlight(hEdit, false);
				break;
			}
			switch (id) {
			case 100:
				SetWindowText(hEdit, "");
				fileName[0] = 0;
				SetWindowText(hWnd, "C++ 编辑器 - 无标题");
				SetWindowText(hStatus, "新建文件");
				break;
			case 101:
				if (CodeEditOpen(hWnd, hEdit, "C++ 源文件\0*.cpp;*.cc;*.cxx;*.h\0所有文件\0*.*\0", fileName)) {
					char t[300];
					sprintf(t, "C++ 编辑器 - %s", fileName);
					SetWindowText(hWnd, t);
					SetWindowText(hStatus, fileName);
					RepaintHighlight(hEdit, false);  // 打开后立即高亮
				}
				break;
			case 102:
				if (fileName[0] == 0) {
					if (!CodeEditSaveAs(hWnd, hEdit, "C++ 源文件\0*.cpp;*.cc;*.cxx\0所有文件\0*.*\0", fileName))
						break;
				} else {
					CodeEditSave(hEdit, fileName);
				}
				SetWindowText(hStatus, "已保存");
				break;
			case 103:
				if (CodeEditSaveAs(hWnd, hEdit, "C++ 源文件\0*.cpp;*.cc;*.cxx\0所有文件\0*.*\0", fileName))
					SetWindowText(hStatus, "已保存");
				break;
			case 104:
				DestroyWindow(hWnd);
				break;
			case 110:
				DoCompile(false);
				break;
			case 111:
				DoCompile(true);
				break;
			}
			break;
		}
		
		case WM_DESTROY: {
			for (auto it = g_appWindows.begin(); it != g_appWindows.end(); ++it) {
				if (*it == hWnd) { g_appWindows.erase(it); break; }
			}
			break;
		}
		
	default:
		return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// ======================== Python 编辑器 ========================
LRESULT CALLBACK PyEditWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	static HWND hEdit = NULL;
	static HWND hOut = NULL;
	static HWND hStatus = NULL;
	static char fileName[MAX_PATH] = "";
	
	auto DoRun = [&]() {
		if (fileName[0] == 0) {
			if (!CodeEditSaveAs(hWnd, hEdit, "Python 源文件\0*.py\0所有文件\0*.*\0", fileName)) {
				SetWindowText(hStatus, "已取消：请先保存文件");
				return;
			}
		} else {
			CodeEditSave(hEdit, fileName);
		}
		char cmd[2200];
		sprintf(cmd, "\"%s\" \"%s\"", g_pythonPath, fileName);
		std::string result = RunCmdCapture(cmd);
		if (result.empty()) result = "(程序已结束，无输出)\r\n";
		SetWindowTextA(hOut, result.c_str());
		std::string errMsg;
		int errLine = ParseErrorLine(result, errMsg, true);
		if (errLine > 0) {
			if (errMsg.length() > 80) { errMsg = errMsg.substr(0, 80); errMsg += "..."; }
			char st[420];
			sprintf(st, "第 %d 行出错：%s", errLine, errMsg.c_str());
			SetWindowText(hStatus, st);
			HighlightErrorLine(hEdit, errLine);
		} else {
			SetWindowText(hStatus, "运行完成");
			RepaintHighlight(hEdit, true);  // 清掉旧错误行背景
		}
	};
	
	switch (msg) {
		case WM_CREATE: {
		RECT rect;
		GetClientRect(hWnd, &rect);
		
		HMENU hMenu = CreateMenu();
		HMENU hFileMenu = CreatePopupMenu();
		AppendMenu(hFileMenu, MF_STRING, 100, "新建");
		AppendMenu(hFileMenu, MF_STRING, 101, "打开...");
		AppendMenu(hFileMenu, MF_STRING, 102, "保存");
		AppendMenu(hFileMenu, MF_STRING, 103, "另存为...");
		AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hFileMenu, MF_STRING, 104, "退出");
		HMENU hRunMenu = CreatePopupMenu();
		AppendMenu(hRunMenu, MF_STRING, 110, "运行");
		AppendMenu(hRunMenu, MF_SEPARATOR, 0, NULL);
		AppendMenu(hRunMenu, MF_STRING, 130, "安装 pip 包...");
		AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFileMenu, "文件");
		AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hRunMenu, "运行");
		SetMenu(hWnd, hMenu);
		
		HFONT hCodeFont = CreateFont(17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
									 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
									 CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
									 DEFAULT_PITCH | FF_DONTCARE, "Consolas");
		
		hEdit = CreateWindowEx(WS_EX_CLIENTEDGE, "RichEdit20A", "",
							   WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL |
							   WS_VSCROLL | ES_AUTOHSCROLL | WS_HSCROLL,
							   10, 10, rect.right - 20, rect.bottom - 170, hWnd, (HMENU)200, g_hInst, NULL);
		SendMessage(hEdit, WM_SETFONT, (WPARAM)hCodeFont, TRUE);
		
		hOut = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "运行输出区",
							  WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL |
							  ES_READONLY | WS_VSCROLL,
							  10, rect.bottom - 155, rect.right - 20, 115, hWnd, NULL, g_hInst, NULL);
		SendMessage(hOut, WM_SETFONT, (WPARAM)hCodeFont, TRUE);
		
		hStatus = CreateWindow("STATIC", "就绪",
							   WS_CHILD | WS_VISIBLE | SS_SUNKEN,
							   10, rect.bottom - 32, rect.right - 20, 24, hWnd, NULL, g_hInst, NULL);
		SendMessage(hStatus, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
		
		// 文件管理器双击传入的 .py 直接载入
		if (g_openPyPath[0]) {
			FILE* f = fopen(g_openPyPath, "rb");
			if (f) {
				std::string text;
				char chunk[4097];
				size_t r;
				while ((r = fread(chunk, 1, 4096, f)) > 0) {
					chunk[r] = 0;
					text += chunk;
				}
				fclose(f);
				SetWindowTextA(hEdit, text.c_str());
				RepaintHighlight(hEdit, true);  // 载入后立即高亮
				strcpy(fileName, g_openPyPath);
				char t[400];
				sprintf(t, "Python 编辑器 - %s", g_openPyPath);
				SetWindowText(hWnd, t);
				SetWindowText(hStatus, g_openPyPath);
			}
			g_openPyPath[0] = 0;
		}
		
		DeleteObject(hCodeFont);
		SetFocus(hEdit);
		break;
	}
		
		case WM_SIZE: {
			RECT rect;
			GetClientRect(hWnd, &rect);
			if (hEdit) SetWindowPos(hEdit, NULL, 10, 10, rect.right - 20, rect.bottom - 170, SWP_NOZORDER);
			if (hOut) SetWindowPos(hOut, NULL, 10, rect.bottom - 155, rect.right - 20, 115, SWP_NOZORDER);
			if (hStatus) SetWindowPos(hStatus, NULL, 10, rect.bottom - 32, rect.right - 20, 24, SWP_NOZORDER);
			break;
		}
		
		case WM_COMMAND: {
			int id = LOWORD(wParam);
			int notif = HIWORD(wParam);
			// 代码编辑区内容变化 → 重新高亮
			if (id == 200 && notif == EN_CHANGE) {
				RepaintHighlight(hEdit, true);
				break;
			}
			switch (id) {
			case 100:
				SetWindowText(hEdit, "");
				fileName[0] = 0;
				SetWindowText(hWnd, "Python 编辑器 - 无标题");
				SetWindowText(hStatus, "新建文件");
				break;
			case 101:
				if (CodeEditOpen(hWnd, hEdit, "Python 源文件\0*.py\0所有文件\0*.*\0", fileName)) {
					char t[300];
					sprintf(t, "Python 编辑器 - %s", fileName);
					SetWindowText(hWnd, t);
					SetWindowText(hStatus, fileName);
					RepaintHighlight(hEdit, true);  // 打开后立即高亮
				}
				break;
			case 102:
				if (fileName[0] == 0) {
					if (!CodeEditSaveAs(hWnd, hEdit, "Python 源文件\0*.py\0所有文件\0*.*\0", fileName))
						break;
				} else {
					CodeEditSave(hEdit, fileName);
				}
				SetWindowText(hStatus, "已保存");
				break;
			case 103:
				if (CodeEditSaveAs(hWnd, hEdit, "Python 源文件\0*.py\0所有文件\0*.*\0", fileName))
					SetWindowText(hStatus, "已保存");
				break;
			case 104:
				DestroyWindow(hWnd);
				break;
			case 110:
				DoRun();
				break;
			case 130: {
				std::string pkg = Win31Prompt(hWnd, "安装 pip 包",
											  "要装哪个包？（例如 requests、numpy、pillow）", "");
				if (pkg.empty()) break;
				SetWindowText(hStatus, "正在安装...");
				std::string cmd = "\"" + std::string(g_pythonPath) + "\" -m pip install " + pkg;
				std::string out = RunCmdCapture(cmd.c_str());
				if (out.empty()) out = "(pip 没有输出)";
				SetWindowTextA(hOut, out.c_str());
				if (out.find("Successfully installed") != std::string::npos ||
					out.find("Requirement already satisfied") != std::string::npos)
					SetWindowText(hStatus, "安装完成，可以 import 了");
				else
					SetWindowText(hStatus, "安装结束，请看下方输出");
				break;
			}
			}
			break;
		}
		
		case WM_DESTROY: {
			for (auto it = g_appWindows.begin(); it != g_appWindows.end(); ++it) {
				if (*it == hWnd) { g_appWindows.erase(it); break; }
			}
			break;
		}
		
	default:
		return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// ======================== 最小化到桌面图标 + 窗口控制菜单 + 任务列表 ========================
static WNDPROC SubFindOrig(HWND h) {
	for (size_t i = 0; i < g_subs.size(); i++)
		if (g_subs[i].hWnd == h) return g_subs[i].orig;
	return NULL;
}

static void SubRemove(HWND h) {
	for (size_t i = 0; i < g_subs.size(); i++)
		if (g_subs[i].hWnd == h) { g_subs.erase(g_subs.begin() + i); return; }
}

static void DeskIconRect(int i, RECT* r) {
	RECT cr;
	GetClientRect(g_hDesktop, &cr);
	r->left = 14;
	r->right = r->left + 64;
	r->bottom = cr.bottom - 12 - i * 80;
	r->top = r->bottom - 72;
}

void DeskIconAdd(HWND hWnd) {
	for (size_t i = 0; i < g_deskIcons.size(); i++)
		if (g_deskIcons[i] == hWnd) return;
	g_deskIcons.push_back(hWnd);
}

void DeskIconRemove(HWND hWnd) {
	for (size_t i = 0; i < g_deskIcons.size(); i++)
		if (g_deskIcons[i] == hWnd) { g_deskIcons.erase(g_deskIcons.begin() + i); return; }
}

// 桌面图标排列：0=按名称 1=按类型 2=按大小 3=自动（按名称）
static void DeskSortIcons(int mode) {
	if (g_deskIcons.size() < 2) { InvalidateRect(g_hDesktop, NULL, TRUE); return; }
	std::vector<HWND> v = g_deskIcons;
	std::stable_sort(v.begin(), v.end(), [mode](HWND a, HWND b) {
		if (!IsWindow(a)) return false;
		if (!IsWindow(b)) return true;
		if (mode == 1) {   // 类型：按窗口类名
			char ca[128] = "", cb[128] = "";
			GetClassNameA(a, ca, sizeof(ca)); GetClassNameA(b, cb, sizeof(cb));
			int c = _stricmp(ca, cb);
			if (c) return c < 0;
		} else if (mode == 2) {   // 大小：按窗口面积
			RECT ra, rb; GetWindowRect(a, &ra); GetWindowRect(b, &rb);
			long sa = (long)(ra.right - ra.left) * (ra.bottom - ra.top);
			long sb = (long)(rb.right - rb.left) * (rb.bottom - rb.top);
			if (sa != sb) return sa > sb;
		}
		char ta[256] = "", tb[256] = "";
		GetWindowTextA(a, ta, sizeof(ta)); GetWindowTextA(b, tb, sizeof(tb));
		return _stricmp(ta, tb) < 0;
	});
	g_deskIcons = v;
	InvalidateRect(g_hDesktop, NULL, TRUE);
}

// 还原淡入用的状态（同一时刻只会有一个窗口在淡入）
static BYTE g_fadeAlpha = 255;
static DWORD g_fadeT0 = 0;
static HWND g_fadeWnd = NULL;
static const UINT WM31_FADE_TIMER = 0x5A31;

static void DeskIconRestore(HWND hWnd) {
	if (!IsWindow(hWnd)) return;
	DeskIconRemove(hWnd);
	// 还原淡入：AnimateWindow 对本机“显示”这一步不生效（只对隐藏生效），
	// 所以自己滚 WS_EX_LAYERED 的 alpha：0 -> 255，16ms 一帧，约 160ms
	long ex = GetWindowLongA(hWnd, GWL_EXSTYLE);
	SetWindowLongA(hWnd, GWL_EXSTYLE, ex | WS_EX_LAYERED);
	// 改 WS_EX_LAYERED 必须带 SWP_FRAMECHANGED，否则 alpha 不参与 DWM 合成
	SetWindowPos(hWnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_FRAMECHANGED);
	SetLayeredWindowAttributes(hWnd, 0, 0, LWA_ALPHA);   // 先全透明，避免第一帧闪白
	ShowWindow(hWnd, SW_SHOW);
	g_fadeAlpha = 0;
	g_fadeT0 = GetTickCount();
	g_fadeWnd = hWnd;
	SetTimer(hWnd, WM31_FADE_TIMER, 16, NULL);
	SetForegroundWindow(hWnd);
	if (g_hDesktop) InvalidateRect(g_hDesktop, NULL, TRUE);
}

// ======================== 桌面快捷方式（.LNK） ========================
static const char* DESK_LINK_DIR = "D:\\win3.1\\DESKTOP";

// .LNK 可能是本程序写的（ANSI/GBK），也可能是用户拿记事本改过的（UTF-8），这里统一成 ANSI 再显示
static std::string DeskLinkAnsi(const std::string& s) {
	bool hi = false;
	for (size_t i = 0; i < s.size(); i++) if ((unsigned char)s[i] >= 0x80) { hi = true; break; }
	if (!hi) return s;
	int wn = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.c_str(), (int)s.size(), NULL, 0);
	if (wn <= 0) return s;
	std::wstring w((size_t)wn, L'\0');
	MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.c_str(), (int)s.size(), &w[0], wn);
	int an = WideCharToMultiByte(CP_ACP, 0, w.c_str(), wn, NULL, 0, NULL, NULL);
	if (an <= 0) return s;
	std::string a((size_t)an, '\0');
	WideCharToMultiByte(CP_ACP, 0, w.c_str(), wn, &a[0], an, NULL, NULL);
	return a;
}

static void DeskLinksLoad() {
	g_deskLinks.clear();
	CreateDirectoryA(DESK_LINK_DIR, NULL);
	WIN32_FIND_DATAA fd;
	HANDLE h = FindFirstFileA("D:\\win3.1\\DESKTOP\\*.LNK", &fd);
	if (h != INVALID_HANDLE_VALUE) {
		do {
			if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
			DeskLink L;
			L.file = fd.cFileName;
			L.name = fd.cFileName;
			size_t dot = L.name.find_last_of('.');
			if (dot != std::string::npos) L.name = L.name.substr(0, dot);
			L.target = "";
			char path[MAX_PATH * 2];
			sprintf(path, "D:\\win3.1\\DESKTOP\\%s", fd.cFileName);
			FILE* f = fopen(path, "rb");
			if (f) {
				char line[512];
				while (fgets(line, sizeof(line), f)) {
					std::string l = line;
					while (!l.empty() && (l[l.size() - 1] == '\n' || l[l.size() - 1] == '\r')) l.erase(l.size() - 1);
					if (l.size() > 5 && l.compare(0, 5, "Name=") == 0) L.name = l.substr(5);
					else if (l.size() > 7 && l.compare(0, 7, "Target=") == 0) L.target = l.substr(7);
				}
				fclose(f);
			}
			L.name = DeskLinkAnsi(L.name);
			if (L.target.empty()) L.target = L.name; else L.target = DeskLinkAnsi(L.target);
			g_deskLinks.push_back(L);
		} while (FindNextFileA(h, &fd));
		FindClose(h);
	}
	std::stable_sort(g_deskLinks.begin(), g_deskLinks.end(), [](const DeskLink& a, const DeskLink& b) {
		return _stricmp(a.name.c_str(), b.name.c_str()) < 0;
	});
}

static void DeskLinkRect(int i, RECT* r) {
	RECT cr;
	if (!g_hDesktop) { SetRect(r, 0, 0, 0, 0); return; }
	GetClientRect(g_hDesktop, &cr);
	r->left = 14 + 104;                  // 第二列：左边一列留给最小化窗口
	r->right = r->left + 64;
	r->bottom = cr.bottom - 12 - i * 80;
	r->top = r->bottom - 72;
}

static void DeskLinkLaunch(int i) {
	if (i < 0 || i >= (int)g_deskLinks.size()) return;
	const std::string t = g_deskLinks[i].target;
	if (!_strnicmp(t.c_str(), "app:", 4)) {      // app:202 这类直接投桌面命令号
		PostMessageA(g_hDesktop, WM_COMMAND, (WPARAM)atoi(t.c_str() + 4), 0);
		return;
	}
	DispatchOpenPath(t.c_str(), g_hDesktop);     // 文件/网址按关联打开
}


// 由一个真实路径生成桌面快捷方式（拖放 / 文件管理器「发送到桌面」共用）
static bool DeskLinkCreateFromPath(const char* path, char* outName) {
	if (!path || !path[0]) return false;
	char nm[220];
	const char* bs = strrchr(path, '\\');
	strcpy(nm, bs ? bs + 1 : path);
	char* dot = strrchr(nm, '.');
	if (dot && dot != nm) *dot = 0;
	CreateDirectoryA(DESK_LINK_DIR, NULL);
	char lp[MAX_PATH * 2];
	sprintf(lp, "D:\\win3.1\\DESKTOP\\%s.LNK", nm);
	FILE* f = fopen(lp, "wb");
	if (!f) return false;
	fprintf(f, "[Shortcut]\r\nName=%s\r\nTarget=%s\r\n", nm, path);
	fclose(f);
	if (outName) strcpy(outName, nm);
	return true;
}

static bool DeskLinkCreate(HWND owner) {
	if (!InputDlgAsk(owner, "新建快捷方式：名称", "记事本")) return false;
	std::string name = g_inputResult;
	if (name.empty()) return false;
	if (!InputDlgAsk(owner, "新建快捷方式：目标（app:202 或文件/网址）", "app:202")) return false;
	std::string target = g_inputResult;
	if (target.empty()) return false;
	CreateDirectoryA(DESK_LINK_DIR, NULL);
	char path[MAX_PATH * 2];
	sprintf(path, "D:\\win3.1\\DESKTOP\\%s.LNK", name.c_str());
	FILE* f = fopen(path, "wb");
	if (!f) {
		MessageBoxA(owner, "快捷方式创建失败（DESKTOP 目录不可写）。", "桌面", MB_OK | MB_ICONERROR);
		return false;
	}
	fprintf(f, "[Shortcut]\r\nName=%s\r\nTarget=%s\r\n", name.c_str(), target.c_str());
	fclose(f);
	DeskLinksLoad();
	if (g_hDesktop) InvalidateRect(g_hDesktop, NULL, TRUE);
	return true;
}

static void DeskLinkDelete(int i) {
	if (i < 0 || i >= (int)g_deskLinks.size()) return;
	char path[MAX_PATH * 2];
	sprintf(path, "D:\\win3.1\\DESKTOP\\%s", g_deskLinks[i].file.c_str());
	DeleteFileA(path);
	g_deskLinks.erase(g_deskLinks.begin() + i);
	g_deskMenuLink = -1;
	if (g_hDesktop) InvalidateRect(g_hDesktop, NULL, TRUE);
}

// #38 桌面图标离屏预渲染：底板每帧都要画，先烘成两张小位图（普通 / 快捷方式），之后只 BitBlt
static HDC s_glyphDc[2] = { NULL, NULL };
static HBITMAP s_glyphBmp[2] = { NULL, NULL };
static HFONT s_iconFont = NULL;

static void DeskGlyphBuild(int k, bool shortcut) {
	HDC screen = GetDC(NULL);
	s_glyphDc[k] = CreateCompatibleDC(screen);
	s_glyphBmp[k] = CreateCompatibleBitmap(screen, 64, 46);
	SelectObject(s_glyphDc[k], s_glyphBmp[k]);
	RECT box = { 0, 0, 64, 46 };
	HBRUSH hb = CreateSolidBrush(RGB(0xC0, 0xC0, 0xC0));
	FillRect(s_glyphDc[k], &box, hb);
	DeleteObject(hb);
	Draw3DRect(s_glyphDc[k], &box, true);
	RECT icon = { 15, 6, 49, 40 };
	HBRUSH wb = CreateSolidBrush(RGB(255, 255, 255));
	FillRect(s_glyphDc[k], &icon, wb);
	DeleteObject(wb);
	RECT tb = { icon.left, icon.top, icon.right, icon.top + 6 };
	HBRUSH bb = CreateSolidBrush(RGB(0, 0, 128));
	FillRect(s_glyphDc[k], &tb, bb);
	DeleteObject(bb);
	FrameRect(s_glyphDc[k], &icon, (HBRUSH)GetStockObject(BLACK_BRUSH));
	if (shortcut) {
		POINT tri[3] = { { icon.right - 14, icon.bottom - 13 }, { icon.right - 3, icon.bottom - 13 },
						{ icon.right - 3, icon.bottom - 2 } };
		HBRUSH ab = CreateSolidBrush(RGB(0, 0, 128));
		HGDIOBJ ob = SelectObject(s_glyphDc[k], ab);
		Polygon(s_glyphDc[k], tri, 3);
		SelectObject(s_glyphDc[k], ob);
		DeleteObject(ab);
	}
	ReleaseDC(NULL, screen);
}

void DrawDesktopIcons(HDC hdc) {
	// 以前没有最小化窗口就直接返回，桌面快捷方式也跟着画不出来
	if (g_deskIcons.empty() && g_deskLinks.empty()) return;
	// #38：底板只烘一次；字体也共享，不再每个图标 CreateFont/CreateSolidBrush
	if (!s_iconFont) {
		s_iconFont = CreateFontA(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
						  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
						  DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "SimSun");
	}
	for (int k = 0; k < 2; k++)
		if (!s_glyphDc[k]) DeskGlyphBuild(k, k == 1);
	HGDIOBJ hOld = SelectObject(hdc, s_iconFont);
	SetBkMode(hdc, TRANSPARENT);
	SetTextColor(hdc, RGB(0, 0, 0));
	for (size_t i = 0; i < g_deskIcons.size(); i++) {
		HWND h = g_deskIcons[i];
		if (!IsWindow(h)) continue;
		RECT r;
		DeskIconRect((int)i, &r);
		BitBlt(hdc, r.left, r.top, 64, 46, s_glyphDc[0], 0, 0, SRCCOPY);
		char title[128] = "";
		GetWindowTextA(h, title, sizeof(title));
		RECT tr = { r.left - 6, r.top + 48, r.right + 6, r.bottom };
		DrawTextA(hdc, title, -1, &tr, DT_CENTER | DT_TOP | DT_WORDBREAK | DT_END_ELLIPSIS);
	}
	for (size_t i = 0; i < g_deskLinks.size(); i++) {
		RECT r;
		DeskLinkRect((int)i, &r);
		BitBlt(hdc, r.left, r.top, 64, 46, s_glyphDc[1], 0, 0, SRCCOPY);
		RECT tr = { r.left - 6, r.top + 48, r.right + 6, r.bottom };
		DrawTextA(hdc, g_deskLinks[i].name.c_str(), -1, &tr,
				  DT_CENTER | DT_TOP | DT_WORDBREAK | DT_END_ELLIPSIS);
	}
	SelectObject(hdc, hOld);
}

static void ShowWindowControlMenu(HWND hWnd, int sx, int sy) {
	HMENU m = CreatePopupMenu();
	AppendMenuA(m, MF_STRING, 1, "还原(&R)");
	AppendMenuA(m, MF_STRING, 2, "移动(&M)");
	AppendMenuA(m, MF_STRING, 3, "大小(&S)");
	AppendMenuA(m, MF_STRING, 4, "最小化(&N)");
	AppendMenuA(m, MF_STRING, 5, "最大化(&X)");
	AppendMenuA(m, MF_SEPARATOR, 0, NULL);
	AppendMenuA(m, MF_STRING, 6, "关闭(&C)");
	AppendMenuA(m, MF_SEPARATOR, 0, NULL);
	AppendMenuA(m, MF_STRING, 7, "切换到(&T)");
	int cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, sx, sy, 0, hWnd, NULL);
	DestroyMenu(m);
	switch (cmd) {
		case 1: SendMessageA(hWnd, WM_SYSCOMMAND, SC_RESTORE, 0); break;
		case 2: SendMessageA(hWnd, WM_SYSCOMMAND, SC_MOVE, 0); break;
		case 3: SendMessageA(hWnd, WM_SYSCOMMAND, SC_SIZE, 0); break;
		case 4: SendMessageA(hWnd, WM_SYSCOMMAND, SC_MINIMIZE, 0); break;
		case 5: SendMessageA(hWnd, WM_SYSCOMMAND, SC_MAXIMIZE, 0); break;
		case 6: SendMessageA(hWnd, WM_CLOSE, 0, 0); break;
		case 7: ShowTaskList(); break;
	}
}

// ======================== Win3.1 风格非客户区（自绘标题栏/边框/控制菜单框） ========================
static int FrameBtnW() { return 34; }

static RECT FrameCaptionRect(HWND hWnd) {
	RECT wr;
	GetWindowRect(hWnd, &wr);
	int fx = GetSystemMetrics(SM_CXFRAME), fy = GetSystemMetrics(SM_CYFRAME);
	int cap = GetSystemMetrics(SM_CYCAPTION);
	RECT r = {fx, fy, (wr.right - wr.left) - fx, fy + cap};
	return r;
}

static bool FrameZoneFromPoint(HWND hWnd, POINT ptScreen, int* zone) {
	// zone: 0 无, 1 控制菜单框, 2 最小化, 3 最大化, 4 关闭, 5 标题栏空白, 6 菜单栏
	RECT wr;
	GetWindowRect(hWnd, &wr);
	RECT cap = FrameCaptionRect(hWnd);
	OffsetRect(&cap, wr.left, wr.top);
	if (!(ptScreen.y >= cap.top && ptScreen.y < cap.bottom))
		return false;
	if (ptScreen.x < wr.left || ptScreen.x >= wr.right) return false;
	RECT sys = cap;
	sys.right = sys.left + 24;
	if (ptScreen.x >= sys.left && ptScreen.x < sys.right) { *zone = 1; return true; }
	int bw = FrameBtnW();
	RECT cl = cap; cl.right = cap.right - 2; cl.left = cl.right - bw;
	if (ptScreen.x >= cl.left) { *zone = 4; return true; }
	RECT mx = cl; mx.left -= bw; mx.right -= bw;
	if (ptScreen.x >= mx.left) { *zone = 3; return true; }
	RECT mn = mx; mn.left -= bw; mn.right -= bw;
	if (ptScreen.x >= mn.left) { *zone = 2; return true; }
	*zone = 5;
	return true;
}

// ---- 自绘 Win3.1 菜单栏（去掉系统标题栏后系统不再画菜单栏，只能自己画）----
struct FrameMenuItem { RECT r; int idx; };
static const int FRAME_MAX_MENU = 24;

static int FrameMenuBarRect(HWND hWnd, RECT* out) {
	HMENU hm = GetMenu(hWnd);
	if (!hm) return 0;
	RECT wr;
	GetWindowRect(hWnd, &wr);
	RECT cr;
	GetClientRect(hWnd, &cr);
	POINT c0 = {0, 0};
	ClientToScreen(hWnd, &c0);
	int cy = c0.y - wr.top;
	int fx = GetSystemMetrics(SM_CXFRAME), fy = GetSystemMetrics(SM_CYFRAME);
	int cap = GetSystemMetrics(SM_CYCAPTION);
	if (cy <= fy + cap) return 0;
	out->left = fx;
	out->right = (wr.right - wr.left) - fx;
	out->top = fy + cap;
	out->bottom = cy;
	(void)cr;
	return out->bottom - out->top;
}

static int FrameMenuItemAt(HWND hWnd, POINT ptScreen, int* outIdx) {
	RECT bar;
	if (!FrameMenuBarRect(hWnd, &bar)) return 0;
	RECT wr;
	GetWindowRect(hWnd, &wr);
	OffsetRect(&bar, wr.left, wr.top);
	if (ptScreen.x < bar.left || ptScreen.x >= bar.right) return 0;
	if (ptScreen.y < bar.top || ptScreen.y >= bar.bottom) return 0;
	HMENU hm = GetMenu(hWnd);
	int n = GetMenuItemCount(hm);
	HFONT f = GetCachedFont(14, 400, false, "SimSun");
	HDC hdc = GetDC(hWnd);
	HGDIOBJ of = SelectObject(hdc, f);
	int x = bar.left + 6;
	for (int i = 0; i < n; i++) {
		char txt[256] = "";
		GetMenuStringA(hm, i, txt, sizeof(txt), MF_BYPOSITION);
		RECT tr = {0, 0, 0, 0};
		DrawTextA(hdc, txt, -1, &tr, DT_CALCRECT | DT_SINGLELINE);
		int w = (tr.right - tr.left) + 14;
		if (ptScreen.x >= x && ptScreen.x < x + w) {
			SelectObject(hdc, of);
			ReleaseDC(hWnd, hdc);
			*outIdx = i;
			return 1;
		}
		x += w;
	}
	SelectObject(hdc, of);
	ReleaseDC(hWnd, hdc);
	return 0;
}

static void DrawWin31MenuBar(HWND hWnd, HDC hdc, bool active) {
	RECT bar;
	int mh = FrameMenuBarRect(hWnd, &bar);
	if (mh <= 0) return;
	FillRect(hdc, &bar, GetCachedBrush(RGB(192, 192, 192)));
	RECT tl = {bar.left, bar.top, bar.right, bar.top + 1};
	RECT bl = {bar.left, bar.bottom - 1, bar.right, bar.bottom};
	FillRect(hdc, &tl, GetCachedBrush(RGB(255, 255, 255)));
	FillRect(hdc, &bl, GetCachedBrush(RGB(0, 0, 0)));
	HMENU hm = GetMenu(hWnd);
	if (!hm) return;
	int n = GetMenuItemCount(hm);
	HFONT f = GetCachedFont(14, 400, false, "SimSun");
	HGDIOBJ of = SelectObject(hdc, f);
	SetBkMode(hdc, TRANSPARENT);
	SetTextColor(hdc, active ? RGB(0, 0, 0) : RGB(96, 96, 96));
	int x = bar.left + 6;
	for (int i = 0; i < n; i++) {
		char txt[256] = "";
		GetMenuStringA(hm, i, txt, sizeof(txt), MF_BYPOSITION);
		RECT tr = {0, 0, 0, 0};
		DrawTextA(hdc, txt, -1, &tr, DT_CALCRECT | DT_SINGLELINE);
		int w = (tr.right - tr.left) + 14;
		if (x + w > bar.right) break;
		RECT ir = {x, bar.top, x + w, bar.bottom};
		DrawTextA(hdc, txt, -1, &ir, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
		x += w;
	}
	SelectObject(hdc, of);
}

static void FramePopupMenuAt(HWND hWnd, int idx, int screenX, int screenY) {
	HMENU hm = GetMenu(hWnd);
	if (!hm) return;
	HMENU sub = GetSubMenu(hm, idx);
	if (!sub) return;
	RECT bar;
	FrameMenuBarRect(hWnd, &bar);
	RECT wr;
	GetWindowRect(hWnd, &wr);
	// 菜单栏第一项向左顶到点击处
	int x = screenX - 10;
	SetForegroundWindow(hWnd);
	TrackPopupMenu(sub, TPM_LEFTALIGN | TPM_TOPALIGN, x, wr.top + bar.bottom, 0, hWnd, NULL);
	PostMessageA(hWnd, WM_NULL, 0, 0);
}

static void DrawWin31FrameDC(HWND hWnd, HDC hdc, bool active, int wW, int wH) {
	char cls[64] = "";
	GetClassNameA(hWnd, cls, sizeof(cls));
	if (!strcmp(cls, TITLE_CLASS)) return;         // 程序管理器/时钟自己画标题栏
	if (IsIconic(hWnd)) return;
	
	if (!hdc) return;
	SelectClipRgn(hdc, NULL);	// WM_NCPAINT 自带裁剪区，去掉才能画到菜单条
	
	RECT wr;
	GetWindowRect(hWnd, &wr);
	int fx = GetSystemMetrics(SM_CXFRAME), fy = GetSystemMetrics(SM_CYFRAME);
	int cap = GetSystemMetrics(SM_CYCAPTION);
	
	COLORREF faceC = RGB(192, 192, 192);
	// 只画边框条与标题栏，菜单区留给系统绘制
	RECT rTop = {0, 0, wW, fy};
	RECT rBot = {0, wH - fy, wW, wH};
	RECT rLft = {0, fy, fx, wH - fy};
	RECT rRgt = {wW - fx, fy, wW, wH - fy};
	HBRUSH faceB = GetCachedBrush(faceC);
	FillRect(hdc, &rTop, faceB);
	FillRect(hdc, &rBot, faceB);
	FillRect(hdc, &rLft, faceB);
	FillRect(hdc, &rRgt, faceB);
	
	// 外框凸起立体边
	HBRUSH white = GetCachedBrush(RGB(255, 255, 255));
	HBRUSH dark = GetCachedBrush(RGB(64, 64, 64));
	RECT r1 = {0, 0, wW, 1}, r2 = {0, 0, 1, wH};
	FillRect(hdc, &r1, white);
	FillRect(hdc, &r2, white);
	RECT r3 = {0, wH - 1, wW, wH}, r4 = {wW - 1, 0, wW, wH};
	FillRect(hdc, &r3, dark);
	FillRect(hdc, &r4, dark);
	
	// 标题栏
	COLORREF capBg = active ? g_colorTitleBg : RGB(128, 128, 128);
	COLORREF capTx = active ? g_colorTitleText : RGB(192, 192, 192);
	RECT capR = {fx, fy, wW - fx, fy + cap};
	FillRect(hdc, &capR, GetCachedBrush(capBg));
	
	// 控制菜单框
	RECT sys = {fx + 3, fy + (cap - 14) / 2, fx + 17, fy + (cap - 14) / 2 + 14};
	FillRect(hdc, &sys, GetCachedBrush(faceC));
	FrameRect(hdc, &sys, white);
	RECT s1 = {sys.right - 1, sys.top, sys.right, sys.bottom};
	RECT s2 = {sys.left, sys.bottom - 1, sys.right, sys.bottom};
	FillRect(hdc, &s1, dark);
	FillRect(hdc, &s2, dark);
	RECT bar = {sys.left + 4, sys.top + 6, sys.right - 4, sys.top + 8};
	FillRect(hdc, &bar, GetCachedBrush(RGB(0, 0, 0)));
	
	// 右侧三个按钮：最小化 / 最大化 / 关闭（Windows 10 样式：宽按钮 + 细线图标 + 悬停高亮）
	int bw = FrameBtnW();
	int bTop = fy + 2, bBot = fy + cap - 2;
	RECT bClose = {wW - fx - 2 - bw, bTop, wW - fx - 2, bBot};
	RECT bMax = bClose; bMax.left -= bw; bMax.right -= bw;
	RECT bMin = bMax; bMin.left -= bw; bMin.right -= bw;
	RECT btns[3] = {bMin, bMax, bClose};
	POINT curPos;
	GetCursorPos(&curPos);
	int hover = -1;
	for (int i = 0; i < 3; i++) {
		RECT sr = btns[i];
		OffsetRect(&sr, wr.left, wr.top);
		if (PtInRect(&sr, curPos)) hover = i;
	}
	for (int i = 0; i < 3; i++) {
		COLORREF hovC = (i == 2) ? RGB(232, 17, 35) : (active ? RGB(64, 80, 160) : RGB(180, 180, 180));
		if (hover == i && active) FillRect(hdc, &btns[i], GetCachedBrush(hovC));
		int mx = (btns[i].left + btns[i].right) / 2;
		int my = (btns[i].top + btns[i].bottom) / 2;
		COLORREF gl = active ? RGB(255, 255, 255) : RGB(80, 80, 80);
		HBRUSH gb = GetCachedBrush(gl);
		if (i == 0) {                                  // 最小化：一根横线
			RECT l = {mx - 5, my, mx + 6, my + 1};
			FillRect(hdc, &l, gb);
		} else if (i == 1) {                           // 最大化：一个方框
			RECT t = {mx - 5, my - 5, mx + 6, my - 4};
			RECT b2 = {mx - 5, my + 5, mx + 6, my + 6};
			RECT lf = {mx - 5, my - 5, mx - 4, my + 6};
			RECT rg = {mx + 5, my - 5, mx + 6, my + 6};
			FillRect(hdc, &t, gb);
			FillRect(hdc, &b2, gb);
			FillRect(hdc, &lf, gb);
			FillRect(hdc, &rg, gb);
		} else {                                       // 关闭：X
			for (int k = 0; k < 11; k++) {
				RECT a = {mx - 6 + k, my - 6 + k, mx - 5 + k, my - 5 + k};
				RECT b2 = {mx + 5 - k, my - 6 + k, mx + 6 - k, my - 5 + k};
				FillRect(hdc, &a, gb);
				FillRect(hdc, &b2, gb);
			}
		}
	}
	
	// 标题文字
	char text[256] = "";
	GetWindowTextA(hWnd, text, sizeof(text));
	HFONT f = GetCachedFont(14, FW_BOLD, false, "SimSun");
	HGDIOBJ of = SelectObject(hdc, f);
	SetBkMode(hdc, TRANSPARENT);
	SetTextColor(hdc, capTx);
	RECT tr = capR;
	tr.left += 24;
	tr.right -= (bw * 3 + 8);
	DrawTextA(hdc, text, -1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
	SelectObject(hdc, of);
}

static void DrawWin31Frame(HWND hWnd, bool active) {
	RECT wr;
	GetWindowRect(hWnd, &wr);
	HDC hdc = GetWindowDC(hWnd);
	if (!hdc) return;
	DrawWin31FrameDC(hWnd, hdc, active, wr.right - wr.left, wr.bottom - wr.top);
	ReleaseDC(hWnd, hdc);
}

// 整块非客户区先画进内存位图再回贴。原来是“系统先画标准边框 → 我们再用
// GetWindowDC 盖一层”，悬停标题栏时能看见系统灰边闪一下；叠在视频/文字窗口
// 上时客户区还会跟着重画，看起来像内容“跑到标题栏上面去了”。
static void DrawWin31Chrome(HWND hWnd, bool active) {
	RECT wr;
	GetWindowRect(hWnd, &wr);
	int wW = wr.right - wr.left, wH = wr.bottom - wr.top;
	if (wW <= 0 || wH <= 0) return;
	HDC hdc = GetWindowDC(hWnd);
	if (!hdc) return;
	HDC mem = CreateCompatibleDC(hdc);
	HBITMAP bmp = CreateCompatibleBitmap(hdc, wW, wH);
	HGDIOBJ ob = SelectObject(mem, bmp);
	RECT full = {0, 0, wW, wH};
	FillRect(mem, &full, GetCachedBrush(RGB(192, 192, 192)));
	DrawWin31FrameDC(hWnd, mem, active, wW, wH);
	DrawWin31MenuBar(hWnd, mem, active);
	int fx = GetSystemMetrics(SM_CXFRAME), fy = GetSystemMetrics(SM_CYFRAME);
	int cap = GetSystemMetrics(SM_CYCAPTION);
	RECT bar;
	int mh = FrameMenuBarRect(hWnd, &bar);
	int topH = fy + cap + (mh > 0 ? mh : 0);
	if (topH > wH) topH = wH;
	BitBlt(hdc, 0, 0, wW, topH, mem, 0, 0, SRCCOPY);
	BitBlt(hdc, 0, wH - fy, wW, fy, mem, 0, wH - fy, SRCCOPY);
	BitBlt(hdc, 0, fy, fx, wH - fy, mem, 0, fy, SRCCOPY);
	BitBlt(hdc, wW - fx, fy, fx, wH - fy, mem, wW - fx, fy, SRCCOPY);
	SelectObject(mem, ob);
	DeleteObject(bmp);
	DeleteDC(mem);
	ReleaseDC(hWnd, hdc);
}

LRESULT CALLBACK AppChromeProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	WNDPROC orig = SubFindOrig(hWnd);
	if (!orig) return DefWindowProc(hWnd, msg, wParam, lParam);
	
	if (msg == WM_SYSCOMMAND) {
		UINT cmd = (UINT)wParam & 0xFFF0;

		if (cmd == SC_MINIMIZE) {
			if (hWnd == g_hDesktop) return CallWindowProc(orig, hWnd, msg, wParam, lParam);
			char miniCls[64] = "";
			GetClassNameA(hWnd, miniCls, sizeof(miniCls));
			if (!strcmp(miniCls, "Win31ProgMan") && g_pmMinFullScreen) {
				ShowWindow(hWnd, SW_MAXIMIZE);
				InvalidateRect(hWnd, NULL, TRUE);
				return 0;
			}
			// 缩成桌面图标时做个 180ms 的淡出，别“啪”一下消失
			AnimateWindow(hWnd, 180, AW_BLEND | AW_HIDE);
			if (IsWindowVisible(hWnd)) ShowWindow(hWnd, SW_HIDE);
			DeskIconAdd(hWnd);
			if (g_hDesktop) InvalidateRect(g_hDesktop, NULL, TRUE);
			return 0;
		}
		if (cmd == SC_RESTORE) {
			// 从桌面图标还原（任务列表/程序管理器切换）也走淡入，不走默认的直接显示
			for (size_t i = 0; i < g_deskIcons.size(); i++) {
				if (g_deskIcons[i] == hWnd) { DeskIconRestore(hWnd); return 0; }
			}
		}
	} else if (msg == WM_TIMER && wParam == WM31_FADE_TIMER) {
		// 还原淡入的 alpha 推进
		// 按真实经过时间算 alpha，保证总时长≈160ms（不依赖计时器精度）
		int a = (int)((GetTickCount() - g_fadeT0) * 255 / 160);
		if (a > 255) a = 255;
		g_fadeAlpha = (BYTE)a;
		SetLayeredWindowAttributes(hWnd, 0, g_fadeAlpha, LWA_ALPHA);
		if (g_fadeAlpha >= 255) {
			KillTimer(hWnd, WM31_FADE_TIMER);
			SetWindowLongA(hWnd, GWL_EXSTYLE, GetWindowLongA(hWnd, GWL_EXSTYLE) & ~WS_EX_LAYERED);
			SetWindowPos(hWnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_FRAMECHANGED);
			if (g_fadeWnd == hWnd) g_fadeWnd = NULL;
			InvalidateRect(hWnd, NULL, TRUE);
		}
		return 0;
	} else if (msg == WM_DROPFILES) {
		// 外部拖进来的文件/文件夹：按落点窗口的类分派
		// #11 统一拖放目标注册：程序管理器程序项、写字板、画图、编辑器等都走登记表，
		//     没登记过的窗口给一句明确提示，不再静默吞掉
		HDROP drop = (HDROP)wParam;
		if (W31DropDispatch(hWnd, drop)) return 0;
		HandleDroppedFiles(hWnd, drop);
		return 0;
	} else if (msg == WM_NCRBUTTONUP) {
		if ((int)(wParam & 0xFFFF) == HTCAPTION) {
			ShowWindowControlMenu(hWnd, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
			return 0;
		}
	} else if (msg == WM_NCDESTROY) {
		DeskIconRemove(hWnd);
		SubRemove(hWnd);
	} else if (msg == WM_NCCALCSIZE && wParam) {
		// 去掉系统标题栏后，为自绘标题栏预留高度
		LRESULT r = CallWindowProc(orig, hWnd, msg, wParam, lParam);
		NCCALCSIZE_PARAMS* p = (NCCALCSIZE_PARAMS*)lParam;
		p->rgrc[0].top += GetSystemMetrics(SM_CYCAPTION);
		return r;
	} else if (msg == WM_NCPAINT) {
		// 不再让系统画标准边框，整块非客户区一次性回贴，去掉两层绘制造成的闪烁
		DrawWin31Chrome(hWnd, GetActiveWindow() == hWnd);
		return 0;
	} else if (msg == WM_NCACTIVATE) {
		// DefWindowProc 会先刷一遍标准边框再被自绘盖住，这里直接自绘
		DrawWin31Chrome(hWnd, wParam != 0);
		return TRUE;
	} else if (msg == WM_NCHITTEST) {
		int zone = 0;
		POINT pt = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
		int mi = 0;
		if (FrameMenuItemAt(hWnd, pt, &mi)) return HTCAPTION;
		if (FrameZoneFromPoint(hWnd, pt, &zone)) {
			if (zone == 1) return HTSYSMENU;
			if (zone == 2) return HTMINBUTTON;
			if (zone == 3) return HTMAXBUTTON;
			if (zone == 4) return HTCLOSE;
			return HTCAPTION;
		}
	} else if (msg == WM_NCLBUTTONDOWN) {
		int zone = 0;
		POINT pt = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
		int mi = 0;
		if (FrameMenuItemAt(hWnd, pt, &mi)) {
			FramePopupMenuAt(hWnd, mi, pt.x, pt.y);
			return 0;
		}
		if (FrameZoneFromPoint(hWnd, pt, &zone)) {
			if (zone == 1) {
				ShowWindowControlMenu(hWnd, pt.x, pt.y);
				return 0;
			}
			if (zone == 2) { PostMessageA(hWnd, WM_SYSCOMMAND, SC_MINIMIZE, 0); return 0; }
			if (zone == 3) {
				bool zoomed = IsZoomed(hWnd) != 0;
				PostMessageA(hWnd, WM_SYSCOMMAND, zoomed ? SC_RESTORE : SC_MAXIMIZE, 0);
				return 0;
			}
			if (zone == 4) { PostMessageA(hWnd, WM_CLOSE, 0, 0); return 0; }
		}
	} else if (msg == WM_NCMOUSEMOVE) {
		// 只重绘标题栏那一条，同一位置不重复重绘。
		// 以前是鼠标在非客户区每动一次就整窗 RDW_INVALIDATE + RDW_UPDATENOW：
		// 客户区也被标脏、同步重画，桌面图标和文字跟着一起闪，看起来像“跑到上面去”。
		POINT pt = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
		static HWND lastHoverWnd = NULL;
		static POINT lastHoverPt = {-100000, -100000};
		if (lastHoverWnd == hWnd && pt.x == lastHoverPt.x && pt.y == lastHoverPt.y) return 0;
		lastHoverWnd = hWnd;
		lastHoverPt = pt;
		RECT wr;
		GetWindowRect(hWnd, &wr);
		RECT strip = {0, 0, wr.right - wr.left,
			GetSystemMetrics(SM_CYFRAME) + GetSystemMetrics(SM_CYCAPTION)};
		RedrawWindow(hWnd, &strip, NULL, RDW_FRAME | RDW_INVALIDATE | RDW_NOCHILDREN);
		return 0;
	} else if (msg == WM_NCLBUTTONDBLCLK) {
		int zone = 0;
		POINT pt = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
		if (FrameZoneFromPoint(hWnd, pt, &zone) && (zone == 5 || zone == 3)) {
			bool zoomed = IsZoomed(hWnd) != 0;
			PostMessageA(hWnd, WM_SYSCOMMAND, zoomed ? SC_RESTORE : SC_MAXIMIZE, 0);
			return 0;
		}
	}
	return CallWindowProc(orig, hWnd, msg, wParam, lParam);
}

// ---- 任务列表（Ctrl+Esc）----
static HWND g_hTaskList = NULL;

// #5 任务列表增强：状态 + 估算内存都进字符串，图标交给 owner-draw 画
static const char* TaskStateText(HWND h) {
	if (IsIconic(h)) return "最小化";
	if (IsZoomed(h)) return "最大化";
	if (GetForegroundWindow() == h) return "前台";
	return "正常";
}

static int TaskMemKB(HWND h) {
	// 没有真实每窗口内存，按「窗口自身 + 客户区像素 + 文本长度」估一个量级，只用于排序/参考
	RECT r;
	GetWindowRect(h, &r);
	long px = (long)(r.right - r.left) * (r.bottom - r.top);
	int kb = 16 + (int)(px / 3800);
	char cls[64] = "";
	GetClassNameA(h, cls, 64);
	if (!strcmp(cls, "Win31Notepad") || !strcmp(cls, "Win31Write")) {
		HWND e = FindWindowExA(h, NULL, "Edit", NULL);
		if (e) {
			int len = (int)SendMessageA(e, WM_GETTEXTLENGTH, 0, 0);
			kb += len * 2 / 1024;
		}
	}
	return kb;
}

static BOOL CALLBACK TaskListEnumProc(HWND h, LPARAM lp) {
	HWND hList = (HWND)lp;
	DWORD pid = 0;
	GetWindowThreadProcessId(h, &pid);
	if (pid != GetCurrentProcessId()) return TRUE;
	if (h == g_hDesktop || !IsWindowVisible(h)) return TRUE;
	char cls[64] = "";
	GetClassNameA(h, cls, sizeof(cls));
	if (!strcmp(cls, "Win31TaskList") || !strcmp(cls, "Win31TaskBlack")) return TRUE;
	if (!strcmp(cls, "Win31ImeCand") || !strcmp(cls, "Win31AltTab")) return TRUE;
	char t[128] = "";
	GetWindowTextA(h, t, sizeof(t));
	if (!t[0]) return TRUE;
	char line[256];
	sprintf(line, "%s\t%s\t%d KB", t, TaskStateText(h), TaskMemKB(h));
	int idx = (int)SendMessageA(hList, LB_ADDSTRING, 0, (LPARAM)line);
	SendMessageA(hList, LB_SETITEMDATA, idx, (LPARAM)h);
	return TRUE;
}

static void TaskListRefresh(HWND hList) {
	SendMessageA(hList, LB_RESETCONTENT, 0, 0);
	EnumWindows(TaskListEnumProc, (LPARAM)hList);
}

LRESULT CALLBACK TaskListWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	// 列表句柄不再用函数内 static：开两个任务列表时，static 会让后建的窗口抢走前一个的控件
	switch (msg) {
		case WM_CREATE: {
			HWND hList = CreateWindowA("LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_BORDER | LBS_NOTIFY | WS_VSCROLL |
				LBS_OWNERDRAWFIXED | LBS_HASSTRINGS,
								  10, 10, 386, 190, hWnd, (HMENU)10, g_hInst, NULL);
			SendMessageA(hList, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			CreateWindowA("BUTTON", "切换到", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
						  10, 212, 90, 28, hWnd, (HMENU)1, g_hInst, NULL);
			CreateWindowA("BUTTON", "结束任务", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
						  106, 212, 90, 28, hWnd, (HMENU)3, g_hInst, NULL);
			CreateWindowA("BUTTON", "刷新", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
						  202, 212, 90, 28, hWnd, (HMENU)4, g_hInst, NULL);
			CreateWindowA("BUTTON", "取消", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
						  298, 212, 90, 28, hWnd, (HMENU)2, g_hInst, NULL);
			TaskListRefresh(hList);
			break;
		}
		case WM_MEASUREITEM: {
			MEASUREITEMSTRUCT* mi = (MEASUREITEMSTRUCT*)lParam;
			if (mi->CtlID == 10) mi->itemHeight = 20;
			return TRUE;
		}
		case WM_DRAWITEM: {
			// #5 每行：小图标 + 标题 + 状态 + 估算内存
			DRAWITEMSTRUCT* ds = (DRAWITEMSTRUCT*)lParam;
			if (ds->CtlID != 10 || ds->itemID == (UINT)-1) break;
			HWND target = (HWND)SendMessageA(ds->hwndItem, LB_GETITEMDATA, ds->itemID, 0);
			char line[256] = "";
			SendMessageA(ds->hwndItem, LB_GETTEXT, ds->itemID, (LPARAM)line);
			char title[160] = "", status[32] = "", mem[32] = "";
			char* p1 = strchr(line, '\t');
			if (p1) { *p1 = 0; strncpy(title, line, sizeof(title) - 1); char* p2 = strchr(p1 + 1, '\t');
				if (p2) { *p2 = 0; strncpy(status, p1 + 1, sizeof(status) - 1); strncpy(mem, p2 + 1, sizeof(mem) - 1); } }
			else strncpy(title, line, sizeof(title) - 1);

			RECT r = ds->rcItem;
			bool sel = (ds->itemState & ODS_SELECTED) != 0;
			FillRect(ds->hDC, &r, (HBRUSH)(INT_PTR)(sel ? COLOR_HIGHLIGHT + 1 : COLOR_WINDOW + 1));
			SetBkMode(ds->hDC, TRANSPARENT);
			SetTextColor(ds->hDC, sel ? RGB(255, 255, 255) : RGB(0, 0, 0));
			HICON ic = NULL;
			if (target) ic = (HICON)SendMessageA(target, WM_GETICON, ICON_SMALL, 0);
			if (!ic && target) ic = (HICON)GetClassLongPtrA(target, GCLP_HICONSM);
			if (!ic) ic = LoadIconA(NULL, IDI_APPLICATION);
			if (ic) DrawIconEx(ds->hDC, r.left + 3, r.top + 2, ic, 16, 16, 0, NULL, DI_NORMAL);
			RECT rt = { r.left + 24, r.top, r.right - 130, r.bottom };
			DrawTextA(ds->hDC, title, -1, &rt, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
			RECT rs = { r.right - 126, r.top, r.right - 46, r.bottom };
			DrawTextA(ds->hDC, status, -1, &rs, DT_LEFT | DT_SINGLELINE | DT_VCENTER);
			RECT rm = { r.right - 46, r.top, r.right - 4, r.bottom };
			DrawTextA(ds->hDC, mem, -1, &rm, DT_RIGHT | DT_SINGLELINE | DT_VCENTER);
			return TRUE;
		}
		case WM_COMMAND: {
			int id = LOWORD(wParam);
			HWND hList = GetDlgItem(hWnd, 10);      // 每个窗口自己的列表（控件 id 10）
			if (id == 1) {
				int sel = (int)SendMessageA(hList, LB_GETCURSEL, 0, 0);
				if (sel != LB_ERR) {
					HWND target = (HWND)SendMessageA(hList, LB_GETITEMDATA, sel, 0);
					if (IsWindow(target)) {
						ShowWindow(target, SW_RESTORE);
						SetForegroundWindow(target);
					}
				}
				DestroyWindow(hWnd);
			} else if (id == 3) {
				// 结束任务：先礼后兵
				int sel = (int)SendMessageA(hList, LB_GETCURSEL, 0, 0);
				if (sel == LB_ERR) { ShowToast("先选一个任务", 1600); break; }
				HWND target = (HWND)SendMessageA(hList, LB_GETITEMDATA, sel, 0);
				if (!IsWindow(target)) { TaskListRefresh(hList); break; }
				char t[128] = "";
				GetWindowTextA(target, t, sizeof(t));
				char q[256];
				sprintf(q, "结束“%s”吗？没保存的内容会丢。", t);
				if (MessageBoxA(hWnd, q, "任务列表", MB_YESNO | MB_ICONWARNING) != IDYES) break;
				PostMessageA(target, WM_CLOSE, 0, 0);
				for (int w = 0; w < 30 && IsWindow(target); w++) { Sleep(20); if (IsWindow(target)) PostMessageA(target, WM_CLOSE, 0, 0); }
				if (IsWindow(target)) DestroyWindow(target);
				TaskListRefresh(hList);
			} else if (id == 4) {
				TaskListRefresh(hList);
			} else if (id == 2) {
				DestroyWindow(hWnd);
			} else if (id == 10 && HIWORD(wParam) == LBN_DBLCLK) {
				SendMessageA(hWnd, WM_COMMAND, 1, 0);
			}
			break;
		}
		case WM_DESTROY:
			g_hTaskList = NULL;
			break;
		default:
			return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

static void ShowTaskList() {
	if (g_hTaskList && IsWindow(g_hTaskList)) {
		TaskListRefresh(GetDlgItem(g_hTaskList, 10));
		SetForegroundWindow(g_hTaskList);
		return;
	}
	int sx = GetSystemMetrics(SM_CXSCREEN), sy = GetSystemMetrics(SM_CYSCREEN);
	g_hTaskList = CreateWindowExA(WS_EX_TOPMOST, "Win31TaskList", "任务列表",
								  WS_POPUP | WS_CAPTION | WS_SYSMENU,
								  (sx - 424) / 2, (sy - 300) / 2, 424, 292,
								  NULL, NULL, g_hInst, NULL);
	ShowWindow(g_hTaskList, SW_SHOW);
	SetForegroundWindow(g_hTaskList);
}

// ======================== 控制面板 ========================
struct CtrlItem { int page; const char* name; };
static const CtrlItem g_ctrlItems[] = {
	{0, "壁纸"}, {1, "桌面图案"}, {2, "颜色"}, {3, "鼠标"},
	{4, "键盘"}, {5, "声音"}, {6, "字体"}, {7, "屏幕保护"},
	{8, "光标"}, {9, "字体安装"},
	{10, "日期/时间"}, {11, "国际"}, {12, "386 增强"},
	{13, "驱动程序"}, {14, "打印机"}
};
static const int g_ctrlCount = 15;

static void CtrlItemRect(int i, RECT* r) {
	int col = i % 4, row = i / 4;
	r->left = 34 + col * 118;
	r->top = 40 + row * 116;
	r->right = r->left + 100;
	r->bottom = r->top + 102;
}

static HWND CtrlStatic(HWND p, const char* text, int x, int y, int w, int ht, int id) {
	HWND h = CreateWindowA("STATIC", text, WS_CHILD | WS_VISIBLE, x, y, w, ht, p, (HMENU)(INT_PTR)id, g_hInst, NULL);
	SendMessageA(h, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
	return h;
}
static HWND CtrlButton(HWND p, const char* text, int x, int y, int w, int ht, int id) {
	HWND h = CreateWindowA("BUTTON", text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, x, y, w, ht, p, (HMENU)(INT_PTR)id, g_hInst, NULL);
	SendMessageA(h, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
	return h;
}
static HWND CtrlCheck(HWND p, const char* text, int x, int y, int w, int ht, int id, bool checked) {
	HWND h = CreateWindowA("BUTTON", text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, x, y, w, ht, p, (HMENU)(INT_PTR)id, g_hInst, NULL);
	SendMessageA(h, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
	SendMessageA(h, BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0);
	return h;
}

static void ApplyDesktopSettings() {
	BuildPatternBitmap();
	g_colorDesktopBg = g_patternBg;
	if (g_hDesktop) InvalidateRect(g_hDesktop, NULL, TRUE);
	SaveSettings();
}

// ---- 光标方案：只改本程序自己的窗口类，绝不动系统光标（不调 SetSystemCursor）----
static HCURSOR g_curArrow = NULL, g_curIBeam = NULL, g_curWait = NULL;
static char g_curFiles[3][MAX_PATH] = {"", "", ""};
static const char* CUR_ROLE[] = {"Arrow", "IBeam", "Wait"};
static const char* CUR_ROLE_CN[] = {"标准箭头", "文本输入 (I 形)", "等待（沙漏）"};

static HCURSOR CurDefault(int i) {
	return LoadCursor(NULL, i == 0 ? IDC_ARROW : (i == 1 ? IDC_IBEAM : IDC_WAIT));
}

static void CurApply(void) {
	g_curArrow = g_curFiles[0][0] ? LoadCursorFromFileA(g_curFiles[0]) : NULL;
	if (!g_curArrow) g_curArrow = CurDefault(0);
	g_curIBeam = g_curFiles[1][0] ? LoadCursorFromFileA(g_curFiles[1]) : NULL;
	if (!g_curIBeam) g_curIBeam = CurDefault(1);
	g_curWait = g_curFiles[2][0] ? LoadCursorFromFileA(g_curFiles[2]) : NULL;
	if (!g_curWait) g_curWait = CurDefault(2);
	// 逐个窗口改所属窗口类的光标（类级别，只影响本程序的窗口）
	if (g_hDesktop) SetClassLongPtrA(g_hDesktop, GCLP_HCURSOR, (LONG_PTR)g_curArrow);
	int touched = 0;
	for (size_t i = 0; i < g_appWindows.size(); i++)
		if (IsWindow(g_appWindows[i])) {
			SetClassLongPtrA(g_appWindows[i], GCLP_HCURSOR, (LONG_PTR)g_curArrow);
			touched++;
		}
	FILE* cf = fopen("D:\\win3.1\\CURSOR.LOG", "ab");
	if (cf) {
		fprintf(cf, "apply arrow=[%s] ibeam=[%s] wait=[%s] windows=%d\r\n",
				g_curFiles[0], g_curFiles[1], g_curFiles[2], touched);
		fclose(cf);
	}
}

static void CurLoadSettings(void) {
	IniGetStr("cursors", "Arrow", "", g_curFiles[0], MAX_PATH);
	IniGetStr("cursors", "IBeam", "", g_curFiles[1], MAX_PATH);
	IniGetStr("cursors", "Wait", "", g_curFiles[2], MAX_PATH);
	for (int i = 0; i < 3; i++)
		if (g_curFiles[i][0] && GetFileAttributesA(g_curFiles[i]) == INVALID_FILE_ATTRIBUTES)
			g_curFiles[i][0] = 0;
	CurApply();
}

static void CurSaveSettings(void) {
	IniSetStr("cursors", "Arrow", g_curFiles[0]);
	IniSetStr("cursors", "IBeam", g_curFiles[1]);
	IniSetStr("cursors", "Wait", g_curFiles[2]);
}

static COLORREF PickColor(HWND owner, COLORREF init) {
	CHOOSECOLORA cc = {};
	COLORREF custom[16] = {0};
	cc.lStructSize = sizeof(cc);
	cc.hwndOwner = owner;
	cc.lpCustColors = custom;
	cc.rgbResult = init;
	cc.Flags = CC_FULLOPEN | CC_RGBINIT;
	if (ChooseColorA(&cc)) return cc.rgbResult;
	return init;
}

LRESULT CALLBACK ControlPanelWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_PAINT: {
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hWnd, &ps);
			RECT cr;
			GetClientRect(hWnd, &cr);
			HBRUSH hb = CreateSolidBrush(COLOR_BUTTON_FACE);
			FillRect(hdc, &cr, hb);
			DeleteObject(hb);
			Draw3DRect(hdc, &cr, true);
			HFONT f = GetCachedFont(14, FW_NORMAL, false, "SimSun");
			HFONT fB = GetCachedFont(22, FW_BOLD, false, "SimSun");
			HGDIOBJ old = SelectObject(hdc, f);
			SetBkMode(hdc, TRANSPARENT);
			for (int i = 0; i < g_ctrlCount; i++) {
				RECT r;
				CtrlItemRect(i, &r);
				RECT box = {r.left, r.top, r.left + 64, r.top + 56};
				HBRUSH b1 = GetCachedBrush(RGB(0xC0, 0xC0, 0xC0));
				FillRect(hdc, &box, b1);
				Draw3DRect(hdc, &box, true);
				char first[4] = {0};
				int n = 1;
				if ((unsigned char)g_ctrlItems[i].name[0] >= 0x81) n = 2;
				for (int k = 0; k < n; k++) first[k] = g_ctrlItems[i].name[k];
				SelectObject(hdc, fB);
				SetTextColor(hdc, RGB(0, 0, 128));
				DrawTextA(hdc, first, -1, &box, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
				SelectObject(hdc, f);
				RECT t = {r.left - 20, r.top + 58, r.left + 84, r.top + 102};
				SetTextColor(hdc, RGB(0, 0, 0));
				DrawTextA(hdc, g_ctrlItems[i].name, -1, &t, DT_CENTER | DT_TOP | DT_WORDBREAK);
			}
			SelectObject(hdc, old);
			DeleteObject(f);
			DeleteObject(fB);
			EndPaint(hWnd, &ps);
			return 0;
		}
		case WM_LBUTTONDBLCLK: {
			POINT pt = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
			for (int i = 0; i < g_ctrlCount; i++) {
				RECT r;
				CtrlItemRect(i, &r);
				if (PtInRect(&r, pt)) {
					OpenCtrlPage(hWnd, g_ctrlItems[i].page);
					break;
				}
			}
			break;
		}
		case WM_LBUTTONDOWN: {
			SetFocus(hWnd);
			break;
		}
		default:
			return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// ---- 控制面板各设置页 ----
static void OpenCtrlPage(HWND owner, int page) {
	static const char* titles[] = {"壁纸", "桌面图案", "颜色", "鼠标",
								   "键盘", "声音", "字体", "屏幕保护",
								   "光标", "字体安装", "日期/时间", "国际",
								   "386 增强", "驱动程序", "打印机"};
	static const int ws[] = {420, 420, 380, 360, 380, 340, 400, 420, 420, 420,
							 380, 430, 400, 440, 460};
	static const int hs[] = {200, 420, 220, 220, 240, 200, 340, 230, 300, 260,
							 300, 360, 300, 340, 360};
	int sx = GetSystemMetrics(SM_CXSCREEN), sy = GetSystemMetrics(SM_CYSCREEN);
	char title[128];
	sprintf(title, "控制面板 - %s", titles[page]);
	HWND h = CreateWindowExA(0, "Win31CtrlPage", title,
							 WS_POPUP | WS_CAPTION | WS_SYSMENU,
							 (sx - ws[page]) / 2, (sy - hs[page]) / 2, ws[page], hs[page],
							 owner, NULL, g_hInst, (LPVOID)(INT_PTR)page);
	ShowWindow(h, SW_SHOW);
	SetForegroundWindow(h);
}

static int CALLBACK CtrlEnumFontProc(const LOGFONTA* lf, const TEXTMETRICA* tm, DWORD type, LPARAM lp) {
	HWND hList = (HWND)lp;
	if (SendMessageA(hList, LB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)lf->lfFaceName) == LB_ERR)
		SendMessageA(hList, LB_ADDSTRING, 0, (LPARAM)lf->lfFaceName);
	return 1;
}

static bool g_soundOn = true;

// ---- 控制面板：列表型设置页的通用存取（驱动程序 / 打印机）----
static void CtrlListLoad(const char* sec, const char* key, const char* def,
						 std::vector<std::string>& out) {
	char buf[2048] = "";
	IniGetStr(sec, key, def, buf, sizeof(buf));
	out.clear();
	std::string s = buf;
	size_t p = 0;
	while (p <= s.size()) {
		size_t q = s.find('|', p);
		if (q == std::string::npos) q = s.size();
		std::string one = s.substr(p, q - p);
		if (!one.empty()) out.push_back(one);
		if (q >= s.size()) break;
		p = q + 1;
	}
}
static void CtrlListSave(const char* sec, const char* key, const std::vector<std::string>& v) {
	std::string s;
	for (size_t i = 0; i < v.size(); i++) { if (i) s += "|"; s += v[i]; }
	IniSetStr(sec, key, s.c_str());
}

// ---- 国际：日期/时间/货币/数字格式（只改本程序的显示口径）----
static const char* g_intlNames[] = {"中国", "美国", "英国", "日本", "德国", "法国"};
static void CtrlFormatDate(int country, const SYSTEMTIME& st, char* out, int n) {
	switch (country) {
		case 0: snprintf(out, n, "%d年%d月%d日", st.wYear, st.wMonth, st.wDay); break;
		case 1: snprintf(out, n, "%d/%d/%d", st.wMonth, st.wDay, st.wYear); break;
		case 2: snprintf(out, n, "%d/%d/%d", st.wDay, st.wMonth, st.wYear); break;
		case 3: snprintf(out, n, "%d年%d月%d日", st.wYear, st.wMonth, st.wDay); break;
		case 4: snprintf(out, n, "%d.%d.%d", st.wDay, st.wMonth, st.wYear); break;
		default: snprintf(out, n, "%d/%d/%d", st.wDay, st.wMonth, st.wYear); break;
	}
}
static const char* g_intlSample[] = {
	"日期 2026年11月22日    时间 13:45:07\n货币 ￥1,234.56    数字 1,234,567.89",
	"日期 11/22/2026        时间 1:45:07 PM\n货币 $1,234.56      数字 1,234,567.89",
	"日期 22/11/2026        时间 13:45:07\n货币 GBP 1,234.56    数字 1,234,567.89",
	"日期 2026年11月22日    时间 13:45:07\n货币 ￥1,234.56    数字 1,234,567.89",
	"日期 22.11.2026        时间 13:45:07\n货币 1.234,56 EUR    数字 1.234.567,89",
	"日期 22/11/2026        时间 13:45:07\n货币 1 234,56 EUR    数字 1 234 567,89"
};

// #27 全局格式函数：所有窗口标题、时钟、日历、状态栏统一走这三个
void CtrlFormatDateFull(char* out, int n) {
	SYSTEMTIME st;
	Win31Now(&st);
	CtrlFormatDate(IniGetInt("intl", "Country", 0), st, out, n);
}
void CtrlFormatTimeFull(char* out, int n) {
	SYSTEMTIME st;
	Win31Now(&st);
	int country = IniGetInt("intl", "Country", 0);
	if (country == 1) {          // 美国：12 小时制 + AM/PM
		int h12 = st.wHour % 12;
		if (h12 == 0) h12 = 12;
		snprintf(out, n, "%d:%02d:%02d %s", h12, st.wMinute, st.wSecond,
				 st.wHour < 12 ? "AM" : "PM");
	} else {
		snprintf(out, n, "%02d:%02d:%02d", st.wHour, st.wMinute, st.wSecond);
	}
}
void CtrlFormatMoney(double v, char* out, int n) {
	int country = IniGetInt("intl", "Country", 0);
	switch (country) {
		case 1: snprintf(out, n, "$%.2f", v); break;
		case 2: snprintf(out, n, "GBP %.2f", v); break;
		case 4: snprintf(out, n, "%.2f EUR", v); break;
		case 5: snprintf(out, n, "%.2f EUR", v); break;
		default: snprintf(out, n, "￥%.2f", v); break;
	}
}

// #29 深色模式：跟随系统 AppsUseLightTheme；变色后全桌面重绘
void ApplyColorScheme() {
	// 手工选过主题（theme/Manual=1）就不再跟随系统深色，避免互相覆盖
	if (IniGetInt("theme", "Manual", 0) != 0) { g_darkMode = false; return; }
	HKEY k = NULL;
	DWORD light = 1, sz = sizeof(light);
	if (RegOpenKeyExA(HKEY_CURRENT_USER,
					  "Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
					  0, KEY_READ, &k) == ERROR_SUCCESS) {
		RegQueryValueExA(k, "AppsUseLightTheme", NULL, NULL, (LPBYTE)&light, &sz);
		RegCloseKey(k);
	}
	g_darkMode = (light == 0);
	if (g_darkMode) {
		g_colorDesktopBg = RGB(0x1E, 0x1E, 0x1E);
		g_colorTitleBg = RGB(0x10, 0x28, 0x50);
		g_colorTitleText = RGB(0xE6, 0xE6, 0xE6);
	} else {
		g_colorDesktopBg = g_patternBg;
		g_colorTitleBg = RGB(0x00, 0x00, 0x80);
		g_colorTitleText = RGB(0xFF, 0xFF, 0xFF);
	}
	if (g_hDesktop) InvalidateRect(g_hDesktop, NULL, TRUE);
}

// #32 系统托盘：Win3.1 没有，但现代桌面习惯右下角有个图标
static NOTIFYICONDATAA g_nid;
static bool g_trayOn = false;
void TrayRemove() {
	if (!g_trayOn) return;
	g_nid.cbSize = sizeof(g_nid);
	Shell_NotifyIconA(NIM_DELETE, &g_nid);
	g_trayOn = false;
}
void TrayInit(HWND owner) {
	if (g_trayOn) return;
	ZeroMemory(&g_nid, sizeof(g_nid));
	g_nid.cbSize = sizeof(g_nid);
	g_nid.hWnd = owner;
	g_nid.uID = 1;
	g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
	g_nid.uCallbackMessage = WM_APP + 70;
	g_nid.hIcon = LoadIconA(NULL, IDI_APPLICATION);
	strcpy(g_nid.szTip, "Windows 3.1 桌面模拟器");
	if (Shell_NotifyIconA(NIM_ADD, &g_nid)) g_trayOn = true;
}

// #31 主题/皮肤：THEMES\*.INI 里写 Bg/TitleBg/TitleText，选中即换整套桌面配色
static void ThemeWriteDefault(const char* path, const char* name,
							  int bgR, int bgG, int bgB, int tR, int tG, int tB,
							  int xR, int xG, int xB) {
	if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES) return;
	FILE* f = fopen(path, "wb");
	if (!f) return;
	fprintf(f, "; Win3.1 桌面模拟器 主题文件\n; #31 主题/皮肤\nName=%s\nBg=%d,%d,%d\nTitleBg=%d,%d,%d\nTitleText=%d,%d,%d\n",
			name, bgR, bgG, bgB, tR, tG, tB, xR, xG, xB);
	fclose(f);
}
void ThemeApply(const char* name, bool save);
void ThemeInit() {
	CreateDirectoryA("D:\\win3.1\\THEMES", NULL);
	ThemeWriteDefault("D:\\win3.1\\THEMES\\CLASSIC.INI", "经典 Windows 3.1", 0, 128, 128, 0, 0, 128, 255, 255, 255);
	ThemeWriteDefault("D:\\win3.1\\THEMES\\DARK.INI", "深色（夜间）", 30, 30, 30, 16, 40, 80, 230, 230, 230);
	ThemeWriteDefault("D:\\win3.1\\THEMES\\PAPER.INI", "纸白（护眼）", 236, 232, 220, 90, 70, 50, 40, 40, 40);
	ThemeWriteDefault("D:\\win3.1\\THEMES\\PLUM.INI", "李子紫", 70, 40, 80, 120, 40, 140, 255, 240, 255);
	// 启动时套用上次保存的主题
	char cur[64] = "CLASSIC";
	IniGetStr("theme", "Current", "CLASSIC", cur, sizeof(cur));
	ThemeApply(cur, false);
}
void ThemeApply(const char* name, bool save) {
	char path[MAX_PATH];
	sprintf(path, "D:\\win3.1\\THEMES\\%s.INI", name);
	FILE* f = fopen(path, "rb");
	if (!f) return;
	char line[512];
	while (fgets(line, sizeof(line), f)) {
		char* eq = strchr(line, '=');
		if (!eq) continue;
		*eq = 0;
		char* v = eq + 1;
		int r = 0, g = 0, b = 0;
		if (sscanf(v, "%d,%d,%d", &r, &g, &b) != 3) continue;
		if (!strcmp(line, "Bg")) { g_colorDesktopBg = RGB(r, g, b); g_patternBg = g_colorDesktopBg; }
		else if (!strcmp(line, "TitleBg")) g_colorTitleBg = RGB(r, g, b);
		else if (!strcmp(line, "TitleText")) g_colorTitleText = RGB(r, g, b);
	}
	fclose(f);
	ApplyDesktopSettings();
	if (save) {
		IniSetStr("theme", "Current", name);
		IniSetInt("theme", "Manual", 1);
	}
	if (g_hDesktop) InvalidateRect(g_hDesktop, NULL, TRUE);
}

// ---- 日期/时间页：把 6 个编辑框里的值念成 SYSTEMTIME ----
static bool CtrlReadDateTime(HWND hWnd, SYSTEMTIME* out) {
	int ids[6] = {20, 21, 22, 23, 24, 25};
	int v[6] = {0};
	for (int i = 0; i < 6; i++) {
		char b[16] = "";
		GetDlgItemTextA(hWnd, ids[i], b, sizeof(b));
		v[i] = atoi(b);
	}
	if (v[0] < 1980 || v[0] > 2100) return false;
	if (v[1] < 1 || v[1] > 12) return false;
	if (v[2] < 1 || v[2] > 31) return false;
	if (v[3] < 0 || v[3] > 23 || v[4] < 0 || v[4] > 59 || v[5] < 0 || v[5] > 59) return false;
	out->wYear = (WORD)v[0]; out->wMonth = (WORD)v[1]; out->wDay = (WORD)v[2];
	out->wHour = (WORD)v[3]; out->wMinute = (WORD)v[4]; out->wSecond = (WORD)v[5];
	out->wMilliseconds = 0;
	out->wDayOfWeek = 0;
	return true;
}

LRESULT CALLBACK CtrlPageWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	int page = (int)(INT_PTR)GetWindowLongPtr(hWnd, GWLP_USERDATA);
	static HWND hList = NULL, hPreview = NULL;
	
	switch (msg) {
		case WM_CREATE: {
			page = (int)(INT_PTR)((CREATESTRUCTA*)lParam)->lpCreateParams;
			SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)page);
			RECT cr;
			GetClientRect(hWnd, &cr);
			switch (page) {
				case 0: {   // 壁纸
					char cur[MAX_PATH];
					sprintf(cur, "当前：%s", g_currentWallpaper[0] ? g_currentWallpaper : "(无)");
					CtrlStatic(hWnd, "选择一张图片作为桌面背景（支持 bmp/jpg/png/gif）。", 16, 14, 380, 20, 100);
					CtrlStatic(hWnd, cur, 16, 44, 380, 20, 101);
					CtrlButton(hWnd, "选择壁纸图片...", 16, 76, 150, 30, 1);
					CtrlCheck(hWnd, "显示壁纸（取消则只显示桌面图案）", 16, 120, 300, 24, 2, g_showWallpaper);
					CtrlButton(hWnd, "关闭", 300, 160, 90, 28, 5);
					break;
				}
				case 1: {   // 桌面图案
					for (int r = 0; r < 8; r++) {
						for (int c = 0; c < 8; c++) {
							CreateWindowA("BUTTON", "", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
										  20 + c * 30, 20 + r * 30, 28, 28, hWnd,
										  (HMENU)(INT_PTR)(100 + r * 8 + c), g_hInst, NULL);
							SendMessageA(GetDlgItem(hWnd, 100 + r * 8 + c), BM_SETCHECK,
										 g_pattern[r][c] ? BST_CHECKED : BST_UNCHECKED, 0);
						}
					}
					CtrlStatic(hWnd, "在方格上点出想要的 8x8 图案，会平铺成桌面底纹。", 300, 20, 110, 60, 102);
					CtrlButton(hWnd, "前景色", 300, 90, 100, 26, 1);
					CtrlButton(hWnd, "背景色", 300, 122, 100, 26, 2);
					CtrlStatic(hWnd, "预设:", 300, 156, 50, 20, 103);
					HWND cb = CreateWindowA("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
											 300, 176, 110, 120, hWnd, (HMENU)3, g_hInst, NULL);
					SendMessageA(cb, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
					const char* presets[] = {"50%% 灰", "砖块", "编织", "斜条纹"};
					for (int i = 0; i < 4; i++) SendMessageA(cb, CB_ADDSTRING, 0, (LPARAM)presets[i]);
					SendMessageA(cb, CB_SETCURSEL, 0, 0);
					CtrlButton(hWnd, "应用", 300, 210, 100, 28, 4);
					CtrlButton(hWnd, "关闭", 300, 246, 100, 28, 5);
					// 原版 Win3.1 图案页的那几个操作按钮
					CtrlButton(hWnd, "擦除", 20, 264, 66, 26, 6);
					CtrlButton(hWnd, "反转", 92, 264, 66, 26, 7);
					CtrlButton(hWnd, "上移", 164, 264, 66, 26, 8);
					CtrlButton(hWnd, "下移", 236, 264, 66, 26, 9);
					CtrlButton(hWnd, "左移", 20, 296, 66, 26, 10);
					CtrlButton(hWnd, "右移", 92, 296, 66, 26, 11);
					if (cr.right < 420) SetWindowPos(hWnd, NULL, 0, 0, 420, 340, SWP_NOMOVE | SWP_NOZORDER);
					break;
				}
				case 2: {   // 颜色
					CtrlStatic(hWnd, "Windows 3.1 经典配色方案：", 16, 14, 300, 22, 100);
					CtrlButton(hWnd, "桌面背景", 16, 50, 170, 30, 1);
					CtrlButton(hWnd, "标题栏", 16, 90, 170, 30, 2);
					CtrlButton(hWnd, "标题文字", 16, 130, 170, 30, 3);
					CtrlButton(hWnd, "默认配色", 16, 172, 170, 28, 4);
					CtrlButton(hWnd, "关闭", 270, 172, 90, 28, 5);
					// #31 主题/皮肤：列出 THEMES 目录下的 .INI
					CtrlStatic(hWnd, "主题/皮肤（THEMES\\*.INI）：", 16, 214, 300, 22, 103);
					{
						HWND cb = CreateWindowA("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
												16, 238, 200, 140, hWnd, (HMENU)14, g_hInst, NULL);
						WIN32_FIND_DATAA fd;
						HANDLE hf = FindFirstFileA("D:\\win3.1\\THEMES\\*.INI", &fd);
						char cur[64] = "CLASSIC";
						IniGetStr("theme", "Current", "CLASSIC", cur, sizeof(cur));
						int idx = 0, sel = 0;
						if (hf != INVALID_HANDLE_VALUE) {
							do {
								char nm[64];
								strcpy(nm, fd.cFileName);
								char* dot = strrchr(nm, '.');
								if (dot) *dot = 0;
								SendMessageA(cb, CB_ADDSTRING, 0, (LPARAM)nm);
								if (_stricmp(nm, cur) == 0) sel = idx;
								idx++;
							} while (FindNextFileA(hf, &fd));
							FindClose(hf);
						}
						SendMessageA(cb, CB_SETCURSEL, sel, 0);
					}
					CtrlButton(hWnd, "应用主题", 226, 236, 100, 28, 6);
					CtrlButton(hWnd, "导入 .W31THEME", 16, 272, 140, 28, 7);
					CtrlButton(hWnd, "导出当前主题包", 162, 272, 140, 28, 8);
					CtrlStatic(hWnd, "", 16, 306, 344, 24, 103);
					break;
				}
				case 3: {   // 鼠标
					CtrlStatic(hWnd, "双击速度（越小越快）：", 16, 14, 220, 22, 100);
					HWND tb = CreateWindowA("msctls_trackbar32", "", WS_CHILD | WS_VISIBLE | TBS_HORZ,
											16, 40, 300, 32, hWnd, (HMENU)10, g_hInst, NULL);
					SendMessageA(tb, TBM_SETRANGE, TRUE, MAKELONG(1, 20));
					SendMessageA(tb, TBM_SETPOS, TRUE, (LPARAM)(20 - GetDoubleClickTime() / 50));
					CtrlCheck(hWnd, "显示鼠标指针轨迹", 16, 84, 240, 24, 2, false);
					CtrlButton(hWnd, "应用", 16, 120, 100, 28, 1);
					CtrlButton(hWnd, "关闭", 230, 120, 90, 28, 5);
					break;
				}
				case 4: {   // 键盘
					CtrlStatic(hWnd, "重复延迟（长 -> 短）：", 16, 10, 220, 22, 100);
					HWND t1 = CreateWindowA("msctls_trackbar32", "", WS_CHILD | WS_VISIBLE | TBS_HORZ,
											16, 34, 300, 30, hWnd, (HMENU)11, g_hInst, NULL);
					SendMessageA(t1, TBM_SETRANGE, TRUE, MAKELONG(0, 3));
					CtrlStatic(hWnd, "重复速度（慢 -> 快）：", 16, 76, 220, 22, 101);
					HWND t2 = CreateWindowA("msctls_trackbar32", "", WS_CHILD | WS_VISIBLE | TBS_HORZ,
											16, 100, 300, 30, hWnd, (HMENU)12, g_hInst, NULL);
					SendMessageA(t2, TBM_SETRANGE, TRUE, MAKELONG(0, 31));
					SendMessageA(t2, TBM_SETPOS, TRUE, 20);
					CtrlStatic(hWnd, "键盘布局（Win3.1 时代可换 Dvorak/AZERTY）：", 16, 140, 340, 22, 102);
					{
						HWND cb = CreateWindowA("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
												16, 164, 240, 140, hWnd, (HMENU)13, g_hInst, NULL);
						SendMessageA(cb, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
						const char* lays[4] = {"QWERTY（美式）", "Dvorak（德沃夏克）", "AZERTY（法语）", "QWERTZ（德语）"};
						for (int i = 0; i < 4; i++) SendMessageA(cb, CB_ADDSTRING, 0, (LPARAM)lays[i]);
						SendMessageA(cb, CB_SETCURSEL, g_kbLayout, 0);
					}
					CtrlButton(hWnd, "应用", 16, 206, 100, 28, 1);
					CtrlButton(hWnd, "关闭", 230, 206, 90, 28, 5);
					break;
				}
				case 5: {   // 声音
					CtrlStatic(hWnd, "试听系统提示音：", 16, 14, 200, 22, 100);
					CtrlButton(hWnd, "叮", 16, 46, 80, 28, 1);
					CtrlButton(hWnd, "当", 106, 46, 80, 28, 2);
					CtrlButton(hWnd, "警告", 196, 46, 80, 28, 3);
					CtrlButton(hWnd, "错误", 16, 84, 80, 28, 4);
					CtrlCheck(hWnd, "启用系统提示音", 110, 88, 200, 24, 6, g_soundOn);
					CtrlButton(hWnd, "关闭", 230, 140, 90, 28, 5);
					break;
				}
				case 6: {   // 字体
					CtrlStatic(hWnd, "系统字体（选中后在下方预览）：", 16, 10, 280, 20, 100);
					hList = CreateWindowA("LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | LBS_NOTIFY,
										  16, 34, 180, 220, hWnd, (HMENU)10, g_hInst, NULL);
					SendMessageA(hList, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
					LOGFONTA lf = {};
					lf.lfCharSet = DEFAULT_CHARSET;
					HDC hdc = GetDC(hWnd);
					EnumFontFamiliesExA(hdc, &lf, CtrlEnumFontProc, (LPARAM)hList, 0);
					ReleaseDC(hWnd, hdc);
					SendMessageA(hList, LB_SETCURSEL, 0, 0);
					hPreview = CtrlStatic(hWnd, "Windows 3.1 字体预览 abc 123", 210, 60, 180, 60, 11);
					CtrlButton(hWnd, "关闭", 240, 270, 90, 28, 5);
					break;
				}
				case 7: {   // 屏幕保护
					CtrlStatic(hWnd, "屏幕保护程序：", 16, 14, 120, 22, 100);
					HWND cb = CreateWindowA("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
											16, 38, 220, 140, hWnd, (HMENU)10, g_hInst, NULL);
					SendMessageA(cb, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
					SendMessageA(cb, CB_ADDSTRING, 0, (LPARAM)"无");
					SendMessageA(cb, CB_ADDSTRING, 0, (LPARAM)"飘带 (Mystify)");
					SendMessageA(cb, CB_ADDSTRING, 0, (LPARAM)"星空 (Starfield)");
					SendMessageA(cb, CB_ADDSTRING, 0, (LPARAM)"跑马灯 (Marquee)");
					SendMessageA(cb, CB_ADDSTRING, 0, (LPARAM)"3D 管道 (Pipes)");
					SendMessageA(cb, CB_SETCURSEL, g_saverType, 0);
					CtrlStatic(hWnd, "等待（分钟）：", 16, 76, 110, 22, 101);
					char buf[16];
					sprintf(buf, "%d", g_saverTimeoutMin);
					HWND ed = CreateWindowA("EDIT", buf, WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER | ES_RIGHT,
											130, 74, 60, 24, hWnd, (HMENU)11, g_hInst, NULL);
					SendMessageA(ed, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
					CtrlButton(hWnd, "立即测试", 16, 116, 110, 30, 1);
					CtrlButton(hWnd, "应用", 140, 116, 90, 30, 2);
					CtrlButton(hWnd, "关闭", 300, 176, 90, 28, 5);
					CtrlStatic(hWnd, "（屏保启动后按任意键或移动鼠标即退出）", 16, 156, 320, 20, 102);
					CtrlCheck(hWnd, "启用密码保护", 16, 190, 200, 22, 12, g_saverPassword[0] != 0);
					CtrlButton(hWnd, "设置密码...", 16, 216, 120, 28, 13);
					CtrlStatic(hWnd, g_saverPassword[0] ? "当前：已设置密码" : "当前：未设置密码", 150, 220, 240, 22, 103);
					break;
				}
				case 8: {   // 光标方案
					CtrlStatic(hWnd, "三种角色的光标文件（只改本程序窗口，不动系统光标）：", 16, 10, 340, 20, 100);
					hList = CreateWindowA("LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | LBS_NOTIFY,
										  16, 34, 380, 90, hWnd, (HMENU)10, g_hInst, NULL);
					SendMessageA(hList, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
					for (int i = 0; i < 3; i++) {
						char line[400];
						if (g_curFiles[i][0]) sprintf(line, "%s = %s", CUR_ROLE_CN[i], g_curFiles[i]);
						else sprintf(line, "%s = （Windows 默认）", CUR_ROLE_CN[i]);
						SendMessageA(hList, LB_ADDSTRING, 0, (LPARAM)line);
					}
					SendMessageA(hList, LB_SETCURSEL, 0, 0);
					SendMessageA(hList, LB_SETSEL, TRUE, 0);
					CtrlButton(hWnd, "选择 .cur / .ani ...", 16, 134, 150, 28, 1);
					CtrlButton(hWnd, "应用", 176, 134, 90, 28, 2);
					CtrlButton(hWnd, "恢复默认", 272, 134, 100, 28, 3);
					CtrlButton(hWnd, "关闭", 296, 200, 90, 28, 5);
					CtrlStatic(hWnd, "提示：光标文件一般是 .cur 或 .ani，可从 C:\\Windows\\Cursors 里挑。",
							   16, 172, 360, 40, 101);
					break;
				}
				case 9: {   // 字体安装
					CtrlStatic(hWnd, "把字体文件装到 D:\\win3.1\\Fonts 并注册给本程序：", 16, 10, 340, 20, 100);
					CtrlButton(hWnd, "打开字体安装 / 删除窗口", 16, 40, 220, 30, 1);
					CtrlStatic(hWnd, "装好的字体在「字体」页里能看到，程序重启后依然有效。", 16, 84, 360, 40, 101);
					CtrlButton(hWnd, "关闭", 296, 180, 90, 28, 5);
					break;
				}
				case 10: {   // 日期/时间
					CtrlStatic(hWnd, "本程序的时钟（不会改动系统时间）：", 16, 10, 330, 20, 100);
					const char* labs[6] = {"年", "月", "日", "时", "分", "秒"};
					int xs[6] = {16, 120, 210, 16, 120, 210};
					int ys[6] = {40, 40, 40, 90, 90, 90};
					SYSTEMTIME st;
					Win31Now(&st);
					int vals[6] = {st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond};
					for (int i = 0; i < 6; i++) {
						CtrlStatic(hWnd, labs[i], xs[i], ys[i], 24, 20, 130 + i);
						char b[16];
						sprintf(b, "%d", vals[i]);
						HWND e = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", b,
												 WS_CHILD | WS_VISIBLE | ES_NUMBER | ES_RIGHT,
												 xs[i] + 26, ys[i] - 2, 60, 24, hWnd,
												 (HMENU)(INT_PTR)(20 + i), g_hInst, NULL);
						SendMessageA(e, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
					}
					CtrlStatic(hWnd, "格式预览：2026年11月22日 13:45", 16, 126, 340, 20, 101);
					CtrlButton(hWnd, "应用", 16, 160, 90, 30, 4);
					CtrlButton(hWnd, "恢复系统时间", 116, 160, 120, 30, 6);
					CtrlButton(hWnd, "关闭", 276, 208, 90, 28, 5);
					break;
				}
				case 11: {   // 国际
					CtrlStatic(hWnd, "国家 / 地区：", 16, 12, 110, 20, 100);
					HWND cb = CreateWindowA("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
											130, 10, 160, 160, hWnd, (HMENU)10, g_hInst, NULL);
					SendMessageA(cb, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
					for (int i = 0; i < 6; i++) SendMessageA(cb, CB_ADDSTRING, 0, (LPARAM)g_intlNames[i]);
					int cur = IniGetInt("intl", "Country", 0);
					if (cur < 0 || cur > 5) cur = 0;
					SendMessageA(cb, CB_SETCURSEL, cur, 0);
					CtrlStatic(hWnd, "日期 / 时间 / 货币 / 数字格式预览：", 16, 48, 330, 20, 101);
					CtrlStatic(hWnd, g_intlSample[cur], 24, 74, 380, 60, 120);
					CtrlButton(hWnd, "应用", 16, 150, 90, 30, 4);
					CtrlButton(hWnd, "关闭", 320, 190, 90, 28, 5);
					break;
				}
				case 12: {   // 386 增强
					CtrlStatic(hWnd, "虚拟内存：", 16, 12, 100, 20, 100);
					int vm = IniGetInt("386enh", "VirtualMemory", 1);   // 0 临时 1 永久 2 无
					HWND r1 = CreateWindowA("BUTTON", "临时", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | WS_GROUP,
											 120, 10, 80, 24, hWnd, (HMENU)20, g_hInst, NULL);
					HWND r2 = CreateWindowA("BUTTON", "永久", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
											 204, 10, 80, 24, hWnd, (HMENU)21, g_hInst, NULL);
					HWND r3 = CreateWindowA("BUTTON", "无", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
											 288, 10, 70, 24, hWnd, (HMENU)22, g_hInst, NULL);
					for (int i = 0; i < 3; i++) {
						HWND r = GetDlgItem(hWnd, 20 + i);
						SendMessageA(r, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
						SendMessageA(r, BM_SETCHECK, vm == i ? BST_CHECKED : BST_UNCHECKED, 0);
					}
					(void)r1; (void)r2; (void)r3;
					CtrlCheck(hWnd, "32 位磁盘访问", 16, 52, 200, 24, 3, IniGetInt("386enh", "FastDisk", 1) != 0);
					CtrlCheck(hWnd, "快速 ROM 仿真", 16, 82, 200, 24, 4, IniGetInt("386enh", "FastROM", 1) != 0);
					CtrlStatic(hWnd, "（这三项在 Win3.1 里是 386 增强模式的开关，", 16, 120, 340, 20, 102);
					CtrlStatic(hWnd, "　本程序只做配置记录，不改变真实内存管理）", 16, 140, 340, 20, 103);
					CtrlButton(hWnd, "应用", 16, 170, 90, 30, 6);
					CtrlButton(hWnd, "关闭", 276, 214, 90, 28, 5);
					break;
				}
				case 13: {   // 驱动程序
					CtrlStatic(hWnd, "已安装的驱动程序（模拟）：", 16, 10, 300, 20, 100);
					hList = CreateWindowA("LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | LBS_NOTIFY,
										  16, 34, 390, 160, hWnd, (HMENU)10, g_hInst, NULL);
					SendMessageA(hList, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
					{
						std::vector<std::string> drv;
						CtrlListLoad("drivers", "Installed", "SYSTEM.DRV|MOUSE.DRV|KEYBOARD.DRV|VGA.DRV|MMSOUND.DRV", drv);
						for (size_t i = 0; i < drv.size(); i++) SendMessageA(hList, LB_ADDSTRING, 0, (LPARAM)drv[i].c_str());
						SendMessageA(hList, LB_SETCURSEL, 0, 0);
					}
					CtrlButton(hWnd, "新增...", 16, 204, 90, 28, 1);
					CtrlButton(hWnd, "删除", 116, 204, 90, 28, 2);
					CtrlButton(hWnd, "设置...", 216, 204, 90, 28, 3);
					CtrlButton(hWnd, "关闭", 320, 276, 90, 28, 5);
					break;
				}
				case 14: {   // 打印机
					CtrlStatic(hWnd, "已安装的打印机：", 16, 10, 300, 20, 100);
					hList = CreateWindowA("LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | LBS_NOTIFY,
										  16, 34, 410, 160, hWnd, (HMENU)10, g_hInst, NULL);
					SendMessageA(hList, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
					{
						std::vector<std::string> prn;
						CtrlListLoad("printers", "Installed", "HP LaserJet II 在 LPT1|Epson LQ-1600K 在 LPT1", prn);
						for (size_t i = 0; i < prn.size(); i++) SendMessageA(hList, LB_ADDSTRING, 0, (LPARAM)prn[i].c_str());
						int d = IniGetInt("printers", "Default", 0);
						if (d < 0 || d >= (int)prn.size()) d = 0;
						SendMessageA(hList, LB_SETCURSEL, d, 0);
					}
					CtrlStatic(hWnd, "添加打印机：端口 LPT1 / COM1 → 厂商型号 → 名称", 16, 200, 380, 20, 101);
					CtrlButton(hWnd, "添加打印机...", 16, 224, 120, 28, 1);
					CtrlButton(hWnd, "删除", 146, 224, 80, 28, 2);
					CtrlButton(hWnd, "设为默认", 236, 224, 100, 28, 3);
					CtrlButton(hWnd, "关闭", 350, 296, 90, 28, 5);
					break;
				}
			}
			return 0;
		}
		case WM_PAINT: {
			HDC hdc = BeginPaint(hWnd, NULL);
			RECT cr;
			GetClientRect(hWnd, &cr);
			HBRUSH hb = CreateSolidBrush(COLOR_BUTTON_FACE);
			FillRect(hdc, &cr, hb);
			DeleteObject(hb);
			if (page == 2) {
				HBRUSH b1 = CreateSolidBrush(g_colorDesktopBg);
				RECT r1 = {200, 54, 240, 76};
				FillRect(hdc, &r1, b1); DeleteObject(b1);
				FrameRect(hdc, &r1, (HBRUSH)GetStockObject(BLACK_BRUSH));
				HBRUSH b2 = CreateSolidBrush(g_colorTitleBg);
				RECT r2 = {200, 94, 240, 116};
				FillRect(hdc, &r2, b2); DeleteObject(b2);
				FrameRect(hdc, &r2, (HBRUSH)GetStockObject(BLACK_BRUSH));
				HBRUSH b3 = CreateSolidBrush(g_colorTitleText);
				RECT r3 = {200, 134, 240, 156};
				FillRect(hdc, &r3, b3); DeleteObject(b3);
				FrameRect(hdc, &r3, (HBRUSH)GetStockObject(BLACK_BRUSH));
			}
			EndPaint(hWnd, NULL);
			return 0;
		}
		case WM_COMMAND: {
			int id = LOWORD(wParam);
			switch (page) {
				case 0: {
					if (id == 1) {
						OPENFILENAME ofn = {};
						char file[MAX_PATH] = "";
						ofn.lStructSize = sizeof(OPENFILENAME);
						ofn.hwndOwner = hWnd;
						ofn.lpstrFilter = "图片文件\0*.bmp;*.jpg;*.jpeg;*.png;*.gif\0所有文件\0*.*\0";
						ofn.lpstrFile = file;
						ofn.nMaxFile = MAX_PATH;
						ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
						if (GetOpenFileNameA(&ofn)) {
							HBITMAP hNew = LoadWallpaper(file);
							if (hNew) {
								if (g_hWallpaper) DeleteObject(g_hWallpaper);
								g_hWallpaper = hNew;
								strcpy(g_currentWallpaper, file);
								g_showWallpaper = true;
								ApplyDesktopSettings();
								InvalidateRect(hWnd, NULL, TRUE);
								char cur[MAX_PATH];
								sprintf(cur, "当前：%s", file);
								SetDlgItemTextA(hWnd, 101, cur);
							} else {
								MessageBoxA(hWnd, "加载壁纸失败", "错误", MB_OK);
							}
						}
					} else if (id == 2) {
						g_showWallpaper = (SendMessageA(GetDlgItem(hWnd, 2), BM_GETCHECK, 0, 0) == BST_CHECKED);
						ApplyDesktopSettings();
					} else if (id == 5) {
						DestroyWindow(hWnd);
					}
					break;
				}
				case 1: {
					if (id == 1) {
						g_patternFg = PickColor(hWnd, g_patternFg);
						BuildPatternBitmap();
						InvalidateRect(hWnd, NULL, TRUE);
					} else if (id == 2) {
						g_patternBg = PickColor(hWnd, g_patternBg);
						BuildPatternBitmap();
						InvalidateRect(hWnd, NULL, TRUE);
					} else if (id == 3 && HIWORD(wParam) == CBN_SELCHANGE) {
						int sel = (int)SendMessageA(GetDlgItem(hWnd, 3), CB_GETCURSEL, 0, 0);
						for (int r = 0; r < 8; r++) {
							for (int c = 0; c < 8; c++) {
								BYTE v = 0;
								if (sel == 0) v = ((r + c) % 2) ? 1 : 0;
								else if (sel == 1) v = (r % 2 == 0) ? 1 : ((c % 4 == 0) ? 1 : 0);
								else if (sel == 2) v = ((r + c) % 4 == 0) ? 1 : (((r * 2 + c) % 3 == 0) ? 1 : 0);
								else if (sel == 3) v = ((r * 3 + c) % 5 == 0) ? 1 : 0;
								g_pattern[r][c] = v;
								SendMessageA(GetDlgItem(hWnd, 100 + r * 8 + c), BM_SETCHECK,
											 v ? BST_CHECKED : BST_UNCHECKED, 0);
							}
						}
						BuildPatternBitmap();
						InvalidateRect(hWnd, NULL, TRUE);
					} else if (id == 4) {
						for (int i = 0; i < 64; i++)
							g_pattern[i / 8][i % 8] = (SendMessageA(GetDlgItem(hWnd, 100 + i), BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;
						ApplyDesktopSettings();
					} else if (id == 6) {                 // 擦除：全清
						for (int r = 0; r < 8; r++)
							for (int c = 0; c < 8; c++) {
								g_pattern[r][c] = 0;
								SendMessageA(GetDlgItem(hWnd, 100 + r * 8 + c), BM_SETCHECK, BST_UNCHECKED, 0);
							}
						BuildPatternBitmap();
						InvalidateRect(hWnd, NULL, TRUE);
					} else if (id == 7) {                 // 反转
						for (int r = 0; r < 8; r++)
							for (int c = 0; c < 8; c++) {
								g_pattern[r][c] = g_pattern[r][c] ? 0 : 1;
								SendMessageA(GetDlgItem(hWnd, 100 + r * 8 + c), BM_SETCHECK,
											 g_pattern[r][c] ? BST_CHECKED : BST_UNCHECKED, 0);
							}
						BuildPatternBitmap();
						InvalidateRect(hWnd, NULL, TRUE);
					} else if (id >= 8 && id <= 11) {     // 上 / 下 / 左 / 右 移
						BYTE tmp[8][8];
						for (int r = 0; r < 8; r++)
							for (int c = 0; c < 8; c++) {
								int sr = r, sc = c;
								if (id == 8) sr = (r + 7) % 8;        // 上移：内容往上一行
								else if (id == 9) sr = (r + 1) % 8;
								else if (id == 10) sc = (c + 1) % 8;
								else sc = (c + 7) % 8;
								tmp[r][c] = g_pattern[sr][sc];
							}
						for (int r = 0; r < 8; r++)
							for (int c = 0; c < 8; c++) {
								g_pattern[r][c] = tmp[r][c];
								SendMessageA(GetDlgItem(hWnd, 100 + r * 8 + c), BM_SETCHECK,
											 g_pattern[r][c] ? BST_CHECKED : BST_UNCHECKED, 0);
							}
						BuildPatternBitmap();
						InvalidateRect(hWnd, NULL, TRUE);
					} else if (id == 5) {
						DestroyWindow(hWnd);
					}
					break;
				}
				case 2: {
					if (id == 1) {
						g_patternBg = PickColor(hWnd, g_patternBg);
						g_colorDesktopBg = g_patternBg;
					} else if (id == 2) {
						g_colorTitleBg = PickColor(hWnd, g_colorTitleBg);
					} else if (id == 3) {
						g_colorTitleText = PickColor(hWnd, g_colorTitleText);
					} else if (id == 4) {
						g_patternBg = RGB(0x00, 0x80, 0x80);
						g_colorDesktopBg = g_patternBg;
						g_colorTitleBg = RGB(0, 0, 0x80);
						g_colorTitleText = RGB(255, 255, 255);
					} else if (id == 6) {
						// #31 应用选中主题
						int sel = (int)SendMessageA(GetDlgItem(hWnd, 14), CB_GETCURSEL, 0, 0);
						char nm[64] = "";
						if (sel != CB_ERR) SendMessageA(GetDlgItem(hWnd, 14), CB_GETLBTEXT, sel, (LPARAM)nm);
						if (nm[0]) {
							ThemeApply(nm, true);
							char st[128];
							sprintf(st, "已套用主题：%s", nm);
							SetDlgItemTextA(hWnd, 100, st);
						}
					} else if (id == 7) {
						// #39 导入 .W31THEME（zip 容器：theme.ini + 壁纸/声音/字体）
						char path[512] = "D:\\win3.1\\Themes\\MyTheme.W31THEME";
						if (!InputDlgAsk(hWnd, "导入主题包（.W31THEME 完整路径）", path)) break;
						strcpy(path, g_inputResult);
						const char* leaf = strrchr(path, '\\');
						leaf = leaf ? leaf + 1 : path;
						char nm[64] = "";
						strncpy(nm, leaf, sizeof(nm) - 1);
						char* dot = strrchr(nm, '.');
						if (dot) *dot = 0;
						char dstDir[MAX_PATH];
						sprintf(dstDir, "D:\\win3.1\\THEMES\\%s", nm);
						CreateDirectoryA(dstDir, NULL);
						char cmd[1200];
						sprintf(cmd, "tar -xf \"%s\" -C \"%s\"", path, dstDir);
						int rc = system(cmd);
						char ini1[MAX_PATH], ini2[MAX_PATH];
						sprintf(ini1, "%s\\theme.ini", dstDir);
						sprintf(ini2, "D:\\win3.1\\THEMES\\%s.INI", nm);
						CopyFileA(ini1, ini2, FALSE);
						char st[400];
						sprintf(st, rc == 0 ? "已导入主题包 %s（解到 THEMES\\%s，重开控制面板即可选）" : "解包失败 rc=%d",
								nm, nm, rc);
						SetDlgItemTextA(hWnd, 103, st);
					} else if (id == 8) {
						// #39 把当前主题打成 .W31THEME（zip）
						int sel = (int)SendMessageA(GetDlgItem(hWnd, 14), CB_GETCURSEL, 0, 0);
						char nm[64] = "";
						if (sel != CB_ERR) SendMessageA(GetDlgItem(hWnd, 14), CB_GETLBTEXT, sel, (LPARAM)nm);
						if (!nm[0]) { SetDlgItemTextA(hWnd, 103, "先选一个主题"); break; }
						char out[MAX_PATH];
						sprintf(out, "D:\\win3.1\\THEMES\\%s.W31THEME", nm);
						char cmd[1200];
						sprintf(cmd, "tar -a -c -f \"%s\" -C \"D:\\win3.1\\THEMES\" \"%s.INI\"", out, nm);
						int rc = system(cmd);
						char st[400];
						sprintf(st, rc == 0 ? "已导出 %s" : "打包失败 rc=%d", out, rc);
						SetDlgItemTextA(hWnd, 103, st);
					} else if (id == 5) {
						DestroyWindow(hWnd);
						break;
					}
					ApplyDesktopSettings();
					InvalidateRect(hWnd, NULL, TRUE);
					break;
				}
				case 3: {
					if (id == 1) {
						int pos = (int)SendMessageA(GetDlgItem(hWnd, 10), TBM_GETPOS, 0, 0);
						SetDoubleClickTime((UINT)(pos * 50));
					} else if (id == 2) {
						int on = (SendMessageA(GetDlgItem(hWnd, 2), BM_GETCHECK, 0, 0) == BST_CHECKED) ? 3 : 0;
						SystemParametersInfoA(SPI_SETMOUSETRAILS, on, NULL, 0);
					} else if (id == 5) {
						DestroyWindow(hWnd);
					}
					break;
				}
				case 4: {
					if (id == 1) {
						int delay = (int)SendMessageA(GetDlgItem(hWnd, 11), TBM_GETPOS, 0, 0);
						int speed = (int)SendMessageA(GetDlgItem(hWnd, 12), TBM_GETPOS, 0, 0);
						SystemParametersInfoA(SPI_SETKEYBOARDDELAY, delay, NULL, 0);
						SystemParametersInfoA(SPI_SETKEYBOARDSPEED, speed, NULL, 0);
					} else if (id == 13 && HIWORD(wParam) == CBN_SELCHANGE) {
						// #28 键盘布局：钩子层把按键重映射，立刻生效
						g_kbLayout = (int)SendMessageA((HWND)lParam, CB_GETCURSEL, 0, 0);
						if (g_kbLayout < 0 || g_kbLayout > 3) g_kbLayout = 0;
						IniSetInt("keyboard", "Layout", g_kbLayout);
						SetDlgItemTextA(hWnd, 102, g_kbLayout == 0 ? "键盘布局：QWERTY（当前生效）" : "键盘布局：已切换，试着敲字母");
					} else if (id == 5) {
						DestroyWindow(hWnd);
					}
					break;
				}
				case 5: {
					if (id >= 1 && id <= 4) {
						if (g_soundOn) {
							DWORD types[4] = {MB_OK, MB_ICONASTERISK, MB_ICONEXCLAMATION, MB_ICONHAND};
							AppBeep(types[id - 1]);
						}
					} else if (id == 6) {
						g_soundOn = (SendMessageA(GetDlgItem(hWnd, 6), BM_GETCHECK, 0, 0) == BST_CHECKED);
					} else if (id == 5) {
						DestroyWindow(hWnd);
					}
					break;
				}
				case 6: {
					if (id == 5) {
						DestroyWindow(hWnd);
					} else if (id == 10 && HIWORD(wParam) == LBN_SELCHANGE) {
						int sel = (int)SendMessageA(hList, LB_GETCURSEL, 0, 0);
						if (sel != LB_ERR && hPreview) {
							char name[LF_FACESIZE] = "";
							SendMessageA(hList, LB_GETTEXT, sel, (LPARAM)name);
							HFONT f = CreateFontA(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
												  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
												  DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, name);
							SendMessageA(hPreview, WM_SETFONT, (WPARAM)f, TRUE);
							DeleteObject(f);
						}
					}
					break;
				}
				case 7: {
					if (id == 1) {
						g_saverType = 1;
						int sel = (int)SendMessageA(GetDlgItem(hWnd, 10), CB_GETCURSEL, 0, 0);
						if (sel > 0) g_saverType = (sel >= 3) ? 4 : sel;
						StartScreenSaver();
					} else if (id == 2) {
						int sel = (int)SendMessageA(GetDlgItem(hWnd, 10), CB_GETCURSEL, 0, 0);
						g_saverType = (sel >= 3) ? 4 : sel;
						char buf[32] = "";
						GetDlgItemTextA(hWnd, 11, buf, sizeof(buf));
						int t = atoi(buf);
						g_saverTimeoutMin = (t < 1) ? 1 : t;
						SaveSettings();
					} else if (id == 12) {
						bool on = SendMessageA(GetDlgItem(hWnd, 12), BM_GETCHECK, 0, 0) == BST_CHECKED;
						if (on && !g_saverPassword[0]) {
							if (InputDlgAsk(hWnd, "设置屏保密码", ""))
								strcpy(g_saverPassword, g_inputResult);
						}
						if (!on) g_saverPassword[0] = 0;
						SendMessageA(GetDlgItem(hWnd, 12), BM_SETCHECK, g_saverPassword[0] ? BST_CHECKED : BST_UNCHECKED, 0);
						SetDlgItemTextA(hWnd, 103, g_saverPassword[0] ? "当前：已设置密码" : "当前：未设置密码");
						SaveSettings();
					} else if (id == 13) {
						if (InputDlgAsk(hWnd, "设置屏保密码", g_saverPassword))
							strcpy(g_saverPassword, g_inputResult);
						SendMessageA(GetDlgItem(hWnd, 12), BM_SETCHECK, g_saverPassword[0] ? BST_CHECKED : BST_UNCHECKED, 0);
						SetDlgItemTextA(hWnd, 103, g_saverPassword[0] ? "当前：已设置密码" : "当前：未设置密码");
						SaveSettings();
					} else if (id == 5) {
						DestroyWindow(hWnd);
					}
					break;
				}
				case 8: {   // 光标
					if (id == 5) {
						DestroyWindow(hWnd);
						break;
					}
					int sel = (int)SendMessageA(GetDlgItem(hWnd, 10), LB_GETCURSEL, 0, 0);
					if (sel < 0 || sel > 2) sel = 0;
					if (id == 1) {
						char file[MAX_PATH] = "";
						if (g_curFiles[sel][0]) strcpy(file, g_curFiles[sel]);
						OPENFILENAME ofn = {};
						ofn.lStructSize = sizeof(ofn);
						ofn.hwndOwner = hWnd;
						ofn.lpstrFilter = "光标文件\0*.cur;*.ani\0所有文件\0*.*\0";
						ofn.lpstrFile = file;
						ofn.nMaxFile = MAX_PATH;
						ofn.lpstrTitle = "选择光标文件（.cur / .ani）";
						ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
						if (GetOpenFileNameA(&ofn)) {
							strcpy(g_curFiles[sel], file);
							char line[400];
							sprintf(line, "%s = %s", CUR_ROLE_CN[sel], file);
							SendMessageA(GetDlgItem(hWnd, 10), LB_DELETESTRING, sel, 0);
							SendMessageA(GetDlgItem(hWnd, 10), LB_INSERTSTRING, sel, (LPARAM)line);
							SendMessageA(GetDlgItem(hWnd, 10), LB_SETCURSEL, sel, 0);
							SetDlgItemTextA(hWnd, 101, "已选择，点「应用」生效");
						}
					} else if (id == 2) {
						CurApply();
						CurSaveSettings();
						SetDlgItemTextA(hWnd, 101, "已应用到本程序的所有窗口（系统光标没动）");
					} else if (id == 3) {
						for (int i = 0; i < 3; i++) g_curFiles[i][0] = 0;
						SendMessageA(GetDlgItem(hWnd, 10), LB_RESETCONTENT, 0, 0);
						for (int i = 0; i < 3; i++) {
							char line[200];
							sprintf(line, "%s = （Windows 默认）", CUR_ROLE_CN[i]);
							SendMessageA(GetDlgItem(hWnd, 10), LB_ADDSTRING, 0, (LPARAM)line);
						}
						CurApply();
						CurSaveSettings();
						SetDlgItemTextA(hWnd, 101, "已恢复 Windows 默认光标");
					}
					break;
				}
				case 9: {   // 字体安装
					if (id == 1) FontMgrOpen();
					else if (id == 5) DestroyWindow(hWnd);
					break;
				}
				case 10: {   // 日期/时间
					if (id == 4) {
						SYSTEMTIME want, cur;
						if (!CtrlReadDateTime(hWnd, &want)) {
							MessageBoxA(hWnd, "日期或时间超出范围。", "日期/时间", MB_OK | MB_ICONERROR);
							break;
						}
						GetLocalTime(&cur);
						FILETIME fa, fb;
						SystemTimeToFileTime(&want, &fa);
						SystemTimeToFileTime(&cur, &fb);
						ULARGE_INTEGER ua, ub;
						ua.LowPart = fa.dwLowDateTime; ua.HighPart = fa.dwHighDateTime;
						ub.LowPart = fb.dwLowDateTime; ub.HighPart = fb.dwHighDateTime;
						g_timeOffsetSec = (long long)((ua.QuadPart - ub.QuadPart) / 10000000LL);
						char b[32];
						sprintf(b, "%lld", g_timeOffsetSec);
						IniSetStr("datetime", "OffsetSec", b);
						if (g_hDesktop) InvalidateRect(g_hDesktop, NULL, TRUE);
						SetDlgItemTextA(hWnd, 101, "已应用（只影响本程序时钟）");
					} else if (id == 6) {
						g_timeOffsetSec = 0;
						IniSetInt("datetime", "OffsetSec", 0);
						SYSTEMTIME st;
						Win31Now(&st);
						int vals[6] = {st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond};
						for (int i = 0; i < 6; i++) {
							char b[16];
							sprintf(b, "%d", vals[i]);
							SetDlgItemTextA(hWnd, 20 + i, b);
						}
						if (g_hDesktop) InvalidateRect(g_hDesktop, NULL, TRUE);
					} else if (id == 5) {
						DestroyWindow(hWnd);
					}
					break;
				}
				case 11: {   // 国际
					if (id == 10 && HIWORD(wParam) == CBN_SELCHANGE) {
						int sel = (int)SendMessageA(GetDlgItem(hWnd, 10), CB_GETCURSEL, 0, 0);
						if (sel >= 0 && sel < 6) SetDlgItemTextA(hWnd, 120, g_intlSample[sel]);
					} else if (id == 4) {
						int sel = (int)SendMessageA(GetDlgItem(hWnd, 10), CB_GETCURSEL, 0, 0);
						if (sel < 0 || sel > 5) sel = 0;
						IniSetInt("intl", "Country", sel);
						SetDlgItemTextA(hWnd, 120, g_intlSample[sel]);
						SYSTEMTIME st;
						Win31Now(&st);
						char d[64];
						CtrlFormatDate(sel, st, d, sizeof(d));
						SetDlgItemTextA(hWnd, 101, d);
					} else if (id == 5) {
						DestroyWindow(hWnd);
					}
					break;
				}
				case 12: {   // 386 增强
					if (id == 6) {
						int vm = 0;
						for (int i = 0; i < 3; i++)
							if (SendMessageA(GetDlgItem(hWnd, 20 + i), BM_GETCHECK, 0, 0) == BST_CHECKED) vm = i;
						IniSetInt("386enh", "VirtualMemory", vm);
						IniSetInt("386enh", "FastDisk",
								  SendMessageA(GetDlgItem(hWnd, 3), BM_GETCHECK, 0, 0) == BST_CHECKED ? 1 : 0);
						IniSetInt("386enh", "FastROM",
								  SendMessageA(GetDlgItem(hWnd, 4), BM_GETCHECK, 0, 0) == BST_CHECKED ? 1 : 0);
						SetDlgItemTextA(hWnd, 102, "已写入 WIN.INI [386enh] 段");
					} else if (id == 5) {
						DestroyWindow(hWnd);
					}
					break;
				}
				case 13: {   // 驱动程序
					if (id == 5) { DestroyWindow(hWnd); break; }
					std::vector<std::string> drv;
					CtrlListLoad("drivers", "Installed", "SYSTEM.DRV|MOUSE.DRV|KEYBOARD.DRV|VGA.DRV|MMSOUND.DRV", drv);
					int sel = (int)SendMessageA(GetDlgItem(hWnd, 10), LB_GETCURSEL, 0, 0);
					if (id == 1) {
						if (!InputDlgAsk(hWnd, "安装驱动程序", "驱动文件名（如 MYDRV.DRV）")) break;
						if (!g_inputResult[0]) break;
						drv.push_back(g_inputResult);
						CtrlListSave("drivers", "Installed", drv);
						SendMessageA(GetDlgItem(hWnd, 10), LB_ADDSTRING, 0, (LPARAM)g_inputResult);
						SendMessageA(GetDlgItem(hWnd, 10), LB_SETCURSEL, (WPARAM)(drv.size() - 1), 0);
					} else if (id == 2) {
						if (sel < 0 || sel >= (int)drv.size()) break;
						if (MessageBoxA(hWnd, "确定删除这个驱动吗？", "驱动程序", MB_YESNO | MB_ICONWARNING) != IDYES) break;
						drv.erase(drv.begin() + sel);
						CtrlListSave("drivers", "Installed", drv);
						SendMessageA(GetDlgItem(hWnd, 10), LB_DELETESTRING, sel, 0);
					} else if (id == 3) {
						if (sel < 0 || sel >= (int)drv.size()) break;
						char msg[300];
						sprintf(msg, "%s\n\n类型：模拟驱动\n状态：已加载\n位置：SYSTEM.INI [drivers]", drv[sel].c_str());
						MessageBoxA(hWnd, msg, "驱动程序设置", MB_OK | MB_ICONINFORMATION);
					} else if (id == 10 && HIWORD(wParam) == LBN_DBLCLK) {
						PostMessageA(hWnd, WM_COMMAND, 3, 0);
					}
					break;
				}
				case 14: {   // 打印机
					if (id == 5) { DestroyWindow(hWnd); break; }
					std::vector<std::string> prn;
					CtrlListLoad("printers", "Installed", "HP LaserJet II 在 LPT1|Epson LQ-1600K 在 LPT1", prn);
					int sel = (int)SendMessageA(GetDlgItem(hWnd, 10), LB_GETCURSEL, 0, 0);
					if (id == 1) {
						const char* models[] = {"HP LaserJet II", "HP LaserJet III", "Epson LQ-1600K", "PostScript 打印机"};
						const char* ports[] = {"LPT1", "LPT2", "COM1", "FILE"};
						int m = 0, p = 0;
						{
							// 两步向导：先端口，再型号（用输入对话框承载，保持 Win3.1 的对话框风格）
							char prompt[200];
							sprintf(prompt, "端口（1=LPT1 2=LPT2 3=COM1 4=FILE，输入编号）");
							if (!InputDlgAsk(hWnd, "添加打印机：端口", prompt)) break;
							p = atoi(g_inputResult);
							if (p < 1 || p > 4) p = 1;
							p--;
							sprintf(prompt, "厂商型号编号：1=%s 2=%s 3=%s 4=%s",
									models[0], models[1], models[2], models[3]);
							if (!InputDlgAsk(hWnd, "添加打印机：型号", prompt)) break;
							m = atoi(g_inputResult);
							if (m < 1 || m > 4) m = 1;
							m--;
							char line[200];
							sprintf(line, "%s 在 %s", models[m], ports[p]);
							prn.push_back(line);
							CtrlListSave("printers", "Installed", prn);
							SendMessageA(GetDlgItem(hWnd, 10), LB_ADDSTRING, 0, (LPARAM)line);
							SendMessageA(GetDlgItem(hWnd, 10), LB_SETCURSEL, (WPARAM)(prn.size() - 1), 0);
						}
					} else if (id == 2) {
						if (sel < 0 || sel >= (int)prn.size()) break;
						prn.erase(prn.begin() + sel);
						CtrlListSave("printers", "Installed", prn);
						int d = IniGetInt("printers", "Default", 0);
						if (d >= (int)prn.size()) { d = 0; IniSetInt("printers", "Default", 0); }
						SendMessageA(GetDlgItem(hWnd, 10), LB_DELETESTRING, sel, 0);
					} else if (id == 3) {
						if (sel < 0 || sel >= (int)prn.size()) break;
						IniSetInt("printers", "Default", sel);
						SetDlgItemTextA(hWnd, 101, "已设为默认打印机");
					}
					break;
				}
			}
			break;
		}
		case WM_HSCROLL: {
			if (page == 3) {
				int pos = (int)SendMessageA(GetDlgItem(hWnd, 10), TBM_GETPOS, 0, 0);
				char b[64];
				sprintf(b, "双击速度：%d（对应 %d ms）", pos, pos * 50);
				SetDlgItemTextA(hWnd, 100, b);
			}
			break;
		}
		default:
			return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// ============================================================================
// part05.inc
// ============================================================================
// ======================== 屏幕保护 ========================
struct SvState {
	int type;
	int PX[4][4], PY[4][4], VX[4][4], VY[4][4];
	COLORREF col[4];
	float starX[220], starY[220], starZ[220];
	int starN, marq, W, H, mouseX, mouseY;
	HBITMAP mem;
	HDC memDC;
	SvState() {
		type = 0; memset(PX, 0, sizeof(PX)); memset(PY, 0, sizeof(PY));
		memset(VX, 0, sizeof(VX)); memset(VY, 0, sizeof(VY));
		memset(col, 0, sizeof(col));
		memset(starX, 0, sizeof(starX)); memset(starY, 0, sizeof(starY)); memset(starZ, 0, sizeof(starZ));
		starN = 200; marq = 0; W = 0; H = 0; mouseX = 0; mouseY = 0;
		mem = NULL; memDC = NULL;
	}
};
static SvState g_svFallback;
static SvState* g_svCur = &g_svFallback;
static SvState* SvStateOf(HWND h, bool create) {
	SvState* S = (SvState*)GetWindowLongPtr(h, GWLP_USERDATA);
	if (!S && create) { S = new SvState(); StateReg(h, "屏幕保护"); SetWindowLongPtr(h, GWLP_USERDATA, (LONG_PTR)S); }
	return S;
}
#define g_svType   (g_svCur->type)
#define g_svPX     (g_svCur->PX)
#define g_svPY     (g_svCur->PY)
#define g_svVX     (g_svCur->VX)
#define g_svVY     (g_svCur->VY)
#define g_svCol    (g_svCur->col)
#define g_svStarX  (g_svCur->starX)
#define g_svStarY  (g_svCur->starY)
#define g_svStarZ  (g_svCur->starZ)
#define g_svStarN  (g_svCur->starN)
#define g_svMarq   (g_svCur->marq)
#define g_svW      (g_svCur->W)
#define g_svH      (g_svCur->H)
#define g_svMem    (g_svCur->mem)
#define g_svMemDC  (g_svCur->memDC)
#define g_svMouseX (g_svCur->mouseX)
#define g_svMouseY (g_svCur->mouseY)

void StartScreenSaver() {
	if (g_hSaverWnd && IsWindow(g_hSaverWnd)) return;
	int type = g_saverType;
	if (type <= 0) type = 1;
	g_svType = type;
	g_svW = GetSystemMetrics(SM_CXSCREEN);
	g_svH = GetSystemMetrics(SM_CYSCREEN);
	
	for (int i = 0; i < 4; i++) {
		for (int k = 0; k < 4; k++) {
			g_svPX[i][k] = rand() % g_svW;
			g_svPY[i][k] = rand() % g_svH;
			g_svVX[i][k] = (rand() % 7) - 3;
			g_svVY[i][k] = (rand() % 7) - 3;
			if (!g_svVX[i][k]) g_svVX[i][k] = 2;
			if (!g_svVY[i][k]) g_svVY[i][k] = 2;
		}
	}
	g_svCol[0] = RGB(0, 255, 255);
	g_svCol[1] = RGB(255, 0, 255);
	g_svCol[2] = RGB(255, 255, 0);
	g_svCol[3] = RGB(0, 255, 0);
	
	for (int i = 0; i < g_svStarN; i++) {
		g_svStarX[i] = (float)((rand() % 2000) - 1000);
		g_svStarY[i] = (float)((rand() % 2000) - 1000);
		g_svStarZ[i] = (float)(rand() % 600 + 10);
	}
	
	POINT pt;
	GetCursorPos(&pt);
	g_svMouseX = pt.x;
	g_svMouseY = pt.y;
	
	g_hSaverWnd = CreateWindowExA(WS_EX_TOPMOST, "Win31Saver", "屏幕保护",
								  WS_POPUP | WS_VISIBLE, 0, 0, g_svW, g_svH,
								  NULL, NULL, g_hInst, NULL);
	{
		FILE* sf = fopen("D:\\win3.1\\BOOT.LOG", "ab");
		if (sf) {
			fprintf(sf, "saver: 窗口已创建 hwnd=0x%p type=%d\r\n", (void*)g_hSaverWnd, g_svType);
			fclose(sf);
		}
	}
	if (g_hSaverWnd) {
		ShowWindow(g_hSaverWnd, SW_SHOW);
		SetForegroundWindow(g_hSaverWnd);
	}
}

LRESULT CALLBACK SaverWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	SvState* S = SvStateOf(hWnd, msg == WM_CREATE);
	g_svCur = S ? S : &g_svFallback;
	if (msg == WM_NCDESTROY) {
		if (S) { SetWindowLongPtr(hWnd, GWLP_USERDATA, 0); StateUnreg(hWnd); delete S; }
		g_svCur = &g_svFallback;
	}
	switch (msg) {
		case WM_CREATE: {
			// StartScreenSaver 先把 type/坐标/颜色/尺寸算进 fallback 状态（那时窗口还没有
			// USERDATA），这里必须继承过来，否则新建的状态是 0×0、type=0，只会画一块黑。
			if (S) *S = g_svFallback;
			HDC hdc = GetDC(hWnd);
			g_svMemDC = CreateCompatibleDC(hdc);
			g_svMem = CreateCompatibleBitmap(hdc, g_svW, g_svH);
			SelectObject(g_svMemDC, g_svMem);
			ReleaseDC(hWnd, hdc);
			SetTimer(hWnd, 1, 33, NULL);
			break;
		}
		case WM_TIMER: {
			if (!g_svMemDC) break;
			HBRUSH hb = CreateSolidBrush(RGB(0, 0, 0));
			RECT rc = {0, 0, g_svW, g_svH};
			FillRect(g_svMemDC, &rc, hb);
			DeleteObject(hb);
			
			if (g_svType == 1) {          // 飘带
				for (int i = 0; i < 4; i++) {
					for (int k = 0; k < 4; k++) {
						g_svPX[i][k] += g_svVX[i][k];
						g_svPY[i][k] += g_svVY[i][k];
						if (g_svPX[i][k] < 0 || g_svPX[i][k] >= g_svW) g_svVX[i][k] = -g_svVX[i][k];
						if (g_svPY[i][k] < 0 || g_svPY[i][k] >= g_svH) g_svVY[i][k] = -g_svVY[i][k];
						if (g_svPX[i][k] < 0) g_svPX[i][k] = 0;
						if (g_svPX[i][k] >= g_svW) g_svPX[i][k] = g_svW - 1;
						if (g_svPY[i][k] < 0) g_svPY[i][k] = 0;
						if (g_svPY[i][k] >= g_svH) g_svPY[i][k] = g_svH - 1;
					}
					HPEN hp = CreatePen(PS_SOLID, 3, g_svCol[i]);
					HPEN ho = (HPEN)SelectObject(g_svMemDC, hp);
					MoveToEx(g_svMemDC, g_svPX[i][0], g_svPY[i][0], NULL);
					LineTo(g_svMemDC, g_svPX[i][1], g_svPY[i][1]);
					LineTo(g_svMemDC, g_svPX[i][2], g_svPY[i][2]);
					LineTo(g_svMemDC, g_svPX[i][3], g_svPY[i][3]);
					LineTo(g_svMemDC, g_svPX[i][0], g_svPY[i][0]);
					SelectObject(g_svMemDC, ho);
					DeleteObject(hp);
				}
			} else if (g_svType == 2) {   // 星空
				int cx = g_svW / 2, cy = g_svH / 2;
				for (int i = 0; i < g_svStarN; i++) {
					g_svStarZ[i] -= 6.0f;
					if (g_svStarZ[i] < 8.0f) {
						g_svStarX[i] = (float)((rand() % 2000) - 1000);
						g_svStarY[i] = (float)((rand() % 2000) - 1000);
						g_svStarZ[i] = 600.0f;
					}
					int px = cx + (int)(g_svStarX[i] / g_svStarZ[i] * 500.0f);
					int py = cy + (int)(g_svStarY[i] / g_svStarZ[i] * 500.0f);
					if (px < 0 || px >= g_svW || py < 0 || py >= g_svH) continue;
					int bright = (int)(255 - g_svStarZ[i] / 3);
					if (bright < 60) bright = 60;
					if (bright > 255) bright = 255;
					SetPixel(g_svMemDC, px, py, RGB(bright, bright, bright));
					if (g_svStarZ[i] < 120.0f) {
						SetPixel(g_svMemDC, px + 1, py, RGB(bright / 2, bright / 2, bright / 2));
						SetPixel(g_svMemDC, px, py + 1, RGB(bright / 2, bright / 2, bright / 2));
					}
				}
			} else if (g_svType == 4) {   // 3D 管道
				static bool pipeInit = false;
				static float pp[6][8][3], pv[6][8][3];
				static int pcol[6] = { 0x00C0C0, 0xC0C000, 0x00C000, 0xC00000, 0x0000C0, 0xC000C0 };
				if (!pipeInit) {
					for (int p = 0; p < 6; p++)
						for (int i = 0; i < 8; i++) {
							pp[p][i][0] = (float)(rand() % g_svW);
							pp[p][i][1] = (float)(rand() % g_svH);
							pp[p][i][2] = (float)((rand() % 400) + 100);
							pv[p][i][0] = (float)((rand() % 7) - 3);
							pv[p][i][1] = (float)((rand() % 7) - 3);
							pv[p][i][2] = (float)((rand() % 5) - 2);
						}
					pipeInit = true;
				}
				for (int p = 0; p < 6; p++) {
					for (int i = 0; i < 8; i++) {
						pp[p][i][0] += pv[p][i][0];
						pp[p][i][1] += pv[p][i][1];
						pp[p][i][2] += pv[p][i][2];
						if (pp[p][i][0] < 0 || pp[p][i][0] > g_svW) pv[p][i][0] = -pv[p][i][0];
						if (pp[p][i][1] < 0 || pp[p][i][1] > g_svH) pv[p][i][1] = -pv[p][i][1];
						if (pp[p][i][2] < 80 || pp[p][i][2] > 600) pv[p][i][2] = -pv[p][i][2];
						if (pp[p][i][0] < 0) pp[p][i][0] = 0;
						if (pp[p][i][0] > g_svW) pp[p][i][0] = (float)g_svW;
						if (pp[p][i][1] < 0) pp[p][i][1] = 0;
						if (pp[p][i][1] > g_svH) pp[p][i][1] = (float)g_svH;
						if (pp[p][i][2] < 80) pp[p][i][2] = 80;
						if (pp[p][i][2] > 600) pp[p][i][2] = 600;
					}
					POINT pts[8];
					for (int i = 0; i < 8; i++) {
						float z = pp[p][i][2];
						float k = 400.0f / z;
						pts[i].x = (LONG)(g_svW / 2 + (pp[p][i][0] - g_svW / 2) * k);
						pts[i].y = (LONG)(g_svH / 2 + (pp[p][i][1] - g_svH / 2) * k);
					}
					COLORREF c = pcol[p];
					HPEN hp = CreatePen(PS_SOLID, 4, c);
					HPEN ho = (HPEN)SelectObject(g_svMemDC, hp);
					Polyline(g_svMemDC, pts, 8);
					SelectObject(g_svMemDC, ho);
					DeleteObject(hp);
				}
			} else if (g_svType == 3) {   // 跑马灯
				const char* text = "Windows 3.1 屏幕保护    --    按任意键或移动鼠标返回    --    ";
				HFONT f = CreateFontA(64, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
									  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
									  ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "SimSun");
				HGDIOBJ old = SelectObject(g_svMemDC, f);
				SetBkMode(g_svMemDC, TRANSPARENT);
				SetTextColor(g_svMemDC, RGB(0, 255, 255));
				g_svMarq -= 5;
				if (g_svMarq < -1500) g_svMarq = g_svW;
				RECT tr = {g_svMarq, g_svH / 2 - 40, g_svMarq + 1500, g_svH / 2 + 40};
				DrawTextA(g_svMemDC, text, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
				SelectObject(g_svMemDC, old);
				DeleteObject(f);
			}
			
			HDC hdc = GetDC(hWnd);
			BitBlt(hdc, 0, 0, g_svW, g_svH, g_svMemDC, 0, 0, SRCCOPY);
			ReleaseDC(hWnd, hdc);
			break;
		}
		case WM_PRINTCLIENT: {                // PrintWindow / 抓图时按内存帧输出
			HDC hdc = (HDC)wParam;
			if (g_svMemDC && g_svMem) {
				BitBlt(hdc, 0, 0, g_svW, g_svH, g_svMemDC, 0, 0, SRCCOPY);
			}
			break;
		}
		case WM_PAINT: {                      // 首帧/被遮挡后重画：把内存帧贴上来
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hWnd, &ps);
			if (g_svMemDC && g_svMem) {
				BitBlt(hdc, 0, 0, g_svW, g_svH, g_svMemDC, 0, 0, SRCCOPY);
			} else {
				RECT rc;
				GetClientRect(hWnd, &rc);
				FillRect(hdc, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));
			}
			EndPaint(hWnd, &ps);
			break;
		}
		case WM_MOUSEMOVE: {
			int x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam);
			if ((abs(x - g_svMouseX) > 12 || abs(y - g_svMouseY) > 12) && SaverPasswordGate(hWnd))
				DestroyWindow(hWnd);
			break;
		}
		case WM_KEYDOWN:
		case WM_SYSKEYDOWN:
		case WM_LBUTTONDOWN:
		case WM_RBUTTONDOWN:
		case WM_MBUTTONDOWN:
		case WM_MOUSEWHEEL:
			if (SaverPasswordGate(hWnd)) DestroyWindow(hWnd);
			break;
		case WM_DESTROY: {
			KillTimer(hWnd, 1);
			if (g_svMemDC) { DeleteDC(g_svMemDC); g_svMemDC = NULL; }
			if (g_svMem) { DeleteObject(g_svMem); g_svMem = NULL; }
			g_hSaverWnd = NULL;
			break;
		}
		default:
			return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// ======================== 黑白棋（Reversi） ========================
struct RVState {
	int b[8][8]; int turn; bool over;
	RVState() { memset(b, 0, sizeof(b)); turn = 1; over = false; }
};
static RVState g_rvFallback;
static RVState* g_rvCur = &g_rvFallback;
static RVState* RvStateOf(HWND h, bool create) {
	RVState* S = (RVState*)GetWindowLongPtr(h, GWLP_USERDATA);
	if (!S && create) { S = new RVState(); StateReg(h, "黑白棋"); SetWindowLongPtr(h, GWLP_USERDATA, (LONG_PTR)S); }
	return S;
}
#define g_rvB    (g_rvCur->b)
#define g_rvTurn (g_rvCur->turn)
#define g_rvOver (g_rvCur->over)
static const int g_rvDir[8][2] = {{-1,-1},{-1,0},{-1,1},{0,-1},{0,1},{1,-1},{1,0},{1,1}};

static void RvReset() {
	for (int y = 0; y < 8; y++)
		for (int x = 0; x < 8; x++) g_rvB[y][x] = 0;
	g_rvB[3][3] = 2; g_rvB[4][4] = 2;
	g_rvB[3][4] = 1; g_rvB[4][3] = 1;
	g_rvTurn = 1;
	g_rvOver = false;
}

static int RvFlips(int b[8][8], int x, int y, int player, int flip) {
	if (x < 0 || x > 7 || y < 0 || y > 7 || b[y][x] != 0) return 0;
	int total = 0;
	for (int d = 0; d < 8; d++) {
		int dx = g_rvDir[d][0], dy = g_rvDir[d][1];
		int nx = x + dx, ny = y + dy, cnt = 0;
		while (nx >= 0 && nx < 8 && ny >= 0 && ny < 8 && b[ny][nx] == 3 - player) {
			nx += dx; ny += dy; cnt++;
		}
		if (cnt > 0 && nx >= 0 && nx < 8 && ny >= 0 && ny < 8 && b[ny][nx] == player) {
			total += cnt;
			if (flip) {
				int fx = x + dx, fy = y + dy;
				for (int k = 0; k < cnt; k++) { b[fy][fx] = player; fx += dx; fy += dy; }
			}
		}
	}
	if (total > 0 && flip) b[y][x] = player;
	return total;
}

static bool RvHasMove(int player) {
	int tmp[8][8];
	for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) tmp[y][x] = g_rvB[y][x];
	for (int y = 0; y < 8; y++)
		for (int x = 0; x < 8; x++)
			if (RvFlips(tmp, x, y, player, 0) > 0) return true;
	return false;
}

static int RvWeight(int x, int y) {
	if ((x == 0 || x == 7) && (y == 0 || y == 7)) return 60;
	if (x == 0 || x == 7 || y == 0 || y == 7) return 8;
	if ((x == 1 || x == 6) && (y == 1 || y == 6)) return -30;
	if ((x == 0 || x == 7) && (y == 1 || y == 6)) return -18;
	if ((y == 0 || y == 7) && (x == 1 || x == 6)) return -18;
	return 0;
}

static void RvAIMove() {
	int bx = -1, by = -1, best = -9999;
	int tmp[8][8];
	for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) tmp[y][x] = g_rvB[y][x];
	for (int y = 0; y < 8; y++) {
		for (int x = 0; x < 8; x++) {
			int f = RvFlips(tmp, x, y, 2, 0);
			if (f <= 0) continue;
			int s = RvWeight(x, y) + f;
			if (s > best) { best = s; bx = x; by = y; }
		}
	}
	if (bx >= 0) RvFlips(g_rvB, bx, by, 2, 1);
}

static void RvCount(int* black, int* white) {
	*black = 0; *white = 0;
	for (int y = 0; y < 8; y++)
		for (int x = 0; x < 8; x++) {
			if (g_rvB[y][x] == 1) (*black)++;
			else if (g_rvB[y][x] == 2) (*white)++;
		}
}

static void RvBoardRect(HWND hWnd, RECT* out) {
	RECT cr;
	GetClientRect(hWnd, &cr);
	int avail = cr.bottom - 46;
	int side = (cr.right < avail ? cr.right : avail) - 24;
	if (side < 200) side = 200;
	out->left = (cr.right - side) / 2;
	out->top = 12;
	out->right = out->left + side;
	out->bottom = out->top + side;
}

static void RvDraw(HWND hWnd, HDC hdc) {
	RECT cr;
	GetClientRect(hWnd, &cr);
	HBRUSH bg = CreateSolidBrush(COLOR_BUTTON_FACE);
	FillRect(hdc, &cr, bg);
	DeleteObject(bg);
	
	RECT bd;
	RvBoardRect(hWnd, &bd);
	int cell = (bd.right - bd.left) / 8;
	
	HBRUSH green = CreateSolidBrush(RGB(0, 128, 0));
	FillRect(hdc, &bd, green);
	DeleteObject(green);
	
	HPEN line = CreatePen(PS_SOLID, 1, RGB(0, 64, 0));
	HPEN oldPen = (HPEN)SelectObject(hdc, line);
	for (int i = 0; i <= 8; i++) {
		MoveToEx(hdc, bd.left + i * cell, bd.top, NULL);
		LineTo(hdc, bd.left + i * cell, bd.bottom);
		MoveToEx(hdc, bd.left, bd.top + i * cell, NULL);
		LineTo(hdc, bd.right, bd.top + i * cell);
	}
	SelectObject(hdc, oldPen);
	DeleteObject(line);
	FrameRect(hdc, &bd, (HBRUSH)GetStockObject(BLACK_BRUSH));
	
	int tmp[8][8];
	for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) tmp[y][x] = g_rvB[y][x];
	
	for (int y = 0; y < 8; y++) {
		for (int x = 0; x < 8; x++) {
			int cxp = bd.left + x * cell + cell / 2;
			int cyp = bd.top + y * cell + cell / 2;
			if (g_rvB[y][x] != 0) {
				int r = cell / 2 - 3;
				COLORREF cFill = (g_rvB[y][x] == 1) ? RGB(24, 24, 24) : RGB(250, 250, 250);
				HBRUSH fill = CreateSolidBrush(cFill);
				HGDIOBJ oldB = SelectObject(hdc, fill);
				HPEN pen = CreatePen(PS_SOLID, 1, (g_rvB[y][x] == 1) ? RGB(90, 90, 90) : RGB(140, 140, 140));
				HGDIOBJ oldP = SelectObject(hdc, pen);
				Ellipse(hdc, cxp - r, cyp - r, cxp + r, cyp + r);
				SelectObject(hdc, oldB);
				SelectObject(hdc, oldP);
				DeleteObject(fill);
				DeleteObject(pen);
				// 高光
				HBRUSH hl = CreateSolidBrush((g_rvB[y][x] == 1) ? RGB(90, 90, 90) : RGB(255, 255, 255));
				HGDIOBJ oldH = SelectObject(hdc, hl);
				int rr = r / 3;
				Ellipse(hdc, cxp - r / 2 - rr / 2, cyp - r / 2 - rr / 2,
						cxp - r / 2 + rr / 2, cyp - r / 2 + rr / 2);
				SelectObject(hdc, oldH);
				DeleteObject(hl);
			} else if (g_rvTurn == 1 && !g_rvOver && RvFlips(tmp, x, y, 1, 0) > 0) {
				HBRUSH hint = CreateSolidBrush(RGB(0, 200, 0));
				int r = 3;
				Ellipse(hdc, cxp - r, cyp - r, cxp + r, cyp + r);
				DeleteObject(hint);
			}
		}
	}
	
	int black, white;
	RvCount(&black, &white);
	RECT bar = {0, cr.bottom - 40, cr.right, cr.bottom};
	HBRUSH bb = CreateSolidBrush(RGB(0xC0, 0xC0, 0xC0));
	FillRect(hdc, &bar, bb);
	DeleteObject(bb);
	
	HFONT f = CreateFontA(16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
						  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
						  DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "SimSun");
	HGDIOBJ old = SelectObject(hdc, f);
	SetBkMode(hdc, TRANSPARENT);
	SetTextColor(hdc, RGB(0, 0, 0));
	char st[160];
	if (g_rvOver) {
		if (black > white) sprintf(st, "黑棋 %d : 白棋 %d  ——  你赢了！", black, white);
		else if (black < white) sprintf(st, "黑棋 %d : 白棋 %d  ——  电脑赢了", black, white);
		else sprintf(st, "黑棋 %d : 白棋 %d  ——  平局", black, white);
	} else {
		sprintf(st, "黑棋 %d : 白棋 %d      %s", black, white, g_rvTurn == 1 ? "轮到你了（黑）" : "电脑思考中（白）...");
	}
	DrawTextA(hdc, st, -1, &bar, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
	SelectObject(hdc, old);
	DeleteObject(f);
}

static void RvRecordResult(void) {
	int black = 0, white = 0;
	RvCount(&black, &white);
	GameStatAdd("reversi", "Games", 1);
	if (black > white) GameStatAdd("reversi", "Wins", 1);
	else if (black < white) GameStatAdd("reversi", "Losses", 1);
	else GameStatAdd("reversi", "Draws", 1);
}

static void RvNextTurn(HWND hWnd) {
	if (g_rvOver) return;
	int black, white;
	RvCount(&black, &white);
	if (black + white >= 64) { g_rvOver = true; RvRecordResult(); InvalidateRect(hWnd, NULL, TRUE); return; }
	if (!RvHasMove(g_rvTurn)) {
		if (!RvHasMove(3 - g_rvTurn)) {
			g_rvOver = true;
			RvRecordResult();
		} else {
			g_rvTurn = 3 - g_rvTurn;
			AppBeep(MB_OK);
		}
	}
	if (!g_rvOver && g_rvTurn == 2) SetTimer(hWnd, 1, 350, NULL);
	InvalidateRect(hWnd, NULL, TRUE);
}

LRESULT CALLBACK ReversiWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	RVState* S = RvStateOf(hWnd, msg == WM_CREATE);
	g_rvCur = S ? S : &g_rvFallback;
	if (msg == WM_NCDESTROY) {
		if (S) { SetWindowLongPtr(hWnd, GWLP_USERDATA, 0); StateUnreg(hWnd); delete S; }
		g_rvCur = &g_rvFallback;
	}
	switch (msg) {
		case WM_CREATE: {
			HMENU m = CreateMenu();
			HMENU g = CreatePopupMenu();
			AppendMenuA(g, MF_STRING, 1, "新游戏(&N)");
			AppendMenuA(g, MF_SEPARATOR, 0, NULL);
			AppendMenuA(g, MF_STRING, 2, "退出(&X)");
			AppendMenu(m, MF_POPUP, (UINT_PTR)g, "游戏(&G)");
			SetMenu(hWnd, m);
			RvReset();
			break;
		}
		case WM_PAINT: {
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hWnd, &ps);
			RvDraw(hWnd, hdc);
			EndPaint(hWnd, &ps);
			return 0;
		}
		case WM_COMMAND: {
			int id = LOWORD(wParam);
			if (id == 1) {
				RvReset();
				InvalidateRect(hWnd, NULL, TRUE);
			} else if (id == 2) {
				DestroyWindow(hWnd);
			}
			break;
		}
		case WM_LBUTTONDOWN: {
			if (g_rvOver || g_rvTurn != 1) break;
			RECT bd;
			RvBoardRect(hWnd, &bd);
			int cell = (bd.right - bd.left) / 8;
			if (cell <= 0) break;
			int x = (GET_X_LPARAM(lParam) - bd.left) / cell;
			int y = (GET_Y_LPARAM(lParam) - bd.top) / cell;
			if (x < 0 || x > 7 || y < 0 || y > 7) break;
			if (RvFlips(g_rvB, x, y, 1, 1) <= 0) {
				AppBeep(MB_ICONHAND);
				break;
			}
			g_rvTurn = 2;
			RvNextTurn(hWnd);
			break;
		}
		case WM_TIMER: {
			KillTimer(hWnd, 1);
			if (g_rvTurn == 2 && !g_rvOver) {
				RvAIMove();
				g_rvTurn = 1;
				RvNextTurn(hWnd);
			}
			break;
		}
		case WM_DESTROY: {
			KillTimer(hWnd, 1);
			DeskIconRemove(hWnd);
			break;
		}
		default:
			return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// ======================== GDI 对象缓存（字体池/画笔池/画刷池） ========================
struct FontItem { char key[96]; HFONT h; };
struct PenItem { COLORREF c; int w; HPEN h; };
struct BrushItem { COLORREF c; HBRUSH h; };
static std::vector<FontItem> g_fontCache;
static std::vector<PenItem> g_penCache;
static std::vector<BrushItem> g_brushCache;

HFONT GetCachedFont(int size, int weight, bool italic, const char* face) {
	char key[96];
	sprintf(key, "%s/%d/%d/%d", face ? face : "SimSun", size, weight, italic ? 1 : 0);
	for (size_t i = 0; i < g_fontCache.size(); i++)
		if (strcmp(g_fontCache[i].key, key) == 0) return g_fontCache[i].h;
	HFONT f = CreateFontA(size, 0, 0, 0, weight, italic ? TRUE : FALSE, FALSE, FALSE,
						  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
						  DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE,
						  face ? face : "SimSun");
	FontItem it;
	strncpy(it.key, key, sizeof(it.key) - 1);
	it.key[sizeof(it.key) - 1] = 0;
	it.h = f;
	g_fontCache.push_back(it);
	return f;
}

HPEN GetCachedPen(COLORREF c, int w) {
	for (size_t i = 0; i < g_penCache.size(); i++)
		if (g_penCache[i].c == c && g_penCache[i].w == w) return g_penCache[i].h;
	PenItem it;
	it.c = c; it.w = w; it.h = CreatePen(PS_SOLID, w, c);
	g_penCache.push_back(it);
	return it.h;
}

HBRUSH GetCachedBrush(COLORREF c) {
	for (size_t i = 0; i < g_brushCache.size(); i++)
		if (g_brushCache[i].c == c) return g_brushCache[i].h;
	BrushItem it;
	it.c = c; it.h = CreateSolidBrush(c);
	g_brushCache.push_back(it);
	return it.h;
}

void ClearGDICache() {
	for (size_t i = 0; i < g_fontCache.size(); i++) DeleteObject(g_fontCache[i].h);
	for (size_t i = 0; i < g_penCache.size(); i++) DeleteObject(g_penCache[i].h);
	for (size_t i = 0; i < g_brushCache.size(); i++) DeleteObject(g_brushCache[i].h);
	g_fontCache.clear(); g_penCache.clear(); g_brushCache.clear();
}

// ======================== 字符映射表 ========================
struct CMState {
	std::wstring text;     // 用宽字符保存，避免 GBK 未定义区转码后变空
	int page;
	CMState() { page = 0; }
};
static CMState g_cmFallback;
static CMState* g_cmCur = &g_cmFallback;
static CMState* CMStateOf(HWND h, bool create) {
	CMState* S = (CMState*)GetWindowLongPtr(h, GWLP_USERDATA);
	if (!S && create) { S = new CMState(); StateReg(h, "聊天"); SetWindowLongPtr(h, GWLP_USERDATA, (LONG_PTR)S); }
	return S;
}
#define g_cmText (g_cmCur->text)
#define g_cmPage (g_cmCur->page)
static const int CM_COLS = 16, CM_ROWS = 16, CM_CELL = 28;
static const int CM_PAGE_CHARS = CM_COLS * CM_ROWS;
static const int CM_BASE = 0x20;          // Unicode 起始码点（空格）
static const int CM_TOTAL = 0xA000 - CM_BASE;   // 0x20 - 0x9FFF 全段，按 256 一页

static void CMCodeOf(int idx, char* out) {
	int lead = 0xA1 + idx / 94;
	int trail = 0xA1 + idx % 94;
	out[0] = (char)lead;
	out[1] = (char)trail;
	out[2] = 0;
}

// GB2312 区位码 -> Unicode 宽字符，失败返回 0
static WCHAR CMWideOf(int idx) {
	// 直接按 Unicode 码点取字符；代理区与非字符码点返回 0（画成空白格）
	int cp = CM_BASE + idx;
	if (cp >= 0xD800 && cp <= 0xDFFF) return 0;
	if (cp >= 0xFDD0 && cp <= 0xFDEF) return 0;
	if (cp >= 0xFFF0) return 0;
	return (WCHAR)cp;
}

LRESULT CALLBACK CharMapWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	CMState* S = CMStateOf(hWnd, msg == WM_CREATE);
	g_cmCur = S ? S : &g_cmFallback;
	if (msg == WM_NCDESTROY) {
		if (S) { SetWindowLongPtr(hWnd, GWLP_USERDATA, 0); StateUnreg(hWnd); delete S; }
		g_cmCur = &g_cmFallback;
	}
	static HWND hFontCombo = NULL, hText = NULL, hPageLabel = NULL;
	auto SyncPage = [&]() {
		char b[64];
		sprintf(b, "第 %d 页 / 共 %d 页（Unicode 0x20-0x9FFF）", g_cmPage + 1, (CM_TOTAL + CM_PAGE_CHARS - 1) / CM_PAGE_CHARS);
		SetWindowTextA(hPageLabel, b);
		InvalidateRect(hWnd, NULL, TRUE);
	};
	switch (msg) {
		case WM_CREATE: {
			CtrlStatic(hWnd, "字体:", 12, 12, 40, 20, 100);
			hFontCombo = CreateWindowA("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
									   54, 10, 200, 200, hWnd, (HMENU)1, g_hInst, NULL);
			SendMessageA(hFontCombo, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			LOGFONTA lf = {};
			lf.lfCharSet = DEFAULT_CHARSET;
			HDC hdc = GetDC(hWnd);
			EnumFontFamiliesExA(hdc, &lf, CtrlEnumFontProc, (LPARAM)hFontCombo, 0);
			ReleaseDC(hWnd, hdc);
			int fi = (int)SendMessageA(hFontCombo, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)"SimSun");
			SendMessageA(hFontCombo, CB_SETCURSEL, fi < 0 ? 0 : fi, 0);
			
			hPageLabel = CtrlStatic(hWnd, "第 1 页 / 共 32 页", 270, 12, 90, 20, 101);
			CtrlButton(hWnd, "< 上一页", 356, 8, 80, 26, 2);
			CtrlButton(hWnd, "下一页 >", 442, 8, 80, 26, 3);
			
			hText = CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
								  12, 508, 380, 26, hWnd, (HMENU)10, g_hInst, NULL);
			// DEFAULT_GUI_FONT 只有 GBK 常用字，西里尔/假名/希腊等码点会被显示成问号；
			// 换成 Microsoft YaHei（覆盖 CJK+假名+希腊+西里尔）
			SendMessageA(hText, WM_SETFONT, (WPARAM)GetCachedFont(16, 400, false, "Microsoft YaHei"), TRUE);
			CtrlButton(hWnd, "清空", 398, 508, 70, 26, 4);
			CtrlButton(hWnd, "复制到剪贴板", 472, 508, 130, 26, 5);
			CtrlStatic(hWnd, "点选字符即可追加到输入框；Unicode 全段 0x20-0x9FFF，按页翻看。", 12, 540, 460, 20, 102);
			break;
		}
		case WM_PAINT: {
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hWnd, &ps);
			char face[LF_FACESIZE] = "SimSun";
			SendMessageA(hFontCombo, CB_GETLBTEXT, (WPARAM)SendMessageA(hFontCombo, CB_GETCURSEL, 0, 0), (LPARAM)face);
			HFONT f = GetCachedFont(18, FW_NORMAL, false, face);
			// 选中的字体缺字形时（西里尔/假名/符号等）回退到 YaHei，避免显示成问号
			HFONT fFallback = GetCachedFont(18, FW_NORMAL, false, "Microsoft YaHei");
			HGDIOBJ old = SelectObject(hdc, f);
			SetBkMode(hdc, TRANSPARENT);
			COLORREF oldTc = SetTextColor(hdc, RGB(0, 0, 0));
			for (int r = 0; r < CM_ROWS; r++) {
				for (int c = 0; c < CM_COLS; c++) {
					int idx = g_cmPage * CM_PAGE_CHARS + r * CM_COLS + c;
					if (idx >= CM_TOTAL) break;
					RECT cell = {12 + c * CM_CELL, 46 + r * CM_CELL,
								 12 + (c + 1) * CM_CELL, 46 + (r + 1) * CM_CELL};
					HBRUSH bg = GetCachedBrush(RGB(255, 255, 255));
					FillRect(hdc, &cell, bg);
					FrameRect(hdc, &cell, (HBRUSH)GetStockObject(GRAY_BRUSH));
					int cp = CM_BASE + idx;                       // 直接按 Unicode 码点取字，不再走 GB2312 区位映射
					WCHAR w = (cp >= 0xD800 && cp <= 0xDFFF) ? 0 : (WCHAR)cp;
					if (w) {
						WCHAR ws[2] = {w, 0};
						WORD gi = 0;
						bool missing = false;
						if (GetGlyphIndicesW(hdc, ws, 1, &gi, GGI_MARK_NONEXISTING_GLYPHS) == GDI_ERROR ||
							gi == 0xFFFF) missing = true;
						if (missing) SelectObject(hdc, fFallback);
						DrawTextW(hdc, ws, 1, &cell, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
						if (missing) SelectObject(hdc, f);
					}
				}
			}
			SetTextColor(hdc, oldTc);
			SelectObject(hdc, old);
			EndPaint(hWnd, &ps);
			return 0;
		}
		case WM_LBUTTONDOWN: {
			int x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam);
			int c = (x - 12) / CM_CELL, r = (y - 46) / CM_CELL;
			if (x < 12 || y < 46 || c < 0 || c > CM_COLS - 1 || r < 0 || r > CM_ROWS - 1) break;
			int idx = g_cmPage * CM_PAGE_CHARS + r * CM_COLS + c;
			if (idx >= CM_TOTAL) break;
			int cp2 = CM_BASE + idx;
					WCHAR w = (cp2 >= 0xD800 && cp2 <= 0xDFFF) ? 0 : (WCHAR)cp2;
			if (!w) break;                       // 该区位没有字形，忽略
			g_cmText += w;
			SetWindowTextW(hText, g_cmText.c_str());   // 关键：走宽字符版，GBK 未定义区也不会丢字
			break;
		}
		case WM_COMMAND: {
			int id = LOWORD(wParam);
			if (id == 1 && HIWORD(wParam) == CBN_SELCHANGE) {
				InvalidateRect(hWnd, NULL, TRUE);
			} else if (id == 2) {
				if (g_cmPage > 0) g_cmPage--;
				SyncPage();
			} else if (id == 3) {
				if ((g_cmPage + 1) * CM_PAGE_CHARS < CM_TOTAL) g_cmPage++;
				SyncPage();
			} else if (id == 4) {
				g_cmText.clear();
				SetWindowTextW(hText, L"");
			} else if (id == 5) {
				if (g_cmText.empty()) break;
				if (OpenClipboard(hWnd)) {
					EmptyClipboard();
					// 同时放 UTF-16 与 GBK 两种文本格式，谁都能粘
					size_t bytes = (g_cmText.size() + 1) * sizeof(WCHAR);
					HGLOBAL hU = GlobalAlloc(GMEM_MOVEABLE, bytes);
					if (hU) {
						void* p = GlobalLock(hU);
						memcpy(p, g_cmText.c_str(), bytes);
						GlobalUnlock(hU);
						SetClipboardData(CF_UNICODETEXT, hU);
					}
					int gbkLen = WideCharToMultiByte(936, 0, g_cmText.c_str(), (int)g_cmText.size(), NULL, 0, NULL, NULL);
					if (gbkLen > 0) {
						HGLOBAL hA = GlobalAlloc(GMEM_MOVEABLE, gbkLen + 1);
						if (hA) {
							char* p = (char*)GlobalLock(hA);
							WideCharToMultiByte(936, 0, g_cmText.c_str(), (int)g_cmText.size(), p, gbkLen, NULL, NULL);
							p[gbkLen] = 0;
							GlobalUnlock(hA);
							SetClipboardData(CF_TEXT, hA);
						}
					}
					CloseClipboard();
				}
			}
			break;
		}
		case WM_SIZE:
			return 0;
		default:
			return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// ======================== 剪贴板查看器 ========================
static HBITMAP g_cvBmp = NULL;
static bool g_cvHasBmp = false;

static std::string ClipGetAnsiData(UINT fmt, size_t maxLen) {
	std::string s;
	HGLOBAL h = GetClipboardData(fmt);
	if (!h) return s;
	size_t n = GlobalSize(h);
	char* p = (char*)GlobalLock(h);
	if (p) {
		size_t len = 0;
		while (len < n && p[len]) len++;
		s.assign(p, len);
		GlobalUnlock(h);
	}
	if (s.size() > maxLen) s = s.substr(0, maxLen) + "\r\n...(以下截断)";
	return s;
}

static void ClipViewLoad(HWND hWnd) {
	char buf[4096] = "";
	bool hasText = false;
	if (g_cvBmp) { DeleteObject(g_cvBmp); g_cvBmp = NULL; }
	g_cvHasBmp = false;
	std::vector<std::string> fmtNames;
	std::string rtfSrc, htmlSrc, richSrc;
	int fmtCount = 0;
	if (OpenClipboard(hWnd)) {
		UINT f = EnumClipboardFormats(0);
		while (f) {
			fmtCount++;
			char nm[160];
			if (f >= 0xC000) {
				if (!GetClipboardFormatNameA(f, nm, sizeof(nm)) || !nm[0]) sprintf(nm, "自定义格式 #%u", f);
			} else if (f == CF_TEXT) strcpy(nm, "CF_TEXT（纯文本）");
			else if (f == CF_UNICODETEXT) strcpy(nm, "CF_UNICODETEXT（Unicode 文本）");
			else if (f == CF_BITMAP) strcpy(nm, "CF_BITMAP（位图）");
			else if (f == CF_DIB) strcpy(nm, "CF_DIB（DIB 位图）");
			else if (f == CF_DIBV5) strcpy(nm, "CF_DIBV5（32 位 DIB）");
			else if (f == CF_HDROP) strcpy(nm, "CF_HDROP（文件列表）");
			else sprintf(nm, "CF_标准格式 #%u", f);
			fmtNames.push_back(nm);
			if (f == FmtRTFId()) rtfSrc = ClipGetAnsiData(f, 900);
			else if (f == FmtHTMLId()) htmlSrc = ClipGetAnsiData(f, 900);
			else if (f == FmtRichId()) richSrc = ClipGetAnsiData(f, 2400);
			f = EnumClipboardFormats(f);
		}
		if (IsClipboardFormatAvailable(CF_UNICODETEXT)) {
			HGLOBAL hMem = GetClipboardData(CF_UNICODETEXT);
			if (hMem) {
				WCHAR* p = (WCHAR*)GlobalLock(hMem);
				if (p) {
					WideCharToMultiByte(936, 0, p, -1, buf, sizeof(buf), NULL, NULL);
					hasText = true;
					GlobalUnlock(hMem);
				}
			}
		} else if (IsClipboardFormatAvailable(CF_TEXT)) {
			HGLOBAL hMem = GetClipboardData(CF_TEXT);
			if (hMem) {
				char* p = (char*)GlobalLock(hMem);
				if (p) {
					strncpy(buf, p, sizeof(buf) - 1);
					hasText = true;
					GlobalUnlock(hMem);
				}
			}
		} else if (IsClipboardFormatAvailable(CF_BITMAP)) {
			HBITMAP hb = (HBITMAP)GetClipboardData(CF_BITMAP);
			if (hb) {
				BITMAP bm;
				GetObject(hb, sizeof(BITMAP), &bm);
				HDC hdc = GetDC(hWnd);
				HDC mem = CreateCompatibleDC(hdc);
				HBITMAP copy = CreateCompatibleBitmap(hdc, bm.bmWidth, bm.bmHeight);
				HGDIOBJ old = SelectObject(mem, copy);
				BitBlt(mem, 0, 0, bm.bmWidth, bm.bmHeight, hdc, 0, 0, SRCCOPY);
				HDC src = CreateCompatibleDC(hdc);
				HGDIOBJ oldS = SelectObject(src, hb);
				BitBlt(mem, 0, 0, bm.bmWidth, bm.bmHeight, src, 0, 0, SRCCOPY);
				SelectObject(src, oldS);
				DeleteDC(src);
				SelectObject(mem, old);
				DeleteDC(mem);
				ReleaseDC(hWnd, hdc);
				g_cvBmp = copy;
				g_cvHasBmp = true;
			}
		}
		CloseClipboard();
	}
	SetDlgItemTextA(hWnd, 10, buf);
	// 格式清单
	if (HWND lb = GetDlgItem(hWnd, 11)) {
		SendMessageA(lb, LB_RESETCONTENT, 0, 0);
		for (size_t i = 0; i < fmtNames.size(); i++)
			SendMessageA(lb, LB_ADDSTRING, 0, (LPARAM)fmtNames[i].c_str());
	}
	// 富格式面板：Win31Rich 优先，其次 RTF，再其次 HTML
	std::string rich;
	if (!richSrc.empty()) {
		rich = "[Win31Rich 自定义富格式]\r\n";
		size_t nl = richSrc.find("\r\n\r\n");
		if (nl != std::string::npos)
			rich += "头部：\r\n" + richSrc.substr(0, nl) + "\r\n正文：\r\n" + richSrc.substr(nl + 4);
		else rich += richSrc;
	} else if (!rtfSrc.empty()) {
		rich = "[Rich Text Format] 可粘到 Word / 写字板保留样式\r\n\r\n" + rtfSrc;
	} else if (!htmlSrc.empty()) {
		rich = "[HTML Format] 可粘到浏览器 / Word\r\n\r\n" + htmlSrc;
	} else {
		rich = "剪贴板里没有富格式（Rich Text Format / HTML Format / Win31Rich）。\r\n\r\n"
			   "小提示：写字板「编辑 → 复制（保留样式）」会把三种富格式一起放进剪贴板。";
	}
	SetDlgItemTextA(hWnd, 12, rich.c_str());
	if (HWND hR = GetDlgItem(hWnd, 12)) ShowWindow(hR, g_cvHasBmp ? SW_HIDE : SW_SHOW);

	char st[400];
	std::string list;
	for (size_t i = 0; i < fmtNames.size() && i < 6; i++) {
		if (i) list += "、";
		list += fmtNames[i];
	}
	if (g_cvHasBmp) {
		BITMAP bm;
		GetObject(g_cvBmp, sizeof(BITMAP), &bm);
		sprintf(st, "位图 %d x %d；共 %d 种格式：%s", (int)bm.bmWidth, (int)bm.bmHeight, fmtCount,
				list.c_str());
	} else if (fmtCount == 0) {
		sprintf(st, "剪贴板为空");
	} else {
		sprintf(st, "共 %d 种格式：%s%s", fmtCount, list.c_str(),
				(fmtCount > 6) ? " …" : "");
	}
	SetDlgItemTextA(hWnd, 101, st);
	InvalidateRect(hWnd, NULL, TRUE);
}

LRESULT CALLBACK ClipViewWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE: {
			CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | WS_HSCROLL |
						  ES_MULTILINE | ES_READONLY,
						  12, 40, 330, 180, hWnd, (HMENU)10, g_hInst, NULL);
			SendMessageA(GetDlgItem(hWnd, 10), WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			CreateWindowA("LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
						  350, 40, 190, 180, hWnd, (HMENU)11, g_hInst, NULL);
			SendMessageA(GetDlgItem(hWnd, 11), WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			CtrlStatic(hWnd, "剪贴板查看器 - 文本内容", 12, 12, 330, 22, 100);
			CtrlStatic(hWnd, "当前格式清单", 350, 12, 190, 22, 103);
			CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL |
						  ES_MULTILINE | ES_READONLY,
						  12, 256, 528, 74, hWnd, (HMENU)12, g_hInst, NULL);
			SendMessageA(GetDlgItem(hWnd, 12), WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			CtrlStatic(hWnd, "富格式预览（RTF / HTML / Win31Rich）", 12, 236, 300, 22, 102);
			CtrlButton(hWnd, "刷新", 12, 336, 90, 28, 1);
			CtrlButton(hWnd, "清空剪贴板", 110, 336, 110, 28, 3);
			CtrlButton(hWnd, "关闭", 440, 336, 90, 28, 2);
			CtrlStatic(hWnd, "", 12, 370, 528, 22, 101);
			ClipViewLoad(hWnd);
			break;
		}
		case WM_PAINT: {
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hWnd, &ps);
			RECT cr;
			GetClientRect(hWnd, &cr);
			HBRUSH bg = GetCachedBrush(COLOR_BUTTON_FACE);
			FillRect(hdc, &cr, bg);
			if (g_cvHasBmp && g_cvBmp) {
				BITMAP bm;
				GetObject(g_cvBmp, sizeof(BITMAP), &bm);
				RECT r = {20, 240, cr.right - 20, cr.bottom - 30};
				HDC mem = CreateCompatibleDC(hdc);
				HGDIOBJ old = SelectObject(mem, g_cvBmp);
				StretchBlt(hdc, r.left, r.top, r.right - r.left, r.bottom - r.top,
						   mem, 0, 0, bm.bmWidth, bm.bmHeight, SRCCOPY);
				SelectObject(mem, old);
				DeleteDC(mem);
			}
			EndPaint(hWnd, &ps);
			return 0;
		}
		case WM_COMMAND:
			if (LOWORD(wParam) == 1) ClipViewLoad(hWnd);
			else if (LOWORD(wParam) == 2) DestroyWindow(hWnd);
			else if (LOWORD(wParam) == 3) {
				if (OpenClipboard(hWnd)) { EmptyClipboard(); CloseClipboard(); }
				ClipViewLoad(hWnd);
			}
			break;
		case WM_DESTROY:
			if (g_cvBmp) { DeleteObject(g_cvBmp); g_cvBmp = NULL; }
			g_cvHasBmp = false;
			break;
		default:
			return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// ======================== WinHelp 帮助系统 ========================
static const char* HELP_TOPICS[][2] = {
	{"俄罗斯方块", "俄罗斯方块（命令 351）\n\n"
				 "7 种方块（I O T S Z J L），10×20 的井。\n"
				 "← → 左右移动，↑ 旋转（贴边时会自动左右挪一格找位置），↓ 加速下落，\n"
				 "空格直接落底，P 暂停，游戏结束后回车重开。\n\n"
				 "消一行 100 分、两行 300、三行 600、四行 1000，都乘当前等级；\n"
				 "每消 10 行升一级，下落间隔从 500ms 逐步缩到 90ms。"},
	{"贪吃蛇", "贪吃蛇（命令 352）\n\n"
				 "30×20 的方格，蛇头白色、身子绿色、食物红点。\n"
				 "←→↑↓ 转向（不能原地掉头），P 暂停，撞墙或撞自己就结束，回车重来。\n"
				 "吃一个食物加 10 分、身子长一格。"},
	{"我的电脑", "我的电脑（命令 348）\n\n"
				 "主群组里的“我的电脑”：窗口里两个驱动器图标。\n"
				 "  C: 虚拟盘 —— 指向模拟器的 D:\\win3.1，程序管理器、帮助、截图都在里面\n"
				 "  D: 本机磁盘 —— 真实的 D:\\\n\n"
				 "双击图标即打开文件管理器并定位到对应根目录（Win3.1 本身没有“我的电脑”，\n"
				 "这是按 Win95 的习惯补的一个薄壳，底层就是文件管理器）。"},
	{"十六进制编辑器", "十六进制编辑器（命令 349）\n\n"
				 "打开任意文件看字节：左列偏移、中间 16 字节 HEX、右侧 ASCII。\n"
				 "在本程序里也能直接改：鼠标点中某个字节，然后敲两个十六进制数字就替换掉它，\n"
				 "敲完自动跳到下一个字节；“保存”写回原文件，“另存为”另存一份。\n\n"
				 "适合看 .PRN 里到底打了什么、.CRD/.CAL 的存储格式、WIN.INI 的原始字节。\n"
				 "滚轮翻页，ESC 关闭。"},
	{"下载管理器", "下载管理器（命令 353）\n\n"
			 "附件组里的“下载管理器”：把网址贴进输入框，点“下载”就会真的把文件存到\n"
			 "D:\\win3.1\\DOWNLOAD 目录（用系统 URLDownloadToFile 接口，支持 http / https / ftp）。\n\n"
			 "列表显示文件名和大小；选中后可以“打开”（用默认程序打开）或“删除”。\n"
			 "IE 浏览器里看到想留的东西，把地址复制过来交给它就行，两边共用同一个下载目录。\n\n"
 "网页内点下载：接的是 WebView2 的 DownloadStarting 事件（ICoreWebView2_4::add_DownloadStarting）。"
 "网页里点下载链接后由本程序接管，用 URLDownloadToFile 落到同一目录，不再弹浏览器自己的下载栏；"
 "下完会弹桌面 Toast「浏览器下载完成：文件名 → DOWNLOAD」，并自动刷新这个列表。"},
{"C++ 项目", "C++ 项目（命令 354）\n\n"
			 "开发工具组里的“C++ 项目”：把多个 .cpp 文件组成一个项目，一次编译成一个 exe。\n\n"
			 "  新建项目：选一个 .W31P 项目文件（纯文本，一行一个源文件路径）\n"
			 "  打开项目：读回 .W31P，恢复文件清单\n"
			 "  添加文件 / 移除：增删清单里的源文件\n"
			 "  编译：自动给每个文件加引号再交给 g++，多文件一起编译链接\n"
			 "  编译并运行：编译成功后直接启动生成的 exe\n\n"
			 ".W31P 内容示例：第一行写 # Win31 C++ Project，之后每行一个源文件的绝对路径。"},
{"局域网共享与上传", "局域网共享与上传（控制面板 → 局域网共享）\n\n"
			 "共享开着时，同一个局域网里的手机 / 电脑用浏览器打开 http://本机IP:端口/ ，\n"
			 "就能看到并操作这台机器的 Win3.1 桌面（点按即点按，键盘也能用）。\n\n"
			 "网页顶部还有“上传文件”按钮：选好文件后，文件会直接写进这台机器的\n"
			 "D:\\win3.1\\INBOX 目录，相当于把手机里的文件传进模拟器。\n"
			 "程序不写死地址：IP 每次都按当前网络实际查一次，DHCP 换地址链接会跟着变。"},
{"总览", "Windows 3.1 桌面模拟器 · 帮助目录\n\n"
			 "本程序用 Win32 API 手工还原 Windows 3.1 的外观与操作。程序管理器里共 5 个程序组：\n"
			 "  主群组 11 项 / 附件 13 项 / 游戏 4 项 / 系统工具 9 项 / 开发工具 4 项\n\n"
			 "想找某个程序的用法：在左边目录里点它的名字；也可以在下方的搜索框输入关键词，\n"
			 "按「搜索」跳到第一个包含该关键词的主题。\n\n"
			 "常用入口：按 F1 打开本帮助；Ctrl+Esc 打开任务列表；Alt+Tab 打开缩略图切换器；\n"
			 "Print Screen 把整个桌面截图存成 D:\\win3.1\\SCREEN\\SCR_001.BMP。"},
	{"程序管理器", "程序管理器（命令 200）\n\n"
				  "每组一个自己的组窗口（层叠摆放，标题栏是组名）：点哪个组窗口就把它提到最前并成为当前组，\n"
				  "拖标题栏可以挪动该窗口，位置按组名记在 [progman] 的 Win_<组名> = \"x,y,w,h\"，下次打开原位复原。\n"
				  "窗口菜单：层叠（命令 21）/ 平铺（命令 22）重新摆所有组窗口，重排组窗口（命令 23）只调整前后次序。\n"
				  "每个组窗口里放的是该组自己的程序项，图标单击选中、双击启动，拖到别的分组条上可跨组搬家。\n"
				  "窗口底部是分组条，单击切组；文件菜单可新建组、删除组、重命名组、新建程序项、删除程序项。\n\n"
				  "程序项支持两种启动方式：\n"
				  "  · 内置程序（按 AppType 直接建窗口）\n"
				  "  · 菜单命令型工具（按桌面命令号启动，如磁盘碎片整理 341、系统监视器 344）\n\n"
				  "全部配置写在 WIN.INI 的 [progman] 段（Active / Win_<组名>：活动组与组窗口位置），\n"
				  "分组本体落成真·Windows 3.1 二进制组文件 D:\\win3.1\\PM\\<组名>.GRP（magic PMCC，\n"
				  "头部 32 字节 + 项数 + 偏移表 + 组名 + 每项 12 字节前缀与 6 个偏移 + 名称/命令行/目录 + 32x32 图标），\n"
				  "老版本留下的文本格式 .GRP 仍能读，读到就自动转成二进制写回。\n"
				  "文件菜单新增两条：导入组文件（命令 32）读外部 .GRP，整组并进程序管理器（重名自动加序号）；\n"
				  "导出当前组（命令 33）把当前组写成 PMCC 文件，可直接给真机 Windows 3.1 的程序管理器用，\n"
				  "图标写字时用 32x32 空白占位，名称/命令行/工作目录全部保留。\n"
				  "启动时会按内建清单把缺少的程序自动补进对应分组，\n"
				  "已有分组顺序和你自己加的程序项不会被改动。"},
	{"文件管理器", "文件管理器（命令 210）\n\n"
				  "虚拟 C 盘根目录固定为 D:\\win3.1，所有操作都被限制在该目录内。\n"
				  "支持新建文件夹、新建 C++/Python 源文件、打开选中项、删除、重命名、复制粘贴。\n"
				  "删除先进回收站（D:\\win3.1\\RECYCLED），在回收站里再删才真正删除。\n"
				  "双击文件按 [associations] 关联到内置程序（见「文件关联」主题）。"},
	{"记事本", "记事本（命令 202）\n\n"
			   "纯文本编辑，支持新建/打开/保存/另存为、撤销、剪切复制粘贴。\n"
			   "读写文件时自动识别 UTF-8 与 GBK 编码。\n\n"
			   "多文档：窗口底部有标签页，每个标签一篇文档；文件菜单可新建文档、关闭当前文档。\n"
			   "打开第二个文件时若已有记事本窗口，会在同一窗口里新开一个标签，而不是再起一个窗口。\n\n"
			   "打印：文件菜单「打印」生成带页眉页脚的 .PRN 送进打印队列；「打印预览」按同样分页显示，\n"
			   "「打印机队列」直接打开打印管理器。\n\n"
			   "查找：Ctrl+F，走增强查找/替换对话框（见「查找与替换」主题）。\n"
			   "也可以把 .txt 文件从资源管理器直接拖进窗口打开。"},
	{"写字板", "写字板（命令 211）\n\n导出 HTML（1009）/ PDF（1011）：HTML 保留标题层级、段落与列表；PDF 由内置排版引擎逐页生成（A4、自动分页、正文 SimSun），页脚带页码。命令行等价：Win31Desktop.exe /pdf 源.md 目标.pdf。\n\n"
			   "带格式的编辑器：字号、粗体、斜体、颜色，文档区是 RichEdit20A。\n"
			   "分「编辑模式」与「Markdown 预览模式」，预览模式会渲染 # 标题、**粗体**、`行内代码`、\n"
			   "列表、> 引用、--- 分隔线与代码块。\n\n"
			   "多文档标签页与记事本一致；文件菜单有「打印预览」。\n"
			   "复制（命令 1101）会同时放 CF_TEXT / CF_UNICODETEXT / RTF / HTML / Win31Rich 五种格式，\n"
			   "粘到别的程序里能保住字体、字号、粗斜体与颜色。\n\n"
			   "#14 标尺 / 页眉页脚：视图菜单「显示标尺」(2003) 打开厘米标尺，左右各留 1.5cm 页边距；\n"
			   "文件菜单「页面设置（页眉/页脚）...」(1012) 设置页眉页脚，模板支持 &f 文件名、&p 当前页、\n"
			   "&P 总页数、&d 日期、&t 时间，打印时按页展开。\n\n"
			   "#15 插入对象：编辑菜单「插入对象...」(1104) 选一个文件，副本落到 D:\\win3.1\\OBJECTS，\n"
			   "同时生成同名 .PKG（对象包装器 237 可打开），并在光标处插入 [对象：文件名](OBJECTS/文件名)；\n"
			   "图片（bmp/png/jpg/gif）插成 ![](OBJECTS/文件名)，预览里显示为蓝色「■ 图片：名称」占位。\n"
			   "插入记录写 D:\\win3.1\\OBJECTS\\INDEX.TXT。\n\n"
			   "#13 段落对齐：视图菜单 2010 左 / 2011 中 / 2012 右 / 2013 两端，作用于 Markdown 预览层。"},
	{"画图", "画图（命令 212）\n\n渐变填充：工具菜单「渐变填充（线性）」= 2020，「渐变填充（径向）」= 2021，以前景色到白色在整块画布或当前选区内渐变；径向是椭圆径向，跟着画布长宽比走。\n文字字体：工具菜单「文字字体…」= 2022 打开系统字体对话框（字体 / 字号 / 粗体斜体 / 颜色），选完再点画布写字，字体就按新的来。\n\n选区缩放 / 旋转：先用「选择」工具框出一块区域，再走工具菜单里的「选区放大 200%」= 2023、「选区缩小 50%」= 2024、「选区旋转 90°」= 2025。放大缩小按 2× / 0.5× 重采样（HALFTONE），旋转是顺时针 90°、宽高互换；三者都改在选区原位，且都进撤销栈（Ctrl+Z 可退）。\n\n导出图片：菜单「文件 → 导出为 PNG」= 命令 1005，「导出为 JPG」= 1006，另一个「另存为」是 1007。导出走 GDI+（固定编码器 CLSID，不枚举编码器），落盘后状态栏显示完整路径。\n\n"
			 "左侧 16 色调色板，工具含铅笔、画笔、填充、橡皮、矩形、椭圆、直线、文字。\n"
			 "支持撤销/重做，文件可保存为 24 位 BMP，也能打开 bmp/jpg/png/gif 作为底图。\n"
			 "把图片文件拖进画图窗口可直接打开。"},
	{"计算器", "计算器（命令 203）\n\n科学型：菜单「查看 → 科学型」，或命令 126。窗口高度 440→582，多出 sin / cos / tan、log / ln、x^y、n!、π 等科学键（130–146）；左侧 Dec / Hex / Oct / Bin 四个进制键会同时改输入与结果区显示。\n\n"
			   "标准计算器：数字键 0-9、小数点、四则运算 + - * /、正负号 +/-、百分号。\n"
			   "记忆键 MC / MR / MS / M+，清除键 C（全清）、CE（清当前输入）、退格。\n"
			   "支持鼠标点按钮，也支持键盘直接输入数字与回车求值。"},
	{"控制面板", "控制面板（命令 403）\n\n"
				 "双击图标进入设置页，共 10 页：\n"
				 "  壁纸 —— 选择 bmp/jpg/png/gif 作为桌面背景\n"
				 "  桌面图案 —— 8x8 点阵平铺底纹，可设前景/背景色\n"
				 "  颜色 —— 桌面、标题栏、标题文字配色\n"
				 "  鼠标 —— 双击速度、指针轨迹\n"
				 "  键盘 —— 重复延迟与重复速度\n"
				 "  声音 —— 选系统事件配的声音并试听\n"
				 "  字体 —— 浏览系统字体并预览\n"
				 "  屏幕保护 —— 飘带/星空/跑马灯/3D 管道，按空闲时间自动启动\n"
				 "  光标 —— 箭头/文本插入/忙碌三种光标各自换文件\n"
				 "  字体安装 —— 把 .ttf/.otf 注册给本程序\n\n"
				 "所有设置写入 D:\\win3.1\\WIN.INI，下次启动自动恢复。"},
	{"屏幕保护", "屏幕保护\n\n"
				  "四种经典效果：Mystify 飘带、Starfield 星空、Marquee 跑马灯、3D 管道 (Pipes)。\n"
				  "桌面每秒用 GetLastInputInfo 检查一次空闲时间，超过设定分钟数就启动；\n"
				  "按任意键或移动鼠标立即退出。\n\n"
				  "命令行加 /saver 可以直接进入屏保（用于测试）。"},
	{"键盘快捷键", "键盘快捷键\n\n"
				   "  Ctrl+Esc   任务列表（文本列表切换窗口）\n"
				   "  Alt+Tab    缩略图切换器（按住 Alt 反复按 Tab 前进，松开 Alt 切换过去）\n"
				   "  Ctrl+N     新建\n  Ctrl+O     打开\n  Ctrl+S     保存\n"
				   "  Ctrl+F     查找/替换\n  F1         打开帮助\n"
				   "  Ctrl+Alt+Ins 安全对话框（模拟 Windows 3.1 的 Ctrl+Alt+Del 界面）\n"
				   "  Print Screen 截取整个桌面（存 BMP 并复制到位图剪贴板）\n"
				   "  Alt+F4     关闭窗口\n  Ctrl+Z/Y   撤销/重做（编辑框自身支持）\n"
				   "  Ctrl+C/V/X 复制/粘贴/剪切（编辑框自身支持，复制带 RTF/HTML 富格式）\n"},
	{"桌面快捷方式", "桌面快捷方式 / 排列图标\n\n"
				 "桌面右键 →「新建快捷方式…」（命令 5014）：先填名称，再填目标。\n"
				 "目标写 app:命令号 就直接启动内置程序（app:202 记事本、app:211 写字板、app:212 画图、\n"
				 "app:203 计算器、app:204 纸牌、app:205 扫雷、app:220 IE、app:240 打印管理器、app:340 注册表编辑器）；\n"
				 "写文件路径或网址则按关联打开。\n\n"
				 "快捷方式存成 D:\\win3.1\\DESKTOP\\<名称>.LNK，内容是文本 [Shortcut] / Name= / Target=，可以自己编辑。\n"
				 "桌面图标分两列：左边是最小化的窗口，右边是快捷方式。双击快捷方式启动，右键快捷方式可以\n"
				 "打开或删除。\n\n"
				 "排列图标：右键 →「按名称 / 按类型 / 按大小排列图标」重排最小化图标，「自动排列」也是按名称；\n"
				 "快捷方式始终按名称排序。\n"},
	{"任务列表", "任务列表（Ctrl+Esc）\n\n黑底任务列表：安全对话框（Ctrl+Alt+Ins）第 4 个按钮「任务列表（黑底）」打开 540×380 黑底列表，用 EnumWindows 列出本进程全部可见窗口，双击切换。物理 Ctrl+Alt+Del 会被系统 SAS 截走，只能用这个入口。\n\n最小化 / 还原：点最小化按钮时窗口做 180ms 的淡出动画收进程序管理器，双击桌面上的程序图标再淡入还原。\n\n"
				 "列出当前所有窗口，选中后按「切换到」或双击即可切到那个窗口。\n"},
	{"最小化与还原动画", "最小化 / 还原动画\n\n"
				   "点最小化按钮：窗口做 180ms 的 AW_BLEND 淡出（AnimateWindow），然后收成桌面左侧的\n"
				   "程序图标，图标上带标题；不再「啪」一下消失。\n"
				   "双击桌面图标还原：160ms 淡入（分层窗口 alpha 逐帧推进，每 16ms 一帧），窗口回到原来的位置与大小；任务列表或程序管理器切回同一窗口也走这段动画。\n"
				   "屏保退出也有 300ms 淡出；动画时长写死在代码里，不吃性能（每帧只画一次整个窗口）。"},
	{"任务管理器", "任务管理器（命令 206）\n\n"
				   "列出本程序的全部窗口（标题 + 类名 + 状态），顶部显示「总计: N 个运行任务」。\n"
				   "按钮：切换到（把选中窗口调到前台）、结束任务（关掉选中窗口）、刷新、关闭。\n"
				   "结束任务会真的销毁该窗口，对正在编辑的文档请先保存。"},
	{"时钟", "时钟（命令 201）\n\n"
			 "数字时钟：窗口里大字显示 HH:MM:SS，下面一行显示年月日，每秒刷新一次。\n"
			 "窗口可拖动、可缩放，标题栏用当前配色方案绘制。"},
	{"纸牌", "纸牌（命令 204）\n\n"
			 "经典 Klondike 接龙：七列牌堆、左上发牌堆、右上四个接龙位。\n"
			 "单击选中一张或一段牌，按住拖到目标牌堆上松手；点发牌堆翻一张到弃牌堆，翻完可重翻。\n"
			 "发一局新牌会让统计里的 Games 加一；通关会记录 Wins 与最高分（存在 [solitaire] 段）。\n"
				 "通关时剩下的牌按 30ms 一步飞向右上接龙位，并显示「恭喜通关！」，动画约 1.7 秒。"},
	{"扫雷", "扫雷（命令 205）\n\n"
			 "左键点开格子，右键插旗；数字表示周围八格雷数，踩到雷就结束。\n"
			 "标题区显示剩余雷数、用时与难度。\n"
			 "初级 9×9 / 10 雷，另有中级、高级难度。\n"
				 "彩蛋：在棋盘上连打 xyzzy 可开关作弊，鼠标指到雷上会出现一个小点（再打一遍关掉）。"},
	{"黑白棋", "黑白棋（命令 208）\n\n"
			   "8x8 棋盘，你执黑先行，电脑执白。AI 按「角 > 边 > 内部」的权重挑点，\n"
			   "角上权重最高，靠近角的 X 位权重为负。绿色小点表示你的合法落子位置。\n"},
	{"终端", "终端（命令 213）\n\n"
			 "真实 cmd 引擎：黑底浅字的多行文本区，在提示符后输入命令按回车即执行，\n"
			 "输出与错误直接回显在窗口里。自带命令：help、dir、cd <路径>、color <背景前景>（如 color 0A）、\n"
			 "cls、exit；ping、ipconfig 等系统命令直接可用。\n"
			 "窗口大小 500×350，等宽字体。"},
	{"PowerShell", "PowerShell（命令 214）\n\n"
				   "真实 PowerShell 引擎：每次回车都会起一个 powershell.exe -NoProfile -NonInteractive\n"
				   "跑这一行命令，把 stdout 与 stderr 一起接回窗口显示。\n"
				   "单条命令超过 15 秒会被强制终止并提示「命令超时」。"},
	{"C++ / Python 编辑器", "C++ 编辑器（命令 215）与 Python 编辑器（命令 216）\n\n"
							"左侧代码区、下方「编译输出区」，工具栏有新建/打开/保存/编译并运行。\n"
							"C++ 用 g++ 编译，Python 用解释器执行；输出与错误都落在编译输出区，状态栏显示就绪/成功/失败。\n"
							"文件默认存到 D:\\win3.1 下的 .cpp / .py。\n\n"
					 "安装第三方包：运行 →「安装 pip 包…」（命令 130），填包名后执行\n"
					 "「<python.exe> -m pip install <包名>」，pip 的输出原样回显在运行输出区；\n"
					 "看到 Successfully installed / already satisfied 时状态栏会提示「安装完成，可以 import 了」。"},
	{"字符映射表", "字符映射表（命令 209）\n\n"
				   "Unicode 全段 0x20-0x9FFF 按页铺开（每页 32×29 格，标题栏显示「第 N 页 / 共 32 页」），\n"
				   "顶部字体下拉可切换字体，某字体缺失的字形会临时借用 Microsoft YaHei 绘制。\n"
				   "单击格子把它送进下方结果框，可复制到剪贴板。"},
	{"剪贴板查看器", "剪贴板查看器（命令 218）\n\n"
					 "显示剪贴板当前内容与「当前格式清单」，并有一块「富格式预览」面板，\n"
					 "优先显示 Win31Rich，其次 RTF，再其次 HTML。\n"
					 "位图内容会显示尺寸与 CF_BITMAP / CF_DIB / CF_DIBV5 三种格式的清单。\n"
					 "按钮：刷新、清空剪贴板、关闭。"},
	{"SysEdit", "SysEdit（命令 219）\n\n"
				"系统配置编辑器：多标签编辑 WIN.INI、SYSTEM.INI 这类文本配置，保存前会提示。\n"
				"标签切换与写字板一致，适合改完配置后直接重启桌面看效果。"},
	{"卡片文件", "卡片文件 Cardfile（命令 232）\n\n"
				 "每张卡 = 标题 + 正文；左侧 LISTBOX 做索引，右侧两个 EDIT 编辑标题与正文。\n"
				 "支持新建卡、删除卡、保存为 .CRD、打开 .CRD；文件默认 D:\\win3.1\\CARDS.CRD。"},
	{"日历", "日历 Calendar（命令 233）\n\n"
			 "自绘月视图（Zeller 同余算周几、闰年判断），点格子跳日。\n"
			 "右侧 24 小时列表 + 备注框，备注以「YYYY-MM-DD HH」为键保存。\n"
			 "闹钟每 500ms 轮询一次 HH:MM，到点响铃并弹提示；文件默认 D:\\win3.1\\CALENDAR.CAL。"},
	{"录音机", "录音机（命令 230）\n\n"
			 "按钮：录音 / 停止 / 播放 / 保存；录音走 waveIn，保存成 .WAV（默认 D:\\win3.1\\REC_0.WAV）。\n"
			 "状态栏显示录音时长与文件大小。"},
	{"媒体播放器", "媒体播放器（命令 234）\n\n"
				   "通过 mciSendString 打开 wav / mid / avi：支持播放、暂停、停止、拖动进度。\n"
				   "300ms 定时器刷新自绘进度条；AVI 用 child 窗口把画面播进窗口内。\n"
				   "文件菜单可打开媒体文件，.wav/.mid/.avi 双击也会关联到这里。"},
	{"宏录制器", "宏录制器（命令 231）\n\n"
				   "录制鼠标与键盘事件到 .REC（默认 D:\\win3.1\\MACRO_0.REC），可回放。\n"
				   "录制期间事件用低级钩子采集，回放按原始时间间隔重放；状态栏显示事件条数。"},
	{"聊天", "聊天 Chat（命令 239）\n\n"
			   "两个窗口即可互聊：一个点「作主机」（监听端口，默认 9009），另一个点「连客户端」\n"
			   "（连 127.0.0.1 或对方 IP）。\n"
			   "日志区分 [我] / [对方] / [系统]，输入框回车或点「发送」发出。\n"
			   "每个窗口的 socket 独立，所以可以同时开多个会话互不干扰。"},
	{"FredOS 16 位系统", "FredOS 16 位系统（命令 241）\n\n"
			 "把 GitHub 上的极简 16 位教学操作系统 FredOS 复刻成一个独立文本窗口：\n"
			 "启动即显示 `-=FredOS=-` 与 `Work in Progress`，配一个极简本地命令行。\n"
			 "命令：HELP 查看帮助、VER 版本号、DIR 列目录、CLEAR 清屏、EXIT 关闭；其余命令回 Work in Progress。\n"
			 "FredOS 本体是 512 字节引导扇区，没有命令行与文件系统，本窗口在 Win32 内复刻其文本输出与极简 shell。"},
	{"DOS 引导命令行", "开机 DOS 引导命令行（启动外壳）\n\n"
			 "复刻 Windows 3.x 的历史引导方式：程序先进入一层黑底白字的 MS-DOS 风格命令行，\n"
			 "本地支持 WIN、VER、DIR、HELP、CLS、EXIT；输入 WIN 才引导进图形桌面。\n"
			 "直通参数（屏保、打开文件、pdf、html、重置）不弹引导壳，直接进桌面。"},
	{"IE 浏览器", "IE 浏览器（命令 220）\n\n"
				   "内嵌 IE 控件（WebBrowser）的浏览器窗口：地址栏 + 后退 / 前进 / 停止 / 刷新 / 主页 / 转到。\n"
				   "输入不带协议的地址会自动补 https://；输入带空格的词会走 Bing 搜索。\n"
				   "也可以打开本地 html 文件。"},
	{"打印管理器", "打印管理器（命令 240）\n\n"
				   "队列就是 D:\\win3.1 里的 *.PRN 文件，窗口里列出每个作业。\n"
				   "按钮：打印文件…（按 55 行一页加页眉与页码）、从队列移除、清空队列。\n"
				   "记事本与写字板的「打印」都会把作业丢进同一队列，队列记录写 PRINT\\QUEUE.TXT。"},
	{"打印与打印预览", "打印与打印预览\n\n"
						"记事本（命令 1007/1008/1009）与写字板（命令 1008）都有这两项。\n"
						"打印：生成 D:\\win3.1\\PRINT\\PRINT_NNN.PRN，带页眉（程序名 / 文档 / 打印时间 / 打印机名）\n"
						"与页脚页码，并追加一行到 PRINT\\QUEUE.TXT。\n"
						"打印预览：和打印共用同一份分页结果，所以预览看到的页数就是实际打印的页数；\n"
						"窗口里可用上一页/下一页翻看，关闭即返回编辑器。"},
	{"文件拖放", "文件拖放\n\n"
				   "记事本、写字板、画图、媒体播放器都注册了 DragAcceptFiles，\n"
				   "把文件从资源管理器拖进窗口就会按类型打开（可一次拖多个）。\n"
				   "如果是同一类型的窗口已经开着，会复用那个窗口并新开一个标签。"},
	{"查找与替换", "查找 / 替换（对话框类 Win31FindDlg）\n\n"
					"记事本、写字板、SysEdit 的 Ctrl+F 都走这个增强对话框：\n"
						"  查找内容 / 替换为 两个输入框\n"
					"  选项：区分大小写、全字匹配、正则表达式\n"
					"  按钮：下一个、上一个、替换、全部替换、关闭\n"
					"命中会选中并滚动到可见位置，状态栏提示「已替换 N 处」。"},
	{"多文档（标签页）", "多文档：标签页\n\n"
						 "记事本、写字板、SysEdit 都支持一个窗口里放多篇文档，底部是标签条。\n"
						 "文件菜单的「新建文档 / 关闭当前文档」增减标签；点标签切换文档，\n"
						 "标题栏会跟着显示「[第 N 篇 / 共 M 篇]」。\n"
						 "再次打开同类型文件不会新开窗口，而是往已有窗口里加一个标签。"},
	{"富格式剪贴板", "富格式剪贴板\n\n"
					 "写字板复制时一次性放四种内容：\n"
					 "  CF_TEXT / CF_UNICODETEXT —— 纯文本，任何编辑框都能接\n"
					 "  Rich Text Format —— 标准 RTF，带字体、字号、粗斜体、颜色\n"
					 "  HTML Format —— 带 StartHTML 头的 HTML 片段，可粘进浏览器或邮件\n"
					 "  Win31Rich —— 本程序自定义格式，头部记录 font/size/bold/italic/color/chars\n\n"
					 "粘回来时优先读 Win31Rich，其次是 RTF，最后是纯文本，所以样式不会丢。\n"
					 "剪贴板查看器的「富格式预览」面板就是用来检查这几份数据的。"},
	{"文件关联", "文件关联\n\n"
				   "WIN.INI 的 [associations] 段，键是小写扩展名，值是内置程序命令号。\n"
				   "内置默认：.txt/.log/.ini/.bat → 记事本 202；.md/.rtf/.wri → 写字板 211；\n"
				   ".bmp/.jpg/.jpeg/.png/.gif/.pcx → 画图 212；.wav/.mid/.avi → 媒体播放器 234；\n"
				   ".crd → 卡片 232；.cal → 日历 233；.pif → PIF 编辑器 236；.pkg → 对象包装器 237；\n"
				   ".cpp/.h → C++ 编辑器 215；.py → Python 编辑器 216。\n"
				   "命令行打开文件（/open:文件）和文件管理器双击都会走这张表。"},
	{"磁盘碎片整理", "磁盘碎片整理（菜单命令 341）\n\n"
					  "把虚拟盘 D:\\win3.1 的文件块按连续顺序重排，减少碎片。\n"
					  "分析后会显示进度条与「搬动 N 块」，完成后写报告 D:\\win3.1\\DEFRAG.RPT，内容包括：\n"
					  "卷标与映射、文件数、占用大小、分配单元数、整理前碎片数、整理后碎片数与用时。\n"
					  "整理只动本虚拟盘，不会碰真实磁盘其它目录。"},
	{"磁盘扫描", "磁盘扫描 ScanDisk（菜单命令 342）\n\n"
				  "检查虚拟盘的文件分配表一致性：文件数、分配表条目、交叉链接（两个文件抢同一块）、\n"
				  "丢失的簇；结果写 D:\\win3.1\\SCANDISK.RPT，每条交叉链接列出冲突的两个文件路径，\n"
				  "并把能恢复的数据块放进 FOUND.000\\FILE000N.CHK。\n"
				  "「修复」会把可判定的问题直接修掉，报告里保留原始记录。"},
	{"注册表编辑器", "注册表编辑器 RegEdit（菜单命令 340）\n\n"
					  "数据文件 D:\\win3.1\\REGISTRY.DAT，行格式「键|值名|类型|数据」；首次运行自动生成种子树。\n"
					  "界面：左侧键列表（1001）、右侧值列表（1002，显示名称/类型/数据）。\n"
					  "按钮：新建键、新建字符串值、新建 DWORD、删除、导出 .REG（REGEDIT4 格式，DWORD 写 dword:%08x）。"},
	{"系统监视器", "系统监视器（菜单命令 344）\n\n"
					"三种曲线可选：CPU 使用率（GetSystemTimes 差值）、内存占用率（GlobalMemoryStatusEx）、\n"
					"磁盘占用率（GetDiskFreeSpaceEx 读 D:）。纵轴 0-100，横向按秒推进。\n"
					"按钮：暂停 / 清空 / 关闭；图例区分 CPU、内存、磁盘三条线。"},
	{"系统信息", "系统信息（命令 235）\n\n"
				   "读取并显示：处理器型号、物理内存总量与可用量（含已用百分比）、D 盘总量与可用量、\n"
				   "资源审计（GDI 对象 / USER 对象 / 内核句柄 / 私有内存）：反复开关窗口后这两行应保持稳定，\n"
				   "数字持续线性上涨就说明有资源没释放。\n"
				   "窗口状态：所有窗口的状态对象都登记在同一张表里，这里显示存活数量与种类，\n"
				   "数量应当等于仍开着的带状态窗口个数，多出来就是有窗口没销账。\n"
				   "显示适配器、Windows 版本与 Build、屏幕分辨率与 DPI 缩放。\n"
				   "数据在窗口打开时刷新一次，关掉再开可看到最新值。"},
	{"声音方案", "声音方案（菜单命令 343）\n\n"
				   "12 个系统事件各自配一个 WAV：启动 Windows、退出 Windows、错误提示、警告、信息、\n"
				   "菜单弹出、最小化、最大化、还原窗口、打开文件、保存文件、关闭窗口。\n"
				   "映射写进 WIN.INI 的 [sounds] 段，一行一个「事件=WAV 路径」。\n"
				   "按钮：浏览 WAV…、播放、清除、测试全部、保存、关闭。"},
	{"光标方案", "光标方案（控制面板 → 光标页）\n\n"
				   "可分别指定三种角色的 .CUR 文件：箭头（正常选择）、文本插入（I 形）、忙碌（等待）。\n"
				   "只改本程序自己的窗口类（RegisterClass 时用 g_curArrow 等），\n"
				   "不会调用 SetSystemCursor 去动整个系统的鼠标指针。\n"
				   "配置存在 WIN.INI 的 [cursors] 段，启动时自动应用。"},
	{"字体安装", "字体安装（菜单命令 346）\n\n"
				   "把 .ttf/.otf/.ttc/.fon 从 D:\\win3.1\\Fonts 目录安装给本程序：AddFontResourceEx 注册后\n"
				   "广播 WM_FONTCHANGE，字体立刻出现在字体下拉与字体查看器里。\n\n"
				   "列表按字体族分组显示（#22）：程序自己解析 TTF/OTF/TTC 的 name 表，取 nameID 1（族名）\n"
				   "和 nameID 2（字重），所以同一个族的多个文件会排在一起，上面插一行「── 族名 ──」标题。\n"
				   "文件行格式：文件名  字节数  类型  [字重]，状态栏显示「已安装字体文件 N 个 / M 个族」。\n"
				   "TTC 会读 ttcf 头把里面的多个子字体都列出来；带 name 表但读不出族名的老式 .FON 会\n"
				   "标注「读不出族名：位图字体或不带 name 表」。选中「── 族名 ──」标题行时删除按钮会拦一下。\n\n"
				   "按钮：安装字体文件…、删除选中（RemoveFontResourceEx）、刷新、打开字体目录、关闭。\n"
				   "只对本程序生效，不会把字体装进 Windows 系统字体目录。"},
	{"字体查看器", "字体查看器（命令 238）\n\n"
				   "顶部字体下拉（EnumFontFamilies 枚举本机字体）、字号输入框、示例文本框，\n"
				   "示例文本用当前字体与字号实时绘制。\n"
				   "下面按 Unicode 码点顺序铺 28px 字符网格，逐字用 GetGlyphIndicesW 判断该字体是否缺字形，\n"
				   "缺字形的格子留白，不会画成问号。"},
	{"Dr.Watson", "Dr.Watson（菜单命令 345）\n\n"
				  "未处理异常记录器：捕获异常后把机器信息、模块列表、异常地址与栈回溯写进\n"
				  "D:\\win3.1\\DRWATSON.LOG（追加写，保留历史崩溃）。\n"
				  "按钮：刷新报告、模拟一次未处理异常、清空日志、关闭。\n\n"
				  "注意：「模拟一次未处理异常」是真的抛一个 0xE0000001 未处理异常，\n"
				  "会写日志、弹出 4 秒的 Dr.Watson 报告窗口，然后进程退出（整个桌面关闭）。\n"
				  "想验证恢复机制时用它正合适：崩溃后重启，会自动提示从 RECOVER 快照恢复文档。"},
	{"游戏统计", "游戏统计（菜单命令 347）\n\n"
				   "读 WIN.INI 里 [Games] / [Wins] / [Best0..] 三组统计（纸牌、扫雷、黑白棋各自累计）：\n"
				   "玩的局数、赢的局数、最佳成绩。\n"
				   "按钮：刷新、清除全部记录、关闭；清除会把三组计数归零。"},
	{"PIF 编辑器", "PIF 编辑器（命令 236）\n\n"
				   "为外部程序写一个 .PIF：程序名、启动目录、内存需求 KB、快捷键、是否全屏。\n"
				   "保存格式是文本「WIN31PIF 1」+ 键值（默认 D:\\win3.1\\notepad.exe.PIF）；\n"
				   "「按 PIF 启动」用 CreateProcessA 按这些参数把程序拉起来。"},
	{"对象包装器", "对象包装器（命令 237）\n\n"
				   "选一个文件 + 写图标说明，生成 .PKG（文本「WIN31PKG 1」+ Target / Label）。\n"
				   "「打开被包装文件」解析 Target 后 ShellExecute 打开它，相当于给文件做了一个快捷方式。"},
	{"自动保存与恢复", "自动保存与恢复\n\n"
						"桌面每 30 秒把打开文档的快照写进 D:\\win3.1\\RECOVER（INDEX.TXT 记有哪些文档，\n"
						"AUTOSAVE.LOG 记每次保存，各文档另存 NOTEPAD_0.TXT 之类）。\n"
						"正常退出会写 CLEAN.TXT 标记干净退出；如果上次是被杀进程或崩溃，\n"
						"下次启动会弹「Windows 3.1 - 自动保存恢复」对话框，选「是」就按快照恢复文档并打开它们。\n"
						"命令行加 /reset 可以跳过恢复、清空快照重新开始。"},
	{"界面语言 / 多语言", "界面语言与多语言\n\n桌面菜单栏已整表翻译：文件 / 应用程序 / 选项 / 网络共享 / 帮助 五个菜单里的每一条（运行、退出、各程序项、壁纸、屏幕保护、共享开关、窗口排列、注册表编辑器、关于…）都有中 / 英 / 日三份文案，改语言后立即重画菜单栏。\n窗口标题也会跟着翻（#26）：主窗口与各应用窗口先按窗口类名换掉前缀，后面挂的「- 文件名」原样保留；对话框标题按标题文本查表替换，覆盖运行 / 关于 / 控制面板各页 / 格式化磁盘 / 页面设置 / 字体管理器 / 插件管理器 / 脚本播放器等约 45 条。切换语言后新弹出的对话框由 2 秒定时器（WM_TIMER 9200）补翻，不用关掉重开。\n限制：各应用窗口自己的菜单（记事本的文件/编辑、画图的工具菜单等）不跟随切换，仍是中文——它们各自建菜单时写死了中文。\n切换入口：桌面右键 → 选项 → 语言，或命令行 /lang:en。选中文 / English / 日本語 三档。\n实现方式：ApplyLanguage 里带一张 (命令号, 中文, English, 日本語) 的静态映射表，遍历桌面菜单栏的每个子菜单，用 GetMenuItemID 命中就 ModifyMenu 改名；「最近打开」是 popup（ID=0），单独按 g_hRecentMenu 定位后改名。\n\n"},
	{"命令行参数", "命令行参数\n\n"
					"  Win31Desktop.exe                      正常启动\n"
					"  Win31Desktop.exe /open:D:\\a.txt      用关联程序打开文件；已有实例时转发给它（不新起窗口）\n"
					"  Win31Desktop.exe /saver               直接进入屏幕保护\n"
					"  Win31Desktop.exe /reset               忽略上次未正常退出，清空恢复快照后启动\n\n"
					"转发靠 OPENREQ.TXT + 自定义消息完成，日志写在 D:\\win3.1\\BOOT.LOG。"},
	{"局域网共享", "局域网共享\n\n"
				   "菜单「网络共享」把整个桌面实时共享到浏览器：程序起一个只读/可操作的 Web 服务，\n"
				   "网页里逐帧显示桌面，并支持用鼠标点击、键盘输入反过来操作这台机器。\n"
				   "网页工具栏：适应宽度、放大 +、缩小 -、键盘（唤起软键盘输入）、声音：开/关、重连、全屏。\n\n"
				   "IP 和端口都是运行时算的（本机网卡 + 可用端口，端口也可在 WIN.INI 的 [share] Port= 指定），\n"
				   "不写死地址，DHCP 换了 IP 会自动更新访问链接。\n"
				   "共享对话框里显示当前地址；点「停止共享」关闭服务。"},
	{"Print Screen 与 Alt+Tab", "Print Screen 与 Alt+Tab\n\n"
								"Print Screen：由 WH_KEYBOARD_LL 键盘钩子直接处理，抓取整个桌面存成\n"
								"D:\\win3.1\\SCREEN\\SCR_001.BMP（24 位），同时 BitBlt 一份进剪贴板 CF_BITMAP，\n"
								"并响一声提示。文件名固定，每次覆盖，所以目录里文件数不会增加。\n\n"
								"Alt+Tab：按住 Alt 反复按 Tab 在缩略图面板里前进，松开 Alt 切到选中窗口。\n"
								"缩略图用 PrintWindow 抓 200×140，4 列排布，当前项有青色高亮框，也可以直接点缩略图切换。"},
	{"Windows 版本 / 关于", "Windows 版本与关于（命令 300 / 301）\n\n彩蛋：在「关于」窗口里点左上角标题区域，会开始滚屏字幕（21 行制作名单，每 40 毫秒上移 5 像素，滚到底自动停）；再点一下暂停，第三下继续。\n\n"
							"「Windows 版本」显示版本号、版权信息、内存与系统模式；\n"
							"「关于」显示本模拟器的说明与作者信息。两个窗口都可以从程序管理器主群组里打开。"},
	{"拼音输入法", "拼音输入法（#25，选项菜单 406 / Ctrl+Space）\n\n"
				   "程序自带一套拼音输入法，不调用系统 IME，也不改系统输入法设置。\n\n"
				   "开关：桌面菜单「选项 → 拼音输入法（Ctrl+Space）」，或程序管理器「附件 → 拼音输入法」，\n"
				   "或任意窗口里按 Ctrl+Space。开关状态记在 WIN.INI 的 [ime] On= 里，下次启动沿用。\n\n"
				   "用法（焦点在记事本 / 写字板 / 帮助搜索框这类编辑框里时）：\n"
				   "  1. 直接敲拼音字母，例如 nihao，光标下方弹出候选条；\n"
				   "  2. 空格 或 回车 选第一个候选，数字 1–9 选第几个，退格删一个字母，Esc 取消本次输入；\n"
				   "  3. 选中的字/词以 GBK 字节直接写进当前编辑框（EM_REPLACESEL），可以接着打下一个。\n\n"
				   "词组：内置约 170 个常用两字词，拼音连写就出词。例如 nihao → 你好、women → 我们、\n"
				   "zhongguo → 中国、xiexie → 谢谢、shurufa → 输入法。打 zhongg 这种半截也会给「中国」这种前缀词。\n"
				   "候选排序规则：先整词，再按使用次数从高到低排列单字（就是「调频」）。\n\n"
				   "联想：一个字/词上屏后，如果联想表里有它，候选条会自动变成「联想 : 1.好 2.们 …」，\n"
				   "按数字直接接下一个词，空格取第一个，Esc 或随便敲个字母就退出联想回到拼音。\n"
				   "例：打 ni 选「你」→ 候选条变「联想 : 1.好 2.们 3.的」→ 按 1 就连成「你好」。\n\n"
				   "调频：每次上屏都给这个词加一次计数，记在 D:\\win3.1\\PINYIN.FRQ（GBK 文本，\n"
				   "一行一个「拼音|词<TAB>次数」）。用得多的词会自动排到候选条前面，删掉这个文件就复位。\n\n"
				   "实现：WH_KEYBOARD_LL 键盘钩子在按键进入编辑框之前先截获，只在本程序是前台、\n"
				   "且焦点确实是 Edit / RichEdit 控件时才生效；Ctrl / Alt 组合键不拦，所以快捷方式不受影响。\n"
				   "音节表（g_pyTab，约 410 个音节）与词组表（g_pyWords）、联想表（g_pyAssoc）都编译进 exe。\n\n"
				   "限制（如实说明）：\n"
				   "  · 词组是内置的固定表，不能自己加词、不能整句输入、没有云联想；\n"
				   "  · 联想只按「上一个字/词」找，不做上下文语义判断；\n"
				   "  · 候选条是自绘的小弹窗，不是系统 IME 的候选窗，不受系统输入法框架管理；\n"
				   "  · 只对 Edit / RichEdit 控件生效，画图、终端这类自绘字符区不接输入法。"},
	{"插件管理器（DLL）", "插件管理器（#38，选项菜单 407 / 系统工具组）\n\n"
						"把 .DLL 放进 D:\\win3.1\\PLUGINS\\，点「重新扫描」或重开本窗口就会全部加载。\n\n"
						"插件需要导出三个 C 名字的函数（__declspec(dllexport) 或 .def 均可）：\n"
						"  const char* Win31PluginName(void);   显示名，可省，省了就用文件名\n"
						"  int         Win31PluginInit(void);   加载时调用一次，返回值当版本号显示\n"
						"  void        Win31PluginRun(HWND owner);  点「运行选中插件」时调用，owner 是桌面窗口\n\n"
						"两个可选导出（有就用，没有也不报错）：\n"
						"  void Win31PluginSetHost(const Win31HostApi* api);  加载后立刻把宿主回调表推给插件\n"
						"  void Win31PluginAbout(HWND owner);   点「关于插件」时调用，做插件自己的关于框\n\n"
						"Win31HostApi（按顺序，都是 __cdecl）：\n"
						"  int size;                                  结构体大小，先判这个再取字段\n"
						"  void (*Toast)(const char* text, int ms);   右下角气泡\n"
						"  void (*Log)(const char* text);             写 D:\\win3.1\\PLUGINS.LOG\n"
						"  int  (*IniGet)(const char* sec, const char* key, int def);  读 WIN.INI\n"
						"  HWND desktop;                              桌面窗口，可以当父窗口用\n"
						"  const char* version;                       宿主版本，例如 3.1.0.115\n\n"
						"列表里每行显示「名字 (v版本) 路径」；加载失败的会显示 [失败] 和原因（缺导出、位数不对等）。\n"
						"「运行选中插件」双击列表项也可以；「关于插件」在插件没导出 About 时显示基本信息兜底。\n"
						"每次加载/运行都追加到 D:\\win3.1\\PLUGINS.LOG，日志里会写宿主回调是否注入成功。\n"
						"自带示例 D:\\win3.1\\PLUGINS\\HELLO.DLL（源码在包的 PLUGINS\\SRC\\hello_plugin.c），\n"
						"它用上了 SetHost 和 About，可以直接拿它当模板改。\n\n"
						"限制：只认 32/64 位与本体一致、且用 C 名字导出的 DLL；不支持插件之间互相调用，\n"
						"也不做签名校验——只加载你自己放进这个目录的东西。"},
	{"脚本播放器（W31S）", "脚本播放器（#40，选项菜单 408 / 系统工具组）\n\n"
						   "脚本是纯文本，放 D:\\win3.1\\SCRIPTS\\*.W31S，一行一条命令，行首 # 或 ; 是注释。\n"
						   "左边选脚本，点「运行选中脚本」（或双击），右边是逐行结果，同时追加到 D:\\win3.1\\SCRIPTS.LOG。\n\n"
						   "支持的命令：\n"
						   "  OPEN 记事本        按程序名启动（程序管理器里有的名字都认）\n"
						   "  CLOSE 记事本       关掉标题里含这个关键字的窗口\n"
						   "  MSG 文本           弹一个确定对话框\n"
						   "  TOAST 文本         右下角气泡提示\n"
						   "  WAIT 500           等待毫秒（上限 10 秒）\n"
						   "  CAPTURE            截屏到 D:\\win3.1\\SCREEN\n"
						   "  SHARE ON / OFF     开关键盘鼠标共享服务\n"
						   "  LANG zh / en / ja  切界面语言\n"
						   "  THEME DARK         套用主题（THEMES 目录里的名字）\n"
						   "  RUN D:\\a.txt       用关联程序打开文件\n"
						   "  INI section key    读 WIN.INI 里的值并打印\n"
						   "  LOG 文本           只写进日志\n\n"
						   "变量与流程（第二版加的）：\n"
						   "  SET name 值        定义变量，例如 SET n 0 / SET who 世界\n"
						   "  ADD name 数字      给变量做整数加，例如 ADD n 1\n"
						   "  $name              任何命令的参数里都能写，运行时替换成变量值（可以拼，如 SET ver $n.0）\n"
						   "  IF 条件 / ELSE / ENDIF   条件支持三种写法：\n"
						   "        IF $n == 3            字符串相等（数字也按字符串比，够用）\n"
						   "        IF $n != 3            不等\n"
						   "        IF EXIST D:\\a.txt     存在；IF NOT EXIST ... 不存在\n"
						   "        IF 后面条件为假时整段跳到 ELSE 或 ENDIF，支持嵌套\n"
						   "  LOOP n / ENDLOOP   循环 n 次（1–1000），可以嵌套；n 也可以是 $变量\n"
						   "  :标签 / GOTO 标签  跳转；:名字 或 LABEL 名字 定义标签，GOTO 跳到标签下一行\n"
						   "  死循环保护：单个脚本最多执行 20000 步，超了就报「循环次数过多」并停下\n\n"
						   "示例见 D:\\win3.1\\SCRIPTS\\DEMO4.W31S（变量/条件/循环/跳转）和 DEMO5.W31S（自检脚本）。\n"
						   "未知命令不会中断脚本，会在日志里记一条「未知命令」，最后统计成功/失败步数。\n"
						   "限制：变量只有字符串一种类型，ADD 只能加整数；没有函数、没有表达式求值；\n"
						   "没有 ELSEIF，多层判断要写嵌套 IF；不能取窗口句柄，也不能读写剪贴板。"},
	{"新增程序与帮助", "新增程序时要做的事（维护约定）\n\n"
					   "本程序的规矩是：任何新加的功能都要同时进两个地方，缺一个都算没做完。\n"
					   "  1. 程序管理器：在 g_pmBuiltins 加一条 PMSpec{分组, 显示名, appType, cmd}，\n"
					   "     并在 PMDefaultGroups 对应分组里加同样一条；老 WIN.INI 会被 PMEnsureBuiltins 自动补齐。\n"
					   "  2. 本帮助：在 HELP_TOPICS 里加一个同名主题，写清入口命令号、按钮与落盘文件。\n\n"
					   "这样从程序管理器点进去的人，按 F1 就能查到这个程序怎么用。"}
};
static const int HELP_TOPIC_COUNT = (int)(sizeof(HELP_TOPICS) / sizeof(HELP_TOPICS[0]));

static std::vector<std::string> g_helpHist;   // 访问过的主题（按时间顺序）
static int g_helpHistPos = -1;
static HMENU g_hHelpHistMenu = NULL;

static void HelpRenderTopic(HWND hWnd, const char* topic) {
	int idx = -1;
	for (int i = 0; i < HELP_TOPIC_COUNT; i++)
		if (strcmp(HELP_TOPICS[i][0], topic) == 0) { idx = i; break; }
	if (idx < 0) idx = 0;
	// 多行 EDIT 控件必须用 CRLF 才会换行
	std::string body = HELP_TOPICS[idx][1];
	std::string crlf;
	for (size_t i = 0; i < body.size(); i++) {
		if (body[i] == '\n') crlf += "\r\n";
		else crlf += body[i];
	}
	SetWindowTextA(GetDlgItem(hWnd, 10), crlf.c_str());
}

static void HelpPushHistory(const char* topic) {
	if (!topic || !topic[0]) return;
	if (g_helpHistPos >= 0 && g_helpHistPos + 1 < (int)g_helpHist.size())
		g_helpHist.erase(g_helpHist.begin() + g_helpHistPos + 1, g_helpHist.end());
	if (!g_helpHist.empty() && g_helpHist.back() == topic) {
		g_helpHistPos = (int)g_helpHist.size() - 1;
		return;
	}
	g_helpHist.push_back(topic);
	if (g_helpHist.size() > 50) g_helpHist.erase(g_helpHist.begin());
	g_helpHistPos = (int)g_helpHist.size() - 1;
}

static void HelpSyncMenu(HWND hWnd) {
	HMENU m = GetMenu(hWnd);
	if (!m) return;
	EnableMenuItem(m, 5, MF_BYCOMMAND | (g_helpHistPos > 0 ? MF_ENABLED : MF_GRAYED));
	bool canF = (g_helpHistPos >= 0 && g_helpHistPos + 1 < (int)g_helpHist.size());
	EnableMenuItem(m, 6, MF_BYCOMMAND | (canF ? MF_ENABLED : MF_GRAYED));
	DrawMenuBar(hWnd);
}

void HelpShowTopic(HWND hWnd, const char* topic) {
	HelpPushHistory(topic);
	HelpRenderTopic(hWnd, topic);
	HelpSyncMenu(hWnd);
}

static HWND g_hHelpWnd = NULL;

void OpenHelpWindow(HWND owner, const char* topic) {
	if (g_hHelpWnd && IsWindow(g_hHelpWnd)) {
		ShowWindow(g_hHelpWnd, SW_SHOW);
		SetForegroundWindow(g_hHelpWnd);
		HelpShowTopic(g_hHelpWnd, topic && topic[0] ? topic : "总览");
		return;
	}
	CreateApplication(APP_HELP, owner, 120, 80, 620, 470);
	if (g_hHelpWnd) HelpShowTopic(g_hHelpWnd, topic && topic[0] ? topic : "总览");
}

LRESULT CALLBACK HelpWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	static HWND hTree = NULL, hView = NULL, hSearch = NULL;
	switch (msg) {
		case WM_CREATE: {
			HMENU m = CreateMenu();
			HMENU h = CreatePopupMenu();
			AppendMenuA(h, MF_STRING, 1, "总览(&O)");
			AppendMenuA(h, MF_SEPARATOR, 0, NULL);
			AppendMenuA(h, MF_STRING, 5, "后退(&B)");
			AppendMenuA(h, MF_STRING, 6, "前进(&F)");
			g_hHelpHistMenu = CreatePopupMenu();
			AppendMenuA(h, MF_POPUP, (UINT_PTR)g_hHelpHistMenu, "历史(&H)");
			AppendMenuA(h, MF_STRING, 8, "打印(&P)...");
			AppendMenuA(h, MF_SEPARATOR, 0, NULL);
			AppendMenuA(h, MF_STRING, 2, "退出");
			AppendMenu(m, MF_POPUP, (UINT_PTR)h, "帮助(&H)");
			SetMenu(hWnd, m);
			
			CtrlStatic(hWnd, "目录", 10, 8, 60, 20, 100);
			hTree = CreateWindowA("SysTreeView32", "", WS_CHILD | WS_VISIBLE | WS_BORDER | TVS_HASBUTTONS |
								  TVS_HASLINES | TVS_LINESATROOT | TVS_SHOWSELALWAYS,
								  10, 30, 222, 378, hWnd, (HMENU)1, g_hInst, NULL);
			SendMessageA(hTree, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			TVINSERTSTRUCTA tv = {};
			tv.hParent = TVI_ROOT;
			tv.hInsertAfter = TVI_LAST;
			tv.item.mask = TVIF_TEXT | TVIF_PARAM;
			tv.item.pszText = (LPSTR)"Windows 3.1 帮助";
			tv.item.lParam = 0;
			HTREEITEM root = (HTREEITEM)SendMessageA(hTree, TVM_INSERTITEM, 0, (LPARAM)&tv);
			for (int i = 0; i < HELP_TOPIC_COUNT; i++) {
				TVINSERTSTRUCTA it = {};
				it.hParent = root;
				it.hInsertAfter = TVI_LAST;
				it.item.mask = TVIF_TEXT | TVIF_PARAM;
				it.item.pszText = (LPSTR)HELP_TOPICS[i][0];
				it.item.lParam = i;
				SendMessageA(hTree, TVM_INSERTITEM, 0, (LPARAM)&it);
			}
			SendMessageA(hTree, TVM_EXPAND, TVE_EXPAND, (LPARAM)root);
			
			hView = CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_MULTILINE |
								  ES_READONLY | WS_VSCROLL, 240, 30, 452, 378, hWnd, (HMENU)10, g_hInst, NULL);
			SendMessageA(hView, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			
			hSearch = CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
									10, 420, 200, 24, hWnd, (HMENU)11, g_hInst, NULL);
			SendMessageA(hSearch, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			CtrlButton(hWnd, "搜索", 218, 418, 80, 26, 3);
			CtrlButton(hWnd, "关闭", 614, 418, 80, 26, 4);
			g_hHelpWnd = hWnd;
			break;
		}
		case WM_NOTIFY: {
			LPNMHDR nh = (LPNMHDR)lParam;
			if (nh->idFrom == 1 && nh->code == TVN_SELCHANGED) {
				LPNMTREEVIEWA nv = (LPNMTREEVIEWA)lParam;
				int idx = (int)nv->itemNew.lParam;
				if (idx >= 0 && idx < HELP_TOPIC_COUNT) HelpShowTopic(hWnd, HELP_TOPICS[idx][0]);
			}
			return 0;
		}
		case WM_INITMENUPOPUP: {
			HMENU sm = (HMENU)wParam;
			if (sm && sm == g_hHelpHistMenu) {
				while (GetMenuItemCount(sm) > 0) DeleteMenu(sm, 0, MF_BYPOSITION);
				if (g_helpHist.empty()) {
					AppendMenuA(sm, MF_STRING | MF_GRAYED, 0, "（还没有历史记录）");
				} else {
					int shown = 0;
					for (int i = (int)g_helpHist.size() - 1; i >= 0 && shown < 12; i--, shown++) {
						char item[200];
						sprintf(item, "%s%s", (i == g_helpHistPos ? "√ " : "  "), g_helpHist[i].c_str());
						AppendMenuA(sm, MF_STRING, 2000 + i, item);
					}
				}
			}
			return 0;
		}
		case WM_COMMAND: {
			int id = LOWORD(wParam);
			if (id == 1) {
				HelpShowTopic(hWnd, "总览");
			} else if (id == 5 || id == 6) {
				int np = g_helpHistPos + (id == 5 ? -1 : 1);
				if (np >= 0 && np < (int)g_helpHist.size()) {
					g_helpHistPos = np;
					HelpRenderTopic(hWnd, g_helpHist[np].c_str());
					HelpSyncMenu(hWnd);
				}
			} else if (id == 8) {
				HWND v = GetDlgItem(hWnd, 10);
				int len = GetWindowTextLengthA(v);
				std::vector<char> body(len + 1, 0);
				if (len > 0) GetWindowTextA(v, body.data(), len + 1);
				if (len > 0) PrintDocToPrn(hWnd, "帮助", body.data(), "");
			} else if (id >= 2000) {
				int hi = id - 2000;
				if (hi >= 0 && hi < (int)g_helpHist.size()) {
					g_helpHistPos = hi;
					HelpRenderTopic(hWnd, g_helpHist[hi].c_str());
					HelpSyncMenu(hWnd);
				}
			} else if (id == 2 || id == 4) {
				DestroyWindow(hWnd);
			} else if (id == 3) {
				char kw[128] = "";
				GetWindowTextA(hSearch, kw, sizeof(kw));
				if (!kw[0]) break;
				int found = -1;
				// 先匹配主题名，再退回正文，避免命中正文里顺带提到的词
				for (int i = 0; i < HELP_TOPIC_COUNT && found < 0; i++)
					if (strstr(HELP_TOPICS[i][0], kw)) found = i;
				for (int i = 0; i < HELP_TOPIC_COUNT && found < 0; i++)
					if (strstr(HELP_TOPICS[i][1], kw)) found = i;
				if (found < 0) {
					MessageBoxA(hWnd, "没有找到匹配的主题。", "帮助搜索", MB_OK | MB_ICONINFORMATION);
				} else {
					HelpShowTopic(hWnd, HELP_TOPICS[found][0]);
					// 同步选中树里的对应项
					HTREEITEM root = (HTREEITEM)SendMessageA(hTree, TVM_GETNEXTITEM, TVGN_ROOT, 0);
					HTREEITEM child = (HTREEITEM)SendMessageA(hTree, TVM_GETNEXTITEM, TVGN_CHILD, (LPARAM)root);
					while (child) {
						TVITEMA ti = {};
						ti.mask = TVIF_PARAM;
						ti.hItem = child;
						SendMessageA(hTree, TVM_GETITEM, 0, (LPARAM)&ti);
						if ((int)ti.lParam == found) {
							SendMessageA(hTree, TVM_SELECTITEM, TVGN_CARET, (LPARAM)child);
							break;
						}
						child = (HTREEITEM)SendMessageA(hTree, TVM_GETNEXTITEM, TVGN_NEXT, (LPARAM)child);
					}
				}
			}
			break;
		}
		case WM_SIZE: {
			if (hTree) {
				RECT cr;
				GetClientRect(hWnd, &cr);
				MoveWindow(hTree, 10, 30, 170, cr.bottom - 90, TRUE);
				MoveWindow(hView, 190, 30, cr.right - 205, cr.bottom - 90, TRUE);
				MoveWindow(hSearch, 10, cr.bottom - 50, 230, 24, TRUE);
				MoveWindow(GetDlgItem(hWnd, 3), 250, cr.bottom - 52, 80, 26, TRUE);
				MoveWindow(GetDlgItem(hWnd, 4), cr.right - 90, cr.bottom - 52, 80, 26, TRUE);
			}
			return 0;
		}
		case WM_DESTROY:
			g_hHelpWnd = NULL;
			break;
		default:
			return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// ======================== SysEdit 系统配置编辑器 ========================
static const char* SYSEDIT_FILES[4] = {
	"D:\\win3.1\\AUTOEXEC.BAT", "D:\\win3.1\\CONFIG.SYS",
	"D:\\win3.1\\WIN.INI", "D:\\win3.1\\SYSTEM.INI"
};
static const char* SYSEDIT_LABELS[4] = {"AUTOEXEC.BAT", "CONFIG.SYS", "WIN.INI", "SYSTEM.INI"};

static void SysEditLoadAll(HWND hWnd) {
	for (int i = 0; i < 4; i++) {
		std::string text = ReadTextFileAuto(SYSEDIT_FILES[i]);
		SetWindowTextA(GetDlgItem(hWnd, 100 + i), text.c_str());
	}
}

static int g_seActive = 0;
static HWND g_seTab = NULL;

LRESULT CALLBACK SysEditWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE: {
			HMENU m = CreateMenu();
			HMENU f = CreatePopupMenu();
			AppendMenuA(f, MF_STRING, 1, "重新载入");
			AppendMenuA(f, MF_STRING, 2, "保存全部");
			AppendMenuA(f, MF_SEPARATOR, 0, NULL);
			AppendMenuA(f, MF_STRING, 3, "退出");
			AppendMenu(m, MF_POPUP, (UINT_PTR)f, "文件(&F)");
			SetMenu(hWnd, m);
			// 多文档：4 个系统文件做成标签页，同一时间只显示当前页
			g_seTab = CreateWindowExA(0, "SysTabControl32", "",
									  WS_CHILD | WS_VISIBLE | TCS_FOCUSNEVER | TCS_HOTTRACK,
									  0, 0, 100, 28, hWnd, (HMENU)300, g_hInst, NULL);
			SendMessageA(g_seTab, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			for (int i = 0; i < 4; i++) {
				TCITEMA it = {};
				it.mask = TCIF_TEXT;
				it.pszText = (LPSTR)SYSEDIT_LABELS[i];
				SendMessageA(g_seTab, TCM_INSERTITEM, (WPARAM)i, (LPARAM)&it);
				CreateWindowA("EDIT", "", WS_CHILD | WS_BORDER | ES_MULTILINE |
							  WS_VSCROLL | ES_AUTOVSCROLL | WS_HSCROLL | ES_AUTOHSCROLL,
							  0, 30, 300, 200, hWnd, (HMENU)(INT_PTR)(100 + i), g_hInst, NULL);
				SendMessageA(GetDlgItem(hWnd, 100 + i), WM_SETFONT,
							 (WPARAM)GetCachedFont(14, FW_NORMAL, false, "Consolas"), TRUE);
			}
			g_seActive = 0;
			SendMessageA(g_seTab, TCM_SETCURSEL, 0, 0);
			SysEditLoadAll(hWnd);
			RECT cr;
			GetClientRect(hWnd, &cr);
			MoveWindow(g_seTab, 0, 0, cr.right, 28, TRUE);
			for (int i = 0; i < 4; i++) {
				MoveWindow(GetDlgItem(hWnd, 100 + i), 0, 28, cr.right, cr.bottom - 28, TRUE);
				ShowWindow(GetDlgItem(hWnd, 100 + i), i == 0 ? SW_SHOW : SW_HIDE);
			}
			break;
		}
		case WM_NOTIFY: {
			LPNMHDR nh = (LPNMHDR)lParam;
			if (nh && nh->hwndFrom == g_seTab && nh->code == TCN_SELCHANGE) {
				int idx = (int)SendMessageA(g_seTab, TCM_GETCURSEL, 0, 0);
				if (idx >= 0 && idx < 4) {
					g_seActive = idx;
					for (int i = 0; i < 4; i++)
						ShowWindow(GetDlgItem(hWnd, 100 + i), i == idx ? SW_SHOW : SW_HIDE);
					SetFocus(GetDlgItem(hWnd, 100 + idx));
				}
			}
			break;
		}
		case WM_SIZE: {
			RECT cr;
			GetClientRect(hWnd, &cr);
			MoveWindow(g_seTab, 0, 0, cr.right, 28, TRUE);
			for (int i = 0; i < 4; i++)
				MoveWindow(GetDlgItem(hWnd, 100 + i), 0, 28, cr.right, cr.bottom - 28, TRUE);
			return 0;
		}
		case WM_COMMAND: {
			int id = LOWORD(wParam);
			if (id == 1) {
				SysEditLoadAll(hWnd);
				MessageBoxA(hWnd, "已重新载入四个系统文件。", "SysEdit", MB_OK);
			} else if (id == 2) {
				for (int i = 0; i < 4; i++) {
					int len = GetWindowTextLengthA(GetDlgItem(hWnd, 100 + i)) + 1;
					char* buf = new char[len + 1];
					GetWindowTextA(GetDlgItem(hWnd, 100 + i), buf, len);
					FILE* fp = fopen(SYSEDIT_FILES[i], "wb");
					if (fp) {
						fputs(buf, fp);
						fclose(fp);
					}
					delete[] buf;
				}
				MessageBoxA(hWnd, "四个文件已保存。", "SysEdit", MB_OK | MB_ICONINFORMATION);
			} else if (id == 3) {
				DestroyWindow(hWnd);
			}
			break;
		}
		default:
			return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// ======================== 统一快捷键分发 ========================
void HandleGlobalHotkey(MSG* msg) {
	if (msg->message != WM_KEYDOWN) return;
	HWND fg = GetForegroundWindow();
	if (!fg) return;
	DWORD pid = 0;
	GetWindowThreadProcessId(fg, &pid);
	if (pid != GetCurrentProcessId()) return;
	
	char cls[64] = "";
	GetClassNameA(fg, cls, sizeof(cls));
	
	if (msg->wParam == VK_F1) {
		const char* topic = "总览";
		if (!strcmp(cls, "Win31FileMan")) topic = "文件管理器";
		else if (!strcmp(cls, "Win31Notepad")) topic = "记事本";
		else if (!strcmp(cls, "Win31Write")) topic = "写字板";
		else if (!strcmp(cls, "Win31Paint")) topic = "画图";
		else if (!strcmp(cls, "Win31Control")) topic = "控制面板";
		else if (!strcmp(cls, "Win31Reversi")) topic = "黑白棋";
		else if (!strcmp(cls, "Win31ProgMan")) topic = "程序管理器";
		OpenHelpWindow(fg, topic);
		return;
	}
	
	if (!(GetKeyState(VK_CONTROL) & 0x8000)) return;
	
	int base = 0;
	if (!strcmp(cls, "Win31CppEdit") || !strcmp(cls, "Win31PyEdit")) base = 100;
	else if (!strcmp(cls, "Win31Notepad")) base = 1001;
	else if (!strcmp(cls, "Win31Write")) base = 1001;
	else if (!strcmp(cls, "Win31Paint")) base = 1001;
	
	if (base) {
		if (msg->wParam == 'N') { PostMessageA(fg, WM_COMMAND, base, 0); return; }
		if (msg->wParam == 'O') { PostMessageA(fg, WM_COMMAND, base + 1, 0); return; }
		if (msg->wParam == 'S') { PostMessageA(fg, WM_COMMAND, base + 2, 0); return; }
	}
	if (msg->wParam == 'F' && !strcmp(cls, "Win31Notepad")) {
		PostMessageA(fg, WM_COMMAND, 2007, 0);
		return;
	}
}

// ---- 低级键盘钩子：Windows 自己吃掉了 Ctrl+Esc（开始菜单）和 Win+L（锁屏），
//      RegisterHotKey 拿不到，只能在这一层拦；只在本程序是前台时拦截，不影响系统 -
static HHOOK g_hKbHook = NULL;
// ======================== Print Screen 截图 ========================
static void CaptureDesktopShot(void) {
	RECT r;
	GetWindowRect(g_hDesktop, &r);
	int w = r.right - r.left, h = r.bottom - r.top;
	if (w <= 0 || h <= 0) return;

	HDC hdc = GetWindowDC(g_hDesktop);
	HDC mem = CreateCompatibleDC(hdc);
	HBITMAP bmp = CreateCompatibleBitmap(hdc, w, h);
	HBITMAP old = (HBITMAP)SelectObject(mem, bmp);
	{ HDC sdc = GetDC(NULL); BitBlt(mem, 0, 0, w, h, sdc, r.left, r.top, SRCCOPY); ReleaseDC(NULL, sdc); }   // 直接抓屏幕（PrintWindow 对桌面常返回空）
	SelectObject(mem, old);

	// 存 BMP
	CreateDirectoryA("D:\\win3.1\\SCREEN", NULL);
	static int seq = 0;
	seq++;
	char path[MAX_PATH];
	sprintf(path, "D:\\win3.1\\SCREEN\\SCR_%03d.BMP", seq);

	BITMAPINFOHEADER ih;
	memset(&ih, 0, sizeof(ih));
	ih.biSize = sizeof(BITMAPINFOHEADER);
	ih.biWidth = w; ih.biHeight = h; ih.biPlanes = 1; ih.biBitCount = 24;
	ih.biCompression = BI_RGB;
	int stride = ((w * 3 + 3) / 4) * 4;
	void* bits = malloc(stride * h);
	GetDIBits(mem, bmp, 0, h, bits, (BITMAPINFO*)&ih, DIB_RGB_COLORS);

	FILE* f = fopen(path, "wb");
	if (f) {
		BITMAPFILEHEADER fh;
		memset(&fh, 0, sizeof(fh));
		fh.bfType = 0x4D42;
		fh.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
		fh.bfSize = fh.bfOffBits + stride * h;
		fwrite(&fh, sizeof(fh), 1, f);
		fwrite(&ih, sizeof(ih), 1, f);
		fwrite(bits, stride * h, 1, f);
		fclose(f);
	}
	free(bits);

	// 进剪贴板
	if (OpenClipboard(g_hDesktop)) {
		EmptyClipboard();
		HBITMAP cbmp = CreateCompatibleBitmap(hdc, w, h);
		HDC cdc = CreateCompatibleDC(hdc);
		HBITMAP cold = (HBITMAP)SelectObject(cdc, cbmp);
		BitBlt(cdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
		SelectObject(cdc, cold);
		DeleteDC(cdc);
		SetClipboardData(CF_BITMAP, cbmp);
		CloseClipboard();
	}

	DeleteObject(bmp);
	DeleteDC(mem);
	ReleaseDC(g_hDesktop, hdc);
	MessageBeep(MB_OK);
}

static void DeskContextMenu(HWND owner, int x, int y) {
	HMENU m = CreatePopupMenu();
	AppendMenuA(m, MF_STRING, 5001, "刷新(&R)");
	AppendMenuA(m, MF_STRING, 5002, "新建文件夹(&F)");
	AppendMenuA(m, MF_STRING, 5003, "新建文本文档(&T)");
	AppendMenuA(m, MF_STRING, 5014, "新建快捷方式(&C)…");
	AppendMenuA(m, MF_SEPARATOR, 0, NULL);
	AppendMenuA(m, MF_STRING, 5004, "属性（控制面板）(&P)");
	AppendMenuA(m, MF_SEPARATOR, 0, NULL);
	AppendMenuA(m, MF_STRING, 5010, "按名称排列图标(&N)");
	AppendMenuA(m, MF_STRING, 5011, "按类型排列图标(&T)");
	AppendMenuA(m, MF_STRING, 5012, "按大小排列图标(&S)");
	AppendMenuA(m, MF_STRING, 5013, "自动排列(&A)");
	if (g_deskMenuLink >= 0 && g_deskMenuLink < (int)g_deskLinks.size()) {
		AppendMenuA(m, MF_SEPARATOR, 0, NULL);
		AppendMenuA(m, MF_STRING, 5020, "打开快捷方式(&O)");
		AppendMenuA(m, MF_STRING, 5021, "删除快捷方式(&D)");
	}
	if (!owner) owner = g_hDesktop;
	SetForegroundWindow(owner);
	if (x < 0 || y < 0) { POINT p; GetCursorPos(&p); x = p.x; y = p.y; }
	TrackPopupMenu(m, TPM_LEFTALIGN | TPM_RIGHTBUTTON, x, y, 0, owner, NULL);
	PostMessageA(owner, WM_NULL, 0, 0);
	DestroyMenu(m);
}
static HHOOK g_hMsHook2 = NULL;
static LRESULT CALLBACK LowLevelMsProc(int nCode, WPARAM wParam, LPARAM lParam) {
	// 桌面右键菜单只在桌面的 WM_CONTEXTMENU 里弹。
	// 以前这里只要前台是本程序的窗口就 ShowDeskMenuNow()，于是在记事本编辑框里右键
	// 会同时弹桌面菜单和编辑框自己的菜单，还跟窗口自身的一份重复弹。
	// 钩子保留（以后要拦别的鼠标组合用），这里不再做任何事。
	(void)nCode; (void)wParam; (void)lParam;
	return CallNextHookEx(NULL, nCode, wParam, lParam);
}
// #28 键盘布局映射：返回目标虚拟键码（0 表示不映射）
static int KbMapLayout(int vk, int layout) {
	if (vk < 'A' || vk > 'Z') return 0;
	int c = vk - 'A';
	if (layout == 1) {          // Dvorak（字母→字母，暂时不处理标点键）
		static const char dv[26] = {
			'A','X','J','E', 0 ,'U','I','D','C','H',
			'T','N','M','B','R','L', 0 ,'P','O','Y',
			'G','K', 0 ,'Q','F', 0
		};
		char m = dv[c];
		if (m >= 'A' && m <= 'Z') return m;
		return 0;
	}
	if (layout == 2) {          // AZERTY
		if (vk == 'Q') return 'A';
		if (vk == 'A') return 'Q';
		if (vk == 'W') return 'Z';
		if (vk == 'Z') return 'W';
		return 0;
	}
	if (layout == 3) {          // QWERTZ
		if (vk == 'Y') return 'Z';
		if (vk == 'Z') return 'Y';
		return 0;
	}
	return 0;
}

// ======================== #25 内置拼音输入法 ========================
// 自带音节表（常用字），不依赖系统 IME；在低级键盘钩子里拦字母，候选窗选字后
// 用 EM_REPLACESEL 把 GBK 字节直接送进当前编辑框。
struct PinyinEnt { const char* py; const char* ch; };
static const PinyinEnt g_pyTab[] = {
	{"a", "啊阿"}, {"ai", "爱哀"}, {"an", "安按"}, {"ang", "昂"}, {"ao", "奥澳"},
	{"ba", "八把吧"}, {"bai", "白百"}, {"ban", "办半版"}, {"bang", "帮棒"}, {"bao", "包报保"},
	{"bei", "北被背"}, {"ben", "本"}, {"beng", "崩"}, {"bi", "比笔必"}, {"bian", "边变便"},
	{"biao", "表"}, {"bie", "别"}, {"bin", "宾"}, {"bing", "病冰并"}, {"bo", "波播"},
	{"bu", "不部步"}, {"ca", "擦"}, {"cai", "才菜"}, {"can", "参餐"}, {"cang", "仓"},
	{"cao", "草"}, {"ce", "册测"}, {"ceng", "层曾"}, {"cha", "查茶"}, {"chai", "拆"},
	{"chan", "产"}, {"chang", "长常场"}, {"chao", "超朝"}, {"che", "车"}, {"chen", "陈沉"},
	{"cheng", "成城程"}, {"chi", "吃尺持"}, {"chong", "冲重"}, {"chou", "抽愁"}, {"chu", "出初除"},
	{"chuan", "船传"}, {"chuang", "窗创"}, {"chui", "吹"}, {"chun", "春"}, {"ci", "次词此"},
	{"cong", "从"}, {"cu", "粗"}, {"cun", "村存"}, {"cuo", "错"}, {"da", "大打达"},
	{"dai", "代带待"}, {"dan", "单但蛋"}, {"dang", "当党"}, {"dao", "到道倒"}, {"de", "的地得"},
	{"deng", "等灯"}, {"di", "地第低"}, {"dian", "点电店"}, {"diao", "掉"}, {"die", "跌"},
	{"ding", "定顶"}, {"diu", "丢"}, {"dong", "东动冬"}, {"dou", "都斗"}, {"du", "读度独"},
	{"duan", "短段"}, {"dui", "对队"}, {"dun", "顿"}, {"duo", "多朵"}, {"e", "饿鹅"},
	{"en", "恩"}, {"er", "二儿"}, {"fa", "发法罚"}, {"fan", "反饭凡"}, {"fang", "方房放"},
	{"fei", "飞非"}, {"fen", "分份"}, {"feng", "风丰封"}, {"fo", "佛"}, {"fou", "否"},
	{"fu", "父服夫"}, {"ga", "咖"}, {"gai", "改该"}, {"gan", "干感"}, {"gang", "刚港"},
	{"gao", "高告"}, {"ge", "个各歌"}, {"gei", "给"}, {"gen", "跟"}, {"geng", "更"},
	{"gong", "工共公"}, {"gou", "狗够"}, {"gu", "古故顾"}, {"gua", "挂瓜"}, {"guai", "怪"},
	{"guan", "关管"}, {"guang", "光广"}, {"gui", "贵归"}, {"gun", "滚"}, {"guo", "国过果"},
	{"ha", "哈"}, {"hai", "还海"}, {"han", "汉寒"}, {"hang", "行航"}, {"hao", "好号"},
	{"he", "和喝合"}, {"hei", "黑"}, {"hen", "很恨"}, {"heng", "横"}, {"hong", "红宏"},
	{"hou", "后厚"}, {"hu", "户湖护"}, {"hua", "花话化"}, {"huai", "坏怀"}, {"huan", "换欢"},
	{"huang", "黄皇"}, {"hui", "会回灰"}, {"hun", "混婚"}, {"huo", "火活"}, {"ji", "机几记"},
	{"jia", "家加"}, {"jian", "见件间"}, {"jiang", "江讲"}, {"jiao", "叫教"}, {"jie", "接结街"},
	{"jin", "今进金"}, {"jing", "京经静"}, {"jiong", "窘"}, {"jiu", "就九酒"}, {"ju", "局举"},
	{"juan", "卷"}, {"jue", "决绝"}, {"jun", "军均"}, {"ka", "卡"}, {"kai", "开"},
	{"kan", "看"}, {"kang", "康抗"}, {"kao", "考"}, {"ke", "可科课"}, {"ken", "肯"},
	{"kong", "空"}, {"kou", "口"}, {"ku", "苦哭"}, {"kua", "夸"}, {"kuai", "快"},
	{"kuan", "宽"}, {"kuang", "矿"}, {"kui", "亏"}, {"kun", "困"}, {"kuo", "扩"},
	{"la", "拉"}, {"lai", "来"}, {"lan", "蓝兰"}, {"lang", "浪"}, {"lao", "老"},
	{"le", "了乐"}, {"lei", "累类"}, {"leng", "冷"}, {"li", "里理力"}, {"lian", "连脸"},
	{"liang", "两量"}, {"liao", "料"}, {"lie", "列烈"}, {"lin", "林"}, {"ling", "零令"},
	{"liu", "六流"}, {"long", "龙"}, {"lou", "楼"}, {"lu", "路"}, {"lv", "绿旅"},
	{"luan", "乱"}, {"lue", "略"}, {"lun", "论"}, {"luo", "落罗"}, {"ma", "马吗"},
	{"mai", "买卖"}, {"man", "满慢"}, {"mang", "忙"}, {"mao", "毛贸"}, {"me", "么"},
	{"mei", "每美"}, {"men", "们门"}, {"meng", "梦"}, {"mi", "米密"}, {"mian", "面"},
	{"miao", "秒"}, {"mie", "灭"}, {"min", "民"}, {"ming", "名明"}, {"mo", "末模"},
	{"mou", "某"}, {"mu", "目母"}, {"na", "那拿"}, {"nai", "奶"}, {"nan", "南难"},
	{"nao", "脑"}, {"ne", "呢"}, {"nei", "内"}, {"neng", "能"}, {"ni", "你"},
	{"nian", "年念"}, {"niang", "娘"}, {"niao", "鸟"}, {"nie", "捏"}, {"nin", "您"},
	{"ning", "宁"}, {"niu", "牛"}, {"nong", "农"}, {"nv", "女"}, {"nuo", "诺"},
	{"ou", "欧"}, {"pa", "怕爬"}, {"pai", "排派"}, {"pan", "盘判"}, {"pang", "旁"},
	{"pao", "跑炮"}, {"pei", "配"}, {"pen", "盆"}, {"peng", "朋碰"}, {"pi", "皮批"},
	{"pian", "片篇"}, {"piao", "票"}, {"pin", "品"}, {"ping", "平"}, {"po", "破"},
	{"pu", "普"}, {"qi", "其七起"}, {"qia", "恰"}, {"qian", "前钱"}, {"qiang", "强"},
	{"qiao", "桥"}, {"qie", "切且"}, {"qin", "亲"}, {"qing", "清请"}, {"qiong", "穷"},
	{"qiu", "求秋"}, {"qu", "去取"}, {"quan", "全"}, {"que", "却"}, {"qun", "群"},
	{"ran", "然"}, {"rang", "让"}, {"rao", "绕"}, {"re", "热"}, {"ren", "人认"},
	{"reng", "仍"}, {"ri", "日"}, {"rong", "容"}, {"rou", "肉"}, {"ru", "如入"},
	{"ruan", "软"}, {"rui", "瑞"}, {"run", "润"}, {"ruo", "若"}, {"sa", "撒"},
	{"sai", "赛"}, {"san", "三"}, {"sang", "桑"}, {"sao", "扫"}, {"se", "色"},
	{"sen", "森"}, {"sha", "沙"}, {"shai", "晒"}, {"shan", "山"}, {"shang", "上商"},
	{"shao", "少"}, {"she", "设社"}, {"shen", "身深"}, {"sheng", "生声"}, {"shi", "是十事"},
	{"shou", "手受"}, {"shu", "书数"}, {"shua", "刷"}, {"shuai", "帅"}, {"shuang", "双"},
	{"shui", "水"}, {"shun", "顺"}, {"shuo", "说"}, {"si", "四思死"}, {"song", "送松"},
	{"sou", "搜"}, {"su", "素速"}, {"suan", "算"}, {"sui", "虽岁"}, {"sun", "孙"},
	{"suo", "所"}, {"ta", "他她它"}, {"tai", "太台"}, {"tan", "谈"}, {"tang", "堂唐"},
	{"tao", "讨套"}, {"te", "特"}, {"teng", "疼"}, {"ti", "体题"}, {"tian", "天田"},
	{"tiao", "条跳"}, {"tie", "铁"}, {"ting", "听停"}, {"tong", "同通"}, {"tou", "头投"},
	{"tu", "图土"}, {"tuan", "团"}, {"tui", "推腿"}, {"tun", "吞"}, {"tuo", "拖脱"},
	{"wa", "挖娃"}, {"wai", "外"}, {"wan", "完万"}, {"wang", "王往"}, {"wei", "为位"},
	{"wen", "问文"}, {"weng", "翁"}, {"wo", "我"}, {"wu", "无五物"}, {"xi", "西系"},
	{"xia", "下夏"}, {"xian", "先现"}, {"xiang", "想向"}, {"xiao", "小笑"}, {"xie", "写些"},
	{"xin", "新心"}, {"xing", "行性"}, {"xiong", "兄"}, {"xiu", "休修"}, {"xu", "需许"},
	{"xuan", "选"}, {"xue", "学"}, {"xun", "训寻"}, {"ya", "压牙"}, {"yan", "言眼"},
	{"yang", "样阳"}, {"yao", "要药"}, {"ye", "也业"}, {"yi", "一已以"}, {"yin", "因音"},
	{"ying", "应英"}, {"yo", "哟"}, {"yong", "用永"}, {"you", "有又"}, {"yu", "于雨"},
	{"yuan", "元院"}, {"yue", "约月"}, {"yun", "云运"}, {"za", "杂"}, {"zai", "在再"},
	{"zan", "赞"}, {"zang", "脏"}, {"zao", "早造"}, {"ze", "则责"}, {"zei", "贼"},
	{"zen", "怎"}, {"zeng", "增"}, {"zha", "炸"}, {"zhai", "摘窄"}, {"zhan", "战站"},
	{"zhang", "长张"}, {"zhao", "找照"}, {"zhe", "这着"}, {"zhen", "真针"}, {"zheng", "正政"},
	{"zhi", "只知直"}, {"zhong", "中重"}, {"zhou", "周州"}, {"zhu", "主住"}, {"zhua", "抓"},
	{"zhuan", "转专"}, {"zhuang", "装状"}, {"zhui", "追"}, {"zhun", "准"}, {"zhuo", "桌"},
	{"zi", "子自字"}, {"zong", "总"}, {"zou", "走"}, {"zu", "组足"}, {"zuan", "钻"},
	{"zui", "最嘴"}, {"zun", "尊"}, {"zuo", "做作"}
};
static bool g_imeOn = false;
static char g_imeBuf[32] = "";
static char g_imeCand[12][32];          // 候选可能整个词，留够位置
static int g_imeCandKind[12];           // 0 单字 / 1 词组 / 2 联想
static int g_imeCandN = 0;
static HWND g_imeCandWnd = NULL;
static bool g_imeClassReg = false;
static bool g_imeAssocMode = false;     // 联想模式：buf 空，候选是上一个词的后继

// ---- 常用词（两字词为主），拼音连写，不带分隔 ----
struct PyWord { const char* py; const char* word; };
static const PyWord g_pyWords[] = {
	{"nihao", "你好"}, {"women", "我们"}, {"nimen", "你们"}, {"tamen", "他们"},
	{"zhongguo", "中国"}, {"shijie", "世界"}, {"gongzuo", "工作"}, {"shenghuo", "生活"},
	{"xuexi", "学习"}, {"pengyou", "朋友"}, {"laoshi", "老师"}, {"xuesheng", "学生"},
	{"jintian", "今天"}, {"mingtian", "明天"}, {"zuotian", "昨天"}, {"xianzai", "现在"},
	{"shijian", "时间"}, {"difang", "地方"}, {"dongxi", "东西"}, {"wenti", "问题"},
	{"fangfa", "方法"}, {"jiejue", "解决"}, {"kaishi", "开始"}, {"jieshu", "结束"},
	{"xihuan", "喜欢"}, {"zhidao", "知道"}, {"renshi", "认识"}, {"kandao", "看到"},
	{"tingdao", "听到"}, {"faxian", "发现"}, {"gaosu", "告诉"}, {"xiexie", "谢谢"},
	{"zaijian", "再见"}, {"qingwen", "请问"}, {"keyi", "可以"}, {"xuyao", "需要"},
	{"yinggai", "应该"}, {"keneng", "可能"}, {"yiding", "一定"}, {"feichang", "非常"},
	{"tebie", "特别"}, {"zhende", "真的"}, {"haode", "好的"}, {"bushi", "不是"},
	{"meiyou", "没有"}, {"yijing", "已经"}, {"yinyue", "音乐"}, {"dianying", "电影"},
	{"youxi", "游戏"}, {"shouji", "手机"}, {"diannao", "电脑"}, {"wangluo", "网络"},
	{"wenjian", "文件"}, {"wenzi", "文字"}, {"tupian", "图片"}, {"yanse", "颜色"},
	{"shengri", "生日"}, {"kuaile", "快乐"}, {"xingfu", "幸福"}, {"jiankang", "健康"},
	{"anquan", "安全"}, {"weixian", "危险"}, {"zhuyi", "注意"}, {"xiaoxin", "小心"},
	{"bianhua", "变化"}, {"fazhan", "发展"}, {"jingji", "经济"}, {"wenhua", "文化"},
	{"lishi", "历史"}, {"dili", "地理"}, {"shuxue", "数学"}, {"yuwen", "语文"},
	{"yingyu", "英语"}, {"tongxue", "同学"}, {"xuexiao", "学校"}, {"jiaoshi", "教室"},
	{"tushuguan", "图书馆"}, {"yisheng", "医生"}, {"yiyuan", "医院"}, {"chifan", "吃饭"},
	{"shuijiao", "睡觉"}, {"qichuang", "起床"}, {"shangban", "上班"}, {"xiaban", "下班"},
	{"huijia", "回家"}, {"chumen", "出门"}, {"kaiche", "开车"}, {"feiji", "飞机"},
	{"huoche", "火车"}, {"qiche", "汽车"}, {"tianqi", "天气"}, {"xiayu", "下雨"},
	{"xiaxue", "下雪"}, {"taiyang", "太阳"}, {"yueliang", "月亮"}, {"xingxing", "星星"},
	{"daolu", "道路"}, {"chengshi", "城市"}, {"nongcun", "农村"}, {"guojia", "国家"},
	{"renmin", "人民"}, {"zhengfu", "政府"}, {"shehui", "社会"}, {"jiating", "家庭"},
	{"fumu", "父母"}, {"baba", "爸爸"}, {"mama", "妈妈"}, {"gege", "哥哥"},
	{"jiejie", "姐姐"}, {"didi", "弟弟"}, {"meimei", "妹妹"}, {"haizi", "孩子"},
	{"xiansheng", "先生"}, {"xiaojie", "小姐"}, {"tongzhi", "同志"}, {"shifu", "师傅"},
	{"jingcha", "警察"}, {"gongren", "工人"}, {"nongmin", "农民"}, {"shangdian", "商店"},
	{"chaoshi", "超市"}, {"fandian", "饭店"}, {"shitang", "食堂"}, {"mianbao", "面包"},
	{"niunai", "牛奶"}, {"pijiu", "啤酒"}, {"kafei", "咖啡"}, {"pingguo", "苹果"},
	{"xiangjiao", "香蕉"}, {"jidan", "鸡蛋"}, {"shucai", "蔬菜"}, {"shuiguo", "水果"},
	{"yifu", "衣服"}, {"xiezi", "鞋子"}, {"maozi", "帽子"}, {"yanjing", "眼镜"},
	{"shubao", "书包"}, {"zhuozi", "桌子"}, {"yizi", "椅子"}, {"chuanghu", "窗户"},
	{"menkou", "门口"}, {"fangjian", "房间"}, {"chufang", "厨房"}, {"dianshi", "电视"},
	{"bingxiang", "冰箱"}, {"xiyiji", "洗衣机"}, {"kongtiao", "空调"}, {"dengpao", "灯泡"},
	{"shoubiao", "手表"}, {"qianbi", "铅笔"}, {"benzi", "本子"}, {"jisuanji", "计算机"},
	{"chengxu", "程序"}, {"sheji", "设计"}, {"kaifa", "开发"}, {"ceshi", "测试"},
	{"cuowu", "错误"}, {"xiufu", "修复"}, {"banben", "版本"}, {"gongneng", "功能"},
	{"fangwen", "访问"}, {"fuwuqi", "服务器"}, {"kehuduan", "客户端"}, {"jiekou", "接口"},
	{"mingling", "命令"}, {"canshu", "参数"}, {"shurufa", "输入法"}, {"pinyin", "拼音"},
	{"xinxi", "信息"}, {"xitong", "系统"}, {"zhuangzhi", "装置"}, {"shengji", "升级"}
};
// ---- 联想表：上一个已上屏的词/字 -> 常见的后继（最多 4 个）----
struct PyAssocEnt { const char* prev; const char* next; };
static const PyAssocEnt g_pyAssoc[] = {
	{"你", "好|们|的"}, {"我", "们|的|想"}, {"他", "们|的|说"}, {"她", "们|的"},
	{"好", "的|好|了"}, {"的", "时候|话|人"}, {"是", "的|不是|什么"}, {"不", "是|好|会"},
	{"有", "的|什么|没有"}, {"在", "这里|那里|家"}, {"中", "国|午|间"}, {"国", "家|内"},
	{"人", "们|民|生"}, {"工", "作|具"}, {"学", "习|校|生"}, {"天", "气|天"},
	{"时", "间|候"}, {"日", "子|本"}, {"年", "级|轻"}, {"月", "亮|份"},
	{"一", "样|起|定"}, {"大", "家|学|小"}, {"小", "心|时|学"}, {"上", "面|午|学"},
	{"下", "面|午|雨"}, {"开", "始|关|心"}, {"关", "系|心|门"}, {"心", "情|里"},
	{"看", "到|见|书"}, {"说", "话|明"}, {"做", "事|什么"}, {"吃", "饭|的"},
	{"喝", "水|茶"}, {"来", "了|自"}, {"去", "年|的"}, {"想", "法|要|你"},
	{"知", "道"}, {"认", "识|真"}, {"问", "题|好"}, {"今", "天|年"},
	{"明", "天|白"}, {"昨", "天"}, {"这", "个|里|样"}, {"那", "个|里|样"},
	{"哪", "里|个"}, {"什", "么"}, {"怎", "么|样"}, {"为", "什么|了"},
	{"因", "为"}, {"所", "以|有"}, {"可", "以|是"}, {"但", "是"},
	{"还", "是|有"}, {"也", "是|有"}, {"就", "是|要"}, {"很", "好|多"},
	{"最", "好|近"}, {"更", "好|多"}, {"你好", "吗|啊|世界"}, {"我们", "的|一起"},
	{"谢谢", "你|！"}, {"中国", "人|话"}, {"工作", "的|站"}, {"学习", "的|方法"},
	{"时间", "不|到"}, {"问题", "是|的"}, {"今天", "的|天气"}, {"现在", "就|开始"}
};
// ---- 调频表：拼音|词 -> 次数，存 D:\win3.1\PINYIN.FRQ ----
static std::map<std::string, int> g_imeFreq;

static int ImeFreqOf(const char* py, const char* word) {
	char k[160];
	snprintf(k, sizeof(k), "%s|%s", py ? py : "", word);
	std::map<std::string, int>::iterator it = g_imeFreq.find(k);
	return it == g_imeFreq.end() ? 0 : it->second;
}
static void ImeFreqSave() {
	FILE* f = fopen("D:\\win3.1\\PINYIN.FRQ", "wb");
	if (!f) return;
	for (std::map<std::string, int>::iterator it = g_imeFreq.begin(); it != g_imeFreq.end(); ++it)
		fprintf(f, "%s\t%d\r\n", it->first.c_str(), it->second);
	fclose(f);
}
static void ImeFreqLoad() {
	g_imeFreq.clear();
	FILE* f = fopen("D:\\win3.1\\PINYIN.FRQ", "rb");
	if (!f) return;
	char line[256];
	while (fgets(line, sizeof(line), f)) {
		char* tab = strchr(line, '\t');
		if (!tab) continue;
		*tab = 0;
		int c = atoi(tab + 1);
		if (c > 0) g_imeFreq[line] = c;
	}
	fclose(f);
}
static void ImeFreqBump(const char* py, const char* word) {
	char k[160];
	snprintf(k, sizeof(k), "%s|%s", py ? py : "", word);
	g_imeFreq[k] = g_imeFreq[k] + 1;
	ImeFreqSave();          // 每次上屏都落盘，文件很小
}

static bool ImeIsTextTarget(HWND h) {
	if (!h || !IsWindow(h)) return false;
	DWORD pid = 0;
	GetWindowThreadProcessId(h, &pid);
	if (pid != GetCurrentProcessId()) return false;
	char cls[64] = "";
	GetClassNameA(h, cls, sizeof(cls));
	if (_strnicmp(cls, "Edit", 4) == 0) return true;
	if (_strnicmp(cls, "Rich", 4) == 0) return true;
	return false;
}
static char g_imeFixed[128] = "";   // 已切分好的前几个音节（各取首字），候选只选最后一个音节

static void ImeAddCand(const char* s, int kind) {
	if (!s || !s[0] || g_imeCandN >= 10) return;
	for (int i = 0; i < g_imeCandN; i++)
		if (!strcmp(g_imeCand[i], s)) return;
	strncpy(g_imeCand[g_imeCandN], s, sizeof(g_imeCand[0]) - 1);
	g_imeCand[g_imeCandN][sizeof(g_imeCand[0]) - 1] = 0;
	g_imeCandKind[g_imeCandN] = kind;
	g_imeCandN++;
}
// 排序：词组在前，然后按调频次数从高到低（同频保持原顺序）
static void ImeSortCands() {
	for (int i = 0; i + 1 < g_imeCandN; i++) {
		for (int j = i + 1; j < g_imeCandN; j++) {
			int pi = (g_imeCandKind[i] == 1) ? 0 : 1;
			int pj = (g_imeCandKind[j] == 1) ? 0 : 1;
			bool swapIt = false;
			if (pi != pj) swapIt = (pj < pi);
			else if (ImeFreqOf(g_imeBuf, g_imeCand[j]) > ImeFreqOf(g_imeBuf, g_imeCand[i])) swapIt = true;
			if (swapIt) {
				char t[32];
				strcpy(t, g_imeCand[i]);
				strcpy(g_imeCand[i], g_imeCand[j]);
				strcpy(g_imeCand[j], t);
				int k = g_imeCandKind[i];
				g_imeCandKind[i] = g_imeCandKind[j];
				g_imeCandKind[j] = k;
			}
		}
	}
}
static void ImeBuildCands() {
	g_imeCandN = 0;
	g_imeFixed[0] = 0;
	g_imeAssocMode = false;
	int len = (int)strlen(g_imeBuf);
	if (len == 0) return;
	const int wordCount = (int)(sizeof(g_pyWords) / sizeof(g_pyWords[0]));
	// 1) 整串就是某个词的拼音：nihao -> 你好（词组优先）
	for (int i = 0; i < wordCount; i++)
		if (!strcmp(g_pyWords[i].py, g_imeBuf)) ImeAddCand(g_pyWords[i].word, 1);
	// 2) 词组前缀：zhongg -> 中国
	if (g_imeCandN == 0) {
		for (int i = 0; i < wordCount && g_imeCandN < 4; i++)
			if (strncmp(g_pyWords[i].py, g_imeBuf, len) == 0) ImeAddCand(g_pyWords[i].word, 1);
	}
	// 3) 单字：贪心最长匹配切音节，前段先落成首字，最后一段留候选
	int pos = 0, lastIdx = -1, tailPos = -1;
	while (pos < len) {
		int best = -1, bestLen = 0;
		for (int i = 0; i < (int)(sizeof(g_pyTab) / sizeof(g_pyTab[0])); i++) {
			int L = (int)strlen(g_pyTab[i].py);
			if (L <= len - pos && L > bestLen && strncmp(g_pyTab[i].py, g_imeBuf + pos, L) == 0) {
				best = i; bestLen = L;
			}
		}
		if (best < 0) { tailPos = pos; break; }
		if (pos + bestLen == len) { lastIdx = best; break; }
		const char* f = g_pyTab[best].ch;
		int n = (IsDBCSLeadByte((BYTE)*f) && f[1]) ? 2 : 1;
		if (strlen(g_imeFixed) + n < sizeof(g_imeFixed) - 1) {
			memcpy(g_imeFixed + strlen(g_imeFixed), f, n);
			g_imeFixed[strlen(g_imeFixed) + n] = 0;
		}
		pos += bestLen;
	}
	// 有词组候选时，前段通常已经被词吃掉了，fixed 清空避免重复出字
	if (g_imeCandN > 0 && g_imeCandKind[0] == 1) g_imeFixed[0] = 0;
	if (lastIdx >= 0) {
		const char* p = g_pyTab[lastIdx].ch;
		while (*p && g_imeCandN < 10) {
			int n = (IsDBCSLeadByte((BYTE)*p) && p[1]) ? 2 : 1;
			char one[8] = { 0 };
			memcpy(one, p, n);
			ImeAddCand(one, 0);
			p += n;
		}
	} else if (tailPos >= 0) {
		const char* tail = g_imeBuf + tailPos;
		int tl = len - tailPos;
		for (int i = 0; i < (int)(sizeof(g_pyTab) / sizeof(g_pyTab[0])) && g_imeCandN < 10; i++) {
			if (strncmp(g_pyTab[i].py, tail, tl) != 0) continue;
			const char* p = g_pyTab[i].ch;
			while (*p && g_imeCandN < 10) {
				int n = (IsDBCSLeadByte((BYTE)*p) && p[1]) ? 2 : 1;
				char one[8] = { 0 };
				memcpy(one, p, n);
				ImeAddCand(one, 0);
				p += n;
			}
		}
	}
	ImeSortCands();
}
// 上屏后按联想表给出后继候选
static void ImeStartAssoc(const char* committed) {
	g_imeAssocMode = false;
	g_imeCandN = 0;
	g_imeFixed[0] = 0;
	g_imeBuf[0] = 0;
	int cl = (int)strlen(committed);
	const char* key = committed;
	if (cl > 6 && IsDBCSLeadByte((BYTE)committed[cl - 2])) key = committed + cl - 2;  // 只留最后一个汉字
	for (int i = 0; i < (int)(sizeof(g_pyAssoc) / sizeof(g_pyAssoc[0])); i++) {
		if (strcmp(g_pyAssoc[i].prev, committed) != 0 && strcmp(g_pyAssoc[i].prev, key) != 0) continue;
		const char* p = g_pyAssoc[i].next;
		while (*p && g_imeCandN < 6) {
			const char* bar = strchr(p, '|');
			int n = bar ? (int)(bar - p) : (int)strlen(p);
			char one[32] = { 0 };
			if (n > 30) n = 30;
			memcpy(one, p, n);
			ImeAddCand(one, 2);
			if (!bar) break;
			p = bar + 1;
		}
		break;
	}
	if (g_imeCandN > 0) g_imeAssocMode = true;
}
static LRESULT CALLBACK ImeCandProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_PAINT: {
		PAINTSTRUCT ps;
		HDC dc = BeginPaint(hWnd, &ps);
		RECT rc;
		GetClientRect(hWnd, &rc);
		HBRUSH bg = CreateSolidBrush(RGB(255, 255, 225));
		FillRect(dc, &rc, bg);
		DeleteObject(bg);
		SetBkMode(dc, TRANSPARENT);
		SetTextColor(dc, RGB(0, 0, 128));
		HFONT f = CreateFontA(16, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
							  0, 0, DEFAULT_QUALITY, DEFAULT_PITCH, "宋体");
		HGDIOBJ of = SelectObject(dc, f);
		char line[300] = "";
		char head[96];
		if (g_imeAssocMode) snprintf(head, sizeof(head), "联想 : ");
		else if (g_imeFixed[0]) snprintf(head, sizeof(head), "%s %s : ", g_imeFixed, g_imeBuf);
		else snprintf(head, sizeof(head), "%s : ", g_imeBuf);
		strcpy(line, head);
		for (int i = 0; i < g_imeCandN; i++) {
			char one[24];
			sprintf(one, "%d.%s ", i + 1, g_imeCand[i]);
			strcat(line, one);
		}
		if (g_imeCandN == 0) strcat(line, "(无候选)");
		TextOutA(dc, 6, 5, line, (int)strlen(line));
		SelectObject(dc, of);
		DeleteObject(f);
		EndPaint(hWnd, &ps);
		return 0;
	}
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}
static void ImeHideCand() {
	if (g_imeCandWnd && IsWindow(g_imeCandWnd)) ShowWindow(g_imeCandWnd, SW_HIDE);
}
static void ImeShowCand(HWND focus) {
	if (!g_imeClassReg) {
		WNDCLASSA wc = {};
		wc.lpfnWndProc = ImeCandProc;
		wc.hInstance = g_hInst;
		wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
		wc.lpszClassName = "Win31ImeCand";
		RegisterClassA(&wc);
		g_imeClassReg = true;
	}
	if (!g_imeCandWnd || !IsWindow(g_imeCandWnd))
		g_imeCandWnd = CreateWindowExA(WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
									   "Win31ImeCand", "", WS_POPUP | WS_BORDER,
									   0, 0, 260, 30, NULL, NULL, g_hInst, NULL);
	POINT pt = { 0, 0 };
	if (focus) {
		GetCaretPos(&pt);
		ClientToScreen(focus, &pt);
	}
	int w = g_imeAssocMode ? (80 + g_imeCandN * 60)
						   : (70 + (int)(strlen(g_imeFixed) + strlen(g_imeBuf)) * 8 + g_imeCandN * 46);
	if (g_imeCandN == 0) w += 60;
	if (w < 220) w = 220;
	if (w > 720) w = 720;
	SetWindowPos(g_imeCandWnd, HWND_TOPMOST, pt.x, pt.y + 22, w, 30,
				 SWP_NOACTIVATE | SWP_SHOWWINDOW);
	InvalidateRect(g_imeCandWnd, NULL, TRUE);
	UpdateWindow(g_imeCandWnd);
}
static void ImeCommit(HWND focus, int idx) {
	char committed[32] = "";
	if (idx >= 0 && idx < g_imeCandN && focus) {
		char out[160];
		if (g_imeAssocMode) snprintf(out, sizeof(out), "%s", g_imeCand[idx]);
		else snprintf(out, sizeof(out), "%s%s", g_imeFixed, g_imeCand[idx]);
		SendMessageA(focus, EM_REPLACESEL, TRUE, (LPARAM)out);
		// 调频：词组记整串拼音，单字记音节
		if (!g_imeAssocMode) ImeFreqBump(g_imeBuf, g_imeCand[idx]);
		else ImeFreqBump("~", g_imeCand[idx]);
		strncpy(committed, out, sizeof(committed) - 1);
	}
	g_imeBuf[0] = 0;
	g_imeFixed[0] = 0;
	g_imeCandN = 0;
	g_imeAssocMode = false;
	ImeHideCand();
	// 联想：上屏后立刻给后继候选
	if (committed[0] && focus) {
		ImeStartAssoc(committed);
		if (g_imeAssocMode) ImeShowCand(focus);
	}
}
// 返回 true 表示这次按键已被输入法吃掉
static bool ImeKey(int vk, bool ctrl, bool alt) {
	if (!g_imeOn) return false;
	if (ctrl || alt) return false;
	HWND focus = GetFocus();
	if (!ImeIsTextTarget(focus)) { ImeHideCand(); g_imeAssocMode = false; return false; }
	// 联想态：数字/空格选，字母或退格退回拼音输入
	if (g_imeAssocMode) {
		if (vk >= '1' && vk <= '9') {
			int idx = vk - '1';
			if (idx < g_imeCandN) ImeCommit(focus, idx);
			else { g_imeAssocMode = false; g_imeCandN = 0; ImeHideCand(); }
			return true;
		}
		if (vk == VK_SPACE || vk == VK_RETURN) { ImeCommit(focus, 0); return true; }
		if (vk == VK_ESCAPE) { g_imeAssocMode = false; g_imeCandN = 0; ImeHideCand(); return true; }
		g_imeAssocMode = false;
		g_imeCandN = 0;
		ImeHideCand();
	}
	if (vk >= 'A' && vk <= 'Z') {
		if (strlen(g_imeBuf) < 24) {
			char one[2] = { (char)('a' + (vk - 'A')), 0 };
			strcat(g_imeBuf, one);
			ImeBuildCands();
			ImeShowCand(focus);
		}
		return true;
	}
	if (vk == VK_BACK) {
		size_t n = strlen(g_imeBuf);
		if (n == 0) return false;
		g_imeBuf[n - 1] = 0;
		ImeBuildCands();
		if (g_imeBuf[0]) ImeShowCand(focus); else ImeHideCand();
		return true;
	}
	if (vk == VK_ESCAPE) {
		if (!g_imeBuf[0]) return false;
		g_imeBuf[0] = 0;
		g_imeCandN = 0;
		ImeHideCand();
		return true;
	}
	if (vk == VK_SPACE || vk == VK_RETURN) {
		if (!g_imeBuf[0]) return false;
		ImeCommit(focus, 0);
		return true;
	}
	if (vk >= '1' && vk <= '9') {
		if (!g_imeBuf[0]) return false;
		int idx = vk - '1';
		if (idx < g_imeCandN) ImeCommit(focus, idx);
		else { g_imeBuf[0] = 0; ImeHideCand(); }
		return true;
	}
	return false;
}
void ImeToggle() {
	g_imeOn = !g_imeOn;
	g_imeBuf[0] = 0;
	g_imeCandN = 0;
	g_imeAssocMode = false;
	ImeHideCand();
	IniSetInt("ime", "On", g_imeOn ? 1 : 0);
	if (g_hDesktop) {
		HMENU m = GetMenu(g_hDesktop);
		if (m) {
			CheckMenuItem(m, 406, MF_BYCOMMAND | (g_imeOn ? MF_CHECKED : MF_UNCHECKED));
			DrawMenuBar(g_hDesktop);
		}
	}
	ShowToast(g_imeOn ? "拼音输入法：开（Ctrl+Space 切换，空格选第一个，数字选候选，Esc 取消）"
					  : "拼音输入法：关", 3500);
}
void ImeInit() {
	g_imeOn = IniGetInt("ime", "On", 0) != 0;
	ImeFreqLoad();
}

// ======================== 键盘钩子 ========================
static LRESULT CALLBACK LowLevelKbProc(int nCode, WPARAM wParam, LPARAM lParam) {
	if (nCode == HC_ACTION) {

		KBDLLHOOKSTRUCT* k = (KBDLLHOOKSTRUCT*)lParam;
		bool down = (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN);
		HWND fg = GetForegroundWindow();
		DWORD fgPid = 0;
		if (fg) GetWindowThreadProcessId(fg, &fgPid);
		// 比进程 ID 而不是线程 ID：菜单/工具栏子线程创建的窗口也算「本程序」
		bool ours = fg && (fgPid == GetCurrentProcessId());
		if (ours && g_kbLayout != 0 && !(k->flags & LLKHF_INJECTED)) {
			// #28 布局重映射：吞掉原键，换成布局下的键再发一次（注入事件带 LLKHF_INJECTED，不会递归）
			int m = KbMapLayout((int)k->vkCode, g_kbLayout);
			if (m != 0 && m != (int)k->vkCode) {
				INPUT in = {};
				in.type = INPUT_KEYBOARD;
				in.ki.wVk = (WORD)m;
				in.ki.dwFlags = down ? 0 : KEYEVENTF_KEYUP;
				SendInput(1, &in, sizeof(in));
				return 1;
			}
		}
		if (down && ours) {
			if (k->vkCode == VK_ESCAPE && (GetAsyncKeyState(VK_CONTROL) & 0x8000)) {
				PostMessageA(g_hDesktop, WM_APP + 1, 0, 0);
				return 1;
			}
			if (k->vkCode == VK_SNAPSHOT) {
				CaptureDesktopShot();   // 钩子直接抓，绕开消息分发
				return 1;
			}
			if (k->vkCode == VK_F1) {
				// F1 帮助：钩子里直接开，不依赖焦点窗口与加速键表
				const char* topic = "总览";
				char fcls[64] = "";
				GetClassNameA(fg, fcls, sizeof(fcls));
				if (!strcmp(fcls, "Win31FileMan")) topic = "文件管理器";
				else if (!strcmp(fcls, "Win31Notepad")) topic = "记事本";
				else if (!strcmp(fcls, "Win31Write")) topic = "写字板";
				else if (!strcmp(fcls, "Win31Paint")) topic = "画图";
				else if (!strcmp(fcls, "Win31Control")) topic = "控制面板";
				else if (!strcmp(fcls, "Win31Reversi")) topic = "黑白棋";
				else if (!strcmp(fcls, "Win31ProgMan")) topic = "程序管理器";
				OpenHelpWindow(fg, topic);
				return 1;
			}
			if (k->vkCode == VK_INSERT &&
				(GetAsyncKeyState(VK_CONTROL) & 0x8000) && (GetAsyncKeyState(VK_MENU) & 0x8000)) {
				PostMessageA(g_hDesktop, WM_APP + 3, 0, 0);
				return 1;
			}
			if (k->vkCode == VK_TAB && (GetAsyncKeyState(VK_MENU) & 0x8000)) {
				PostMessageA(g_hDesktop, WM_APP + 20, 0, 0);
				return 1;
			}
			// #25 拼音输入法：Ctrl+Space 开关；开启后字母/退格/空格/数字/Esc 先给输入法
			if (k->vkCode == VK_SPACE && (GetAsyncKeyState(VK_CONTROL) & 0x8000)) {
				ImeToggle();
				return 1;
			}
			// 注入的按键也送进来：远程网页输入法、自动化脚本都靠 SendInput，输入法不该只认物理键盘
			if (ImeKey((int)k->vkCode,
					   (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0,
					   (GetAsyncKeyState(VK_MENU) & 0x8000) != 0))
				return 1;
			if (k->vkCode == 'L' &&
				((GetAsyncKeyState(VK_LWIN) & 0x8000) || (GetAsyncKeyState(VK_RWIN) & 0x8000))) {
				PostMessageA(g_hDesktop, WM_APP + 2, 0, 0);
				return 1;
			}
		}
		if (!down && k->vkCode == VK_MENU) {
			PostMessageA(g_hDesktop, WM_APP + 21, 0, 0);
		}
	}
	return CallNextHookEx(g_hKbHook, nCode, wParam, lParam);
}

// ---- 系统级加速键表（ACCEL + TranslateAccelerator），不再用“按类名分发” ---- 
static HACCEL g_hAccelGlobal = NULL, g_hAccelPaint = NULL, g_hAccelNote = NULL,
			 g_hAccelEdit = NULL, g_hAccelFileMan = NULL;

static void BuildAccelTables() {
	ACCEL g[] = {
		{FVIRTKEY | FCONTROL, VK_ESCAPE, 9001},   // 任务列表
		{FVIRTKEY | FCONTROL | FALT, 'L', 9002},  // 屏保
		{FVIRTKEY, VK_F1, 500}                    // 帮助目录
	};
	g_hAccelGlobal = CreateAcceleratorTableA(g, 3);

	ACCEL pa[] = {
		{FVIRTKEY | FCONTROL, 'N', 1001}, {FVIRTKEY | FCONTROL, 'O', 1002},
		{FVIRTKEY | FCONTROL, 'S', 1003}, {FVIRTKEY | FCONTROL, 'Z', 2101},
		{FVIRTKEY | FCONTROL, 'Y', 2102}
	};
	g_hAccelPaint = CreateAcceleratorTableA(pa, 5);

	ACCEL nt[] = {
		{FVIRTKEY | FCONTROL, 'N', 1001}, {FVIRTKEY | FCONTROL, 'O', 1002},
		{FVIRTKEY | FCONTROL, 'S', 1003}, {FVIRTKEY | FCONTROL, 'F', 2007}
	};
	g_hAccelNote = CreateAcceleratorTableA(nt, 4);

	ACCEL ed[] = {
		{FVIRTKEY | FCONTROL, 'N', 100}, {FVIRTKEY | FCONTROL, 'O', 101},
		{FVIRTKEY | FCONTROL, 'S', 102}
	};
	g_hAccelEdit = CreateAcceleratorTableA(ed, 3);

	ACCEL fm[] = {
		{FVIRTKEY, VK_F5, 101}, {FVIRTKEY | FCONTROL, 'A', 126}
	};
	g_hAccelFileMan = CreateAcceleratorTableA(fm, 2);
}

static HACCEL AccelForClass(HWND hWnd) {
	if (!hWnd || !IsWindow(hWnd)) return NULL;
	char cls[64] = "";
	GetClassNameA(hWnd, cls, sizeof(cls));
	if (!strcmp(cls, "Win31Paint")) return g_hAccelPaint;
	if (!strcmp(cls, "Win31Notepad") || !strcmp(cls, "Win31Write")) return g_hAccelNote;
	if (!strcmp(cls, "Win31CppEdit") || !strcmp(cls, "Win31PyEdit")) return g_hAccelEdit;
	if (!strcmp(cls, "Win31FileMan")) return g_hAccelFileMan;
	return NULL;
}


// ======================== IE 浏览器（WebView2 / 最新 Chromium 内核） ========================
#define IE_BAR_H 40
#define IE_EDIT_ID 5001

struct IEWin {
	HWND hwnd;
	ICoreWebView2Controller* ctrl;
	ICoreWebView2* web;
	char pending[2048];
	char home[MAX_PATH];
	char current[2048];
	bool started;
};

static std::vector<IEWin*> g_ieWins;
static ICoreWebView2Environment* g_ieEnv = NULL;
static bool g_ieEnvStarted = false;
static int g_ieError = 0;                 // 0=正常 1=缺 loader 2=缺导出函数 3=创建环境失败 4=创建控制器失败
static char g_ieHomePath[MAX_PATH] = "";
static std::map<HWND, WNDPROC> g_ieEditOrig;
#define IE_BM_H 26
static std::vector<std::pair<std::string, std::string> > g_ieBm;
static bool g_ieBmLoaded = false;
static const char* IEBmFile() { return "D:\\win3.1\\IE_BOOKMARKS.TXT"; }
static void IELoadBookmarks() {
	if (g_ieBmLoaded) return;
	g_ieBmLoaded = true;
	g_ieBm.clear();
	FILE* f = fopen(IEBmFile(), "rb");
	if (f) {
		char line[1200];
		while (fgets(line, sizeof(line), f)) {
			std::string s(line);
			while (!s.empty() && (s[s.size()-1] == '\r' || s[s.size()-1] == '\n')) s.erase(s.size()-1);
			if (s.empty() || s[0] == ';' || s[0] == '#') continue;
			size_t bar = s.find('|');
			if (bar == std::string::npos) g_ieBm.push_back(std::make_pair(s, s));
			else g_ieBm.push_back(std::make_pair(s.substr(0, bar), s.substr(bar + 1)));
		}
		fclose(f);
	}
	if (g_ieBm.empty()) {
		g_ieBm.push_back(std::make_pair(std::string("起始页"), std::string(g_ieHomePath)));
		g_ieBm.push_back(std::make_pair(std::string("必应"), std::string("https://www.bing.com")));
		g_ieBm.push_back(std::make_pair(std::string("百度百科"), std::string("https://baike.baidu.com")));
		FILE* o = fopen(IEBmFile(), "wb");
		if (o) {
			for (size_t i = 0; i < g_ieBm.size(); i++)
				fprintf(o, "%s|%s\r\n", g_ieBm[i].first.c_str(), g_ieBm[i].second.c_str());
			fclose(o);
		}
	}
}
static bool IESaveBookmark(const char* name, const char* url) {
	IELoadBookmarks();
	for (size_t i = 0; i < g_ieBm.size(); i++)
		if (g_ieBm[i].second == std::string(url ? url : "")) return false;
	g_ieBm.push_back(std::make_pair(std::string(name && *name ? name : "新书签"), std::string(url ? url : "")));
	FILE* o = fopen(IEBmFile(), "wb");
	if (!o) return false;
	for (size_t i = 0; i < g_ieBm.size(); i++)
		fprintf(o, "%s|%s\r\n", g_ieBm[i].first.c_str(), g_ieBm[i].second.c_str());
	fclose(o);
	return true;
}
static void IEBmRect(int idx, RECT* r, int cw) {
	r->left = 6 + idx * 128;
	r->right = r->left + 122;
	r->top = IE_BAR_H + 3;
	r->bottom = IE_BAR_H + IE_BM_H - 3;
	if (r->right > cw) { r->left = cw; r->right = cw; }
}
static unsigned g_ieTempSeq = 0;

// MinGW 没有这些接口的 __uuidof，IID 必须硬编码
static const GUID IID_IE_EnvCompleted = {0x4e8a3389, 0xc9d8, 0x4bd2, {0xb6, 0xb5, 0x12, 0x4f, 0xee, 0x6c, 0xc1, 0x4d}};
static const GUID IID_IE_CtrlCompleted = {0x6c4819f3, 0xc9b7, 0x4260, {0x81, 0x27, 0xc9, 0xf5, 0xbd, 0xe7, 0xf6, 0x8c}};
static const GUID IID_IE_Capture = {0x697e05e9, 0x3d8f, 0x45fa, {0x96, 0xf4, 0x8f, 0xfe, 0x1e, 0xde, 0xda, 0xf5}};
static const GUID IID_IE_SourceChanged = {0x3c067f9f, 0x5388, 0x4772, {0x8b, 0x48, 0x79, 0xf7, 0xef, 0x1a, 0xb3, 0x7c}};

static std::wstring IEWide(const char* s) {
	if (!s || !*s) return std::wstring();
	int n = MultiByteToWideChar(CP_ACP, 0, s, -1, NULL, 0);
	if (n <= 0) return std::wstring();
	std::wstring w; w.resize(n);
	MultiByteToWideChar(CP_ACP, 0, s, -1, &w[0], n);
	w.resize(n - 1);
	return w;
}
static std::wstring IEWideUtf8(const char* s) {
	if (!s || !*s) return std::wstring();
	int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
	if (n <= 0) return IEWide(s);
	std::wstring w; w.resize(n);
	MultiByteToWideChar(CP_UTF8, 0, s, -1, &w[0], n);
	w.resize(n - 1);
	return w;
}
static std::string IEAnsi(const std::wstring& w) {
	if (w.empty()) return std::string();
	int n = WideCharToMultiByte(CP_ACP, 0, w.c_str(), (int)w.size(), NULL, 0, NULL, NULL);
	if (n <= 0) return std::string();
	std::string s; s.resize(n);
	WideCharToMultiByte(CP_ACP, 0, w.c_str(), (int)w.size(), &s[0], n, NULL, NULL);
	return s;
}
static std::wstring IEFileUrl(const char* path) {
	char full[MAX_PATH] = "";
	GetFullPathNameA(path, MAX_PATH, full, NULL);
	std::wstring w = IEWide(full);
	for (size_t i = 0; i < w.size(); i++) if (w[i] == L'\\') w[i] = L'/';
	return L"file:///" + w;
}
static bool IEFileExists(const char* p) {
	return p && p[0] && GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES;
}
static bool IEIsUtf8(const std::string& s) {
	size_t i = 0;
	while (i < s.size()) {
		unsigned char c = (unsigned char)s[i];
		int n = 0;
		if (c < 0x80) { i++; continue; }
		else if ((c & 0xE0) == 0xC0) n = 1;
		else if ((c & 0xF0) == 0xE0) n = 2;
		else if ((c & 0xF8) == 0xF0) n = 3;
		else return false;
		if (i + n >= s.size()) return false;
		for (int k = 1; k <= n; k++)
			if (((unsigned char)s[i + k] & 0xC0) != 0x80) return false;
		i += n + 1;
	}
	return true;
}
static std::string IEHtmlEscape(const std::string& s) {
	std::string o;
	for (size_t i = 0; i < s.size(); i++) {
		char c = s[i];
		if (c == '&') o += "&amp;";
		else if (c == '<') o += "&lt;";
		else if (c == '>') o += "&gt;";
		else if (c == '"') o += "&quot;";
		else o += c;
	}
	return o;
}
// ---- 极简 Markdown → HTML（标题/粗斜体/行内代码/链接/列表/引用/代码块）----
static std::string IEMdInline(const std::string& in) {
	std::string o;
	size_t i = 0;
	while (i < in.size()) {
		if (in[i] == '`') {
			size_t j = in.find('`', i + 1);
			if (j != std::string::npos) {
				o += "<code>" + IEHtmlEscape(in.substr(i + 1, j - i - 1)) + "</code>";
				i = j + 1; continue;
			}
		}
		if (in[i] == '*' && i + 1 < in.size() && in[i + 1] == '*') {
			size_t j = in.find("**", i + 2);
			if (j != std::string::npos) {
				o += "<b>" + IEMdInline(in.substr(i + 2, j - i - 2)) + "</b>";
				i = j + 2; continue;
			}
		}
		if (in[i] == '*' && i + 1 < in.size()) {
			size_t j = in.find('*', i + 1);
			if (j != std::string::npos && j > i + 1) {
				o += "<i>" + IEMdInline(in.substr(i + 1, j - i - 1)) + "</i>";
				i = j + 1; continue;
			}
		}
		if (in[i] == '[') {
			size_t rb = in.find(']', i + 1);
			if (rb != std::string::npos && rb + 1 < in.size() && in[rb + 1] == '(') {
				size_t rp = in.find(')', rb + 2);
				if (rp != std::string::npos) {
					std::string text = in.substr(i + 1, rb - i - 1);
					std::string url = in.substr(rb + 2, rp - rb - 2);
					o += "<a href=\"" + IEHtmlEscape(url) + "\">" + IEMdInline(text) + "</a>";
					i = rp + 1; continue;
				}
			}
		}
		o += in[i];
		i++;
	}
	return o;
}

static std::string IEMdToHtml(const std::string& md, const char* title) {
	std::string html;
	html += "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><title>";
	html += IEHtmlEscape(title ? title : "Markdown");
	html += "</title><style>body{font-family:'Microsoft YaHei','SimSun',sans-serif;font-size:15px;"
			"line-height:1.75;max-width:900px;margin:0 auto;padding:24px 28px;color:#1f1f1f;background:#fff}"
			"h1,h2{border-bottom:1px solid #e2e2e2;padding-bottom:6px}h1{font-size:26px}h2{font-size:21px}"
			"h3{font-size:18px}code{background:#f2f4f6;padding:1px 5px;border-radius:3px;font-family:Consolas,monospace}"
			"pre{background:#f7f8fa;border:1px solid #e3e6ea;padding:12px;overflow:auto;border-radius:4px}"
			"pre code{background:none;padding:0}ul,ol{padding-left:26px}blockquote{border-left:4px solid #d0d5dd;"
			"margin:8px 0;padding:2px 0 2px 12px;color:#5a6472}a{color:#1554b8}table{border-collapse:collapse}"
			"th,td{border:1px solid #cfd4da;padding:5px 10px}th{background:#f2f4f7}</style></head><body>\n";
	std::vector<std::string> lines;
	size_t i = 0;
	while (i <= md.size()) {
		size_t j = md.find('\n', i);
		std::string line = (j == std::string::npos) ? md.substr(i) : md.substr(i, j - i);
		if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
		lines.push_back(line);
		if (j == std::string::npos) break;
		i = j + 1;
	}
	bool inPre = false, inUl = false, inOl = false;
	for (size_t k = 0; k < lines.size(); k++) {
		std::string ln = lines[k];
		if (ln.compare(0, 3, "```") == 0) {
			if (inUl) { html += "</ul>\n"; inUl = false; }
			if (inOl) { html += "</ol>\n"; inOl = false; }
			html += inPre ? "</code></pre>\n" : "<pre><code>";
			inPre = !inPre;
			continue;
		}
		if (inPre) { html += IEHtmlEscape(ln) + "\n"; continue; }
		while (!ln.empty() && (ln[0] == ' ' || ln[0] == '\t')) ln.erase(0, 1);
		if (ln.empty()) {
			if (inUl) { html += "</ul>\n"; inUl = false; }
			if (inOl) { html += "</ol>\n"; inOl = false; }
			continue;
		}
		if (ln[0] == '#') {
			int lvl = 0;
			while (lvl < 6 && lvl < (int)ln.size() && ln[lvl] == '#') lvl++;
			std::string txt = ln.substr(lvl);
			while (!txt.empty() && txt[0] == ' ') txt.erase(0, 1);
			if (inUl) { html += "</ul>\n"; inUl = false; }
			if (inOl) { html += "</ol>\n"; inOl = false; }
			char tag[8];
			sprintf(tag, "h%d", lvl);
			html += std::string("<") + tag + ">" + IEMdInline(txt) + "</" + tag + ">\n";
			continue;
		}
		if (ln[0] == '>') {
			std::string txt = ln.substr(1);
			while (!txt.empty() && txt[0] == ' ') txt.erase(0, 1);
			html += "<blockquote>" + IEMdInline(txt) + "</blockquote>\n";
			continue;
		}
		bool isUl = (ln[0] == '-' || ln[0] == '*') && ln.size() > 1 && ln[1] == ' ';
		bool isOl = false;
		{
			size_t d = 0;
			while (d < ln.size() && ln[d] >= '0' && ln[d] <= '9') d++;
			if (d > 0 && d + 1 < ln.size() && ln[d] == '.' && ln[d + 1] == ' ') isOl = true;
		}
		if (isUl || isOl) {
			size_t cut = isUl ? 2 : 0;
			if (isOl) {
				size_t d = 0;
				while (d < ln.size() && ln[d] >= '0' && ln[d] <= '9') d++;
				cut = d + 2;
			}
			if (isUl && !inUl) { if (inOl) { html += "</ol>\n"; inOl = false; } html += "<ul>\n"; inUl = true; }
			if (isOl && !inOl) { if (inUl) { html += "</ul>\n"; inUl = false; } html += "<ol>\n"; inOl = true; }
			html += "<li>" + IEMdInline(ln.substr(cut)) + "</li>\n";
			continue;
		}
		if (inUl) { html += "</ul>\n"; inUl = false; }
		if (inOl) { html += "</ol>\n"; inOl = false; }
		html += "<p>" + IEMdInline(ln) + "</p>\n";
	}
	if (inPre) html += "</code></pre>\n";
	if (inUl) html += "</ul>\n";
	if (inOl) html += "</ol>\n";
	html += "</body></html>\n";
	return html;
}

static bool IEWriteTempFile(const std::string& data, const char* tag, char* outPath, int n) {
	char tmp[MAX_PATH] = "";
	GetTempPathA(MAX_PATH, tmp);
	g_ieTempSeq++;
	sprintf(outPath, "%swin31_%s_%u.html", tmp, tag, g_ieTempSeq);
	FILE* f = fopen(outPath, "wb");
	if (!f) return false;
	fwrite(data.data(), 1, data.size(), f);
	fclose(f);
	return true;
}

static void IEEnsureHomePage() {
	if (IEFileExists(g_ieHomePath)) return;
	std::string h;
	h += "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><title>Windows 3.1 IE 浏览器</title>"
		 "<style>body{margin:0;padding:28px 34px;font-family:'SimSun','Microsoft YaHei',serif;background:#ffffff;color:#111}"
		 "h1{font-family:Arial,sans-serif;font-size:30px;color:#000080;margin:0 0 6px 0;font-style:italic}"
		 "h2{font-size:20px;border-bottom:2px solid #000080;padding-bottom:4px;margin-top:26px}"
		 "p,li{font-size:15px;line-height:1.8}a{color:#0000a0;text-decoration:underline}"
		 "code{background:#f0f0f0;padding:1px 4px}.tip{color:#555}</style></head><body>"
		 "<h1>Windows 3.1 &nbsp;IE 浏览器</h1>"
		 "<p class=\"tip\">Chromium（WebView2）内核 · 全中文 Win3.1 桌面的浏览器组件</p>"
		 "<h2>可以做什么</h2>"
		 "<ul><li>访问任意网页（在地址栏输入网址后按回车，或点“转到”）</li>"
		 "<li>打开本机文件：<code>HTML</code>、<code>PDF</code>、<code>Markdown(.md)</code></li>"
		 "<li>PDF 用内置阅读器直接显示；Markdown 会自动排版成网页</li>"
		 "<li>后退 / 前进 / 停止 / 刷新 / 主页 五个按钮都是真功能</li></ul>"
		 "<h2>试一试</h2>"
		 "<ul><li><a href=\"https://www.bing.com\">https://www.bing.com</a></li>"
		 "<li><a href=\"https://baike.baidu.com\">https://baike.baidu.com</a></li>"
		 "<li>在地址栏输入 <code>D:\\win3.1\\说明.md</code> 之类的本机路径</li></ul>"
		 "<p class=\"tip\">提示：不带 http/https 的输入会被当作网址补全；带空格的输入会走搜索。</p>"
		 "</body></html>\n";
	char tmp[MAX_PATH] = "";
	GetTempPathA(MAX_PATH, tmp);
	sprintf(g_ieHomePath, "%swin31_ie_home.html", tmp);
	std::string u8 = GbkToUtf8(h);
	FILE* f = fopen(g_ieHomePath, "wb");
	if (f) { fwrite(u8.data(), 1, u8.size(), f); fclose(f); }
}

// 简易 URL 编码（搜索用）
static std::string IEUrlEncode(const char* s) {
	std::string u = GbkToUtf8(s ? s : "");
	std::string o;
	char b[8];
	for (size_t i = 0; i < u.size(); i++) {
		unsigned char c = (unsigned char)u[i];
		if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
			c == '-' || c == '_' || c == '.' || c == '~') o += (char)c;
		else if (c == ' ') o += '+';
		else { sprintf(b, "%%%02X", c); o += b; }
	}
	return o;
}

static void IENavigate(IEWin* iw, const char* target) {
	if (!iw || !iw->web) {
		if (iw) { strncpy(iw->pending, target ? target : "", sizeof(iw->pending) - 1); iw->pending[sizeof(iw->pending) - 1] = 0; }
		return;
	}
	if (!target) return;
	char t[2048];
	strncpy(t, target, sizeof(t) - 1); t[sizeof(t) - 1] = 0;
	// 去掉首尾空白与引号
	char* s = t;
	while (*s == ' ' || *s == '\t' || *s == '"') s++;
	char* e = s + strlen(s);
	while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '"' || e[-1] == '\r' || e[-1] == '\n')) e--;
	*e = 0;
	if (!*s) return;

	std::wstring url;
	bool isUrl = false;
	for (const char* pfx : {"http://", "https://", "file://", "about:", "edge:"}) {
		if (_strnicmp(s, pfx, (int)strlen(pfx)) == 0) { isUrl = true; break; }
	}
	if (isUrl) {
		url = IEWideUtf8(s);
	} else if (IEFileExists(s)) {
		// 本机文件：Markdown 先转成 HTML，其它直接 file:/// 打开
		const char* dot = strrchr(s, '.');
		if (dot && (_stricmp(dot, ".md") == 0 || _stricmp(dot, ".markdown") == 0)) {
			std::string raw;
			FILE* f = fopen(s, "rb");
			if (f) {
				char buf[8192]; size_t n;
				while ((n = fread(buf, 1, sizeof(buf), f)) > 0) raw.append(buf, n);
				fclose(f);
			}
			if (raw.size() >= 3 && (unsigned char)raw[0] == 0xEF && (unsigned char)raw[1] == 0xBB && (unsigned char)raw[2] == 0xBF)
				raw.erase(0, 3);
			else if (!IEIsUtf8(raw))
				raw = GbkToUtf8(raw);      // GBK/ANSI 编码的 md 也能正确显示
			const char* name = strrchr(s, '\\');
			name = name ? name + 1 : s;
			std::string titleU8 = GbkToUtf8(std::string(name));
			std::string html = IEMdToHtml(raw, titleU8.c_str());
			char tp[MAX_PATH] = "";
			if (IEWriteTempFile(html, "md", tp, MAX_PATH)) url = IEFileUrl(tp);
			else return;
		} else {
			url = IEFileUrl(s);
		}
	} else if (strchr(s, ' ') || !strchr(s, '.')) {
		url = L"https://www.bing.com/search?q=" + IEWideUtf8(IEUrlEncode(s).c_str());
	} else {
		url = L"https://" + IEWideUtf8(s);
	}
	strncpy(iw->current, IEAnsi(url).c_str(), sizeof(iw->current) - 1);
		iw->current[sizeof(iw->current) - 1] = 0;
		iw->web->Navigate(url.c_str());
}

// ---- COM 回调 ----
// CapturePreview：把当前可见页面截成 PNG（用于验证渲染，和窗口遮挡无关）
struct IECapHandler : ICoreWebView2CapturePreviewCompletedHandler {
	LONG ref;
	IStream* st;
	char path[MAX_PATH];
	IECapHandler() : ref(1), st(NULL), path{0} {}
	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
		if (!ppv) return E_POINTER;
		*ppv = NULL;
		if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IE_Capture)) {
			*ppv = this; AddRef(); return S_OK;
		}
		return E_NOINTERFACE;
	}
	ULONG STDMETHODCALLTYPE AddRef() override { return (ULONG)InterlockedIncrement(&ref); }
	ULONG STDMETHODCALLTYPE Release() override {
		LONG r = InterlockedDecrement(&ref);
		if (r == 0) delete this;
		return (ULONG)r;
	}
	HRESULT STDMETHODCALLTYPE Invoke(LONG result) override {
		if (SUCCEEDED(result) && st) {
			HGLOBAL g = NULL;
			GetHGlobalFromStream(st, &g);
			STATSTG ss = {};
			if (st->Stat(&ss, STATFLAG_NONAME) == S_OK && g) {
				void* p = GlobalLock(g);
				FILE* f = fopen(path, "wb");
				if (f && p) {
					fwrite(p, 1, (size_t)ss.cbSize.QuadPart, f);
					fclose(f);
				}
				if (p) GlobalUnlock(g);
			}
		}
		if (st) { st->Release(); st = NULL; }
		return S_OK;
	}
};
static void IECapture(IEWin* iw, const char* path) {
	if (!iw || !iw->web) return;
	IStream* st = NULL;
	if (FAILED(CreateStreamOnHGlobal(NULL, TRUE, &st))) return;
	IECapHandler* h = new IECapHandler();
	strcpy(h->path, path);
	h->st = st; st->AddRef();
	iw->web->CapturePreview(COREWEBVIEW2_CAPTURE_PREVIEW_IMAGE_FORMAT_PNG, st, h);
	h->Release();
	st->Release();
}


struct IESourceHandler : ICoreWebView2SourceChangedEventHandler {
	LONG ref;
	IEWin* iw;
	IESourceHandler() : ref(1), iw(NULL) {}
	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
		if (!ppv) return E_POINTER;
		*ppv = NULL;
		if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IE_SourceChanged)) { *ppv = this; AddRef(); return S_OK; }
		return E_NOINTERFACE;
	}
	ULONG STDMETHODCALLTYPE AddRef() override { return (ULONG)InterlockedIncrement(&ref); }
	ULONG STDMETHODCALLTYPE Release() override {
		LONG r = InterlockedDecrement(&ref);
		if (r == 0) delete this;
		return (ULONG)r;
	}
	HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2* sender, ICoreWebView2SourceChangedEventArgs* args) override {
		LPWSTR src = NULL;
		if (sender && SUCCEEDED(sender->get_Source(&src)) && src) {
			std::string a = IEAnsi(src);
			if (iw && IsWindow(iw->hwnd)) {
				SetDlgItemTextA(iw->hwnd, IE_EDIT_ID, a.c_str());
				char line[512];
				sprintf(line, "IE 浏览器 - %s", a.c_str());
				SetWindowTextA(iw->hwnd, line);
			}
			CoTaskMemFree(src);
		}
		return S_OK;
	}
};


// ---------------- 浏览器下载：接 add_DownloadStarting，改由下载管理器接管 ----------------
struct IeDlJob { std::string url, name; };
static DWORD WINAPI IeDlWorker(LPVOID p) {
	IeDlJob* j = (IeDlJob*)p;
	CoInitializeEx(NULL, COINIT_MULTITHREADED);   // urlmon 在工作线程里要 COM 单元，MTA 不会等消息泵
	const char* dir = "D:\\win3.1\\DOWNLOAD";
	CreateDirectoryA(dir, NULL);
	std::string finalPath = std::string(dir) + "\\" + j->name;
	std::string part = finalPath + ".tmp";
	DeleteFileA(part.c_str());
	HRESULT hr = URLDownloadToFileA(NULL, j->url.c_str(), part.c_str(), 0, NULL);
	if (hr == S_OK) {
		DeleteFileA(finalPath.c_str());
		if (!MoveFileExA(part.c_str(), finalPath.c_str(), MOVEFILE_REPLACE_EXISTING)) hr = E_FAIL;
	} else DeleteFileA(part.c_str());
	std::string msg;
	char b[480];
	if (hr == S_OK) sprintf(b, "浏览器下载完成：%s → DOWNLOAD", j->name.c_str());
	else sprintf(b, "浏览器下载失败（0x%08X）：%s", (unsigned)hr, j->name.c_str());
	msg = b;
	{ FILE* lg = fopen("D:\\win3.1\\BOOT.LOG", "a");
	  if (lg) { fprintf(lg, "ie-dl: %s hr=0x%08X\n", j->name.c_str(), (unsigned)hr); fclose(lg); } }
	HWND dl = FindWindowA("Win31DlMgr", NULL);
	if (dl) PostMessageA(dl, WM_COMMAND, 4, 0);   // 刷新列表
	if (g_hDesktop && IsWindow(g_hDesktop))
		PostMessageA(g_hDesktop, WM_APP + 42, 0, (LPARAM)new std::string(msg));
	CoUninitialize();
	delete j;
	return 0;
}

struct IEDlStartHandler : ICoreWebView2DownloadStartingEventHandler {
	LONG ref;
	IEWin* iw;
	IEDlStartHandler() : ref(1), iw(NULL) {}
	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
		if (!ppv) return E_POINTER;
		*ppv = NULL;
		if (IsEqualIID(riid, IID_IUnknown) ||
			IsEqualIID(riid, IID_ICoreWebView2DownloadStartingEventHandler)) {
			*ppv = this; AddRef(); return S_OK;
		}
		return E_NOINTERFACE;
	}
	ULONG STDMETHODCALLTYPE AddRef() override { return (ULONG)InterlockedIncrement(&ref); }
	ULONG STDMETHODCALLTYPE Release() override {
		LONG r = InterlockedDecrement(&ref);
		if (r == 0) delete this;
		return (ULONG)r;
	}
	HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2* sender,
									 ICoreWebView2DownloadStartingEventArgs* args) override {
		if (!args) return S_OK;
		ICoreWebView2DownloadOperation* op = NULL;
		args->get_DownloadOperation(&op);
		LPWSTR uri = NULL, rp = NULL;
		if (op) { op->get_Uri(&uri); op->get_ResultFilePath(&rp); }
		std::string url = uri ? IEAnsi(uri) : "";
		std::string rps = rp ? IEAnsi(rp) : "";
		if (uri) CoTaskMemFree(uri);
		if (rp) CoTaskMemFree(rp);
		std::string name;
		if (!rps.empty()) {
			size_t s1 = rps.find_last_of("\\/");
			name = (s1 == std::string::npos) ? rps : rps.substr(s1 + 1);
		}
		// WebView2 给的 ResultFilePath 会按默认下载目录做重名编号（dl_test (3).bin），
		// 这里把 " (N)" 去掉，回到原始文件名
		{
			size_t ext = name.find_last_of('.');
			size_t par = name.find_last_of('(');
			if (par != std::string::npos && par > 2 && name[par - 1] == ' ' &&
				(ext == std::string::npos || par < ext) && name[name.size() - 1] == ')') {
				std::string core = name.substr(0, par - 1);
				std::string tail = (ext == std::string::npos) ? "" : name.substr(ext);
				name = core + tail;
			}
		}
		if (name.empty() || name == "-") {
			size_t s2 = url.find_last_of("/");
			name = (s2 == std::string::npos) ? "download.bin" : url.substr(s2 + 1);
			size_t qm = name.find('?');
			if (qm != std::string::npos) name = name.substr(0, qm);
			if (name.empty()) name = "download.bin";
		}
		if (url.empty()) { if (op) op->Release(); return S_OK; }
		// 关键：告诉 WebView2「这次下载由宿主接管」，不再写它自己的临时文件
		args->put_Handled(TRUE);
		if (op) op->Release();
		IeDlJob* j = new IeDlJob();
		j->url = url;
		j->name = name;
		HANDLE th = CreateThread(NULL, 0, IeDlWorker, j, 0, NULL);
		if (th) CloseHandle(th); else delete j;
		if (iw && IsWindow(iw->hwnd)) SetDlgItemTextA(iw->hwnd, IE_EDIT_ID, url.c_str());
		return S_OK;
	}
};

struct IECtrlHandler : ICoreWebView2CreateCoreWebView2ControllerCompletedHandler {
	LONG ref;
	IEWin* iw;
	IECtrlHandler() : ref(1), iw(NULL) {}
	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
		if (!ppv) return E_POINTER;
		*ppv = NULL;
		if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IE_CtrlCompleted)) { *ppv = this; AddRef(); return S_OK; }
		return E_NOINTERFACE;
	}
	ULONG STDMETHODCALLTYPE AddRef() override { return (ULONG)InterlockedIncrement(&ref); }
	ULONG STDMETHODCALLTYPE Release() override {
		LONG r = InterlockedDecrement(&ref);
		if (r == 0) delete this;
		return (ULONG)r;
	}
	HRESULT STDMETHODCALLTYPE Invoke(LONG result, ICoreWebView2Controller* c) override {
		if (FAILED(result) || !c || !iw) {
			g_ieError = 4;
			if (iw && IsWindow(iw->hwnd)) InvalidateRect(iw->hwnd, NULL, TRUE);
			return S_OK;
		}
		iw->ctrl = c; c->AddRef();
		RECT rc; GetClientRect(iw->hwnd, &rc);
		RECT b = {0, IE_BAR_H + IE_BM_H, rc.right, rc.bottom};
		c->put_Bounds(b);
		c->put_IsVisible(TRUE);
		ICoreWebView2* wv = NULL;
		c->get_CoreWebView2(&wv);
		if (wv) {
			iw->web = wv;
			// 页面地址变化 -> 同步地址栏与窗口标题
			IESourceHandler* sh = new IESourceHandler();
			sh->iw = iw;
			EventRegistrationToken tok;
			HRESULT hre = wv->add_SourceChanged(sh, &tok);
			(void)hre;
			sh->Release();
			// 下载事件：网页里点下载 -> 交给下载管理器落 D:\win3.1\DOWNLOAD
			ICoreWebView2_4* wv4 = NULL;
			HRESULT hrQi = wv->QueryInterface(IID_ICoreWebView2_4, (void**)&wv4);
			if (SUCCEEDED(hrQi) && wv4) {
				IEDlStartHandler* dh = new IEDlStartHandler();
				dh->iw = iw;
				EventRegistrationToken tok2;
				HRESULT hrDs = wv4->add_DownloadStarting(dh, &tok2);
				dh->Release();
				wv4->Release();
			}
			const char* start = iw->pending[0] ? iw->pending : iw->home;
			IENavigate(iw, start);
			iw->pending[0] = 0;
		}
		InvalidateRect(iw->hwnd, NULL, TRUE);
		return S_OK;
	}
};

// ============================================================================
// part06.inc
// ============================================================================
#include <wincrypt.h>
struct IEEnvHandler : ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler {
	LONG ref;
	IEEnvHandler() : ref(1) {}
	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
		if (!ppv) return E_POINTER;
		*ppv = NULL;
		if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IE_EnvCompleted)) { *ppv = this; AddRef(); return S_OK; }
		return E_NOINTERFACE;
	}
	ULONG STDMETHODCALLTYPE AddRef() override { return (ULONG)InterlockedIncrement(&ref); }
	ULONG STDMETHODCALLTYPE Release() override {
		LONG r = InterlockedDecrement(&ref);
		if (r == 0) delete this;
		return (ULONG)r;
	}
	HRESULT STDMETHODCALLTYPE Invoke(LONG result, ICoreWebView2Environment* e) override {
		if (FAILED(result) || !e) {
			g_ieError = 3;
			for (size_t i = 0; i < g_ieWins.size(); i++)
				if (IsWindow(g_ieWins[i]->hwnd)) InvalidateRect(g_ieWins[i]->hwnd, NULL, TRUE);
			return S_OK;
		}
		g_ieEnv = e; e->AddRef();
		for (size_t i = 0; i < g_ieWins.size(); i++) {
			IEWin* iw = g_ieWins[i];
			if (iw->ctrl || iw->started || !IsWindow(iw->hwnd)) continue;
			iw->started = true;
			IECtrlHandler* ch = new IECtrlHandler();
			ch->iw = iw;
			e->CreateCoreWebView2Controller(iw->hwnd, ch);
			ch->Release();
		}
		return S_OK;
	}
};

static void IEStartEnv() {
	if (g_ieEnvStarted) return;
	g_ieEnvStarted = true;
	HMODULE hdll = LoadLibraryA("D:\\win3.1\\WebView2Loader.dll");
	if (!hdll) hdll = LoadLibraryA("WebView2Loader.dll");
	if (!hdll) { g_ieError = 1; return; }
	typedef HRESULT (STDMETHODCALLTYPE *PFN_CreateEnv)(PCWSTR, PCWSTR, ICoreWebView2EnvironmentOptions*,
			ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler*);
	PFN_CreateEnv fn = (PFN_CreateEnv)GetProcAddress(hdll, "CreateCoreWebView2EnvironmentWithOptions");
	if (!fn) { g_ieError = 2; return; }
	IEEnvHandler* eh = new IEEnvHandler();
	HRESULT hr = fn(NULL, L"D:\\win3.1\\IEUserData", NULL, eh);
	if (FAILED(hr)) { g_ieError = 3; eh->Release(); }
	// 成功时回调由 WebView2 持有，不在这里 Release（避免提前释放）
}

static IEWin* IEOf(HWND h) {
	for (size_t i = 0; i < g_ieWins.size(); i++) if (g_ieWins[i]->hwnd == h) return g_ieWins[i];
	return NULL;
}
static IEWin* IEEnsure(HWND h) {
	IEWin* iw = IEOf(h);
	if (iw) return iw;
	iw = new IEWin();
	iw->hwnd = h; iw->ctrl = NULL; iw->web = NULL;
	iw->pending[0] = 0; iw->home[0] = 0; iw->started = false;
	g_ieWins.push_back(iw);
	return iw;
}
static void IEBarButtonRect(int idx, RECT* r, int cw) {
	if (idx < 5) {
		r->left = 4 + idx * 46; r->right = r->left + 42; r->top = 6; r->bottom = 34;
	} else if (idx == 5) {          // 转到
		r->right = cw - 6; r->left = r->right - 50; r->top = 6; r->bottom = 34;
	} else if (idx == 6) {          // 打开文件
		r->right = cw - 12 - 50; r->left = r->right - 60; r->top = 6; r->bottom = 34;
	} else {                        // 收藏
		r->right = cw - 18 - 50 - 60; r->left = r->right - 46; r->top = 6; r->bottom = 34;
	}
}
static const char* IEBarButtonName(int idx) {
	static const char* n[8] = {"后退", "前进", "停止", "刷新", "主页", "转到", "打开", "收藏"};
	return n[idx];
}
static void IEGoFromEdit(IEWin* iw) {
	char url[2048] = "";
	HWND ed = GetDlgItem(iw->hwnd, IE_EDIT_ID);
	// 子类化 EDIT 后 WM_GETTEXT 有时拿不到最新文本（粘贴/程序写入时尤其明显），先试窗口文本
	if (ed) GetWindowTextA(ed, url, sizeof(url));
	if (!url[0] && ed) GetDlgItemTextA(iw->hwnd, IE_EDIT_ID, url, sizeof(url));
	if (!url[0]) return;
	IENavigate(iw, url);
}

static LRESULT CALLBACK IEAddrProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	if (msg == WM_KEYDOWN && wParam == VK_RETURN) {
		PostMessageA(GetParent(hWnd), WM_APP + 20, 0, 0);
		return 0;
	}
	if (msg == WM_CHAR && wParam == '\r') return 0;
	std::map<HWND, WNDPROC>::iterator it = g_ieEditOrig.find(hWnd);
	if (it != g_ieEditOrig.end()) return CallWindowProc(it->second, hWnd, msg, wParam, lParam);
	return DefWindowProc(hWnd, msg, wParam, lParam);
}

static void IEOpenFileDialog(IEWin* iw) {
	OPENFILENAME ofn = {};
	char file[MAX_PATH] = "";
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = iw->hwnd;
	ofn.lpstrFilter = "网页与文档\0*.html;*.htm;*.pdf;*.md;*.markdown;*.txt\0所有文件\0*.*\0";
	ofn.lpstrFile = file;
	ofn.nMaxFile = MAX_PATH;
	ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
	if (GetOpenFileName(&ofn)) {
		SetDlgItemTextA(iw->hwnd, IE_EDIT_ID, file);
		IENavigate(iw, file);
	}
}

LRESULT CALLBACK IEWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE: {
			IEWin* iw = IEEnsure(hWnd);
			HWND edit = CreateWindowExA(0, "EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
										240, 8, 300, 24, hWnd, (HMENU)IE_EDIT_ID, g_hInst, NULL);
			SendMessageA(edit, WM_SETFONT, (WPARAM)GetCachedFont(14, FW_NORMAL, false, "SimSun"), TRUE);
			WNDPROC op = (WNDPROC)SetWindowLongPtrA(edit, GWLP_WNDPROC, (LONG_PTR)IEAddrProc);
			g_ieEditOrig[edit] = op;
			IEEnsureHomePage();
			strcpy(iw->home, g_ieHomePath);
			IEStartEnv();
			if (g_ieEnv && !iw->started) {
				iw->started = true;
				IECtrlHandler* ch = new IECtrlHandler();
				ch->iw = iw;
				g_ieEnv->CreateCoreWebView2Controller(hWnd, ch);
				ch->Release();
			}
			break;
		}
		case WM_SIZE: {
			int cw = LOWORD(lParam), chh = HIWORD(lParam);
			RECT br; IEBarButtonRect(6, &br, cw);
			RECT tr; IEBarButtonRect(5, &tr, cw);
			HWND edit = GetDlgItem(hWnd, IE_EDIT_ID);
			if (edit) MoveWindow(edit, 240, 8, tr.left - 248, 24, TRUE);
			IEWin* iw = IEOf(hWnd);
			if (iw && iw->ctrl) {
				RECT b = {0, IE_BAR_H + IE_BM_H, cw, chh};
				iw->ctrl->put_Bounds(b);
			}
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		case WM_PAINT: {
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hWnd, &ps);
			RECT rc; GetClientRect(hWnd, &rc);
			RECT bar = {0, 0, rc.right, IE_BAR_H};
			FillRect(hdc, &bar, GetCachedBrush(COLOR_BUTTON_FACE));
			HBRUSH pen = GetCachedBrush(RGB(0x80, 0x80, 0x80));
			RECT line = {0, IE_BAR_H - 1, rc.right, IE_BAR_H};
			FillRect(hdc, &line, pen);
			SetBkMode(hdc, TRANSPARENT);
			HFONT f = GetCachedFont(14, FW_NORMAL, false, "SimSun");
			HGDIOBJ of = SelectObject(hdc, f);
			SetTextColor(hdc, RGB(0, 0, 0));
			for (int i = 0; i < 8; i++) {
				RECT b; IEBarButtonRect(i, &b, rc.right);
				FillRect(hdc, &b, GetCachedBrush(COLOR_BUTTON_FACE));
				Draw3DRect(hdc, &b, true);
				DrawTextA(hdc, IEBarButtonName(i), -1, &b, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
			}
			IELoadBookmarks();
			RECT bmBar = {0, IE_BAR_H, rc.right, IE_BAR_H + IE_BM_H};
			FillRect(hdc, &bmBar, GetCachedBrush(RGB(0xC0, 0xC0, 0xC0)));
			RECT bmLine = {0, IE_BAR_H, rc.right, IE_BAR_H + 1};
			FillRect(hdc, &bmLine, GetCachedBrush(RGB(0x80, 0x80, 0x80)));
			for (size_t i = 0; i < g_ieBm.size(); i++) {
				RECT b; IEBmRect((int)i, &b, rc.right);
				if (b.right <= b.left) break;
				FillRect(hdc, &b, GetCachedBrush(RGB(0xE8, 0xE8, 0xE8)));
				FrameRect(hdc, &b, (HBRUSH)GetStockObject(GRAY_BRUSH));
				SetTextColor(hdc, RGB(0, 0, 0x80));
				DrawTextA(hdc, g_ieBm[i].first.c_str(), -1, &b, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
			}
			IEWin* iw = IEOf(hWnd);
			RECT body = {0, IE_BAR_H + IE_BM_H, rc.right, rc.bottom};
			if (!iw || !iw->web) {
				FillRect(hdc, &body, GetCachedBrush(RGB(0xFF, 0xFF, 0xFF)));
				const char* tip = "正在加载 Chromium 内核...";
				if (g_ieError == 1) tip = "缺少 WebView2Loader.dll（应放在 D:\\win3.1\\ 下）";
				else if (g_ieError == 2) tip = "WebView2Loader.dll 里没有 CreateCoreWebView2EnvironmentWithOptions";
				else if (g_ieError == 3) tip = "创建 WebView2 环境失败：请确认已安装 WebView2 运行库（Edge 内核）";
				else if (g_ieError == 4) tip = "创建 WebView2 控制器失败";
				SetTextColor(hdc, RGB(0x60, 0x60, 0x60));
				DrawTextA(hdc, tip, -1, &body, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
			} else if (g_ieError) {
				FillRect(hdc, &body, GetCachedBrush(RGB(0xFF, 0xFF, 0xFF)));
			}
			SelectObject(hdc, of);
			EndPaint(hWnd, &ps);
			return 0;
		}
		case WM_LBUTTONDOWN: {
			POINT pt = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
			RECT rc; GetClientRect(hWnd, &rc);
			IEWin* iw = IEOf(hWnd);
			if (pt.y >= IE_BAR_H && pt.y < IE_BAR_H + IE_BM_H) {
				IELoadBookmarks();
				for (size_t i = 0; i < g_ieBm.size(); i++) {
					RECT b; IEBmRect((int)i, &b, rc.right);
					if (b.right <= b.left) break;
					if (PtInRect(&b, pt)) { if (iw) IENavigate(iw, g_ieBm[i].second.c_str()); return 0; }
				}
				return 0;
			}
			for (int i = 0; i < 8; i++) {
				RECT b; IEBarButtonRect(i, &b, rc.right);
				if (!PtInRect(&b, pt)) continue;
				if (!iw) break;
				if (i == 0) { if (iw->web) iw->web->GoBack(); }
				else if (i == 1) { if (iw->web) iw->web->GoForward(); }
				else if (i == 2) { if (iw->web) iw->web->Stop(); }
				else if (i == 3) { if (iw->web) iw->web->Reload(); }
				else if (i == 4) { IENavigate(iw, iw->home); }
				else if (i == 5) { IEGoFromEdit(iw); }
				else if (i == 6) { IEOpenFileDialog(iw); }
				else {
					const char* u = iw->current[0] ? iw->current : iw->home;
					std::string nm = u;
					size_t sp = nm.find("://");
					if (sp != std::string::npos) nm = nm.substr(sp + 3);
					size_t slash = nm.find('/');
					if (slash != std::string::npos) nm = nm.substr(0, slash);
					if (nm.empty()) nm = "新书签";
					if (!IESaveBookmark(nm.c_str(), u))
						MessageBoxA(hWnd, "这一页已经在书签栏里了。", "IE 浏览器 - 收藏", MB_OK | MB_ICONINFORMATION);
					InvalidateRect(hWnd, NULL, TRUE);
				}
				break;
			}
			break;
		}
		case WM_APP + 30: {          // 调试/自检：截取当前页面
			IEWin* iw = IEOf(hWnd);
			if (iw) {
				char tmp[MAX_PATH] = "", cap[MAX_PATH] = "";
				GetTempPathA(MAX_PATH, tmp);
				sprintf(cap, "%swin31_ie_cap.png", tmp);
				IECapture(iw, cap);
			}
			break;
		}
		case WM_APP + 20: {          // 地址栏回车
			IEWin* iw = IEOf(hWnd);
			if (iw) IEGoFromEdit(iw);
			break;
		}
		case WM_DESTROY: {
			IEWin* iw = IEOf(hWnd);
			if (iw) {
				if (iw->web) { iw->web->Release(); iw->web = NULL; }
				if (iw->ctrl) { iw->ctrl->Close(); iw->ctrl->Release(); iw->ctrl = NULL; }
				for (size_t i = 0; i < g_ieWins.size(); i++)
					if (g_ieWins[i] == iw) { g_ieWins.erase(g_ieWins.begin() + i); break; }
				delete iw;
			}
			HWND edit = GetDlgItem(hWnd, IE_EDIT_ID);
			if (edit) g_ieEditOrig.erase(edit);
			break;
		}
	}
	return DefWindowProc(hWnd, msg, wParam, lParam);
}

// ======================== 通用应用程序窗口过程 ========================
LRESULT CALLBACK AppWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	return DefWindowProc(hWnd, msg, wParam, lParam);
}

// ======================== 主函数 ========================

// ---------- 小工具 ----------
static int ShareEncodeJpegClsid(CLSID* clsid) {
	UINT num = 0, size = 0;
	if (Gdiplus::GetImageEncodersSize(&num, &size) != Gdiplus::Ok || size == 0) return 0;
	Gdiplus::ImageCodecInfo* info = (Gdiplus::ImageCodecInfo*)malloc(size);
	if (!info) return 0;
	Gdiplus::GetImageEncoders(num, size, info);
	int ok = 0;
	for (UINT i = 0; i < num; i++) {
		if (wcscmp(info[i].MimeType, L"image/jpeg") == 0) { *clsid = info[i].Clsid; ok = 1; break; }
	}
	free(info);
	return ok;
}

static bool ShareIsOwnWindow(HWND h) {
	DWORD pid = 0;
	GetWindowThreadProcessId(h, &pid);
	return pid == GetCurrentProcessId();
}

// 从顶层到底层收集本进程的窗口（含桌面主窗）
static void ShareCollectWindows(std::vector<HWND>& out) {
	out.clear();
	HWND h = GetTopWindow(NULL);
	while (h) {
		if (ShareIsOwnWindow(h)) out.push_back(h);
		h = GetNextWindow(h, GW_HWNDNEXT);
	}
}

// 合成一帧并编码成 JPEG（必须在 UI 线程调用）
static bool ShareCaptureJpeg(int outW, std::string& out) {
	if (!g_hDesktop || !IsWindow(g_hDesktop)) return false;
	RECT dr;
	GetWindowRect(g_hDesktop, &dr);
	int W = dr.right - dr.left, H = dr.bottom - dr.top;
	if (W <= 0 || H <= 0) return false;
	if (outW < 200) outW = 200;
	if (outW > 1000) outW = 1000;

	HDC screenDC = GetDC(NULL);
	if (!screenDC) return false;
	HDC mem = CreateCompatibleDC(screenDC);
	HBITMAP bmp = CreateCompatibleBitmap(screenDC, W, H);
	if (!mem || !bmp) {
		if (mem) DeleteDC(mem);
		if (bmp) DeleteObject(bmp);
		ReleaseDC(NULL, screenDC);
		return false;
	}
	HGDIOBJ oldBmp = SelectObject(mem, bmp);
	RECT rc = {0, 0, W, H};
	FillRect(mem, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));

	// 底 -> 顶 依次把每个窗口画进合成位图（含非客户区，用 PW_RENDERFULLCONTENT）
	std::vector<HWND> wins;
	ShareCollectWindows(wins);
	for (int i = (int)wins.size() - 1; i >= 0; i--) {
		HWND h = wins[i];
		if (!IsWindow(h) || !IsWindowVisible(h) || IsIconic(h)) continue;
		RECT wr;
		GetWindowRect(h, &wr);
		SetViewportOrgEx(mem, wr.left - dr.left, wr.top - dr.top, NULL);
		PrintWindow(h, mem, 0);
	}
	SetViewportOrgEx(mem, 0, 0, NULL);

	int ow = outW, oh = (int)((double)H * outW / W + 0.5);
	if (oh < 1) oh = 1;

	Gdiplus::Bitmap src(bmp, NULL);
	Gdiplus::Bitmap dst(ow, oh, PixelFormat24bppRGB);
	bool ok = false;
	if (dst.GetLastStatus() == Gdiplus::Ok) {
		Gdiplus::Graphics g(&dst);
		g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBilinear);
		g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
		g.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
		g.DrawImage(&src, Gdiplus::Rect(0, 0, ow, oh), 0, 0, W, H, Gdiplus::UnitPixel);
		CLSID clsid;
		if (ShareEncodeJpegClsid(&clsid)) {
			IStream* st = NULL;
			if (CreateStreamOnHGlobal(NULL, TRUE, &st) == S_OK) {
				ULONG q = 74;
				Gdiplus::EncoderParameters ep;
				ep.Count = 1;
				ep.Parameter[0].Guid = Gdiplus::EncoderQuality;
				ep.Parameter[0].Type = Gdiplus::EncoderParameterValueTypeLong;
				ep.Parameter[0].NumberOfValues = 1;
				ep.Parameter[0].Value = &q;
				if (dst.Save(st, &clsid, &ep) == Gdiplus::Ok) {
					STATSTG stat;
					ZeroMemory(&stat, sizeof(stat));
					if (st->Stat(&stat, STATFLAG_NONAME) == S_OK) {
						SIZE_T sz = (SIZE_T)stat.cbSize.QuadPart;
						HGLOBAL hg = NULL;
						if (GetHGlobalFromStream(st, &hg) == S_OK) {
							void* p = GlobalLock(hg);
							if (p && sz > 0) {
								out.assign((const char*)p, sz);
								ok = true;
							}
							if (p) GlobalUnlock(hg);
						}
					}
				}
				st->Release();
			}
		}
	}

	SelectObject(mem, oldBmp);
	DeleteObject(bmp);
	DeleteDC(mem);
	ReleaseDC(NULL, screenDC);
	return ok;
}

// 服务线程请求一帧：PostMessage 到 UI 线程，等它画完
static bool ShareRequestFrame(int outW, std::string& out, int timeoutMs) {
	if (!g_hDesktop || !g_shareCapEvent) return false;
	EnterCriticalSection(&g_shareCapCs);
	InterlockedIncrement(&g_shareReqTotal);
	// 多客户端共用同一帧：同宽度 90ms 内直接复用，避免每个人各抓一次
	if (g_shareFrameW == outW && !g_shareFrameCache.empty() &&
		GetTickCount() - g_shareFrameAt < 90) {
		out = g_shareFrameCache;
		LeaveCriticalSection(&g_shareCapCs);
		return true;
	}
	ResetEvent(g_shareCapEvent);
	g_shareCapBuf.clear();
	PostMessage(g_hDesktop, SHARE_MSG_CAP, (WPARAM)outW, 0);
	bool ok = false;
	if (WaitForSingleObject(g_shareCapEvent, (DWORD)timeoutMs) == WAIT_OBJECT_0 && !g_shareCapBuf.empty()) {
		out.swap(g_shareCapBuf);
		g_shareCapBuf.clear();
		g_shareFrameCache = out;
		g_shareFrameW = outW;
		g_shareFrameAt = GetTickCount();
		InterlockedIncrement(&g_shareCapTotal);
		ok = true;
	}
	LeaveCriticalSection(&g_shareCapCs);
	return ok;
}

// ---------- 输入注入 ----------
static void ShareScreenPt(int nx, int ny, int& sx, int& sy) {
	RECT dr;
	GetWindowRect(g_hDesktop, &dr);
	int w = dr.right - dr.left, h = dr.bottom - dr.top;
	if (nx < 0) nx = 0;
	if (nx > 1000) nx = 1000;
	if (ny < 0) ny = 0;
	if (ny > 1000) ny = 1000;
	sx = dr.left + (int)((double)w * nx / 1000.0);
	sy = dr.top + (int)((double)h * ny / 1000.0);
}

// 接受键盘/鼠标前，确保桌面这一组窗口在其它程序之上，注入的点击才落得进来
static void ShareRaiseOwn() {
	if (!g_hDesktop) return;
	SetWindowPos(g_hDesktop, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
	{
		// 抢前台必须附加到当前前台线程，否则 SetForegroundWindow 会被系统拒绝，
		// 菜单弹不出来、键盘也进不来
		HWND fg = GetForegroundWindow();
		DWORD fgTid = fg ? GetWindowThreadProcessId(fg, NULL) : 0;
		DWORD myTid = GetCurrentThreadId();
		if (fgTid && fgTid != myTid) AttachThreadInput(myTid, fgTid, TRUE);
		SetForegroundWindow(g_hDesktop);
		SetActiveWindow(g_hDesktop);
		SetFocus(g_hDesktop);
		if (fgTid && fgTid != myTid) AttachThreadInput(myTid, fgTid, FALSE);
	}
}

static void ShareMouseButton(DWORD flag) {
	INPUT in;
	ZeroMemory(&in, sizeof(in));
	in.type = INPUT_MOUSE;
	in.mi.dwFlags = flag;
	SendInput(1, &in, sizeof(INPUT));
}

static void ShareWheel(int delta) {
	INPUT in;
	ZeroMemory(&in, sizeof(in));
	in.type = INPUT_MOUSE;
	in.mi.dwFlags = MOUSEEVENTF_WHEEL;
	in.mi.mouseData = (DWORD)(-delta * 120);
	SendInput(1, &in, sizeof(INPUT));
}

static void ShareKeyEvent(WORD vk, bool up) {
	INPUT in;
	ZeroMemory(&in, sizeof(in));
	in.type = INPUT_KEYBOARD;
	in.ki.wVk = vk;
	in.ki.wScan = (WORD)MapVirtualKey(vk, MAPVK_VK_TO_VSC);
	in.ki.dwFlags = up ? KEYEVENTF_KEYUP : 0;
	SendInput(1, &in, sizeof(INPUT));
}

static void ShareKeyTap(WORD vk) {
	ShareKeyEvent(vk, false);
	Sleep(30);
	ShareKeyEvent(vk, true);
}

static void ShareKeyCombo(WORD mod, WORD vk) {
	ShareKeyEvent(mod, false);
	ShareKeyEvent(vk, false);
	Sleep(30);
	ShareKeyEvent(vk, true);
	ShareKeyEvent(mod, true);
}

static std::wstring ShareWideUtf8(const std::string& u8) {
	if (u8.empty()) return std::wstring();
	int n = MultiByteToWideChar(CP_UTF8, 0, u8.c_str(), (int)u8.size(), NULL, 0);
	if (n <= 0) return std::wstring();
	std::wstring w;
	w.resize(n);
	MultiByteToWideChar(CP_UTF8, 0, u8.c_str(), (int)u8.size(), &w[0], n);
	return w;
}

static void ShareSetClipboardText(const std::wstring& w) {
	if (!OpenClipboard(g_hDesktop)) return;
	EmptyClipboard();
	HGLOBAL hg = GlobalAlloc(GMEM_MOVEABLE, (w.size() + 1) * sizeof(wchar_t));
	if (hg) {
		void* p = GlobalLock(hg);
		if (p) {
			memcpy(p, w.c_str(), (w.size() + 1) * sizeof(wchar_t));
			GlobalUnlock(hg);
			SetClipboardData(CF_UNICODETEXT, hg);
		}
	}
	CloseClipboard();
}

static HWND ShareFocusWindow() {
	GUITHREADINFO gti;
	ZeroMemory(&gti, sizeof(gti));
	gti.cbSize = sizeof(gti);
	if (GetGUIThreadInfo(0, &gti)) {
		if (gti.hwndFocus) return gti.hwndFocus;
		if (gti.hwndActive) return gti.hwndActive;
	}
	return GetActiveWindow();
}

// 文字输入：ASCII 走 WM_CHAR（跟真人敲键一样），非 ASCII 走剪贴板 + Ctrl+V
static void ShareTypeText(const std::string& u8) {
	if (u8.empty()) return;
	bool ascii = true;
	for (size_t i = 0; i < u8.size(); i++) {
		unsigned char c = (unsigned char)u8[i];
		if (c >= 0x80 || c == '\n' || c == '\r' || c == '\t') { ascii = false; break; }
	}
	HWND focus = ShareFocusWindow();
	if (ascii && focus) {
		for (size_t i = 0; i < u8.size(); i++) PostMessageA(focus, WM_CHAR, (WPARAM)(unsigned char)u8[i], 1);
		return;
	}
	std::wstring w = ShareWideUtf8(u8);
	if (w.empty()) return;
	ShareSetClipboardText(w);
	Sleep(20);
	ShareKeyCombo(VK_CONTROL, 'V');
}

static void ShareDoInput(const std::string& q);

// ---------- HTTP ----------
static std::string ShareUrlDecode(const std::string& s) {
	std::string r;
	for (size_t i = 0; i < s.size(); i++) {
		if (s[i] == '+') r += ' ';
		else if (s[i] == '%' && i + 2 < s.size()) {
			int hi = 0, lo = 0;
			char a = s[i + 1], b = s[i + 2];
			hi = (a >= '0' && a <= '9') ? a - '0' : (a >= 'a' && a <= 'f') ? a - 'a' + 10 : (a >= 'A' && a <= 'F') ? a - 'A' + 10 : -1;
			lo = (b >= '0' && b <= '9') ? b - '0' : (b >= 'a' && b <= 'f') ? b - 'a' + 10 : (b >= 'A' && b <= 'F') ? b - 'A' + 10 : -1;
			if (hi >= 0 && lo >= 0) { r += (char)((hi << 4) | lo); i += 2; }
			else r += s[i];
		}
		else r += s[i];
	}
	return r;
}

static std::string ShareParam(const std::string& q, const char* key, const char* defv) {
	std::string k(key);
	size_t pos = 0;
	while (pos < q.size()) {
		size_t amp = q.find('&', pos);
		std::string kv = q.substr(pos, (amp == std::string::npos ? q.size() : amp) - pos);
		size_t eq = kv.find('=');
		if (eq != std::string::npos) {
			if (kv.substr(0, eq) == k) return ShareUrlDecode(kv.substr(eq + 1));
		}
		if (amp == std::string::npos) break;
		pos = amp + 1;
	}
	return std::string(defv);
}

static void ShareSendAll(SOCKET s, const void* data, size_t len) {
	const char* p = (const char*)data;
	while (len > 0) {
		int n = send(s, p, (int)(len > 65535 ? 65535 : len), 0);
		if (n <= 0) return;
		p += n;
		len -= (size_t)n;
	}
}

static void ShareSendResponse(SOCKET s, const char* status, const char* ctype, const std::string& body) {
	char head[512];
	sprintf(head,
			"HTTP/1.1 %s\r\n"
			"Content-Type: %s\r\n"
			"Content-Length: %d\r\n"
			"Cache-Control: no-store, no-cache, must-revalidate\r\n"
			"Pragma: no-cache\r\n"
			"Expires: 0\r\n"
			"Connection: close\r\n"
			"Access-Control-Allow-Origin: *\r\n\r\n",
			status, ctype, (int)body.size());
	ShareSendAll(s, head, strlen(head));
	if (!body.empty()) ShareSendAll(s, body.data(), body.size());
}

static void ShareSendText(SOCKET s, const char* status, const std::string& body) {
	ShareSendResponse(s, status, "text/plain; charset=utf-8", body);
}

// 远端页面：GBK 编码（-fexec-charset=GBK 会把字面量自动转成 GBK）
static const char* SharePage() {
	return R"HTML(<!DOCTYPE html>
<html><head>
<meta charset="gbk">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<meta name="format-detection" content="telephone=no">
<title>Windows 3.1 桌面 - 局域网共享</title>
<style>
html,body{margin:0;padding:0;height:100%;background:#008080;font-family:SimSun,"宋体",Tahoma,monospace;font-size:13px;color:#000;-webkit-text-size-adjust:100%;overflow:hidden}
#bar{position:fixed;left:0;right:0;top:0;background:#c0c0c0;border-bottom:2px solid #000;padding:3px;z-index:9}
#title{background:#000080;color:#fff;padding:4px 8px;font-weight:bold;border:1px solid #000;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
#tools{padding:4px 2px 2px 2px;white-space:normal;overflow:hidden}
@media (max-width:560px){.b{padding:2px 6px;font-size:12px;margin-right:3px}}
.b{display:inline-block;background:#c0c0c0;border:2px solid #fff;border-right-color:#404040;border-bottom-color:#404040;padding:3px 9px;margin-right:4px;cursor:pointer;font-family:SimSun,monospace;font-size:13px;color:#000;white-space:nowrap;vertical-align:middle}
.b:active{border-color:#404040 #fff #fff #404040;padding:4px 8px 2px 10px}
#stage{position:fixed;left:0;right:0;overflow:auto;background:#008080;-webkit-overflow-scrolling:touch}
#scr{display:block;margin:0 auto;border:0;image-rendering:auto;cursor:default}
#stat{position:fixed;left:0;right:0;bottom:0;height:22px;line-height:22px;background:#c0c0c0;border-top:1px solid #808080;padding:0 6px;font-size:12px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
#load{position:fixed;left:0;right:0;text-align:center;color:#fff;font-size:14px;z-index:8}
#tin{position:fixed;left:-9999px;top:0;width:10px;height:10px;opacity:0}
</style>
</head><body>
<div id="bar">
 <div id="title">Windows 3.1 桌面 &middot; 局域网共享</div>
 <div id="tools">
  <span class="b" id="bFit">适应宽度</span><span class="b" id="bIn">放大 +</span><span class="b" id="bOut">缩小 -</span><span class="b" id="bKey">键盘</span><span class="b" id="bSnd">声音：开</span><span class="b" id="bRel">重连</span><span class="b" id="bFull">全屏</span><span class="b" id="bUp">上传文件</span>
 </div>
</div>
<div id="stage"><img id="scr" alt="正在连接主机...">
<div id="load">正在连接主机桌面...</div>
</div>
<div id="stat">就绪</div>
<textarea id="tin" autocapitalize="off" autocomplete="off"></textarea>
<script type="text/javascript">
var img=document.getElementById('scr'),stage=document.getElementById('stage');
var bar=document.getElementById('bar'),stat=document.getElementById('stat'),load=document.getElementById('load');
var tin=document.getElementById('tin');
var zoom=1,fitPx=0,frames=0,fpsT=0,fps=0,wReq=800,pressed=false,lastTap=0,lx=0,ly=0,touchMode=false,dead=false,sndOn=true,sndSeq=-1,sndPrimed=false,beepCache={};
var stickMsg='',stickT=0;function setStat(m,keep){stat.textContent=m;if(keep){stickMsg=m;stickT=nowMs()+5000;}}
function nowMs(){return (new Date()).getTime();}
function layout(){
 var h=bar.offsetHeight;
 stage.style.top=h+'px';stage.style.bottom='22px';
 load.style.top=(h+60)+'px';
 var vw=stage.clientWidth||document.documentElement.clientWidth||360;
 var vh=stage.clientHeight||((window.innerHeight||700)-h-22)||200;
 var dpr=window.devicePixelRatio||1;
 var byW=vw*dpr, byH=(vh*dpr)*1000/700;
 wReq=Math.round(byW<byH?byW:byH);
 if(wReq<200)wReq=200;if(wReq>1000)wReq=1000;
 fitPx=Math.round(wReq/dpr);
 if(fitPx<180)fitPx=180;
 if(zoom===1){img.style.width=fitPx+'px';img.style.height='auto';
  var ih=Math.round(fitPx*700/1000);
  img.style.marginTop=(vh-ih>20?Math.round((vh-ih)/2):0)+'px';}
}
function send(q){try{var o=new Image();o.src='/input?'+q+'&r='+nowMs();}catch(e){}}

// ---- 声音转发：主机响提示音时，远端跟着放同一段音效 ----
function beepUrl(t){return '/beep.wav?t='+t;}
function playBeep(t){
 if(!sndOn)return;
 try{
  var a=beepCache[t];
  if(!a){if(!window.Audio)return;a=new Audio(beepUrl(t));beepCache[t]=a;}
  try{a.currentTime=0;}catch(e){}
  a.play();
 }catch(e){}
}
function primeAudio(){   // 浏览器要求先有用户操作才允许发声
 try{
  var a=new Audio(beepUrl(0x40));
  a.volume=0;
  a.play();
  setTimeout(function(){try{a.pause();}catch(e){}},60);
 }catch(e){}
}
function sndPoll(){
 if(!sndOn){setTimeout(sndPoll,1000);return;}
 if(!window.XMLHttpRequest){setTimeout(sndPoll,2000);return;}
 var done=false;
 var go=function(){
  if(done)return;done=true;
  setTimeout(sndPoll,600);
 };
 try{
  var x=new XMLHttpRequest();
  x.open('GET','/snd?since='+(sndSeq<0?-1:sndSeq)+'&r='+nowMs(),true);
  x.onreadystatechange=function(){
   if(x.readyState!==4)return;
   try{
    if(x.status===200&&x.responseText){
     var lines=x.responseText.split('\n');
     var mx=parseInt(lines[0],10);
     var list=(lines[1]||'').split(' ');
     if(sndSeq<0){sndSeq=mx?mx:0;}           // 首次连接不补放历史音效
     else{
      for(var i=0;i<list.length;i++){
       if(!list[i])continue;
       var kv=list[i].split(':');
       var no=parseInt(kv[0],10),ty=parseInt(kv[1],10);
       if(no>sndSeq&&!isNaN(ty))playBeep(ty);
      }
      if(mx&&mx>sndSeq)sndSeq=mx;
     }
    }
   }catch(e){}
   go();
  };
  setTimeout(function(){try{x.abort();}catch(e){}go();},2500);
  x.send(null);
 }catch(e){ setTimeout(sndPoll,1500); }
}
function norm(e){
 var cx,cy;
 if(e.touches&&e.touches.length){cx=e.touches[0].clientX;cy=e.touches[0].clientY;}
 else if(e.changedTouches&&e.changedTouches.length){cx=e.changedTouches[0].clientX;cy=e.changedTouches[0].clientY;}
 else {cx=e.clientX;cy=e.clientY;}
 var r=img.getBoundingClientRect?img.getBoundingClientRect():{left:0,top:0,width:img.offsetWidth,height:img.offsetHeight};
 var nx=Math.round((cx-r.left)/r.width*1000),ny=Math.round((cy-r.top)/r.height*1000);
 if(r.width<=0||r.height<=0)return [500,500];
 if(nx<0)nx=0;if(nx>1000)nx=1000;if(ny<0)ny=0;if(ny>1000)ny=1000;
 return [nx,ny];
}
function doDown(e){
 if(e&&e.preventDefault)e.preventDefault();
 pressed=true;
 if(!sndPrimed){sndPrimed=true;primeAudio();}
 var p=norm(e);
 send('ev=down&x='+p[0]+'&y='+p[1]);
 var t=nowMs();
 if(t-lastTap<330&&Math.abs(p[0]-lx)<60&&Math.abs(p[1]-ly)<60){send('ev=dbl&x='+p[0]+'&y='+p[1]);lastTap=0;}
 else lastTap=t;
 lx=p[0];ly=p[1];
}
function doMove(e){
 if(!pressed)return;
 if(e&&e.preventDefault)e.preventDefault();
 var p=norm(e);
 send('ev=move&x='+p[0]+'&y='+p[1]);
}
function doUp(e){
 pressed=false;
 send('ev=up');
}
function hook(){
 if(stage.addEventListener){
  stage.addEventListener('touchstart',function(e){touchMode=true;doDown(e);},false);
  stage.addEventListener('touchmove',function(e){doMove(e);},false);
  stage.addEventListener('touchend',function(e){doUp(e);},false);
  stage.addEventListener('touchcancel',function(e){doUp(e);},false);
  stage.addEventListener('mousedown',function(e){if(touchMode)return;doDown(e);},false);
  stage.addEventListener('mousemove',function(e){if(touchMode)return;doMove(e);},false);
  stage.addEventListener('mouseup',function(e){if(touchMode)return;doUp(e);},false);
  stage.addEventListener('mouseleave',function(e){if(pressed)doUp(e);},false);
  stage.addEventListener('contextmenu',function(e){e.preventDefault();var p=norm(e);send('ev=rclick&x='+p[0]+'&y='+p[1]);},false);
  stage.addEventListener('mousewheel',function(e){if(zoom<1.2){e.preventDefault();var p=norm(e);send('ev=wheel&x='+p[0]+'&y='+p[1]+'&d='+(e.wheelDeltaY<0?-1:1));}},false);
  stage.addEventListener('DOMMouseScroll',function(e){if(zoom<1.2){e.preventDefault();var p=norm(e);send('ev=wheel&x='+p[0]+'&y='+p[1]+'&d='+(e.detail>0?-1:1));}},false);
 }
 window.onkeydown=function(e){
  var k=e.keyCode||e.which; if(!k)return;
  if(tin.value){return;}
  var special=(k===13||k===8||k===27||k===9||k===46||(k>=37&&k<=40)||(k>=112&&k<=123)||k===32||k===36||k===35);
  if(!special)return;
  if(e.preventDefault)e.preventDefault();
  send('ev=key&k='+k);
 };
 tin.oninput=function(){var v=tin.value;if(v){send('ev=text&t='+encodeURIComponent(v));tin.value='';}};
 tin.onkeydown=function(e){var k=e.keyCode||e.which;if(k===13||k===8||k===27){if(e.preventDefault)e.preventDefault();send('ev=key&k='+k);}else if(k===9){send('ev=key&k='+k);}};
 window.onresize=function(){layout();};
}
function tick(){
 if(dead)return;
 layout();
 img.src='/frame.jpg?w='+wReq+'&r='+nowMs();
}
img.onload=function(){
 frames++;
 if(load)load.style.display='none';
 var t=nowMs();
 if(!fpsT)fpsT=t;
 if(t-fpsT>1500){fps=Math.round(frames*1000/(t-fpsT));frames=0;fpsT=t;
  if(!(stickMsg&&nowMs()<stickT)){stat.innerHTML='已连接 &middot; '+img.naturalWidth+'&times;'+img.naturalHeight+' &middot; '+fps+' fps &middot; 点击画面操作，标题栏可拖动窗口';}}
 setTimeout(tick,110);
};
img.onerror=function(){
 if(load){load.style.display='block';load.innerHTML='主机暂时没有响应，正在重试...';}
 setTimeout(tick,1200);
};
document.getElementById('bFit').onclick=function(){zoom=1;layout();stat.innerHTML='显示：适应屏幕';};
document.getElementById('bIn').onclick=function(){if(zoom<4){zoom=zoom*1.5;img.style.width=Math.round(fitPx*zoom)+'px';stat.innerHTML='显示：'+(Math.round(zoom*100))+'% （可滑动查看）';}};
document.getElementById('bOut').onclick=function(){if(zoom>1){zoom=zoom/1.5;if(zoom<1){zoom=1;}if(zoom===1){layout();}else{img.style.width=Math.round(fitPx*zoom)+'px';}stat.innerHTML='显示：'+(Math.round(zoom*100))+'%';}};
document.getElementById('bKey').onclick=function(){tin.value='';tin.focus();stat.innerHTML='键盘已开启：在输入法里打字即可送到主机（回车发送）';};
document.getElementById('bRel').onclick=function(){dead=false;fpsT=0;frames=0;tick();};
document.getElementById('bSnd').onclick=function(){
 sndOn=!sndOn;
 this.innerHTML=sndOn?'声音：开':'声音：关';
 stat.innerHTML=sndOn?'声音已打开（主机提示音会同步播放）':'声音已关闭';
 if(sndOn&&!sndPrimed){sndPrimed=true;primeAudio();}
};
document.getElementById('bFull').onclick=function(){
 var d=document.documentElement;
 if(d.requestFullscreen){d.requestFullscreen();}
 else if(d.webkitRequestFullScreen){d.webkitRequestFullScreen();}
 else if(d.msRequestFullscreen){d.msRequestFullscreen();}
 stat.innerHTML='全屏模式';
};
layout();hook();tick();sndPoll();
var bUp=document.getElementById('bUp');
var filePick=document.createElement('input');filePick.type='file';filePick.style.display='none';
document.body.appendChild(filePick);
if(bUp){bUp.onclick=function(){filePick.click();};
 filePick.onchange=function(){
  var f=filePick.files&&filePick.files[0];if(!f)return;
  setStat('正在上传 '+f.name+' ...',true);
  var rd=new FileReader();
  rd.onload=function(){
   var x=new XMLHttpRequest();
   x.open('POST','/upload?name='+encodeURIComponent(f.name),true);
   x.setRequestHeader('Content-Type','application/octet-stream');
   x.onload=function(){setStat('已上传：D:\\win3.1\\INBOX\\'+f.name,true);};
   x.onerror=function(){setStat('上传失败（检查主机是否还在运行）',true);};
   x.send(rd.result);
  };
  rd.onerror=function(){setStat('读取文件失败',true);};
  rd.readAsArrayBuffer(f);
  filePick.value='';
 };
}
</script>
</body></html>)HTML";
}

// ---------- 声音转发 ----------
static void ShareInitSound() {
	if (!g_sndCsInit) {
		InitializeCriticalSection(&g_sndCs);
		ZeroMemory(g_sndNo, sizeof(g_sndNo));
		ZeroMemory(g_sndType, sizeof(g_sndType));
		g_sndCsInit = true;
	}
}

static void AppBeep(int type) {
	MessageBeep((UINT)type);
	ShareNotifySound((int)type);
}

static void ShareNotifySound(int type) {
	if (!g_sndCsInit) return;
	EnterCriticalSection(&g_sndCs);
	LONG s = InterlockedIncrement(&g_sndSeq);
	int k = (int)(s & 63);
	g_sndNo[k] = (int)s;
	g_sndType[k] = type;
	LeaveCriticalSection(&g_sndCs);
}

static void ShareSndList(std::string& out, int since) {
	out.clear();
	if (!g_sndCsInit) { out = "0\n\n"; return; }
	EnterCriticalSection(&g_sndCs);
	LONG mx = g_sndSeq;
	LONG from = (since < 0) ? 0 : (LONG)since;
	if (mx - from > 63) from = mx - 63;      // 落后太多就只补最近 64 个
	char b[512];
	sprintf(b, "%d\n", (int)mx);
	out += b;
	for (LONG i = from + 1; i <= mx; i++) {
		int k = (int)(i & 63);
		if (g_sndNo[k] != (int)i) continue;
		sprintf(b, "%d:%d ", (int)i, g_sndType[k]);
		out += b;
	}
	LeaveCriticalSection(&g_sndCs);
	out += "\n";
}

// 生成一段 16bit 单声道 22050Hz 的提示音 WAV
static std::string ShareBeepWav(int type) {
	struct Tone { int hz; int ms; };
	Tone t[3];
	int n = 0;
	switch (type) {
	case 0x10: t[n++] = {500, 100}; t[n++] = {380, 150}; break;   // 错误
	case 0x20: t[n++] = {720, 90};  t[n++] = {560, 110}; break;   // 问号
	case 0x30: t[n++] = {990, 80};  t[n++] = {780, 130}; break;   // 感叹
	case 0x40: t[n++] = {880, 150}; break;                        // 提示
	default:   t[n++] = {660, 150}; break;
	}
	const int rate = 22050;
	std::vector<short> pcm;
	for (int i = 0; i < n; i++) {
		int cnt = rate * t[i].ms / 1000;
		int fade = rate / 200;              // 5ms 淡入淡出，避免爆音
		if (fade < 1) fade = 1;
		for (int j = 0; j < cnt; j++) {
			double ph = 6.28318530718 * t[i].hz * j / rate;
			double amp = 0.35;
			if (j < fade) amp *= (double)j / fade;
			if (cnt - j < fade) amp *= (double)(cnt - j) / fade;
			pcm.push_back((short)(sin(ph) * amp * 32767.0));
		}
		if (i + 1 < n) {
			int gap = rate / 100;           // 10ms 间隔
			for (int j = 0; j < gap; j++) pcm.push_back(0);
		}
	}
	std::string wav;
	int dataBytes = (int)pcm.size() * 2;
	int riffLen = 36 + dataBytes;
	auto put32 = [&](int v) { wav.push_back((char)(v & 0xFF)); wav.push_back((char)((v >> 8) & 0xFF)); wav.push_back((char)((v >> 16) & 0xFF)); wav.push_back((char)((v >> 24) & 0xFF)); };
	auto put16 = [&](int v) { wav.push_back((char)(v & 0xFF)); wav.push_back((char)((v >> 8) & 0xFF)); };
	wav += "RIFF"; put32(riffLen); wav += "WAVE";
	wav += "fmt "; put32(16); put16(1); put16(1); put32(rate); put32(rate * 2); put16(2); put16(16);
	wav += "data"; put32(dataBytes);
	for (size_t i = 0; i < pcm.size(); i++) put16((int)(unsigned short)pcm[i]);
	return wav;
}

// ---------- 局域网文件上传 ----------
static void ShareSaveUpload(SOCKET c, const std::string& req, const std::string& query) {
	std::string name = ShareParam(query, "name", "upload.bin");
	if (name.empty()) name = "upload.bin";
	for (size_t i = 0; i < name.size(); i++)
		if (name[i] == '/' || name[i] == '\\' || name[i] == ':' || name[i] == '*') name[i] = '_';
	int contentLen = 0;
	std::string low = req;
	for (size_t i = 0; i < low.size(); i++) low[i] = (char)tolower((unsigned char)low[i]);
	size_t cl = low.find("content-length:");
	if (cl != std::string::npos) contentLen = atoi(req.c_str() + cl + 15);
	size_t hdrEnd = req.find("\r\n\r\n");
	std::string body = (hdrEnd == std::string::npos) ? std::string() : req.substr(hdrEnd + 4);
	while ((int)body.size() < contentLen) {
		char buf[8192];
		int n = recv(c, buf, sizeof(buf), 0);
		if (n <= 0) break;
		body.append(buf, (size_t)n);
	}
	if (contentLen > 0 && (int)body.size() > contentLen) body.resize(contentLen);
	CreateDirectoryA("D:\\win3.1\\INBOX", NULL);
	char save[MAX_PATH];
	sprintf(save, "D:\\win3.1\\INBOX\\%s", name.c_str());
	FILE* f = fopen(save, "wb");
	if (!f) { ShareSendText(c, "500 Internal Error", "cannot open file"); closesocket(c); return; }
	fwrite(body.data(), 1, body.size(), f);
	fclose(f);
	char msg[600];
	sprintf(msg, "已接收 %s（%d 字节）→ %s", name.c_str(), (int)body.size(), save);
	FILE* blog = fopen("D:\\win3.1\\BOOT.LOG", "ab");
	if (blog) { fprintf(blog, "lan-upload: %s\r\n", msg); fclose(blog); }
	if (g_hDesktop) {
		char tmsg[300];
		sprintf(tmsg, "远端上传：%s（%d 字节）→ INBOX", name.c_str(), (int)body.size());
		std::string* tp = new std::string(tmsg);
		if (!PostMessageA(g_hDesktop, WM_APP + 42, 0, (LPARAM)tp)) delete tp;
	}
	ShareSendText(c, "200 OK", msg);
	shutdown(c, SD_SEND);
	closesocket(c);
}

// ---------- #33 WebSocket（RFC 6455 最小实现：握手 + 二进制帧推送） ----------
static void WsBase64(const unsigned char* in, int len, char* out, int n) {
	static const char tbl[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
	int o = 0;
	for (int i = 0; i < len && o + 4 < n; i += 3) {
		unsigned v = in[i] << 16;
		if (i + 1 < len) v |= in[i + 1] << 8;
		if (i + 2 < len) v |= in[i + 2];
		out[o++] = tbl[(v >> 18) & 63];
		out[o++] = tbl[(v >> 12) & 63];
		out[o++] = (i + 1 < len) ? tbl[(v >> 6) & 63] : '=';
		out[o++] = (i + 2 < len) ? tbl[v & 63] : '=';
	}
	out[o] = 0;
}
static bool WsAcceptKey(const char* key, char* out, int n) {
	char joined[200];
	snprintf(joined, sizeof(joined), "%s258EAFA5-E914-47DA-95CA-C5AB0DC85B11", key);
	unsigned char digest[20];
	HCRYPTPROV prov = 0;
	HCRYPTHASH hash = 0;
	bool ok = false;
	if (CryptAcquireContextA(&prov, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT)) {
		if (CryptCreateHash(prov, CALG_SHA1, 0, 0, &hash)) {
			if (CryptHashData(hash, (BYTE*)joined, (DWORD)strlen(joined), 0)) {
				DWORD dl = 20;
				if (CryptGetHashParam(hash, HP_HASHVAL, digest, &dl, 0)) ok = true;
			}
			CryptDestroyHash(hash);
		}
		CryptReleaseContext(prov, 0);
	}
	if (ok) WsBase64(digest, 20, out, n);
	return ok;
}
static bool WsSendBytes(SOCKET c, const unsigned char* data, int len) {
	// 服务端帧不做掩码：1 字节 FIN|opcode，1~3 字节长度，可能 4 字节扩展
	unsigned char hdr[10];
	hdr[0] = 0x82;   // FIN + binary
	int hl = 0;
	if (len < 126) { hdr[1] = (unsigned char)len; hl = 2; }
	else if (len < 65536) { hdr[1] = 126; hdr[2] = (unsigned char)(len >> 8); hdr[3] = (unsigned char)(len & 255); hl = 4; }
	else { hdr[1] = 127; hdr[2] = 0; hdr[3] = 0; hdr[4] = 0; hdr[5] = 0;
		   hdr[6] = (unsigned char)(len >> 24); hdr[7] = (unsigned char)(len >> 16);
		   hdr[8] = (unsigned char)(len >> 8); hdr[9] = (unsigned char)(len & 255); hl = 10; }
	if (send(c, (const char*)hdr, hl, 0) != hl) return false;
	int sentTotal = 0;
	while (sentTotal < len) {
		int r = send(c, (const char*)data + sentTotal, len - sentTotal, 0);
		if (r <= 0) return false;
		sentTotal += r;
	}
	return true;
}
static void ShareWsLoop(SOCKET c, int width) {
	DWORD tv = 100;
	setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof(tv));
	while (!g_shareStopFlag) {
		std::string jpg;
		if (!ShareRequestFrame(width, jpg, 3000)) { Sleep(120); continue; }
		if (!WsSendBytes(c, (const unsigned char*)jpg.data(), (int)jpg.size())) break;
		// 顺手收一下客户端的 close/ping，避免缓冲区堆满
		char tmp[512];
		int r = recv(c, tmp, sizeof(tmp), 0);
		if (r > 0 && (tmp[0] & 0x0F) == 0x8) break;
		Sleep(70);
	}
	closesocket(c);
}

// ---------- 请求分发 ----------
static void ShareHandleClient(SOCKET c) {
	g_shareLastReq = GetTickCount();
	DWORD tv = 3000;
	setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof(tv));
	setsockopt(c, SOL_SOCKET, SO_SNDTIMEO, (const char*)&tv, sizeof(tv));
	char buf[2048];
	int n = recv(c, buf, sizeof(buf) - 1, 0);
	if (n <= 0) { closesocket(c); return; }
	buf[n] = 0;
	std::string req(buf, (size_t)n);
	size_t sp1 = req.find(' ');
	if (sp1 == std::string::npos) { closesocket(c); return; }
	size_t sp2 = req.find(' ', sp1 + 1);
	if (sp2 == std::string::npos) sp2 = req.size();
	std::string method = req.substr(0, sp1);
	std::string target = req.substr(sp1 + 1, sp2 - sp1 - 1);
	std::string path = target, query;
	size_t qm = target.find('?');
	if (qm != std::string::npos) { path = target.substr(0, qm); query = target.substr(qm + 1); }
	// #34 鉴权：IP 白名单 + token；控制类接口（/input /upload /snd）必须过，只读的 /frame.jpg 放行
	{
		bool local = false, authed = (g_shareToken[0] == 0);
		char peerIp[40] = "";
		sockaddr_in pa;
		int pl = sizeof(pa);
		if (getpeername(c, (sockaddr*)&pa, &pl) == 0) {
			unsigned ip = ntohl(pa.sin_addr.s_addr);
			sprintf(peerIp, "%u.%u.%u.%u", ip >> 24, (ip >> 16) & 255, (ip >> 8) & 255, ip & 255);
			local = ((ip >> 24) == 127);
		}
		char allow[160] = "";
		IniGetStr("share", "AllowIP", "", allow, sizeof(allow));
		if (allow[0] && !local && strstr(allow, peerIp) == NULL) {
			ShareSendText(c, "403 Forbidden", "IP not in whitelist");
			closesocket(c);
			return;
		}
		if (g_shareToken[0]) {
			if (query.find(std::string("t=") + g_shareToken) != std::string::npos) authed = true;
			else {
				size_t rf = req.find("Referer:");
				if (rf != std::string::npos && req.find(g_shareToken, rf) != std::string::npos) authed = true;
			}
			if (local) authed = true;
		}
		if (!authed && (path == "/input" || path == "/upload" || path == "/snd")) {
			char b[256];
			sprintf(b, "需要 token：请用带 ?t= 的完整链接打开。当前 token=%s", g_shareToken);
			ShareSendText(c, "403 Forbidden", b);
			closesocket(c);
			return;
		}
	}
	// #33 WebSocket：/ws 走 RFC 6455 握手，然后按帧推 JPEG（不再靠轮询）
	if (path == "/ws") {
		size_t kp = req.find("Sec-WebSocket-Key:");
		if (kp == std::string::npos) { ShareSendText(c, "400 Bad Request", "missing Sec-WebSocket-Key"); return; }
		kp += strlen("Sec-WebSocket-Key:");
		while (kp < req.size() && (req[kp] == ' ' || req[kp] == '\t')) kp++;
		size_t ke = req.find("\r\n", kp);
		if (ke == std::string::npos) ke = req.size();
		std::string key = req.substr(kp, ke - kp);
		char accept[64] = "";
		if (!WsAcceptKey(key.c_str(), accept, sizeof(accept))) {
			ShareSendText(c, "500 Internal Server Error", "sha1 failed");
			return;
		}
		std::string resp =
			"HTTP/1.1 101 Switching Protocols\r\n"
			"Upgrade: websocket\r\n"
			"Connection: Upgrade\r\n"
			"Sec-WebSocket-Accept: " + std::string(accept) + "\r\n\r\n";
		send(c, resp.c_str(), (int)resp.size(), 0);
		int w = atoi(ShareParam(query, "w", "900").c_str());
		if (w < 320 || w > 1920) w = 900;
		ShareWsLoop(c, w);
		return;
	}
	if (method == "POST" && path == "/upload") {
		ShareSaveUpload(c, req, query);
		return;
	}

	if (path == "/" || path == "/index.html" || path == "/index.htm") {
		ShareSendResponse(c, "200 OK", "text/html; charset=gbk", std::string(SharePage()));
	} else if (path == "/frame.jpg") {
		int w = atoi(ShareParam(query, "w", "800").c_str());
		std::string jpg;
		if (ShareRequestFrame(w, jpg, 5000)) {
			ShareSendResponse(c, "200 OK", "image/jpeg", jpg);
		} else {
			ShareSendText(c, "503 Service Unavailable", "frame timeout");
		}
	} else if (path == "/input") {
		ShareDoInput(query);
		ShareSendText(c, "200 OK", "ok");
	} else if (path == "/snd") {
		int since = atoi(ShareParam(query, "since", "-1").c_str());
		std::string body;
		ShareSndList(body, since);
		ShareSendText(c, "200 OK", body);
	} else if (path == "/beep.wav") {
		int t = atoi(ShareParam(query, "t", "0").c_str());
		ShareSendResponse(c, "200 OK", "audio/wav", ShareBeepWav(t));
	} else if (path == "/info") {
		char info[256];
		sprintf(info, "Win31 desktop share on port %d, url %s\ncap_total=%d req_total=%d active=%d\n",
				g_sharePort, g_shareUrl, (int)g_shareCapTotal, (int)g_shareReqTotal, (int)g_shareActive);
		ShareSendText(c, "200 OK", std::string(info));
	} else if (path == "/favicon.ico") {
		ShareSendText(c, "204 No Content", "");
	} else {
		ShareSendText(c, "404 Not Found", "not found");
	}
	shutdown(c, SD_SEND);
	closesocket(c);
}

static void ShareDoInput(const std::string& q) {
	std::string ev = ShareParam(q, "ev", "");
	int x = atoi(ShareParam(q, "x", "500").c_str());
	int y = atoi(ShareParam(q, "y", "500").c_str());
	int sx = 0, sy = 0;
	ShareScreenPt(x, y, sx, sy);

	if (ev == "move") {
		SetCursorPos(sx, sy);
	} else if (ev == "down") {
		ShareRaiseOwn();
		SetCursorPos(sx, sy);
		Sleep(10);
		ShareMouseButton(MOUSEEVENTF_LEFTDOWN);
	} else if (ev == "up") {
		ShareMouseButton(MOUSEEVENTF_LEFTUP);
	} else if (ev == "dbl") {
		ShareRaiseOwn();
		SetCursorPos(sx, sy);
		Sleep(10);
		for (int i = 0; i < 2; i++) {
			ShareMouseButton(MOUSEEVENTF_LEFTDOWN);
			Sleep(15);
			ShareMouseButton(MOUSEEVENTF_LEFTUP);
			Sleep(25);
		}
	} else if (ev == "rclick") {
		ShareRaiseOwn();
		SetCursorPos(sx, sy);
		Sleep(10);
		ShareMouseButton(MOUSEEVENTF_RIGHTDOWN);
		Sleep(20);
		ShareMouseButton(MOUSEEVENTF_RIGHTUP);
	} else if (ev == "wheel") {
		SetCursorPos(sx, sy);
		int d = atoi(ShareParam(q, "d", "1").c_str());
		ShareWheel(d >= 0 ? 1 : -1);
	} else if (ev == "key") {
		int k = atoi(ShareParam(q, "k", "0").c_str());
		if (k > 0) ShareKeyTap((WORD)k);
	} else if (ev == "combo") {
		int m = atoi(ShareParam(q, "m", "0").c_str());
		int k = atoi(ShareParam(q, "k", "0").c_str());
		if (k > 0) ShareKeyCombo((WORD)m, (WORD)k);
	} else if (ev == "text") {
		std::string t = ShareParam(q, "t", "");
		if (!t.empty()) ShareTypeText(t);
	}
}

static DWORD WINAPI ShareClientThread(LPVOID p) {
	SOCKET c = (SOCKET)(INT_PTR)p;
	if (InterlockedIncrement(&g_shareActive) > 40) {
		InterlockedDecrement(&g_shareActive);
		closesocket(c);
		return 0;
	}
	ShareHandleClient(c);
	InterlockedDecrement(&g_shareActive);
	return 0;
}

static DWORD WINAPI ShareThreadProc(LPVOID) {
	while (!g_shareStopFlag) {
		sockaddr_in ca;
		int cl = sizeof(ca);
		SOCKET c = accept(g_shareListenSock, (sockaddr*)&ca, &cl);
		if (c == INVALID_SOCKET) {
			if (g_shareStopFlag) break;
			Sleep(50);
			continue;
		}
		DWORD tid = 0;
		HANDLE th = CreateThread(NULL, 0, ShareClientThread, (LPVOID)(INT_PTR)c, 0, &tid);
		if (th) CloseHandle(th);
		else { ShareHandleClient(c); }
	}
	return 0;
}

static const char* ShareLanIp(char* out, int n) {
	out[0] = 0;
	SOCKET s = socket(AF_INET, SOCK_DGRAM, 0);
	if (s != INVALID_SOCKET) {
		sockaddr_in dst;
		ZeroMemory(&dst, sizeof(dst));
		dst.sin_family = AF_INET;
		dst.sin_port = htons(9);
		dst.sin_addr.s_addr = inet_addr("10.255.255.255");
		if (connect(s, (sockaddr*)&dst, sizeof(dst)) == 0) {
			sockaddr_in me;
			int len = sizeof(me);
			if (getsockname(s, (sockaddr*)&me, &len) == 0) {
				strncpy(out, inet_ntoa(me.sin_addr), n - 1);
				out[n - 1] = 0;
			}
		}
		closesocket(s);
	}
	if (!out[0]) strcpy(out, "127.0.0.1");
	return out;
}

static bool ShareStart(int port) {
	if (g_shareOn) return true;
	if (!g_shareCsInit) {
		InitializeCriticalSection(&g_shareCapCs);
		g_shareCsInit = true;
	}
	if (!g_shareCapEvent) g_shareCapEvent = CreateEvent(NULL, FALSE, FALSE, NULL);
	if (!g_shareCapEvent) return false;

	WSADATA wsa;
	if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return false;

	SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (s == INVALID_SOCKET) { WSACleanup(); return false; }
	BOOL yes = TRUE;
	setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));
	sockaddr_in a;
	ZeroMemory(&a, sizeof(a));
	a.sin_family = AF_INET;
	a.sin_addr.s_addr = INADDR_ANY;
	a.sin_port = htons((u_short)port);
	if (bind(s, (sockaddr*)&a, sizeof(a)) != 0) {
		closesocket(s);
		WSACleanup();
		return false;
	}
	if (listen(s, 16) != 0) {
		closesocket(s);
		WSACleanup();
		return false;
	}

	g_shareListenSock = s;
	g_shareStopFlag = 0;
	g_sharePort = port;
	g_shareOn = true;
	// #34 共享鉴权：生成一次性 token，URL 里带 ?t=，/input 与 /upload 必须带对
	sprintf(g_shareToken, "%08X", (unsigned)(GetTickCount() ^ (rand() << 8) ^ port));
	IniSetStr("share", "Token", g_shareToken);
	ShareInitSound();
	ShareRefreshUrl();

	g_shareThr = CreateThread(NULL, 0, ShareThreadProc, NULL, 0, NULL);
	return true;
}

// DHCP 环境下地址可能变：按默认路由查一次本机 IP，变了就更新访问链接
static void ShareRefreshUrl() {
	if (!g_shareOn) return;
	char ip[64] = "";
	ShareLanIp(ip, sizeof(ip));
	char u[200];
	sprintf(u, "http://%s:%d/?t=%s", ip, g_sharePort, g_shareToken);
	if (strcmp(u, g_shareUrl) != 0) strcpy(g_shareUrl, u);
	g_shareUrlAt = GetTickCount();
}

static void ShareStop() {
	if (!g_shareOn) return;
	g_shareStopFlag = 1;
	if (g_shareListenSock != INVALID_SOCKET) {
		closesocket(g_shareListenSock);
		g_shareListenSock = INVALID_SOCKET;
	}
	if (g_shareThr) {
		WaitForSingleObject(g_shareThr, 2000);
		CloseHandle(g_shareThr);
		g_shareThr = NULL;
	}
	g_shareOn = false;
	if (g_shareTopmost && g_hDesktop) {
		SetWindowPos(g_hDesktop, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
		g_shareTopmost = false;
	}
	WSACleanup();
}

// #35 网络邻居：UDP 8766 广播发现（只发现，不传输文件）
static SOCKET g_nbSock = INVALID_SOCKET;
static std::vector<std::string> g_nbPeers;

static void NbPayload(char* out, int n) {
	char host[64] = "WIN31";
	gethostname(host, sizeof(host) - 1);
	char ip[32] = "0.0.0.0";
	ShareLanIp(ip, sizeof(ip));
	snprintf(out, n, "WIN31NB|%s|%s|%d", host, ip, g_shareOn ? g_sharePort : 0);
}
static void NbAnnounce() {
	if (g_nbSock == INVALID_SOCKET) return;
	char buf[128];
	NbPayload(buf, sizeof(buf));
	sockaddr_in to;
	memset(&to, 0, sizeof(to));
	to.sin_family = AF_INET;
	to.sin_port = htons(8766);
	to.sin_addr.s_addr = INADDR_BROADCAST;
	sendto(g_nbSock, buf, (int)strlen(buf), 0, (sockaddr*)&to, sizeof(to));
}
static bool NbStart() {
	if (g_nbSock != INVALID_SOCKET) return true;
	WSADATA wsa;
	WSAStartup(MAKEWORD(2, 2), &wsa);
	g_nbSock = socket(AF_INET, SOCK_DGRAM, 0);
	if (g_nbSock == INVALID_SOCKET) { g_nbSock = INVALID_SOCKET; return false; }
	BOOL on = TRUE;
	setsockopt(g_nbSock, SOL_SOCKET, SO_BROADCAST, (char*)&on, sizeof(on));
	sockaddr_in me;
	memset(&me, 0, sizeof(me));
	me.sin_family = AF_INET;
	me.sin_port = htons(8766);
	me.sin_addr.s_addr = INADDR_ANY;
	if (bind(g_nbSock, (sockaddr*)&me, sizeof(me)) != 0) {
		closesocket(g_nbSock);
		g_nbSock = INVALID_SOCKET;
		return false;
	}
	WSAAsyncSelect(g_nbSock, g_hDesktop, WM_APP + 80, FD_READ);
	NbAnnounce();
	return true;
}
static void NbStop() {
	if (g_nbSock != INVALID_SOCKET) {
		closesocket(g_nbSock);
		g_nbSock = INVALID_SOCKET;
		WSACleanup();
	}
}
void NbOnPacket() {
	char buf[256];
	for (int guard = 0; guard < 32; guard++) {
		sockaddr_in from;
		int fl = sizeof(from);
		int r = recvfrom(g_nbSock, buf, sizeof(buf) - 1, 0, (sockaddr*)&from, &fl);
		if (r <= 0) break;
		buf[r] = 0;
		if (strncmp(buf, "WIN31NB|", 8) != 0) continue;
		std::string rec = buf + 8;
		bool dup = false;
		for (size_t i = 0; i < g_nbPeers.size(); i++)
		if (g_nbPeers[i] == rec) dup = true;
		if (!dup && g_nbPeers.size() < 64) g_nbPeers.push_back(rec);
	}
}
static void NbRefreshList(HWND hWnd) {
	HWND lb = GetDlgItem(hWnd, 10);
	if (!lb) return;
	SendMessageA(lb, LB_RESETCONTENT, 0, 0);
	for (size_t i = 0; i < g_nbPeers.size(); i++) {
		std::string s = g_nbPeers[i];
		// name|ip|port -> "name  ip:port"
		size_t a = s.find('|'), b = s.rfind('|');
		if (a != std::string::npos && b != std::string::npos && b > a) {
			char line[200];
			snprintf(line, sizeof(line), "%-20s  %s:%s", s.substr(0, a).c_str(),
					 s.substr(a + 1, b - a - 1).c_str(), s.substr(b + 1).c_str());
			SendMessageA(lb, LB_ADDSTRING, 0, (LPARAM)line);
		}
	}
	char st[120];
	sprintf(st, "发现 %d 台设备（UDP 8766 广播）", (int)g_nbPeers.size());
	SetDlgItemTextA(hWnd, 11, st);
}
static LRESULT CALLBACK NetHoodProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_CREATE:
		CreateWindowA("STATIC", "网络邻居（本程序实例，同一局域网）", WS_CHILD | WS_VISIBLE,
					  12, 10, 330, 20, hWnd, (HMENU)12, g_hInst, NULL);
		CreateWindowA("LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL,
					  12, 34, 340, 160, hWnd, (HMENU)10, g_hInst, NULL);
		CreateWindowA("STATIC", "", WS_CHILD | WS_VISIBLE, 12, 200, 340, 20,
					  hWnd, (HMENU)11, g_hInst, NULL);
		CreateWindowA("BUTTON", "刷新", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 12, 228, 80, 28,
					  hWnd, (HMENU)1, g_hInst, NULL);
		CreateWindowA("BUTTON", "广播一次", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 100, 228, 100, 28,
					  hWnd, (HMENU)2, g_hInst, NULL);
		CreateWindowA("BUTTON", "关闭", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 290, 228, 60, 28,
					  hWnd, (HMENU)3, g_hInst, NULL);
		NbRefreshList(hWnd);
		return 0;
	case WM_COMMAND:
		if (LOWORD(wParam) == 1) NbRefreshList(hWnd);
		else if (LOWORD(wParam) == 2) { NbAnnounce(); NbRefreshList(hWnd); }
		else if (LOWORD(wParam) == 3) DestroyWindow(hWnd);
		return 0;
	case WM_CLOSE:
		DestroyWindow(hWnd);
		return 0;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}
void NbShowWindow() {
	if (!NbStart()) {
		MessageBoxA(g_hDesktop, "UDP 8766 打不开（端口占用或防火墙拦截）", "网络邻居", MB_ICONWARNING);
		return;
	}
	NbAnnounce();
	static bool reg = false;
	if (!reg) {
		WNDCLASSA wc = {};
		wc.lpfnWndProc = NetHoodProc;
		wc.hInstance = g_hInst;
		wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
		wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
		wc.lpszClassName = "Win31NetHood";
		RegisterClassA(&wc);
		reg = true;
	}
	HWND old = FindWindowA("Win31NetHood", NULL);
	if (old) { ShowWindow(old, SW_SHOW); SetForegroundWindow(old); return; }
	HWND w = CreateWindowExA(WS_EX_TOOLWINDOW, "Win31NetHood", "网络邻居", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
							 200, 120, 380, 300, g_hDesktop, NULL, g_hInst, NULL);
	if (w) ShowWindow(w, SW_SHOW);
}

static void ShareInfoDialog() {
	ShareRefreshUrl();
	char msg[512];
	sprintf(msg,
			"局域网共享：%s\r\n\r\n"
			"地址：%s\r\n"
			"（本机测试：http://127.0.0.1:%d/）\r\n\r\n"
			"同一局域网的手机、平板、电脑在浏览器里输入上面的地址即可\r\n"
			"直接操作这个 Win3.1 桌面；画面就是本程序本身，功能完全一致。\r\n"
			"内容会自动适配屏幕宽度；手机可点“键盘”输入文字。",
			g_shareOn ? "已开启" : "未开启", g_shareUrl, g_sharePort);
	MessageBoxA(g_hDesktop, msg, "网络共享", MB_OK | MB_ICONINFORMATION);
}

static void ShareCopyUrl() {
	if (!g_shareOn) {
		MessageBoxA(g_hDesktop, "共享还没开启，先在“网络共享”里点“开启共享”。", "网络共享", MB_OK | MB_ICONINFORMATION);
		return;
	}
	std::wstring w = ShareWideUtf8(std::string(g_shareUrl));
	ShareSetClipboardText(w);
	MessageBoxA(g_hDesktop, "地址已复制到剪贴板。", "网络共享", MB_OK | MB_ICONINFORMATION);
}
// ======================== 局域网共享结束 ========================

// ======================== 回收站 / 最近打开 / 安全对话框 ========================
#include <cpuid.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm")

static char g_recent[10][MAX_PATH * 2];
static int g_recentN = 0;

static void RecentLoad() {
	g_recentN = IniGetInt("recent", "Count", 0);
	if (g_recentN < 0) g_recentN = 0;
	if (g_recentN > 10) g_recentN = 10;
	for (int i = 0; i < g_recentN; i++) {
		char k[32];
		sprintf(k, "Item%d", i);
		g_recent[i][0] = 0;
		IniGetStr("recent", k, "", g_recent[i], MAX_PATH * 2);
	}
}

static void RecentSave() {
	IniSetInt("recent", "Count", g_recentN);
	for (int i = 0; i < g_recentN; i++) {
		char k[32];
		sprintf(k, "Item%d", i);
		IniSetStr("recent", k, g_recent[i]);
	}
}

static void RecentAdd(const char* path) {
	if (!path || !path[0]) return;
	if (g_recentN == 0) RecentLoad();
	int found = -1;
	for (int i = 0; i < g_recentN; i++)
		if (_stricmp(g_recent[i], path) == 0) { found = i; break; }
	if (found == 0) return;
	if (found > 0) {
		for (int i = found; i > 0; i--) strcpy(g_recent[i], g_recent[i - 1]);
	} else {
		if (g_recentN < 10) g_recentN++;
		for (int i = g_recentN - 1; i > 0; i--) strcpy(g_recent[i], g_recent[i - 1]);
	}
	strcpy(g_recent[0], path);
	RecentSave();
	RebuildRecentMenu();
}

static void RebuildRecentMenu() {
	if (!g_hRecentMenu) return;
	while (GetMenuItemCount(g_hRecentMenu) > 0)
		DeleteMenu(g_hRecentMenu, 0, MF_BYPOSITION);
	if (g_recentN == 0) RecentLoad();
	if (g_recentN == 0) {
		AppendMenuA(g_hRecentMenu, MF_STRING | MF_GRAYED, 4100, "(暂无)");
		return;
	}
	for (int i = 0; i < g_recentN; i++) {
		const char* p = g_recent[i];
		const char* base = strrchr(p, '\\');
		base = base ? base + 1 : p;
		char text[MAX_PATH * 2];
		sprintf(text, "&%d  %s", i + 1, base);
		AppendMenuA(g_hRecentMenu, MF_STRING, 4100 + i, text);
	}
	AppendMenuA(g_hRecentMenu, MF_SEPARATOR, 0, NULL);
	AppendMenuA(g_hRecentMenu, MF_STRING, 4110, "清除列表");
}

static void OpenRecent(int idx) {
	if (g_recentN == 0) RecentLoad();
	if (idx < 0 || idx >= g_recentN) return;
	const char* p = g_recent[idx];
	if (GetFileAttributesA(p) == INVALID_FILE_ATTRIBUTES) {
		MessageBoxA(g_hDesktop, "这个文件已经不在了，会从列表里移除。", "最近打开", MB_OK | MB_ICONINFORMATION);
		for (int i = idx; i < g_recentN - 1; i++) strcpy(g_recent[i], g_recent[i + 1]);
		g_recentN--;
		RecentSave();
		RebuildRecentMenu();
		return;
	}
	const char* ext = strrchr(p, '.');
	RECT dr;
	GetWindowRect(g_hDesktop, &dr);
	if (ext && (_stricmp(ext, ".cpp") == 0 || _stricmp(ext, ".c") == 0 || _stricmp(ext, ".h") == 0)) {
		strcpy(g_openCppPath, p);
		CreateApplication(APP_CPPEDIT, g_hDesktop, dr.left + 40, dr.top + 40, 640, 460);
	} else if (ext && _stricmp(ext, ".py") == 0) {
		strcpy(g_openPyPath, p);
		CreateApplication(APP_PYEDIT, g_hDesktop, dr.left + 40, dr.top + 40, 640, 460);
	} else {
		ShellExecuteA(g_hDesktop, "open", p, NULL, NULL, SW_SHOWNORMAL);
	}
}

// ---- 回收站 ----
static const char* FMBinDir() { return "D:\\win3.1\\RECYCLED"; }

static void FmUniqueTarget(const char* name, char* out) {
	CreateDirectoryA(FMBinDir(), NULL);
	sprintf(out, "%s\\%s", FMBinDir(), name);
	if (GetFileAttributesA(out) == INVALID_FILE_ATTRIBUTES) return;
	for (int i = 1; i < 999; i++) {
		const char* dot = strrchr(name, '.');
		if (dot && dot != name) {
			char stem[MAX_PATH] = "";
			strncpy(stem, name, (size_t)(dot - name));
			stem[dot - name] = 0;
			sprintf(out, "%s\\%s (%d)%s", FMBinDir(), stem, i, dot);
		} else {
			sprintf(out, "%s\\%s (%d)", FMBinDir(), name, i);
		}
		if (GetFileAttributesA(out) == INVALID_FILE_ATTRIBUTES) return;
	}
}

static bool FmPathInBin(const char* path) {
	return _strnicmp(path, FMBinDir(), strlen(FMBinDir())) == 0;
}

static void FmSendToBin(const char* path) {
	DWORD attr = GetFileAttributesA(path);
	if (attr == INVALID_FILE_ATTRIBUTES) return;
	if (FmPathInBin(path)) {             // 已经在回收站里，就是真删
		FmDeleteRecursive(path);
		return;
	}
	const char* base = strrchr(path, '\\');
	base = base ? base + 1 : path;
	char target[MAX_PATH * 2];
	FmUniqueTarget(base, target);
	if (attr & FILE_ATTRIBUTE_DIRECTORY) {
		FmCopyOne(path, target);
		FmDeleteRecursive(path);
	} else {
		SetFileAttributesA(path, FILE_ATTRIBUTE_NORMAL);
		if (!MoveFileExA(path, target, MOVEFILE_REPLACE_EXISTING)) {
			FmCopyOne(path, target);
			if (GetFileAttributesA(target) != INVALID_FILE_ATTRIBUTES) DeleteFileA(path);
		}
	}
}

// ---- 安全对话框（Ctrl+Alt+Ins） ----
static HWND g_secDlg = NULL;
static bool g_secRestart = false;

static BOOL CALLBACK CloseSessionEnum(HWND h, LPARAM lp) {
	DWORD pid = 0;
	if (!GetWindowThreadProcessId(h, &pid)) return TRUE;
	if (pid != GetCurrentProcessId()) return TRUE;
	if (h == g_hDesktop || h == g_secDlg) return TRUE;
	char cls[64] = "";
	GetClassNameA(h, cls, sizeof(cls));
	if (!strcmp(cls, "Win31Title") || !strcmp(cls, "Win31Icon")) return TRUE;
	if (!IsWindowVisible(h)) return TRUE;
	PostMessageA(h, WM_CLOSE, 0, 0);
	return TRUE;
}

static void SecRestart() {
	char self[MAX_PATH * 4];
	GetModuleFileNameA(NULL, self, MAX_PATH * 4);
	STARTUPINFOA si = {};
	si.cb = sizeof(si);
	PROCESS_INFORMATION pi = {};
	g_secRestart = true;
	if (CreateProcessA(self, NULL, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
		PostQuitMessage(0);
	} else {
		MessageBoxA(g_hDesktop, "无法重新启动程序。", "安全", MB_OK | MB_ICONERROR);
		g_secRestart = false;
	}
}

LRESULT CALLBACK SecDlgWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE: {
			RECT dr;
			GetWindowRect(g_hDesktop, &dr);
			SetWindowPos(hWnd, HWND_TOP, dr.left + (dr.right - dr.left - 460) / 2,
							 dr.top + (dr.bottom - dr.top - 240) / 2, 460, 240,
						 SWP_NOACTIVATE);
			HWND st = CreateWindowA("STATIC", "Windows 正在重新启动", WS_CHILD | WS_VISIBLE,
									24, 22, 400, 26, hWnd, (HMENU)200, g_hInst, NULL);
			CreateWindowA("STATIC", "选择要执行的操作，或按“取消”返回 Windows。", WS_CHILD | WS_VISIBLE,
						  24, 54, 400, 24, hWnd, (HMENU)201, g_hInst, NULL);
			CreateWindowA("STATIC", "（本模拟器：按住 Ctrl+Alt 再按 Ins 打开）", WS_CHILD | WS_VISIBLE,
						  24, 78, 400, 22, hWnd, (HMENU)202, g_hInst, NULL);
			HFONT f = GetCachedFont(16, FW_BOLD, false, "SimSun");
			SendMessageA(st, WM_SETFONT, (WPARAM)f, TRUE);
			HWND b1 = CreateWindowA("BUTTON", "重新启动", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
									24, 118, 130, 32, hWnd, (HMENU)1, g_hInst, NULL);
			HWND b2 = CreateWindowA("BUTTON", "结束会话", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
									164, 118, 130, 32, hWnd, (HMENU)2, g_hInst, NULL);
			HWND b3 = CreateWindowA("BUTTON", "取消", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
									304, 118, 130, 32, hWnd, (HMENU)3, g_hInst, NULL);
			HWND b4 = CreateWindowA("BUTTON", "任务列表…（Ctrl+Alt+Del 那种）", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
							24, 158, 410, 30, hWnd, (HMENU)4, g_hInst, NULL);
			SendMessageA(b4, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			SendMessageA(b1, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			SendMessageA(b2, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			SendMessageA(b3, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			SetForegroundWindow(hWnd);
			break;
		}
		case WM_CTLCOLORSTATIC: {
			SetBkColor((HDC)wParam, GetSysColor(COLOR_BTNFACE));
			return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
		}
		case WM_COMMAND: {
			int id = LOWORD(wParam);
			if (id == 1) { SecRestart(); return 0; }
			if (id == 2) {
				EnumWindows(CloseSessionEnum, 0);
				DestroyWindow(hWnd);
				return 0;
			}
			if (id == 3) { DestroyWindow(hWnd); return 0; }
			if (id == 4) { OpenBlackTaskList(); return 0; }
			break;
		}
		case WM_CLOSE:
			DestroyWindow(hWnd);
			return 0;
		case WM_DESTROY:
			g_secDlg = NULL;
			break;
		default:
			return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

static void OpenSecDialog() {
	if (IsWindow(g_secDlg)) { SetForegroundWindow(g_secDlg); return; }
	g_secDlg = CreateWindowExA(0, "Win31SecDlg", "Windows 安全", WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
								   0, 0, 460, 240, g_hDesktop, NULL, g_hInst, NULL);
	if (!g_secDlg)
		MessageBoxA(g_hDesktop, "无法打开安全对话框。", "安全", MB_OK | MB_ICONERROR);
}

// ======================== 关闭 Windows 对话框（Win3.1 原版那个） ========================
static HWND g_shutDlg = NULL;

static LRESULT CALLBACK ShutDlgProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE: {
			HFONT f = GetCachedFont(17, FW_BOLD, false, "SimSun");
			HWND st = CreateWindowA("STATIC", "关闭 Windows", WS_CHILD | WS_VISIBLE,
									20, 14, 300, 26, hWnd, (HMENU)200, g_hInst, NULL);
			SendMessageA(st, WM_SETFONT, (WPARAM)f, TRUE);
			CreateWindowA("STATIC", "您想要做什么？", WS_CHILD | WS_VISIBLE,
						  20, 44, 320, 22, hWnd, (HMENU)201, g_hInst, NULL);
			HWND r1 = CreateWindowA("BUTTON", "关闭计算机？", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | WS_GROUP,
						   40, 72, 300, 24, hWnd, (HMENU)1, g_hInst, NULL);
			HWND r2 = CreateWindowA("BUTTON", "重新启动计算机？", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
						   40, 100, 300, 24, hWnd, (HMENU)2, g_hInst, NULL);
			HWND r3 = CreateWindowA("BUTTON", "返回 Windows？", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
						   40, 128, 300, 24, hWnd, (HMENU)3, g_hInst, NULL);
			SendMessageA(r2, BM_SETCHECK, BST_CHECKED, 0);   // 默认选中“重新启动”（Win3.1 的默认）
			CreateWindowA("BUTTON", "确定", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
						  40, 168, 88, 30, hWnd, (HMENU)10, g_hInst, NULL);
			CreateWindowA("BUTTON", "取消", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
						  144, 168, 88, 30, hWnd, (HMENU)11, g_hInst, NULL);
			CreateWindowA("BUTTON", "帮助", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
						  248, 168, 88, 30, hWnd, (HMENU)12, g_hInst, NULL);
			for (int id = 1; id <= 3; id++) SendMessageA(GetDlgItem(hWnd, id), WM_SETFONT,
										(WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			for (int id = 10; id <= 12; id++) SendMessageA(GetDlgItem(hWnd, id), WM_SETFONT,
										(WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			break;
		}
		case WM_CTLCOLORSTATIC:
			SetBkColor((HDC)wParam, GetSysColor(COLOR_BTNFACE));
			return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
		case WM_COMMAND: {
			int id = LOWORD(wParam);
			if (id == 10) {
				int sel = 2;
				for (int r = 1; r <= 3; r++)
					if (SendMessageA(GetDlgItem(hWnd, r), BM_GETCHECK, 0, 0) == BST_CHECKED) { sel = r; break; }
				if (sel == 1) {            // 关闭计算机
					SaveSettings();
					DestroyWindow(hWnd);
					PostQuitMessage(0);
				} else if (sel == 2) {     // 重新启动
					SecRestart();
				} else {                   // 返回 Windows
					DestroyWindow(hWnd);
				}
				return 0;
			}
			if (id == 11) { DestroyWindow(hWnd); return 0; }
			if (id == 12) { OpenHelpWindow(hWnd, "Windows 版本 / 关于"); return 0; }
			break;
		}
		case WM_CLOSE:
			DestroyWindow(hWnd);
			return 0;
		case WM_DESTROY:
			g_shutDlg = NULL;
			break;
		default:
			return DefWindowProcA(hWnd, msg, wParam, lParam);
	}
	return 0;
}

static void OpenShutdownDialog() {
	if (IsWindow(g_shutDlg)) { SetForegroundWindow(g_shutDlg); return; }
	WNDCLASSA wc;
	if (!GetClassInfoA(g_hInst, "Win31ShutDlg", &wc)) {
		ZeroMemory(&wc, sizeof(wc));
		wc.lpfnWndProc = ShutDlgProc;
		wc.hInstance = g_hInst;
		wc.hCursor = LoadCursor(NULL, IDC_ARROW);
		wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
		wc.lpszClassName = "Win31ShutDlg";
		RegisterClassA(&wc);
	}
	RECT dr;
	GetWindowRect(g_hDesktop, &dr);
	g_shutDlg = CreateWindowExA(WS_EX_DLGMODALFRAME, "Win31ShutDlg", "关闭 Windows",
							  WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
							  dr.left + (dr.right - dr.left - 380) / 2,
							  dr.top + (dr.bottom - dr.top - 240) / 2,
							  380, 240, g_hDesktop, NULL, g_hInst, NULL);
	if (!g_shutDlg) { MessageBoxA(g_hDesktop, "无法打开“关闭 Windows”对话框。", "关闭 Windows", MB_OK | MB_ICONERROR); return; }
	ShowWindow(g_shutDlg, SW_SHOW);
	SetForegroundWindow(g_shutDlg);
}

// ======================== Ctrl+Alt+Del 那种黑底任务列表 ========================
static HWND g_blackTask = NULL;

static void BlackTaskRefresh(HWND hWnd) {
	HWND lb = GetDlgItem(hWnd, 10);
	if (lb) TaskListRefresh(lb);   // 和“任务列表”共用一份窗口枚举
}

static LRESULT CALLBACK BlackTaskProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE: {
			HFONT f = GetCachedFont(15, FW_NORMAL, false, "SimSun");
			HWND t = CreateWindowA("STATIC", "Windows 3.1  任务列表", WS_CHILD | WS_VISIBLE,
								  20, 14, 420, 24, hWnd, (HMENU)11, g_hInst, NULL);
			SendMessageA(t, WM_SETFONT, (WPARAM)GetCachedFont(16, FW_BOLD, false, "SimSun"), TRUE);
			HWND lb = CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", "",
								  WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY,
								  20, 44, 480, 240, hWnd, (HMENU)10, g_hInst, NULL);
			SendMessageA(lb, WM_SETFONT, (WPARAM)f, TRUE);
			CreateWindowA("BUTTON", "结束任务", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
						  20, 296, 110, 32, hWnd, (HMENU)1, g_hInst, NULL);
			CreateWindowA("BUTTON", "关机", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
						  140, 296, 110, 32, hWnd, (HMENU)2, g_hInst, NULL);
			CreateWindowA("BUTTON", "取消", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
						  260, 296, 110, 32, hWnd, (HMENU)3, g_hInst, NULL);
			for (int id = 1; id <= 3; id++) SendMessageA(GetDlgItem(hWnd, id), WM_SETFONT,
										(WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			BlackTaskRefresh(hWnd);
			break;
		}
		case WM_CTLCOLORSTATIC:
			SetTextColor((HDC)wParam, RGB(230, 230, 230));
			SetBkColor((HDC)wParam, RGB(0, 0, 0));
			return (LRESULT)GetStockObject(BLACK_BRUSH);
		case WM_CTLCOLORLISTBOX:
			SetTextColor((HDC)wParam, RGB(235, 235, 235));
			SetBkColor((HDC)wParam, RGB(0, 0, 0));
			return (LRESULT)GetStockObject(BLACK_BRUSH);
		case WM_ERASEBKGND: {
			RECT rc; GetClientRect(hWnd, &rc);
			FillRect((HDC)wParam, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));
			return 1;
		}
		case WM_COMMAND: {
			int id = LOWORD(wParam);
			if (id == 1) {
				HWND lb = GetDlgItem(hWnd, 10);
				int sel = (int)SendMessageA(lb, LB_GETCURSEL, 0, 0);
				if (sel != LB_ERR) {
					HWND target = (HWND)SendMessageA(lb, LB_GETITEMDATA, sel, 0);
					if (IsWindow(target)) PostMessageA(target, WM_CLOSE, 0, 0);
				}
				Sleep(60);
				BlackTaskRefresh(hWnd);
				return 0;
			}
			if (id == 2) {          // 关机：关掉所有程序再退出
				EnumWindows(CloseSessionEnum, 0);
				SaveSettings();
				DestroyWindow(hWnd);
				PostQuitMessage(0);
				return 0;
			}
			if (id == 3) { DestroyWindow(hWnd); return 0; }
			if (id == 10 && HIWORD(wParam) == LBN_DBLCLK) { SendMessageA(hWnd, WM_COMMAND, 1, 0); return 0; }
			break;
		}
		case WM_CLOSE:
			DestroyWindow(hWnd);
			return 0;
		case WM_DESTROY:
			g_blackTask = NULL;
			break;
		default:
			return DefWindowProcA(hWnd, msg, wParam, lParam);
	}
	return 0;
}

static void OpenBlackTaskList() {
	if (IsWindow(g_blackTask)) { SetForegroundWindow(g_blackTask); BlackTaskRefresh(g_blackTask); return; }
	WNDCLASSA wc;
	if (!GetClassInfoA(g_hInst, "Win31TaskBlack", &wc)) {
		ZeroMemory(&wc, sizeof(wc));
		wc.lpfnWndProc = BlackTaskProc;
		wc.hInstance = g_hInst;
		wc.hCursor = LoadCursor(NULL, IDC_ARROW);
		wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
		wc.lpszClassName = "Win31TaskBlack";
		RegisterClassA(&wc);
	}
	RECT dr;
	GetWindowRect(g_hDesktop, &dr);
	g_blackTask = CreateWindowExA(WS_EX_TOPMOST | WS_EX_DLGMODALFRAME, "Win31TaskBlack",
								  "Windows 任务列表",
								  WS_POPUP | WS_CAPTION,
								  dr.left + (dr.right - dr.left - 540) / 2,
								  dr.top + (dr.bottom - dr.top - 380) / 2,
								  540, 380, g_hDesktop, NULL, g_hInst, NULL);
	if (!g_blackTask) return;
	ShowWindow(g_blackTask, SW_SHOW);
	SetForegroundWindow(g_blackTask);
}

// ======================== 启动画面 ========================
static HWND g_splashWnd = NULL;
static int  g_splashProgress = 0;

static void SplashWaveQuad(HDC hdc, int x0, int y0, int w, int h, COLORREF c, int phase) {
	HBRUSH br = CreateSolidBrush(c);
	HGDIOBJ oldBr = SelectObject(hdc, br);
	POINT pts[80];
	int n = 0;
	for (int x = 0; x <= w && n < 78; x += 5) {
		pts[n].x = x0 + x;
		pts[n].y = y0 + (int)(sin((double)(x + phase) * 3.14159265 / (double)w) * 7);
		n++;
	}
	for (int x = w; x >= 0 && n < 80; x -= 5) {
		pts[n].x = x0 + x;
		pts[n].y = y0 + h + (int)(sin((double)(x + phase) * 3.14159265 / (double)w) * 7);
		n++;
	}
	Polygon(hdc, pts, n);
	SelectObject(hdc, oldBr);
	DeleteObject(br);
}

static LRESULT CALLBACK SplashProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE:
			SetTimer(hWnd, 1, 50, NULL);
			break;
		case WM_TIMER:
			g_splashProgress += 3;
			InvalidateRect(hWnd, NULL, FALSE);
			if (g_splashProgress >= 100) {
				KillTimer(hWnd, 1);
				AnimateWindow(hWnd, 300, AW_BLEND | AW_HIDE);
				DestroyWindow(hWnd);
			}
			break;
		case WM_ERASEBKGND: return 1;
		case WM_PAINT: {
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hWnd, &ps);
			RECT rc; GetClientRect(hWnd, &rc);
			FillRect(hdc, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));
			SetBkMode(hdc, TRANSPARENT);
			// 四面旗：红 绿 蓝 黄
			SplashWaveQuad(hdc, 150, 44, 100, 62, RGB(220, 40, 40), 0);
			SplashWaveQuad(hdc, 250, 44, 100, 62, RGB(40, 170, 60), 20);
			SplashWaveQuad(hdc, 150, 106, 100, 62, RGB(40, 90, 220), 30);
			SplashWaveQuad(hdc, 250, 106, 100, 62, RGB(240, 200, 30), 10);
			SetTextColor(hdc, RGB(255, 255, 255));
			HFONT big = CreateFontA(30, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
							   OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
							   DEFAULT_PITCH | FF_DONTCARE, "Arial");
			HGDIOBJ oldF = SelectObject(hdc, big);
			DrawTextA(hdc, "Microsoft Windows 3.1", -1, &rc, DT_CENTER | DT_TOP | DT_SINGLELINE);
			SelectObject(hdc, oldF);
			DeleteObject(big);
			RECT rc2 = { 0, 210, rc.right, 236 };
			SetTextColor(hdc, RGB(190, 190, 190));
			DrawTextA(hdc, "版权所有 (C) 1985-1992 Microsoft Corporation", -1, &rc2,
					 DT_CENTER | DT_TOP | DT_SINGLELINE);
			RECT rc3 = { 0, 176, rc.right, 200 };
			SetTextColor(hdc, RGB(220, 220, 220));
			DrawTextA(hdc, "正在启动 Windows…", -1, &rc3, DT_CENTER | DT_TOP | DT_SINGLELINE);
			// 进度条
			RECT bar = { 100, 258, rc.right - 100, 274 };
			FrameRect(hdc, &bar, (HBRUSH)GetStockObject(GRAY_BRUSH));
			RECT inner = { bar.left + 2, bar.top + 2,
						   bar.left + 2 + (int)((bar.right - bar.left - 4) * g_splashProgress / 100.0),
						   bar.bottom - 2 };
			FillRect(hdc, &inner, (HBRUSH)GetStockObject(WHITE_BRUSH));
			EndPaint(hWnd, &ps);
			break;
		}
		case WM_DESTROY:
			g_splashWnd = NULL;
			break;
		default:
			return DefWindowProcA(hWnd, msg, wParam, lParam);
	}
	return 0;
}

static void ShowBootSplash() {
	WNDCLASSA wc;
	if (!GetClassInfoA(g_hInst, "Win31Splash", &wc)) {
		ZeroMemory(&wc, sizeof(wc));
		wc.lpfnWndProc = SplashProc;
		wc.hInstance = g_hInst;
		wc.hCursor = LoadCursor(NULL, IDC_ARROW);
		wc.lpszClassName = "Win31Splash";
		RegisterClassA(&wc);
	}
	int sx = GetSystemMetrics(SM_CXSCREEN), sy = GetSystemMetrics(SM_CYSCREEN);
	RECT dr; GetWindowRect(g_hDesktop, &dr);
	int px = dr.left + ((dr.right - dr.left) - 520) / 2;
	int py = dr.top + ((dr.bottom - dr.top) - 300) / 2;
	if (px < 0) px = (sx - 520) / 2;
	if (py < 0) py = (sy - 300) / 2;
	g_splashProgress = 0;
	g_splashWnd = CreateWindowExA(WS_EX_TOPMOST, "Win31Splash", "", WS_POPUP,
							  px, py, 520, 300, NULL, NULL, g_hInst, NULL);
	if (!g_splashWnd) return;
	ShowWindow(g_splashWnd, SW_SHOW);
	UpdateWindow(g_splashWnd);
	// 自己的小消息泵：让进度条真的动，约 1.7 秒
	DWORD t0 = GetTickCount();
	while (IsWindow(g_splashWnd) && GetTickCount() - t0 < 2600) {
		MSG m;
		while (PeekMessage(&m, NULL, 0, 0, PM_REMOVE)) {
			TranslateMessage(&m);
			DispatchMessage(&m);
		}
		Sleep(16);
	}
	if (IsWindow(g_splashWnd)) DestroyWindow(g_splashWnd);
}

// ======================== 录音机（Sound Recorder） ========================
#define SR_RATE     22050
#define SR_BUF_N    8
#define SR_BUF_SAMP 2048

static HWND   g_srWnd = NULL;
static HWAVEIN g_srH = NULL;
static WAVEHDR g_srHdr[SR_BUF_N];
static short   g_srBuf[SR_BUF_N][SR_BUF_SAMP];
static std::vector<short> g_srData;
static bool   g_srRecording = false;
static char   g_srPath[MAX_PATH * 2] = "";
static int    g_srSeq = 0;

static bool SndRecWriteWav(const char* path, const short* pcm, int nSamp) {
	FILE* f = fopen(path, "wb");
	if (!f) return false;
	DWORD dataBytes = (DWORD)nSamp * 2;
	DWORD riffSize = 36 + dataBytes;
	DWORD fmtSize = 16, rate = SR_RATE, byteRate = SR_RATE * 2;
	WORD  fmtTag = 1, ch = 1, blockAlign = 2, bits = 16;
	fwrite("RIFF", 1, 4, f); fwrite(&riffSize, 4, 1, f);
	fwrite("WAVEfmt ", 1, 8, f); fwrite(&fmtSize, 4, 1, f);
	fwrite(&fmtTag, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&rate, 4, 1, f);
	fwrite(&byteRate, 4, 1, f); fwrite(&blockAlign, 2, 1, f); fwrite(&bits, 2, 1, f);
	fwrite("data", 1, 4, f); fwrite(&dataBytes, 4, 1, f);
	if (nSamp > 0) fwrite(pcm, 2, (size_t)nSamp, f);
	fclose(f);
	return true;
}

static void CALLBACK SndRecWaveProc(HWAVEIN hwi, UINT msg, DWORD_PTR inst, DWORD_PTR p1, DWORD_PTR p2) {
	if (msg == WIM_DATA && g_srWnd) PostMessageA(g_srWnd, WM_APP + 50, 0, (LPARAM)p1);
}

static void SndRecClose() {
	if (!g_srH) { g_srRecording = false; return; }
	waveInStop(g_srH);
	waveInReset(g_srH);
	for (int i = 0; i < SR_BUF_N; i++) waveInUnprepareHeader(g_srH, &g_srHdr[i], sizeof(WAVEHDR));
	waveInClose(g_srH);
	g_srH = NULL;
	g_srRecording = false;
}

static int SndRecOpenDevice() {
	if (g_srRecording) return 0;
	g_srData.clear();
	g_srPath[0] = 0;
	WAVEFORMATEX fmt;
	memset(&fmt, 0, sizeof(fmt));
	fmt.wFormatTag = WAVE_FORMAT_PCM;
	fmt.nChannels = 1;
	fmt.nSamplesPerSec = SR_RATE;
	fmt.nAvgBytesPerSec = SR_RATE * 2;
	fmt.wBitsPerSample = 16;
	fmt.nBlockAlign = 2;
	fmt.cbSize = 0;
	MMRESULT r = waveInOpen(&g_srH, WAVE_MAPPER, &fmt, (DWORD_PTR)SndRecWaveProc, 0, CALLBACK_FUNCTION);
	if (r != MMSYSERR_NOERROR) { g_srH = NULL; return (int)r; }
	for (int i = 0; i < SR_BUF_N; i++) {
		memset(&g_srHdr[i], 0, sizeof(WAVEHDR));
		g_srHdr[i].lpData = (LPSTR)g_srBuf[i];
		g_srHdr[i].dwBufferLength = SR_BUF_SAMP * 2;
		waveInPrepareHeader(g_srH, &g_srHdr[i], sizeof(WAVEHDR));
		waveInAddBuffer(g_srH, &g_srHdr[i], sizeof(WAVEHDR));
	}
	r = waveInStart(g_srH);
	if (r != MMSYSERR_NOERROR) { SndRecClose(); return (int)r; }
	g_srRecording = true;
	return 0;
}

static void SndRecSetStatus(const char* txt) {
	if (g_srWnd) SetDlgItemTextA(g_srWnd, 100, txt);
}

static LRESULT CALLBACK SndRecWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_CREATE: {
		g_srWnd = hWnd;
		CreateWindowA("BUTTON", "录制", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 12, 12, 84, 30,
					  hWnd, (HMENU)1, g_hInst, NULL);
		CreateWindowA("BUTTON", "停止", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 100, 12, 84, 30,
					  hWnd, (HMENU)2, g_hInst, NULL);
		CreateWindowA("BUTTON", "播放", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 188, 12, 84, 30,
					  hWnd, (HMENU)3, g_hInst, NULL);
		CreateWindowA("BUTTON", "保存", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 276, 12, 84, 30,
					  hWnd, (HMENU)4, g_hInst, NULL);
		CreateWindowA("STATIC", "22050 Hz · 16 位 · 单声道", WS_CHILD | WS_VISIBLE,
					  12, 52, 350, 18, hWnd, (HMENU)110, g_hInst, NULL);
		CreateWindowA("STATIC", "按“录制”开始；麦克风需在系统里允许", WS_CHILD | WS_VISIBLE,
					  12, 74, 350, 18, hWnd, (HMENU)100, g_hInst, NULL);
		return 0;
	}
	case WM_APP + 50: {   // 一块录音缓冲回传
		WAVEHDR* hdr = (WAVEHDR*)lParam;
		if (hdr && hdr->dwBytesRecorded > 0 && g_srRecording) {
			short* p = (short*)hdr->lpData;
			int n = (int)(hdr->dwBytesRecorded / 2);
			for (int i = 0; i < n; i++) g_srData.push_back(p[i]);
			char st[160];
			sprintf(st, "录制中… %d.%d 秒", (int)(g_srData.size() / SR_RATE),
					(int)((g_srData.size() % SR_RATE) * 10 / SR_RATE));
			SndRecSetStatus(st);
			InvalidateRect(hWnd, NULL, FALSE);
		}
		if (g_srH && g_srRecording) waveInAddBuffer(g_srH, hdr, sizeof(WAVEHDR));
		return 0;
	}
	case WM_PAINT: {
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(hWnd, &ps);
		RECT rc;
		GetClientRect(hWnd, &rc);
		RECT wave = { 8, 96, rc.right - 8, rc.bottom - 8 };
		if (wave.bottom < wave.top + 40) wave.bottom = wave.top + 40;
		FillRect(hdc, &wave, (HBRUSH)GetStockObject(WHITE_BRUSH));
		FrameRect(hdc, &wave, (HBRUSH)GetStockObject(GRAY_BRUSH));
		int w = wave.right - wave.left - 2;
		int h = wave.bottom - wave.top - 2;
		int mid = wave.top + 1 + h / 2;
		if (w > 0 && g_srData.size() > 1) {
			HPEN pen = CreatePen(PS_SOLID, 1, RGB(0, 128, 128));
			HGDIOBJ old = SelectObject(hdc, pen);
			size_t total = g_srData.size();
			for (int x = 0; x < w; x++) {
				size_t i0 = total * x / w, i1 = total * (x + 1) / w;
				if (i1 > total) i1 = total;
				short v = g_srData[i0];
				int y = mid - (int)((long)v * (h / 2) / 32768);
				if (x == 0) MoveToEx(hdc, wave.left + 1 + x, y, NULL);
				else LineTo(hdc, wave.left + 1 + x, y);
			}
			SelectObject(hdc, old);
			DeleteObject(pen);
		}
		EndPaint(hWnd, &ps);
		return 0;
	}
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case 1: {
			int r = SndRecOpenDevice();
			if (r) {
				char st[128];
				sprintf(st, "打不开麦克风（waveInOpen 错误 %d）", r);
				SndRecSetStatus(st);
			} else {
				SndRecSetStatus("录制中…");
			}
			InvalidateRect(hWnd, NULL, FALSE);
			break;
		}
		case 2: {
			if (!g_srRecording) { SndRecSetStatus("当前没有在录"); break; }
			SndRecClose();
			if (g_srData.empty()) { SndRecSetStatus("没录到数据，检查麦克风权限"); break; }
			char path[MAX_PATH * 2];
			sprintf(path, "D:\\win3.1\\REC_%d.WAV", g_srSeq++);
			if (SndRecWriteWav(path, &g_srData[0], (int)g_srData.size())) {
				strncpy(g_srPath, path, sizeof(g_srPath) - 1);
				char st[300];
				sprintf(st, "已保存 %s（%.2f 秒，%d 字节）", path,
						(double)g_srData.size() / SR_RATE, (int)g_srData.size() * 2);
				SndRecSetStatus(st);
			} else {
				SndRecSetStatus("写 WAV 失败");
			}
			InvalidateRect(hWnd, NULL, FALSE);
			break;
		}
		case 3: {
			if (!g_srPath[0]) { SndRecSetStatus("还没有录好的文件可放"); break; }
			PlaySoundA(g_srPath, NULL, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
			SndRecSetStatus("正在播放刚才的录音…");
			break;
		}
		case 4: {
			if (g_srData.empty()) { SndRecSetStatus("没有数据可保存"); break; }
			char path[MAX_PATH * 2];
			sprintf(path, "D:\\win3.1\\REC_%d.WAV", g_srSeq++);
			if (SndRecWriteWav(path, &g_srData[0], (int)g_srData.size())) {
				strncpy(g_srPath, path, sizeof(g_srPath) - 1);
				char st[300];
				sprintf(st, "已另存 %s", path);
				SndRecSetStatus(st);
			}
			break;
		}
		}
		return 0;
	case WM_CLOSE:
		if (g_srRecording) SndRecClose();
		DestroyWindow(hWnd);
		return 0;
	case WM_NCDESTROY:
		if (g_srRecording) SndRecClose();
		g_srWnd = NULL;
		break;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// ======================== 宏录制器（Recorder） ========================
struct MacroEv {
	DWORD t;      // 相对开始时刻(ms)
	int   kind;   // 0=键盘 1=鼠标按下 2=鼠标松开 3=滚轮
	DWORD a;      // 键盘: 虚拟键码 / 鼠标: x
	DWORD b;      // 键盘: flags / 鼠标: y / 滚轮: delta
};

static std::vector<MacroEv> g_macEv;
static bool   g_macRec = false, g_macPlaying = false;
static bool   g_macKbOn = false, g_macMsOn = false;
static HHOOK  g_macKbHook = NULL, g_macMsHook = NULL;
static HWND   g_macWnd = NULL;
static DWORD  g_macT0 = 0, g_macPlayT0 = 0;
static size_t g_macIdx = 0;
static DWORD  g_myPid = 0;
static char   g_macPath[MAX_PATH * 2] = "";
static int    g_macSeq = 0;

static void MacSetStatus(const char* txt) {
	if (g_macWnd) SetDlgItemTextA(g_macWnd, 100, txt);
}

static bool MacForegroundIsOurs() {
	HWND fg = GetForegroundWindow();
	if (!fg) return false;
	DWORD pid = 0;
	GetWindowThreadProcessId(fg, &pid);
	return pid == g_myPid;
}

static void MacPush(int kind, DWORD a, DWORD b) {
	if (!g_macRec) return;
	if (!MacForegroundIsOurs()) return;   // 只录本程序窗口里的事件
	MacroEv e;
	e.t = GetTickCount() - g_macT0;
	e.kind = kind;
	e.a = a;
	e.b = b;
	g_macEv.push_back(e);
	if (g_macWnd) {
		char st[96];
		sprintf(st, "录制中… %d 个事件", (int)g_macEv.size());
		MacSetStatus(st);
	}
}

static LRESULT CALLBACK MacroKbProc(int code, WPARAM wParam, LPARAM lParam) {
	if (code == HC_ACTION && g_macRec) {
		KBDLLHOOKSTRUCT* k = (KBDLLHOOKSTRUCT*)lParam;
		MacPush(0, k->vkCode, k->flags);
	}
	return CallNextHookEx(g_macKbHook, code, wParam, lParam);
}

static LRESULT CALLBACK MacroMsProc(int code, WPARAM wParam, LPARAM lParam) {
	if (code == HC_ACTION && g_macRec) {
		MSLLHOOKSTRUCT* m = (MSLLHOOKSTRUCT*)lParam;
		if (wParam == WM_LBUTTONDOWN) MacPush(1, m->pt.x, m->pt.y);
		else if (wParam == WM_LBUTTONUP) MacPush(2, m->pt.x, m->pt.y);
		else if (wParam == WM_MOUSEWHEEL) MacPush(3, m->pt.x, (DWORD)(short)HIWORD(m->mouseData));
	}
	return CallNextHookEx(g_macMsHook, code, wParam, lParam);
}

static void MacHooksOn() {
	if (!g_macKbOn) {
		g_macKbHook = SetWindowsHookExA(WH_KEYBOARD_LL, MacroKbProc, g_hInst, 0);
		g_macKbOn = (g_macKbHook != NULL);
	}
	if (!g_macMsOn) {
		g_macMsHook = SetWindowsHookExA(WH_MOUSE_LL, MacroMsProc, g_hInst, 0);
		g_macMsOn = (g_macMsHook != NULL);
	}
}

static void MacHooksOff() {
	if (g_macKbOn && g_macKbHook) UnhookWindowsHookEx(g_macKbHook);
	if (g_macMsOn && g_macMsHook) UnhookWindowsHookEx(g_macMsHook);
	g_macKbHook = NULL;
	g_macMsHook = NULL;
	g_macKbOn = g_macMsOn = false;
}

static bool MacSave(const char* path) {
	FILE* f = fopen(path, "wb");
	if (!f) return false;
	fprintf(f, "WIN31REC 1 %d\n", (int)g_macEv.size());
	for (size_t i = 0; i < g_macEv.size(); i++)
		fprintf(f, "%lu %d %lu %lu\n", (unsigned long)g_macEv[i].t, g_macEv[i].kind,
				(unsigned long)g_macEv[i].a, (unsigned long)g_macEv[i].b);
	fclose(f);
	return true;
}

static bool MacLoad(const char* path) {
	FILE* f = fopen(path, "rb");
	if (!f) return false;
	char line[256];
	g_macEv.clear();
	if (!fgets(line, sizeof(line), f)) { fclose(f); return false; }
	int n = 0;
	if (sscanf(line, "WIN31REC %*d %d", &n) != 1) { fclose(f); return false; }
	for (int i = 0; i < n; i++) {
		unsigned long t = 0, a = 0, b = 0, k = 0;
		if (fscanf(f, "%lu %lu %lu %lu", &t, &k, &a, &b) != 4) break;
		MacroEv e;
		e.t = (DWORD)t;
		e.kind = (int)k;
		e.a = (DWORD)a;
		e.b = (DWORD)b;
		g_macEv.push_back(e);
	}
	fclose(f);
	return true;
}

static void MacReplayStep(HWND hWnd) {
	DWORD el = GetTickCount() - g_macPlayT0;
	while (g_macIdx < g_macEv.size() && g_macEv[g_macIdx].t <= el) {
		MacroEv& e = g_macEv[g_macIdx];
		if (e.kind == 0) {
			BYTE flags = (BYTE)((e.b & LLKHF_UP) ? KEYEVENTF_KEYUP : 0);
			keybd_event((BYTE)e.a, (BYTE)(e.b & 0xFF), flags, 0);
		} else if (e.kind == 1) {
			SetCursorPos((int)e.a, (int)e.b);
			mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0);
		} else if (e.kind == 2) {
			SetCursorPos((int)e.a, (int)e.b);
			mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
		} else if (e.kind == 3) {
			SetCursorPos((int)e.a, (int)e.b);
			mouse_event(MOUSEEVENTF_WHEEL, 0, 0, (DWORD)e.b, 0);
		}
		g_macIdx++;
	}
	if (g_macIdx >= g_macEv.size()) {
		KillTimer(hWnd, 7);
		g_macPlaying = false;
		MacSetStatus("回放结束");
	}
}

static LRESULT CALLBACK MacroRecWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_CREATE: {
		g_macWnd = hWnd;
		if (!g_myPid) g_myPid = GetCurrentProcessId();
		CreateWindowA("BUTTON", "开始录制", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 12, 12, 88, 30,
					  hWnd, (HMENU)1, g_hInst, NULL);
		CreateWindowA("BUTTON", "停止", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 104, 12, 72, 30,
					  hWnd, (HMENU)2, g_hInst, NULL);
		CreateWindowA("BUTTON", "回放", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 180, 12, 72, 30,
					  hWnd, (HMENU)3, g_hInst, NULL);
		CreateWindowA("BUTTON", "保存 .REC", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 256, 12, 96, 30,
					  hWnd, (HMENU)4, g_hInst, NULL);
		CreateWindowA("STATIC",
					  "只记录本程序窗口内的键盘/鼠标事件（其它程序的输入不会录进来）。",
					  WS_CHILD | WS_VISIBLE, 12, 52, 372, 34, hWnd, (HMENU)110, g_hInst, NULL);
		CreateWindowA("STATIC", "空闲", WS_CHILD | WS_VISIBLE,
					  12, 92, 372, 34, hWnd, (HMENU)100, g_hInst, NULL);
		return 0;
	}
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case 1: {
			g_macEv.clear();
			g_macRec = true;
			g_macT0 = GetTickCount();
			MacHooksOn();
			MacSetStatus("录制中… 现在在窗口里按键/点击都会被记下");
			SetTimer(hWnd, 8, 200, NULL);
			break;
		}
		case 2: {
			if (!g_macRec) { MacSetStatus("当前没有在录"); break; }
			g_macRec = false;
			MacHooksOff();
			KillTimer(hWnd, 8);
			char st[128];
			sprintf(st, "已停止，共记录 %d 个事件", (int)g_macEv.size());
			MacSetStatus(st);
			break;
		}
		case 3: {
			if (g_macEv.empty()) { MacSetStatus("没有可回放的事件，先录制或先载入"); break; }
			g_macRec = false;
			MacHooksOff();
			g_macPlaying = true;
			g_macIdx = 0;
			g_macPlayT0 = GetTickCount();
			MacSetStatus("回放中…");
			SetTimer(hWnd, 7, 10, NULL);
			break;
		}
		case 4: {
			if (g_macEv.empty()) { MacSetStatus("没有可保存的事件"); break; }
			char path[MAX_PATH * 2];
			sprintf(path, "D:\\win3.1\\MACRO_%d.REC", g_macSeq++);
			if (MacSave(path)) {
				strncpy(g_macPath, path, sizeof(g_macPath) - 1);
				char st[300];
				sprintf(st, "已保存 %s（%d 个事件）", path, (int)g_macEv.size());
				MacSetStatus(st);
			}
			break;
		}
		}
		return 0;
	case WM_TIMER:
		if (wParam == 8) {   // 录制提示刷新
			char st[128];
			sprintf(st, "录制中… %d 个事件（%d 毫秒）", (int)g_macEv.size(),
					(int)(GetTickCount() - g_macT0));
			MacSetStatus(st);
			return 0;
		}
		if (wParam == 7) { MacReplayStep(hWnd); return 0; }
		break;
	case WM_CLOSE:
		g_macRec = false;
		MacHooksOff();
		KillTimer(hWnd, 7);
		KillTimer(hWnd, 8);
		g_macPlaying = false;
		DestroyWindow(hWnd);
		return 0;
	case WM_NCDESTROY:
		g_macRec = false;
		MacHooksOff();
		g_macWnd = NULL;
		break;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// ======================== 卡片文件（Cardfile） ========================
struct Card {
	std::string title;
	std::string body;
};
// 卡片盒：原来这四样是文件级全局，两个卡片盒窗口会共用同一叠卡片。
// 现在每个窗口一份，助手函数照旧用 g_cfXxx 名字，靠宏指向“当前窗口那一份”。
struct CfState {
	std::vector<Card> cards;
	int  cur = -1;
	char path[MAX_PATH * 2] = "";
	HWND list = NULL, body = NULL, title = NULL;
	bool listView = false;
};
static CfState g_cfDefaultState;
static CfState* g_cf = &g_cfDefaultState;
static std::map<HWND, CfState*> g_cfStates;
#define g_cfCards (g_cf->cards)
#define g_cfCur   (g_cf->cur)
#define g_cfPath  (g_cf->path)
#define g_cfList  (g_cf->list)
#define g_cfBody  (g_cf->body)
#define g_cfTitle (g_cf->title)
static CfState* CfOf(HWND h, UINT msg) {
	if (msg == WM_CREATE) {
		CfState* s = new CfState(); StateReg(h, "卡片文件");
		g_cfStates[h] = s;
		return s;
	}
	std::map<HWND, CfState*>::iterator it = g_cfStates.find(h);
	return it == g_cfStates.end() ? NULL : it->second;
}
static void CfFree2(HWND h) {
	std::map<HWND, CfState*>::iterator it = g_cfStates.find(h);
	if (it != g_cfStates.end()) { StateUnreg(it->first); delete it->second; g_cfStates.erase(it); }
}


static void CfApplyView(HWND hWnd, CfState* S) {
	RECT rc;
	GetClientRect(hWnd, &rc);
	HWND lst = GetDlgItem(hWnd, 200);
	if (S->listView) {
		SetWindowPos(lst, NULL, 10, 10, rc.right - 20, rc.bottom - 60, SWP_NOZORDER);
		ShowWindow(GetDlgItem(hWnd, 201), SW_HIDE);
		ShowWindow(GetDlgItem(hWnd, 202), SW_HIDE);
		ShowWindow(GetDlgItem(hWnd, 211), SW_HIDE);
	} else {
		SetWindowPos(lst, NULL, 10, 10, 170, rc.bottom - 80, SWP_NOZORDER);
		ShowWindow(GetDlgItem(hWnd, 201), SW_SHOW);
		ShowWindow(GetDlgItem(hWnd, 202), SW_SHOW);
		ShowWindow(GetDlgItem(hWnd, 211), SW_SHOW);
	}
}

static void CfRefreshList(HWND hWnd, int sel) {
	g_cfList = GetDlgItem(hWnd, 200);
	SendMessage(g_cfList, LB_RESETCONTENT, 0, 0);
	for (size_t i = 0; i < g_cfCards.size(); i++)
		SendMessageA(g_cfList, LB_ADDSTRING, 0, (LPARAM)g_cfCards[i].title.c_str());
	if (g_cfCards.empty()) {
		g_cfCur = -1;
		SetWindowTextA(g_cfTitle, "");
		SetWindowTextA(g_cfBody, "");
	} else {
		if (sel < 0) sel = 0;
		if ((size_t)sel >= g_cfCards.size()) sel = (int)g_cfCards.size() - 1;
		g_cfCur = sel;

		SendMessage(g_cfList, LB_SETCURSEL, sel, 0);
		SetWindowTextA(g_cfTitle, g_cfCards[sel].title.c_str());
		SetWindowTextA(g_cfBody, g_cfCards[sel].body.c_str());
		// #17 索引行同步：列出全部标题并选中当前卡片
		HWND cb = GetDlgItem(hWnd, 211);
		if (cb) {
			SendMessage(cb, CB_RESETCONTENT, 0, 0);
			for (size_t i = 0; i < g_cfCards.size(); i++)
				SendMessageA(cb, CB_ADDSTRING, 0, (LPARAM)g_cfCards[i].title.c_str());
			SendMessage(cb, CB_SETCURSEL, sel, 0);
		}
	}
}

static void CfCommitEdits() {
	if (g_cfCur < 0 || (size_t)g_cfCur >= g_cfCards.size()) return;
	char buf[4096];
	GetWindowTextA(g_cfTitle, buf, sizeof(buf));
	g_cfCards[g_cfCur].title = buf;
	GetWindowTextA(g_cfBody, buf, sizeof(buf));
	g_cfCards[g_cfCur].body = buf;
}

static bool CfSave(const char* path) {
	CfCommitEdits();
	FILE* f = fopen(path, "wb");
	if (!f) return false;
	fprintf(f, "WIN31CRD 1\n%d\n", (int)g_cfCards.size());
	for (size_t i = 0; i < g_cfCards.size(); i++) {
		fprintf(f, "#%s\n", g_cfCards[i].title.c_str());
		fprintf(f, "%s", g_cfCards[i].body.c_str());
		fprintf(f, "\n@@\n");
	}
	fclose(f);
	return true;
}

static bool CfLoad(const char* path) {
	FILE* f = fopen(path, "rb");
	if (!f) return false;
	char line[4096];
	g_cfCards.clear();
	if (!fgets(line, sizeof(line), f)) { fclose(f); return false; }
	int n = 0;
	if (!fgets(line, sizeof(line), f) || sscanf(line, "%d", &n) != 1) { fclose(f); return false; }
	for (int i = 0; i < n; i++) {
		if (!fgets(line, sizeof(line), f)) break;
		std::string t = line;
		while (!t.empty() && (t[t.size() - 1] == '\n' || t[t.size() - 1] == '\r')) t.erase(t.size() - 1);
		if (!t.empty() && t[0] == '#') t.erase(0, 1);
		Card c;
		c.title = t;
		std::string body;
		while (fgets(line, sizeof(line), f)) {
			std::string l = line;
			while (!l.empty() && (l[l.size() - 1] == '\n' || l[l.size() - 1] == '\r')) l.erase(l.size() - 1);
			if (l == "@@") break;
			if (!body.empty()) body += "\r\n";
			body += l;
		}
		c.body = body;
		g_cfCards.push_back(c);
	}
	fclose(f);
	return true;
}

static LRESULT CALLBACK CardfileWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	CfState* S = CfOf(hWnd, msg);
	if (!S) return DefWindowProcA(hWnd, msg, wParam, lParam);
	g_cf = S;   // 让下面的助手函数都作用于这个窗口自己的卡片
	switch (msg) {

	case WM_CREATE: {
		{
			HMENU hMenu = CreateMenu();
			HMENU hFileM = CreatePopupMenu();
			AppendMenu(hFileM, MF_STRING, 2301, "打印当前卡片...");
			AppendMenu(hFileM, MF_STRING, 2302, "打印全部卡片...");
			AppendMenu(hFileM, MF_SEPARATOR, 0, NULL);
			AppendMenu(hFileM, MF_STRING, 2320, "自动拨号...");
			AppendMenu(hFileM, MF_SEPARATOR, 0, NULL);
			AppendMenu(hFileM, MF_STRING, 102, "退出");
			HMENU hViewM = CreatePopupMenu();
			AppendMenu(hViewM, MF_STRING, 2310, "卡片视图");
			AppendMenu(hViewM, MF_STRING, 2311, "列表视图");
			AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFileM, "文件");
			AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hViewM, "查看");
			SetMenu(hWnd, hMenu);
			CheckMenuItem(hMenu, 2310, MF_BYCOMMAND | MF_CHECKED);
		}
		CreateWindowA("LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | LBS_NOTIFY,
					  10, 10, 170, 340, hWnd, (HMENU)200, g_hInst, NULL);
		g_cfList = GetDlgItem(hWnd, 200);
		g_cfTitle = CreateWindowA("EDIT", "新卡片", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
								  190, 10, 350, 24, hWnd, (HMENU)201, g_hInst, NULL);

		// #17 索引行：卡片顶部的可点选索引条（下拉即跳到对应卡片）
		CreateWindowA("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
					  190, 40, 350, 140, hWnd, (HMENU)211, g_hInst, NULL);
		g_cfBody = CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_MULTILINE
								 | ES_AUTOVSCROLL | WS_VSCROLL,
								 190, 60, 350, 230, hWnd, (HMENU)202, g_hInst, NULL);
		CreateWindowA("BUTTON", "新建卡片", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 190, 298, 84, 26,
					  hWnd, (HMENU)1, g_hInst, NULL);
		CreateWindowA("BUTTON", "删除卡片", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 278, 298, 84, 26,
					  hWnd, (HMENU)2, g_hInst, NULL);
		CreateWindowA("BUTTON", "保存 .CRD", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 366, 298, 84, 26,
					  hWnd, (HMENU)3, g_hInst, NULL);
		CreateWindowA("BUTTON", "打开 .CRD", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 454, 298, 86, 26,
					  hWnd, (HMENU)4, g_hInst, NULL);
		CreateWindowA("STATIC", "卡片文件", WS_CHILD | WS_VISIBLE, 190, 332, 350, 18,
					  hWnd, (HMENU)210, g_hInst, NULL);
		if (g_cfCards.empty()) {
			Card c;
			c.title = "示例卡片";
			c.body = "这是卡片文件的正文。左边是索引，右边是内容。";
			g_cfCards.push_back(c);
		}
		CfRefreshList(hWnd, 0);
		return 0;
	}
	case WM_COMMAND: {
		int id = LOWORD(wParam);
		HWND ctl = (HWND)lParam;
		if (ctl == g_cfList && HIWORD(wParam) == LBN_SELCHANGE) {
			int sel = (int)SendMessage(g_cfList, LB_GETCURSEL, 0, 0);
			if (sel >= 0 && sel != g_cfCur) {
				CfCommitEdits();
				g_cfCur = sel;
				SetWindowTextA(g_cfTitle, g_cfCards[sel].title.c_str());
				SetWindowTextA(g_cfBody, g_cfCards[sel].body.c_str());
			}

			return 0;
		}
		if (id == 211 && HIWORD(wParam) == CBN_SELCHANGE) {   // #17 索引行点选 → 换卡片
			int sel = (int)SendMessage((HWND)lParam, CB_GETCURSEL, 0, 0);
			if (sel >= 0 && (size_t)sel < g_cfCards.size()) {
				CfCommitEdits();
				g_cfCur = sel;
				SetWindowTextA(g_cfTitle, g_cfCards[sel].title.c_str());
				SetWindowTextA(g_cfBody, g_cfCards[sel].body.c_str());
				SendMessage(g_cfList, LB_SETCURSEL, sel, 0);
			}
			return 0;
		}
		if (id == 2320) {   // #17 自动拨号：从卡片里找号码，走模拟调制解调器
			if (g_cfCur < 0 || (size_t)g_cfCur >= g_cfCards.size()) {
				SetDlgItemTextA(hWnd, 210, "没有卡片可拨号");
				return 0;
			}
			std::string all = g_cfCards[g_cfCur].title + "\n" + g_cfCards[g_cfCur].body;
			std::string num;
			// 抓一段连续的数字/加号/横杠/括号/空格，长度 >= 5 视为号码
			for (size_t i = 0; i < all.size(); i++) {
				char c = all[i];
				if ((c >= '0' && c <= '9') || c == '+' || c == '-' || c == '(' || c == ')' || c == ' ') {
					std::string cand;
					size_t j = i;
					while (j < all.size()) {
						char d = all[j];
						if ((d >= '0' && d <= '9') || d == '+' || d == '-' || d == '(' || d == ')' || d == ' ') { cand += d; j++; }
						else break;
					}
					int digits = 0;
					for (size_t k = 0; k < cand.size(); k++) if (cand[k] >= '0' && cand[k] <= '9') digits++;
					if (digits >= 5) { num = cand; break; }
					i = j;
				}
			}
			char prompt[400];
			if (num.empty())
				sprintf(prompt, "自动拨号 - 《%s》里没有号码，请输入", g_cfCards[g_cfCur].title.c_str());
			else
				sprintf(prompt, "自动拨号 - 号码（来自《%s》）", g_cfCards[g_cfCur].title.c_str());
			char info[400];
			if (num.empty()) sprintf(info, "卡片《%s》里没找到号码，请手输", g_cfCards[g_cfCur].title.c_str());
			else sprintf(info, "在卡片《%s》里找到号码：%s", g_cfCards[g_cfCur].title.c_str(), num.c_str());
			SetDlgItemTextA(hWnd, 210, info);
			char dial[64] = "";
			sprintf(dial, "%s", num.c_str());
			if (!InputDlgAsk(hWnd, prompt, dial)) return 0;
			strncpy(dial, g_inputResult, sizeof(dial) - 1);
			// 逐位“拨号”，先显示在状态栏
			char st[400];
			std::string shown;
			for (const char* p = dial; *p; p++) {
				if (*p == ' ') continue;
				shown += *p;
				sprintf(st, "自动拨号：%s …", shown.c_str());
				SetDlgItemTextA(hWnd, 210, st);
				UpdateWindow(hWnd);
			}
			CreateDirectoryA("D:\\win3.1", NULL);
			FILE* lg = fopen("D:\\win3.1\\CARDS_DIAL.LOG", "ab");
			SYSTEMTIME stm;
			Win31Now(&stm);
			if (lg) {
				fprintf(lg, "%04d-%02d-%02d %02d:%02d:%02d\t%s\t%s\r\n",
						stm.wYear, stm.wMonth, stm.wDay, stm.wHour, stm.wMinute, stm.wSecond,
						g_cfCards[g_cfCur].title.c_str(), dial);
				fclose(lg);
			}
			sprintf(st, "拨号完成：%s（模拟，本机无调制解调器）—— 记录见 D:\\win3.1\\CARDS_DIAL.LOG", dial);
			SetDlgItemTextA(hWnd, 210, st);
			char m2[400];
			sprintf(m2, "自动拨号（模拟）\n\n号码：%s\n卡片：%s\n\n拨号记录追加到 D:\\win3.1\\CARDS_DIAL.LOG。\n（Windows 3.1 真机上这一步会驱动 Hayes 兼容调制解调器，这里只做拨号流程与记录）",
					dial, g_cfCards[g_cfCur].title.c_str());
			MessageBoxA(hWnd, m2, "自动拨号", MB_OK | MB_ICONINFORMATION);
			return 0;
		}
		if (id == 102) { DestroyWindow(hWnd); return 0; }
		if (id == 2310 || id == 2311) {
			S->listView = (id == 2311);
			CfApplyView(hWnd, S);
			CheckMenuItem(GetMenu(hWnd), 2310, MF_BYCOMMAND | (S->listView ? MF_UNCHECKED : MF_CHECKED));
			CheckMenuItem(GetMenu(hWnd), 2311, MF_BYCOMMAND | (S->listView ? MF_CHECKED : MF_UNCHECKED));
			SetDlgItemTextA(hWnd, 210, S->listView ? "列表视图：全部卡片标题" : "卡片视图");
			return 0;
		}
		if (id == 2301 || id == 2302) {
			CfCommitEdits();
			std::string txt;
			if (id == 2301) {
				if (g_cfCur < 0 || (size_t)g_cfCur >= g_cfCards.size()) { SetDlgItemTextA(hWnd, 210, "没有卡片可打印"); return 0; }
				txt = g_cfCards[g_cfCur].title + "\r\n------------------------------------------------------------\r\n" + g_cfCards[g_cfCur].body;
			} else {
				for (size_t i = 0; i < g_cfCards.size(); i++) {
					char head[300];
					sprintf(head, "【%s】\r\n", g_cfCards[i].title.c_str());
					txt += head;
					txt += g_cfCards[i].body;
					txt += "\r\n\r\n";
				}
			}
			PrintDocToPrn(hWnd, "卡片文件", txt.c_str(), g_cfPath);
			return 0;
		}
		switch (id) {
		case 1: {       // 新建
			CfCommitEdits();
			Card c;
			char t[64];
			sprintf(t, "新卡片 %d", (int)g_cfCards.size() + 1);
			c.title = t;
			c.body = "";
			g_cfCards.push_back(c);
			CfRefreshList(hWnd, (int)g_cfCards.size() - 1);
			break;
		}
		case 2: {       // 删除
			if (g_cfCur < 0) break;
			g_cfCards.erase(g_cfCards.begin() + g_cfCur);
			CfRefreshList(hWnd, g_cfCur > 0 ? g_cfCur - 1 : 0);
			break;
		}
		case 3: {       // 保存
			char path[MAX_PATH * 2];
			if (g_cfPath[0]) strcpy(path, g_cfPath);
			else sprintf(path, "D:\\win3.1\\CARDS.CRD");
			if (CfSave(path)) {
				strcpy(g_cfPath, path);
				char st[300];
				sprintf(st, "已保存 %s（%d 张卡片）", path, (int)g_cfCards.size());
				SetDlgItemTextA(hWnd, 210, st);
				CfRefreshList(hWnd, g_cfCur);
			} else {
				SetDlgItemTextA(hWnd, 210, "保存失败");
			}
			break;
		}
		case 4: {       // 打开
			char path[MAX_PATH * 2];
			if (g_cfPath[0]) strcpy(path, g_cfPath);
			else sprintf(path, "D:\\win3.1\\CARDS.CRD");
			if (CfLoad(path)) {
				strcpy(g_cfPath, path);
				char st[300];
				sprintf(st, "已打开 %s（%d 张卡片）", path, (int)g_cfCards.size());
				SetDlgItemTextA(hWnd, 210, st);
				CfRefreshList(hWnd, 0);
			} else {
				SetDlgItemTextA(hWnd, 210, "打开失败（文件不存在）");
			}
			break;
		}
		}
		return 0;
	}
	case WM_CLOSE:
		CfCommitEdits();
		DestroyWindow(hWnd);
		return 0;
	case WM_NCDESTROY:
		CfFree2(hWnd);
		if (g_cf == S) g_cf = &g_cfDefaultState;
		break;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// ======================== 日历（Calendar） ========================
// 日历：全局 → 每个窗口一份（宏把老名字指到“当前窗口那一份”）
struct CalState {
	std::map<std::string, std::string> notes;   // "YYYY-MM-DD HH" -> 内容
	int y = 0, m = 0, d = 1;                     // 当前选中日期
	int timer = 0;
	char alarm[16] = "07:30";
	bool alarmOn = false, alarmFired = false;
	int alarmAdv = 0;                           // 提前 N 分钟提醒
	bool alarmSound = true;                     // 提示音
	bool alarmNotifyOnStart = false;            // 下次启动时通知
	bool dayView = false;                       // 月历 / 日视图
	HWND wnd = NULL, hours = NULL, note = NULL;
};
static CalState g_calDefaultState;
static CalState* g_cal = &g_calDefaultState;
static std::map<HWND, CalState*> g_calStates;
#define g_calDayView (g_cal->dayView)
#define g_calNotes   (g_cal->notes)
#define g_calY       (g_cal->y)
#define g_calM       (g_cal->m)
#define g_calD       (g_cal->d)
#define g_calTimer   (g_cal->timer)
#define g_calAlarm   (g_cal->alarm)
#define g_calAlarmOn (g_cal->alarmOn)
#define g_calFired   (g_cal->alarmFired)
#define g_calAlarmAdv (g_cal->alarmAdv)
#define g_calAlarmSound (g_cal->alarmSound)
#define g_calAlarmNotify (g_cal->alarmNotifyOnStart)
#define g_calWnd     (g_cal->wnd)
#define g_calHours   (g_cal->hours)
#define g_calNote    (g_cal->note)
static CalState* CalOf(HWND h, UINT msg) {
	if (msg == WM_CREATE) {
		CalState* s = new CalState(); StateReg(h, "日历");
		g_calStates[h] = s;
		return s;
	}
	std::map<HWND, CalState*>::iterator it = g_calStates.find(h);
	return it == g_calStates.end() ? NULL : it->second;
}
static void CalFree2(HWND h) {
	std::map<HWND, CalState*>::iterator it = g_calStates.find(h);
	if (it != g_calStates.end()) { StateUnreg(it->first); delete it->second; g_calStates.erase(it); }
}

static std::string CalKey(int y, int m, int d, int hour) {
	char k[32];
	if (hour >= 0) sprintf(k, "%04d-%02d-%02d %02d", y, m, d, hour);
	else sprintf(k, "%04d-%02d-%02d", y, m, d);
	return std::string(k);
}

static int CalDaysInMonth(int y, int m) {
	static const int dm[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
	if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) return 29;
	return dm[m - 1];
}

static int CalWeekday(int y, int m, int d) {   // 0=周日
	if (m < 3) { m += 12; y -= 1; }
	int k = y % 100, j = y / 100;
	int h = (d + 13 * (m + 1) / 5 + k + k / 4 + j / 4 + 5 * j) % 7;
	return ((h + 6) % 7);
}

static void CalRefreshHours(HWND hWnd) {
	g_calHours = GetDlgItem(hWnd, 300);
	int sel = (int)SendMessage(g_calHours, LB_GETCURSEL, 0, 0);
	SendMessage(g_calHours, LB_RESETCONTENT, 0, 0);
	for (int i = 0; i < 24; i++) {
		std::string key = CalKey(g_calY, g_calM, g_calD, i);
		char line[256];
		std::string note;
		std::map<std::string, std::string>::iterator it = g_calNotes.find(key);
		if (it != g_calNotes.end()) note = it->second;
		if (note.size() > 26) note = note.substr(0, 26) + "…";
		sprintf(line, "%02d:00  %s", i, note.c_str());
		SendMessageA(g_calHours, LB_ADDSTRING, 0, (LPARAM)line);
	}
	if (sel < 0) sel = 0;
	SendMessage(g_calHours, LB_SETCURSEL, sel, 0);
	char st[64];
	sprintf(st, "%04d 年 %d 月 %d 日", g_calY, g_calM, g_calD);
	SetDlgItemTextA(hWnd, 310, st);
	InvalidateRect(hWnd, NULL, FALSE);
}

static void CalLoadNote(HWND hWnd) {
	int h = (int)SendMessage(g_calHours, LB_GETCURSEL, 0, 0);
	if (h < 0) h = 0;
	std::string key = CalKey(g_calY, g_calM, g_calD, h);
	std::map<std::string, std::string>::iterator it = g_calNotes.find(key);
	SetWindowTextA(g_calNote, it == g_calNotes.end() ? "" : it->second.c_str());
}

static void CalStoreNote(HWND hWnd) {
	int h = (int)SendMessage(g_calHours, LB_GETCURSEL, 0, 0);
	if (h < 0) h = 0;
	char buf[512];
	GetWindowTextA(g_calNote, buf, sizeof(buf));
	std::string key = CalKey(g_calY, g_calM, g_calD, h);
	if (buf[0]) g_calNotes[key] = buf;
	else g_calNotes.erase(key);
}

static bool CalSave(const char* path) {
	FILE* f = fopen(path, "wb");
	if (!f) return false;
	fprintf(f, "WIN31CAL 1\n");
	for (std::map<std::string, std::string>::iterator it = g_calNotes.begin(); it != g_calNotes.end(); ++it)
		fprintf(f, "%s\t%s\n", it->first.c_str(), it->second.c_str());
	fclose(f);
	return true;
}

static bool CalLoad(const char* path) {
	FILE* f = fopen(path, "rb");
	if (!f) return false;
	char line[1024];
	g_calNotes.clear();
	if (!fgets(line, sizeof(line), f)) { fclose(f); return false; }
	while (fgets(line, sizeof(line), f)) {
		std::string l = line;
		while (!l.empty() && (l[l.size() - 1] == '\n' || l[l.size() - 1] == '\r')) l.erase(l.size() - 1);
		size_t tab = l.find('\t');
		if (tab == std::string::npos) continue;
		g_calNotes[l.substr(0, tab)] = l.substr(tab + 1);
	}
	fclose(f);
	return true;
}

static void CalApplyView(HWND hWnd) {
	HWND h311 = GetDlgItem(hWnd, 311), h312 = GetDlgItem(hWnd, 312), h302 = GetDlgItem(hWnd, 302);
	HWND h313 = GetDlgItem(hWnd, 313), h4 = GetDlgItem(hWnd, 4), h5 = GetDlgItem(hWnd, 5), h6 = GetDlgItem(hWnd, 6);
	if (g_calDayView) {
		if (g_calHours) SetWindowPos(g_calHours, NULL, 10, 54, 240, 300, SWP_NOZORDER);
		if (h311) { SetWindowPos(h311, NULL, 270, 54, 300, 18, SWP_NOZORDER); SetWindowTextA(h311, "当日备注（可多行）："); }
		if (g_calNote) SetWindowPos(g_calNote, NULL, 270, 78, 340, 284, SWP_NOZORDER);
		if (g_calHours) InvalidateRect(g_calHours, NULL, TRUE);
		if (h312) SetWindowPos(h312, NULL, 10, 388, 90, 18, SWP_NOZORDER);
		if (h302) SetWindowPos(h302, NULL, 100, 386, 60, 24, SWP_NOZORDER);
		if (h4) SetWindowPos(h4, NULL, 170, 386, 60, 24, SWP_NOZORDER);
		if (h313) SetWindowPos(h313, NULL, 240, 388, 360, 18, SWP_NOZORDER);
		if (h5) SetWindowPos(h5, NULL, 344, 416, 90, 26, SWP_NOZORDER);
		if (h6) SetWindowPos(h6, NULL, 438, 416, 90, 26, SWP_NOZORDER);
		SetWindowPos(GetDlgItem(hWnd, 1), NULL, 10, 420, 30, 24, SWP_NOZORDER);
		SetWindowPos(GetDlgItem(hWnd, 2), NULL, 44, 420, 30, 24, SWP_NOZORDER);
		SetWindowPos(GetDlgItem(hWnd, 3), NULL, 80, 420, 54, 24, SWP_NOZORDER);
		ShowWindow(GetDlgItem(hWnd, 310), SW_HIDE);
	} else {
		if (g_calHours) SetWindowPos(g_calHours, NULL, 344, 10, 170, 300, SWP_NOZORDER);
		if (h311) { SetWindowPos(h311, NULL, 344, 318, 240, 18, SWP_NOZORDER); SetWindowTextA(h311, "选中时段的备注："); }
		if (g_calNote) SetWindowPos(g_calNote, NULL, 344, 338, 270, 24, SWP_NOZORDER);
		if (h312) SetWindowPos(h312, NULL, 344, 370, 90, 18, SWP_NOZORDER);
		if (h302) SetWindowPos(h302, NULL, 434, 368, 60, 24, SWP_NOZORDER);
		if (h4) SetWindowPos(h4, NULL, 500, 368, 60, 24, SWP_NOZORDER);
		if (h313) SetWindowPos(h313, NULL, 344, 432, 280, 34, SWP_NOZORDER);
		if (h5) SetWindowPos(h5, NULL, 344, 400, 90, 26, SWP_NOZORDER);
		if (h6) SetWindowPos(h6, NULL, 440, 400, 90, 26, SWP_NOZORDER);
		SetWindowPos(GetDlgItem(hWnd, 1), NULL, 10, 256, 30, 24, SWP_NOZORDER);
		SetWindowPos(GetDlgItem(hWnd, 2), NULL, 44, 256, 30, 24, SWP_NOZORDER);
		SetWindowPos(GetDlgItem(hWnd, 3), NULL, 80, 256, 54, 24, SWP_NOZORDER);
		SetWindowPos(GetDlgItem(hWnd, 310), NULL, 140, 260, 180, 18, SWP_NOZORDER);
		ShowWindow(GetDlgItem(hWnd, 310), SW_SHOW);
	}
	RedrawWindow(hWnd, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

static void CalPaint(HWND hWnd) {
	PAINTSTRUCT ps;
	HDC hdc = BeginPaint(hWnd, &ps);
	RECT rc;
	GetClientRect(hWnd, &rc);
	RECT grid = { 10, 10, 330, 250 };
	FillRect(hdc, &grid, (HBRUSH)GetStockObject(WHITE_BRUSH));
	FrameRect(hdc, &grid, (HBRUSH)GetStockObject(GRAY_BRUSH));
	HFONT font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
	HGDIOBJ old = SelectObject(hdc, font);
	SetBkMode(hdc, TRANSPARENT);
	if (g_calDayView) {
		const char* wdn[7] = { "日", "一", "二", "三", "四", "五", "六" };
		char buf[72];
		sprintf(buf, "%04d 年 %d 月 %d 日  星期%s", g_calY, g_calM, g_calD, wdn[CalWeekday(g_calY, g_calM, g_calD)]);
		SetTextColor(hdc, RGB(0, 0, 0));
		TextOutA(hdc, 12, 16, buf, (int)strlen(buf));
		SelectObject(hdc, old);
		EndPaint(hWnd, &ps);
		return;
	}
	char head[32];
	sprintf(head, "%04d 年 %d 月", g_calY, g_calM);
	SetTextColor(hdc, RGB(0, 0, 0));
	TextOutA(hdc, 12, -2, head, (int)strlen(head));
	int cw = (grid.right - grid.left) / 7;
	int ch = (grid.bottom - grid.top - 24) / 6;
	const char* wd[7] = { "日", "一", "二", "三", "四", "五", "六" };
	for (int i = 0; i < 7; i++) TextOutA(hdc, grid.left + i * cw + 8, grid.top + 4, wd[i], (int)strlen(wd[i]));
	int first = CalWeekday(g_calY, g_calM, 1);
	int days = CalDaysInMonth(g_calY, g_calM);
	for (int d = 1; d <= days; d++) {
		int idx = first + d - 1;
		int col = idx % 7, row = idx / 7;
		int x = grid.left + col * cw, y = grid.top + 24 + row * ch;
		RECT cell = { x, y, x + cw, y + ch };
		if (d == g_calD) {
			FillRect(hdc, &cell, (HBRUSH)GetStockObject(BLACK_BRUSH));
			SetTextColor(hdc, RGB(255, 255, 255));
		} else {
			SetTextColor(hdc, RGB(0, 0, 0));
		}
		char num[8];
		sprintf(num, "%d", d);
		TextOutA(hdc, x + 8, y + 4, num, (int)strlen(num));
	}
	SetTextColor(hdc, RGB(0, 0, 0));
	SelectObject(hdc, old);
	EndPaint(hWnd, &ps);
}

static LRESULT CALLBACK CalendarWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	CalState* S = CalOf(hWnd, msg);
	if (!S) return DefWindowProcA(hWnd, msg, wParam, lParam);
	g_cal = S;
	switch (msg) {
	case WM_CREATE: {
		g_calWnd = hWnd;
		{
			char al[16] = "07:30";
			IniGetStr("calendar", "Alarm", "07:30", al, sizeof(al));
			strncpy(g_calAlarm, al, sizeof(g_calAlarm) - 1);
			g_calAlarmOn = IniGetInt("calendar", "AlarmOn", 0) != 0;
			g_calAlarmAdv = IniGetInt("calendar", "Advance", 0);
			g_calAlarmSound = IniGetInt("calendar", "Sound", 1) != 0;
			g_calAlarmNotify = IniGetInt("calendar", "NotifyOnStart", 0) != 0;
		}
		SYSTEMTIME st;
		Win31Now(&st);
		g_calY = st.wYear; g_calM = st.wMonth; g_calD = st.wDay;
		CreateWindowA("BUTTON", "<", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 10, 256, 30, 24,
					  hWnd, (HMENU)1, g_hInst, NULL);
		CreateWindowA("BUTTON", ">", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 44, 256, 30, 24,
					  hWnd, (HMENU)2, g_hInst, NULL);
		CreateWindowA("BUTTON", "今天", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 80, 256, 54, 24,
					  hWnd, (HMENU)3, g_hInst, NULL);
		CreateWindowA("STATIC", "", WS_CHILD | WS_VISIBLE, 140, 260, 180, 18,
					  hWnd, (HMENU)310, g_hInst, NULL);
		g_calHours = CreateWindowA("LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | LBS_NOTIFY,
								   344, 10, 170, 300, hWnd, (HMENU)300, g_hInst, NULL);
		CreateWindowA("STATIC", "选中时段的备注：", WS_CHILD | WS_VISIBLE, 344, 318, 240, 18,
					  hWnd, (HMENU)311, g_hInst, NULL);
		g_calNote = CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_MULTILINE | ES_WANTRETURN | WS_VSCROLL,
								  344, 338, 270, 24, hWnd, (HMENU)301, g_hInst, NULL);
		{
			HMENU m = CreateMenu();
			HMENU v = CreatePopupMenu();
			AppendMenuA(v, MF_STRING, 2401, "月视图(&M)");
			AppendMenuA(v, MF_STRING, 2402, "日视图(&D)");
			AppendMenuA(m, MF_POPUP, (UINT_PTR)v, "查看(&V)");
			SetMenu(hWnd, m);
			CheckMenuItem(GetMenu(hWnd), 2401, MF_BYCOMMAND | MF_CHECKED);
		}
		CreateWindowA("STATIC", "闹钟(HH:MM)：", WS_CHILD | WS_VISIBLE, 344, 370, 90, 18,
					  hWnd, (HMENU)312, g_hInst, NULL);
		CreateWindowA("EDIT", g_calAlarm, WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
					  434, 368, 60, 24, hWnd, (HMENU)302, g_hInst, NULL);
		CreateWindowA("BUTTON", "启用", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 500, 368, 60, 24,
					  hWnd, (HMENU)4, g_hInst, NULL);
		CreateWindowA("STATIC", "提前(分)：", WS_CHILD | WS_VISIBLE, 344, 396, 64, 18,
					  hWnd, (HMENU)314, g_hInst, NULL);
		{
			char adv[16];
			sprintf(adv, "%d", g_calAlarmAdv);
			CreateWindowA("EDIT", adv, WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER,
						  410, 394, 40, 22, hWnd, (HMENU)303, g_hInst, NULL);
		}
		CreateWindowA("BUTTON", "提示音", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 456, 394, 60, 22,
					  hWnd, (HMENU)7, g_hInst, NULL);
		CreateWindowA("BUTTON", "下次启动通知", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 344, 422, 110, 22,
					  hWnd, (HMENU)8, g_hInst, NULL);
		SendMessageA(GetDlgItem(hWnd, 4), BM_SETCHECK, g_calAlarmOn ? BST_CHECKED : BST_UNCHECKED, 0);
		SendMessageA(GetDlgItem(hWnd, 7), BM_SETCHECK, g_calAlarmSound ? BST_CHECKED : BST_UNCHECKED, 0);
		SendMessageA(GetDlgItem(hWnd, 8), BM_SETCHECK, g_calAlarmNotify ? BST_CHECKED : BST_UNCHECKED, 0);
		CreateWindowA("BUTTON", "保存 .CAL", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 344, 450, 90, 26,
					  hWnd, (HMENU)5, g_hInst, NULL);
		CreateWindowA("BUTTON", "打开 .CAL", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 440, 450, 90, 26,
					  hWnd, (HMENU)6, g_hInst, NULL);
		CreateWindowA("STATIC", "", WS_CHILD | WS_VISIBLE, 344, 478, 280, 24,
					  hWnd, (HMENU)313, g_hInst, NULL);
		CalRefreshHours(hWnd);
		CalLoadNote(hWnd);
		g_calTimer = SetTimer(hWnd, 9, 500, NULL);
		return 0;
	}
	case WM_PAINT:
		CalPaint(hWnd);
		return 0;
	case WM_LBUTTONDOWN: {
		int mx = (short)LOWORD(lParam), my = (short)HIWORD(lParam);
		RECT grid = { 10, 10, 330, 250 };
		if (mx < grid.left || mx >= grid.right || my < grid.top + 24 || my >= grid.bottom) break;
		int cw = (grid.right - grid.left) / 7;
		int ch = (grid.bottom - grid.top - 24) / 6;
		int col = (mx - grid.left) / cw;
		int row = (my - grid.top - 24) / ch;
		int idx = row * 7 + col;
		int first = CalWeekday(g_calY, g_calM, 1);
		int d = idx - first + 1;
		if (d >= 1 && d <= CalDaysInMonth(g_calY, g_calM)) {
			CalStoreNote(hWnd);
			g_calD = d;
			CalRefreshHours(hWnd);
			CalLoadNote(hWnd);
		}
		return 0;
	}
	case WM_TIMER:
		if (wParam == 9 && g_calAlarmOn && !g_calFired) {
			SYSTEMTIME st;
			Win31Now(&st);
			char now[8];
			sprintf(now, "%02d:%02d", st.wHour, st.wMinute);
			// 提前 N 分钟：把闹钟时间往前推，到点就响
			char target[8] = "";
			int hh = 0, mm = 0;
			if (sscanf(g_calAlarm, "%d:%d", &hh, &mm) == 2) {
				int total = hh * 60 + mm - g_calAlarmAdv;
				if (total < 0) total += 24 * 60;
				sprintf(target, "%02d:%02d", total / 60, total % 60);
			}
			if (strcmp(now, target) == 0) {
				g_calFired = true;
				if (g_calAlarmSound) MessageBeep(MB_ICONEXCLAMATION);
				char msg[160];
				sprintf(msg, "闹钟时间到：%s（提前 %d 分钟提醒）", g_calAlarm, g_calAlarmAdv);
				MessageBoxA(hWnd, msg, "日历闹钟", MB_OK | MB_ICONINFORMATION);
			}
			SetDlgItemTextA(hWnd, 313, "闹钟运行中…");
		}
		return 0;
	case WM_COMMAND: {
		int id = LOWORD(wParam);
		if ((HWND)lParam == g_calHours && HIWORD(wParam) == LBN_SELCHANGE) {
			CalLoadNote(hWnd);
			return 0;
		}
		switch (id) {
		case 1:
			CalStoreNote(hWnd);
			g_calM--;
			if (g_calM < 1) { g_calM = 12; g_calY--; }
			if (g_calD > CalDaysInMonth(g_calY, g_calM)) g_calD = CalDaysInMonth(g_calY, g_calM);
			CalRefreshHours(hWnd); CalLoadNote(hWnd);
			break;
		case 2:
			CalStoreNote(hWnd);
			g_calM++;
			if (g_calM > 12) { g_calM = 1; g_calY++; }
			if (g_calD > CalDaysInMonth(g_calY, g_calM)) g_calD = CalDaysInMonth(g_calY, g_calM);
			CalRefreshHours(hWnd); CalLoadNote(hWnd);
			break;
		case 3: {
			SYSTEMTIME st;
			Win31Now(&st);
			CalStoreNote(hWnd);
			g_calY = st.wYear; g_calM = st.wMonth; g_calD = st.wDay;
			CalRefreshHours(hWnd); CalLoadNote(hWnd);
			break;
		}
		case 2401:
			g_calDayView = false;
			CheckMenuItem(GetMenu(hWnd), 2401, MF_BYCOMMAND | MF_CHECKED);
			CheckMenuItem(GetMenu(hWnd), 2402, MF_BYCOMMAND | MF_UNCHECKED);
			CalApplyView(hWnd);
			break;
		case 2402:
			g_calDayView = true;
			CheckMenuItem(GetMenu(hWnd), 2402, MF_BYCOMMAND | MF_CHECKED);
			CheckMenuItem(GetMenu(hWnd), 2401, MF_BYCOMMAND | MF_UNCHECKED);
			CalApplyView(hWnd);
			break;
		case 4:
			g_calAlarmOn = (SendMessage(GetDlgItem(hWnd, 4), BM_GETCHECK, 0, 0) == BST_CHECKED);
			GetDlgItemTextA(hWnd, 302, g_calAlarm, sizeof(g_calAlarm));
			{
				char adv[16] = "";
				GetDlgItemTextA(hWnd, 303, adv, sizeof(adv));
				g_calAlarmAdv = atoi(adv);
				if (g_calAlarmAdv < 0) g_calAlarmAdv = 0;
				if (g_calAlarmAdv > 120) g_calAlarmAdv = 120;
				g_calAlarmSound = (SendMessage(GetDlgItem(hWnd, 7), BM_GETCHECK, 0, 0) == BST_CHECKED);
				g_calAlarmNotify = (SendMessage(GetDlgItem(hWnd, 8), BM_GETCHECK, 0, 0) == BST_CHECKED);
				IniSetStr("calendar", "Alarm", g_calAlarm);
				IniSetInt("calendar", "AlarmOn", g_calAlarmOn ? 1 : 0);
				IniSetInt("calendar", "Advance", g_calAlarmAdv);
				IniSetInt("calendar", "Sound", g_calAlarmSound ? 1 : 0);
				IniSetInt("calendar", "NotifyOnStart", g_calAlarmNotify ? 1 : 0);
			}
			g_calFired = false;
			SetDlgItemTextA(hWnd, 313, g_calAlarmOn ? "闹钟已启用" : "闹钟已关闭");
			break;
		case 5: {
			CalStoreNote(hWnd);
			char path[MAX_PATH * 2];
			sprintf(path, "D:\\win3.1\\CALENDAR.CAL");
			if (CalSave(path)) {
				char st[200];
				sprintf(st, "已保存 %s（%d 条备注）", path, (int)g_calNotes.size());
				SetDlgItemTextA(hWnd, 313, st);
			}
			break;
		}
		case 6: {
			char path[MAX_PATH * 2];
			sprintf(path, "D:\\win3.1\\CALENDAR.CAL");
			if (CalLoad(path)) {
				char st[200];
				sprintf(st, "已打开 %s（%d 条备注）", path, (int)g_calNotes.size());
				SetDlgItemTextA(hWnd, 313, st);
				CalRefreshHours(hWnd); CalLoadNote(hWnd);
			} else {
				SetDlgItemTextA(hWnd, 313, "打开失败（没有 .CAL 文件）");
			}
			break;
		}
		}
		return 0;
	}
	case WM_CLOSE:
		CalStoreNote(hWnd);
		DestroyWindow(hWnd);
		return 0;
	case WM_NCDESTROY:
		if (g_calTimer) { KillTimer(hWnd, 9); g_calTimer = 0; }
		g_calWnd = NULL;
		CalFree2(hWnd);
		g_cal = &g_calDefaultState;
		break;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// ============================================================================
// part07.inc
// ============================================================================
// ======================== 媒体播放器（Media Player） ========================
// 媒体播放器：全局 → 每个窗口一份
struct MpState {
	char file[MAX_PATH * 2] = "";
	bool opened = false;
	int  len = 0, pos = 0;
	HWND wnd = NULL, view = NULL;
	int  timer = 0;
	char dev[16] = "waveaudio";
	int  scale = 0;                // 0 时间 1 轨道
};
static MpState g_mpDefaultState;
static MpState* g_mp = &g_mpDefaultState;
static std::map<HWND, MpState*> g_mpStates;
#define g_mpFile   (g_mp->file)
#define g_mpOpened (g_mp->opened)
#define g_mpLen    (g_mp->len)
#define g_mpPos    (g_mp->pos)
#define g_mpWnd    (g_mp->wnd)
#define g_mpView   (g_mp->view)
#define g_mpTimer  (g_mp->timer)
static MpState* MpOf(HWND h, UINT msg) {
	if (msg == WM_CREATE) {
		MpState* s = new MpState(); StateReg(h, "媒体播放器");
		g_mpStates[h] = s;
		return s;
	}
	std::map<HWND, MpState*>::iterator it = g_mpStates.find(h);
	return it == g_mpStates.end() ? NULL : it->second;
}
static void MpFree2(HWND h) {
	std::map<HWND, MpState*>::iterator it = g_mpStates.find(h);
	if (it != g_mpStates.end()) { StateUnreg(it->first); delete it->second; g_mpStates.erase(it); }
}

static void MpCloseDevice() {
	mciSendStringA("stop mp", NULL, 0, NULL);
	mciSendStringA("close mp", NULL, 0, NULL);
	g_mpOpened = false;
	g_mpLen = g_mpPos = 0;
	if (g_mpWnd) InvalidateRect(g_mpWnd, NULL, FALSE);
}

static void MpOpenFile(HWND hWnd) {
	char file[MAX_PATH * 2] = "";
	OPENFILENAMEA ofn;
	memset(&ofn, 0, sizeof(ofn));
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = hWnd;
	ofn.lpstrFilter = "媒体文件\0*.wav;*.mid;*.midi;*.avi\0所有文件\0*.*\0\0";
	ofn.lpstrFile = file;
	ofn.nMaxFile = sizeof(file);
	ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
	if (!GetOpenFileNameA(&ofn)) return;
	MpCloseDevice();
	strcpy(g_mpFile, file);
	bool isAvi = (GetFileAttributesA(file) != INVALID_FILE_ATTRIBUTES) &&
				 (_stricmp(strrchr(file, '.') ? strrchr(file, '.') : "", ".avi") == 0);
	char cmd[1024];
	if (isAvi) {
		// AVI 播到子窗口里出画面
		RECT rc;
		GetClientRect(g_mpView, &rc);
		sprintf(cmd, "open \"%s\" alias mp type mpegvideo style child parent %lu",
				file, (unsigned long)(UINT_PTR)g_mpView);
		if (mciSendStringA(cmd, NULL, 0, NULL) != 0) {
			sprintf(cmd, "open \"%s\" alias mp type %s", file, g_mp->dev);
			mciSendStringA(cmd, NULL, 0, NULL);
		}
		sprintf(cmd, "put mp window at 0 0 %d %d", (int)rc.right, (int)rc.bottom);
		mciSendStringA(cmd, NULL, 0, NULL);
	} else {
		sprintf(cmd, "open \"%s\" alias mp", file);
		mciSendStringA(cmd, NULL, 0, NULL);
	}
	g_mpOpened = true;
	char len[64] = "0";
	sprintf(cmd, "status mp length");
	mciSendStringA(cmd, len, sizeof(len), NULL);
	g_mpLen = atoi(len);
	if (isAvi) mciSendStringA("play mp", NULL, 0, NULL);
	char st[320];
	sprintf(st, "已打开 %s（长度 %d 个 1/1000 秒）", file, g_mpLen);
	SetDlgItemTextA(hWnd, 310, st);
	SetWindowTextA(hWnd, isAvi ? "媒体播放器 - AVI" : "媒体播放器");
	InvalidateRect(hWnd, NULL, FALSE);
}

static LRESULT CALLBACK MPlayerWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	MpState* S = MpOf(hWnd, msg);
	if (!S) return DefWindowProcA(hWnd, msg, wParam, lParam);
	g_mp = S;
	switch (msg) {
	case WM_CREATE: {
		g_mpWnd = hWnd;
		CreateWindowA("BUTTON", "打开…", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 10, 10, 76, 28,
					  hWnd, (HMENU)1, g_hInst, NULL);
		CreateWindowA("BUTTON", "播放", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 90, 10, 64, 28,
					  hWnd, (HMENU)2, g_hInst, NULL);
		CreateWindowA("BUTTON", "暂停", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 158, 10, 64, 28,
					  hWnd, (HMENU)3, g_hInst, NULL);
		CreateWindowA("BUTTON", "停止", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 226, 10, 64, 28,
					  hWnd, (HMENU)4, g_hInst, NULL);
		g_mpView = CreateWindowA("STATIC", "", WS_CHILD | WS_VISIBLE | SS_BLACKRECT,
								 10, 46, 490, 300, hWnd, (HMENU)320, g_hInst, NULL);
		CreateWindowA("STATIC", "未打开文件", WS_CHILD | WS_VISIBLE, 10, 352, 490, 18,
					  hWnd, (HMENU)310, g_hInst, NULL);
		g_mpTimer = SetTimer(hWnd, 5, 300, NULL);
		{
			HMENU m = CreateMenu();
			HMENU d = CreatePopupMenu();
			AppendMenuA(d, MF_STRING, 2501, "Wave Audio（波形）");
			AppendMenuA(d, MF_STRING, 2502, "MIDI Sequencer（MIDI）");
			AppendMenuA(d, MF_STRING, 2503, "CD Audio（CD 音轨）");
			AppendMenuA(d, MF_STRING, 2504, "AVI Video（视频）");
			AppendMenuA(m, MF_POPUP, (UINT_PTR)d, "设备(&D)");
			HMENU sc = CreatePopupMenu();
			AppendMenuA(sc, MF_STRING, 2510, "时间(&T)");
			AppendMenuA(sc, MF_STRING, 2511, "轨道(&K)");
			AppendMenuA(m, MF_POPUP, (UINT_PTR)sc, "刻度(&S)");
			SetMenu(hWnd, m);
			CheckMenuItem(GetMenu(hWnd), 2501, MF_BYCOMMAND | MF_CHECKED);
			CheckMenuItem(GetMenu(hWnd), 2510, MF_BYCOMMAND | MF_CHECKED);
		}
		return 0;
	}
	case WM_TIMER:
		if (wParam == 5 && g_mpOpened) {
			char buf[64] = "0";
			mciSendStringA("status mp position", buf, sizeof(buf), NULL);
			g_mpPos = atoi(buf);
			char mode[64] = "";
			mciSendStringA("status mp mode", mode, sizeof(mode), NULL);
			if (strcmp(mode, "stopped") == 0 && g_mpPos >= g_mpLen && g_mpLen > 0) {
				char st[128];
				sprintf(st, "播放完毕（%d）", g_mpLen);
				SetDlgItemTextA(hWnd, 310, st);
			}
			InvalidateRect(hWnd, NULL, FALSE);
		}
		return 0;
	case WM_PAINT: {
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(hWnd, &ps);
		RECT rc;
		GetClientRect(hWnd, &rc);
		RECT bar = { 10, 378, rc.right - 10, 394 };
		FillRect(hdc, &bar, (HBRUSH)GetStockObject(WHITE_BRUSH));
		FrameRect(hdc, &bar, (HBRUSH)GetStockObject(GRAY_BRUSH));
		if (g_mpLen > 0) {
			RECT fill = bar;
			fill.right = bar.left + (int)((long)(bar.right - bar.left - 2) * g_mpPos / g_mpLen) + 1;
			if (fill.right > bar.right - 1) fill.right = bar.right - 1;
			HBRUSH br = CreateSolidBrush(RGB(0, 128, 128));
			FillRect(hdc, &fill, br);
			DeleteObject(br);
		}
		char st[96];
		if (g_mp->scale == 0) {
			int ps = g_mpPos / 1000, ls = g_mpLen / 1000;
			sprintf(st, "%02d:%02d / %02d:%02d", ps / 60, ps % 60, ls / 60, ls % 60);
		} else {
			sprintf(st, "第 1 轨 / 共 1 轨  (%d)", g_mpPos);
		}
		SetBkMode(hdc, TRANSPARENT);
		TextOutA(hdc, bar.left + 4, bar.top + 1, st, (int)strlen(st));
		EndPaint(hWnd, &ps);
		return 0;
	}
	case WM_SIZE: {
		if (g_mpView) {
			RECT rc;
			GetClientRect(hWnd, &rc);
			SetWindowPos(g_mpView, NULL, 10, 46, rc.right - 20, 300, SWP_NOZORDER);
		}
		return 0;
	}
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case 1: MpOpenFile(hWnd); break;
		case 2:
			if (!g_mpOpened) { SetDlgItemTextA(hWnd, 310, "先用“打开…”选一个 wav/mid/avi"); break; }
			mciSendStringA("seek mp to start", NULL, 0, NULL);
			mciSendStringA("play mp", NULL, 0, NULL);
			SetDlgItemTextA(hWnd, 310, "播放中…");
			break;
		case 3:
			if (g_mpOpened) {
				mciSendStringA("pause mp", NULL, 0, NULL);
				SetDlgItemTextA(hWnd, 310, "已暂停");
			}
			break;
		case 2501: case 2502: case 2503: case 2504: {
			const char* devs[4] = { "waveaudio", "sequencer", "cdaudio", "mpegvideo" };
			const char* names[4] = { "Wave Audio", "MIDI Sequencer", "CD Audio", "AVI Video" };
			int di = (int)LOWORD(wParam) - 2501;
			strcpy(g_mp->dev, devs[di]);
			for (int i = 0; i < 4; i++)
				CheckMenuItem(GetMenu(hWnd), 2501 + i, MF_BYCOMMAND | (i == di ? MF_CHECKED : MF_UNCHECKED));
			char st[96];
			sprintf(st, "设备已切到 %s（下次打开文件生效）", names[di]);
			SetDlgItemTextA(hWnd, 310, st);
			break;
		}
		case 2510: case 2511:
			g_mp->scale = ((int)LOWORD(wParam) == 2511) ? 1 : 0;
			CheckMenuItem(GetMenu(hWnd), 2510, MF_BYCOMMAND | (g_mp->scale == 0 ? MF_CHECKED : MF_UNCHECKED));
			CheckMenuItem(GetMenu(hWnd), 2511, MF_BYCOMMAND | (g_mp->scale == 1 ? MF_CHECKED : MF_UNCHECKED));
			InvalidateRect(hWnd, NULL, FALSE);
			break;
		case 4:
			if (g_mpOpened) {
				mciSendStringA("stop mp", NULL, 0, NULL);
				mciSendStringA("seek mp to start", NULL, 0, NULL);
				g_mpPos = 0;
				SetDlgItemTextA(hWnd, 310, "已停止");
				InvalidateRect(hWnd, NULL, FALSE);
			}
			break;
		}
		return 0;
	case WM_CLOSE:
		MpCloseDevice();
		DestroyWindow(hWnd);
		return 0;
	case WM_NCDESTROY:
		if (g_mpTimer) { KillTimer(hWnd, 5); g_mpTimer = 0; }
		MpCloseDevice();
		g_mpWnd = NULL;
		g_mpView = NULL;
		MpFree2(hWnd);
		g_mp = &g_mpDefaultState;
		break;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// ======================== 系统信息（Setup） ========================
static void SysInfoFill(HWND hWnd) {
	std::string out;
	char buf[512];

	// CPU
	unsigned int regs[4] = { 0, 0, 0, 0 };
	__get_cpuid(0x80000000u, &regs[0], &regs[1], &regs[2], &regs[3]);
	unsigned maxExt = regs[0];
	unsigned int v[4] = { 0, 0, 0, 0 };
	__get_cpuid(1u, &v[0], &v[1], &v[2], &v[3]);
	char vendor[16];
	__get_cpuid(0u, &regs[0], &regs[1], &regs[2], &regs[3]);
	memcpy(vendor, &regs[1], 4); memcpy(vendor + 4, &regs[3], 4); memcpy(vendor + 8, &regs[2], 4);
	vendor[12] = 0;
	if (maxExt >= 0x80000004) {
		char brand[56] = "";
		for (unsigned i = 0; i < 3; i++) {
			__get_cpuid(0x80000002u + i, &regs[0], &regs[1], &regs[2], &regs[3]);
			memcpy(brand + i * 16, regs, 16);
		}
		brand[48] = 0;
		sprintf(buf, "处理器：%s\r\n", brand);
	} else {
		sprintf(buf, "处理器：%s  Family %d Model %d Stepping %d\r\n", vendor,
				(int)((v[0] >> 8) & 0xF), (int)((v[0] >> 4) & 0xF), (int)(v[0] & 0xF));
	}
	out += buf;

	// 内存
	MEMORYSTATUSEX ms;
	memset(&ms, 0, sizeof(ms));
	ms.dwLength = sizeof(ms);
	if (GlobalMemoryStatusEx(&ms)) {
		sprintf(buf, "内存：共 %llu MB，可用 %llu MB（已用 %d%%）\r\n",
				(unsigned long long)(ms.ullTotalPhys / (1024 * 1024)),
				(unsigned long long)(ms.ullAvailPhys / (1024 * 1024)),
				(int)ms.dwMemoryLoad);
		out += buf;
	}
	// #23 16 位段模型：真段式在 64 位宿主上无法复现，这里只给 Win3.1 用户认得的元信息
	{
		SYSTEMTIME st;
		Win31Now(&st);
		unsigned sel = (unsigned)((st.wHour * 0x100 + st.wMinute) | 0x0F00);
		unsigned off = (unsigned)((st.wSecond * 0x10 + st.wMilliseconds / 100) | 0x0040);
		sprintf(buf, "16 位段模型（模拟）：选择子 %04X:%04X，段长 64KB，远指针 32 位\r\n", sel, off);
		out += buf;
		out += "  说明：宿主为 64 位平面地址空间，段选择子只作显示用；程序项/ PIF 里按 64KB 段折算内存需求\r\n";
	}
	// 磁盘
	ULARGE_INTEGER freeB, totalB, totalFree;
	if (GetDiskFreeSpaceExA("D:\\win3.1", &freeB, &totalB, &totalFree)) {
		sprintf(buf, "磁盘 D: 共 %llu MB，可用 %llu MB\r\n",
				(unsigned long long)(totalB.QuadPart / (1024 * 1024)),
				(unsigned long long)(freeB.QuadPart / (1024 * 1024)));
		out += buf;
	}
	// 资源审计：GDI / USER 对象、内核句柄、私有内存（关掉一堆窗口后可以自己核对有没有泄漏）
	{
		struct PmcLite {
			DWORD cb, PageFaultCount;
			SIZE_T PeakWorkingSetSize, WorkingSetSize, QuotaPeakPagedPoolUsage, QuotaPagedPoolUsage;
			SIZE_T QuotaPeakNonPagedPoolUsage, QuotaNonPagedPoolUsage, PagefileUsage, PeakPagefileUsage;
			SIZE_T PrivateUsage;
		};
		typedef BOOL(WINAPI * GpmFn)(HANDLE, PmcLite*, DWORD);
		DWORD gdiN = GetGuiResources(GetCurrentProcess(), 0);
		DWORD usrN = GetGuiResources(GetCurrentProcess(), 1);
		DWORD hcnt = 0;
		GetProcessHandleCount(GetCurrentProcess(), &hcnt);
		sprintf(buf, "资源：GDI 对象 %lu，USER 对象 %lu，内核句柄 %lu", gdiN, usrN, hcnt);
		out += buf;
		GpmFn gpm = NULL;
		HMODULE psapi = LoadLibraryA("psapi.dll");
		if (psapi) gpm = (GpmFn)GetProcAddress(psapi, "GetProcessMemoryInfo");
		if (gpm) {
			PmcLite pmc;
			memset(&pmc, 0, sizeof(pmc));
			pmc.cb = sizeof(pmc);
			if (gpm(GetCurrentProcess(), &pmc, sizeof(pmc))) {
				sprintf(buf, "，私有内存 %llu KB\r\n", (unsigned long long)(pmc.PrivateUsage / 1024));
				out += buf;
			} else out += "\r\n";
		} else out += "\r\n";
		if (psapi) FreeLibrary(psapi);
	}
	{
		sprintf(buf, "窗口状态：%s\r\n", StateLiveSummary().c_str());
		out += buf;
	}
	// 显示
	DISPLAY_DEVICEA dd;
	memset(&dd, 0, sizeof(dd));
	dd.cb = sizeof(dd);
	if (EnumDisplayDevicesA(NULL, 0, &dd, 0)) {
		sprintf(buf, "显示适配器：%s\r\n", dd.DeviceString);
		out += buf;
	}
	// Windows 版本
	typedef LONG(WINAPI * RtlGetVersionFn)(PRTL_OSVERSIONINFOW);
	RtlGetVersionFn fn = NULL;
	HMODULE nt = GetModuleHandleA("ntdll.dll");
	if (nt) fn = (RtlGetVersionFn)GetProcAddress(nt, "RtlGetVersion");
	if (fn) {
		RTL_OSVERSIONINFOW vi;
		memset(&vi, 0, sizeof(vi));
		vi.dwOSVersionInfoSize = sizeof(vi);
		if (fn(&vi) == 0) {
			sprintf(buf, "Windows 版本：%lu.%lu.%lu（Build %lu）\r\n",
					vi.dwMajorVersion, vi.dwMinorVersion, 0UL, vi.dwBuildNumber);
			out += buf;
		}
	}
	// 屏幕
	HDC hdc = GetDC(NULL);
	int sw = GetDeviceCaps(hdc, HORZRES), sh = GetDeviceCaps(hdc, VERTRES);
	int dpi = GetDeviceCaps(hdc, LOGPIXELSX);
	ReleaseDC(NULL, hdc);
	sprintf(buf, "屏幕：%d × %d，DPI %d（缩放 %d%%）\r\n", sw, sh, dpi, (int)(dpi * 100 / 96));
	out += buf;
	// 虚拟 C 盘：真实递归统计（文件数与占用空间），不再写死 0
	{
		std::vector<std::string> dirs;
		dirs.push_back("D:\\win3.1");
		int fc = 0;
		unsigned long long bytes = 0;
		int guard = 0;
		while (!dirs.empty() && guard++ < 4000) {
			std::string d = dirs.back();
			dirs.pop_back();
			WIN32_FIND_DATAA fd;
			HANDLE hf = FindFirstFileA((d + "\\*").c_str(), &fd);
			if (hf == INVALID_HANDLE_VALUE) continue;
			do {
				if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
					if (fd.cFileName[0] != '.') dirs.push_back(d + "\\" + fd.cFileName);
				} else {
					fc++;
					bytes += (unsigned long long)fd.nFileSizeHigh * 4294967296ULL + fd.nFileSizeLow;
				}
			} while (FindNextFileA(hf, &fd));
			FindClose(hf);
		}
		sprintf(buf, "虚拟 C 盘：D:\\win3.1（%d 个文件，%llu KB）\r\n", fc, bytes / 1024);
		out += buf;
	}
	// 本程序：路径与版本资源（version.dll 动态加载，不给构建加 -lversion）
	{
		char exePath[MAX_PATH] = "";
		GetModuleFileNameA(NULL, exePath, MAX_PATH);
		const char* leaf = strrchr(exePath, '\\');
		leaf = leaf ? leaf + 1 : exePath;
		char verStr[64] = "未知";
		typedef DWORD(WINAPI * GVFS)(const char*, DWORD*);
		typedef BOOL(WINAPI * GVFI)(const char*, DWORD, DWORD, void*);
		typedef BOOL(WINAPI * VQV)(void*, const char*, void**, UINT*);
		HMODULE vd = LoadLibraryA("version.dll");
		if (vd) {
			GVFS fsz = (GVFS)GetProcAddress(vd, "GetFileVersionInfoSizeA");
			GVFI fin = (GVFI)GetProcAddress(vd, "GetFileVersionInfoA");
			VQV qv = (VQV)GetProcAddress(vd, "VerQueryValueA");
			if (fsz && fin && qv) {
				DWORD sz = fsz(exePath, NULL);
				if (sz) {
					void* blk = malloc(sz);
					if (blk && fin(exePath, 0, sz, blk)) {
						void* pv = NULL;
						UINT pl = 0;
						if (qv(blk, "\\StringFileInfo\\040904b0\\FileVersion", &pv, &pl) ||
							qv(blk, "\\StringFileInfo\\080404b0\\FileVersion", &pv, &pl)) {
							if (pv && pl > 0) {
								int n = (int)pl;
								if (n > 63) n = 63;
								memcpy(verStr, pv, n);
								verStr[n] = 0;
							}
						}
					}
					if (blk) free(blk);
				}
			}
			FreeLibrary(vd);
		}
		sprintf(buf, "本程序：%s，版本 %s\r\n", leaf, verStr);
		out += buf;
	}

	SetDlgItemTextA(hWnd, 400, out.c_str());
}

static LRESULT CALLBACK SysInfoWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_CREATE: {
		CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_MULTILINE | ES_READONLY
					  | WS_VSCROLL, 10, 10, 430, 320, hWnd, (HMENU)400, g_hInst, NULL);
		SendMessageA(GetDlgItem(hWnd, 400), WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
		CreateWindowA("BUTTON", "刷新", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 10, 340, 76, 28,
					  hWnd, (HMENU)1, g_hInst, NULL);
		CreateWindowA("BUTTON", "关闭", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 364, 340, 76, 28,
					  hWnd, (HMENU)2, g_hInst, NULL);
		SysInfoFill(hWnd);
		return 0;
	}
	case WM_COMMAND:
		if (LOWORD(wParam) == 1) SysInfoFill(hWnd);
		else if (LOWORD(wParam) == 2) DestroyWindow(hWnd);
		return 0;
	case WM_CLOSE:
		DestroyWindow(hWnd);
		return 0;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// ======================== PIF 编辑器 ========================
static LRESULT CALLBACK PifWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_CREATE: {
		CreateWindowA("STATIC", "程序名（含路径）：", WS_CHILD | WS_VISIBLE, 12, 12, 130, 18,
					  hWnd, (HMENU)110, g_hInst, NULL);
		CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL, 12, 32, 440, 24,
					  hWnd, (HMENU)1, g_hInst, NULL);
		CreateWindowA("STATIC", "命令行参数：", WS_CHILD | WS_VISIBLE, 12, 64, 130, 18,
					  hWnd, (HMENU)111, g_hInst, NULL);
		CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL, 12, 84, 440, 24,
					  hWnd, (HMENU)8, g_hInst, NULL);
		CreateWindowA("STATIC", "启动目录：", WS_CHILD | WS_VISIBLE, 12, 116, 130, 18,
					  hWnd, (HMENU)112, g_hInst, NULL);
		CreateWindowA("EDIT", "C:\\", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL, 12, 136, 440, 24,
					  hWnd, (HMENU)2, g_hInst, NULL);
		CreateWindowA("STATIC", "常规内存（KB）", WS_CHILD | WS_VISIBLE, 12, 168, 96, 18,
					  hWnd, (HMENU)113, g_hInst, NULL);
		CreateWindowA("EDIT", "640", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL | ES_NUMBER,
					  12, 188, 80, 24, hWnd, (HMENU)3, g_hInst, NULL);
		CreateWindowA("STATIC", "EMS（KB）", WS_CHILD | WS_VISIBLE, 108, 168, 70, 18,
					  hWnd, (HMENU)114, g_hInst, NULL);
		CreateWindowA("EDIT", "0", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL | ES_NUMBER,
					  108, 188, 76, 24, hWnd, (HMENU)9, g_hInst, NULL);
		CreateWindowA("STATIC", "XMS（KB）", WS_CHILD | WS_VISIBLE, 198, 168, 70, 18,
					  hWnd, (HMENU)115, g_hInst, NULL);
		CreateWindowA("EDIT", "1024", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL | ES_NUMBER,
					  198, 188, 80, 24, hWnd, (HMENU)10, g_hInst, NULL);
		CreateWindowA("STATIC", "显示方式", WS_CHILD | WS_VISIBLE, 292, 168, 70, 18,
					  hWnd, (HMENU)116, g_hInst, NULL);
		{
			HWND cbv = CreateWindowA("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
									 292, 188, 160, 120, hWnd, (HMENU)11, g_hInst, NULL);
			SendMessageA(cbv, CB_ADDSTRING, 0, (LPARAM)"窗口");
			SendMessageA(cbv, CB_ADDSTRING, 0, (LPARAM)"全屏");
			SendMessageA(cbv, CB_ADDSTRING, 0, (LPARAM)"后台");
			SendMessageA(cbv, CB_SETCURSEL, 0, 0);
		}
		CreateWindowA("STATIC", "执行优先级", WS_CHILD | WS_VISIBLE, 12, 220, 90, 18,
					  hWnd, (HMENU)117, g_hInst, NULL);
		{
			HWND cbe = CreateWindowA("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
									 12, 240, 140, 120, hWnd, (HMENU)12, g_hInst, NULL);
			SendMessageA(cbe, CB_ADDSTRING, 0, (LPARAM)"前台");
			SendMessageA(cbe, CB_ADDSTRING, 0, (LPARAM)"后台");
			SendMessageA(cbe, CB_ADDSTRING, 0, (LPARAM)"独占");
			SendMessageA(cbe, CB_SETCURSEL, 0, 0);
		}
		CreateWindowA("BUTTON", "关闭窗口时退出程序", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
					  166, 240, 180, 24, hWnd, (HMENU)13, g_hInst, NULL);
		CreateWindowA("STATIC", "快捷键：", WS_CHILD | WS_VISIBLE, 350, 220, 60, 18,
					  hWnd, (HMENU)118, g_hInst, NULL);
		CreateWindowA("EDIT", "Ctrl+Alt+W", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
					  350, 240, 102, 24, hWnd, (HMENU)4, g_hInst, NULL);
		CreateWindowA("BUTTON", "保存为 .PIF", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 12, 288, 110, 30,
					  hWnd, (HMENU)6, g_hInst, NULL);
		CreateWindowA("BUTTON", "按 PIF 启动", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 130, 288, 110, 30,
					  hWnd, (HMENU)7, g_hInst, NULL);
		CreateWindowA("BUTTON", "打开 .PIF...", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 248, 288, 110, 30,
					  hWnd, (HMENU)14, g_hInst, NULL);
		CreateWindowA("STATIC", "", WS_CHILD | WS_VISIBLE, 12, 326, 440, 80,
					  hWnd, (HMENU)120, g_hInst, NULL);
		CreateWindowA("STATIC", "PIF 文本格式：WIN31PIF 1 + 各项键值，保存在 D:\\win3.1\\*.PIF\n"
					  "按 PIF 启动会用 CreateProcessA 按参数/目录/显示方式/优先级拉起程序。",
					  WS_CHILD | WS_VISIBLE, 12, 418, 440, 60, hWnd, (HMENU)121, g_hInst, NULL);
		return 0;
	}
	case WM_COMMAND: {
		int id = LOWORD(wParam);
		char prog[MAX_PATH * 2] = "", dir[MAX_PATH * 2] = "", hot[64] = "", args[MAX_PATH * 2] = "";
		int mem = 640, ems = 0, xms = 1024;
		int video = 0, exec = 0, closeExit = 0;
		if (id == 6 || id == 7) {
			GetDlgItemTextA(hWnd, 1, prog, sizeof(prog));
			GetDlgItemTextA(hWnd, 8, args, sizeof(args));
			GetDlgItemTextA(hWnd, 2, dir, sizeof(dir));
			GetDlgItemTextA(hWnd, 4, hot, sizeof(hot));
			mem = GetDlgItemInt(hWnd, 3, NULL, FALSE);
			ems = GetDlgItemInt(hWnd, 9, NULL, FALSE);
			xms = GetDlgItemInt(hWnd, 10, NULL, FALSE);
			video = (int)SendMessageA(GetDlgItem(hWnd, 11), CB_GETCURSEL, 0, 0);
			exec = (int)SendMessageA(GetDlgItem(hWnd, 12), CB_GETCURSEL, 0, 0);
			closeExit = (SendMessageA(GetDlgItem(hWnd, 13), BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;
		}
		if (id == 14) {   // #20 打开已有 .PIF 回填
			char path[MAX_PATH * 2] = "D:\\win3.1\\DEMO.PIF";
			if (!InputDlgAsk(hWnd, "打开 .PIF（完整路径）", path)) return 0;
			strcpy(path, g_inputResult);
			FILE* f = fopen(path, "rb");
			if (!f) { SetDlgItemTextA(hWnd, 120, "打不开这个 PIF"); return 0; }
			char line[2048];
			while (fgets(line, sizeof(line), f)) {
				char* eq = strchr(line, '=');
				if (!eq) continue;
				*eq = 0;
				char* v = eq + 1;
				while (*v == ' ') v++;
				char* nl = strpbrk(v, "\r\n");
				if (nl) *nl = 0;
				if (!strcmp(line, "Program")) SetDlgItemTextA(hWnd, 1, v);
				else if (!strcmp(line, "Args")) SetDlgItemTextA(hWnd, 8, v);
				else if (!strcmp(line, "StartDir") || !strcmp(line, "Dir")) SetDlgItemTextA(hWnd, 2, v);
				else if (!strcmp(line, "MemoryKB") || !strcmp(line, "MemKB")) SetDlgItemTextA(hWnd, 3, v);
				else if (!strcmp(line, "EMS_KB")) SetDlgItemTextA(hWnd, 9, v);
				else if (!strcmp(line, "XMS_KB")) SetDlgItemTextA(hWnd, 10, v);
				else if (!strcmp(line, "HotKey")) SetDlgItemTextA(hWnd, 4, v);
				else if (!strcmp(line, "Video")) {
					int vi = atoi(v);
					SendMessageA(GetDlgItem(hWnd, 11), CB_SETCURSEL, vi, 0);
				} else if (!strcmp(line, "Exec")) {
					int ei = atoi(v);
					SendMessageA(GetDlgItem(hWnd, 12), CB_SETCURSEL, ei, 0);
				} else if (!strcmp(line, "CloseOnExit")) {
					SendMessageA(GetDlgItem(hWnd, 13), BM_SETCHECK,
								 atoi(v) ? BST_CHECKED : BST_UNCHECKED, 0);
				}
			}
			fclose(f);
			char st[400];
			sprintf(st, "已读入 %s", path);
			SetDlgItemTextA(hWnd, 120, st);
			return 0;
		}
		if (id == 6) {
			if (!prog[0]) { SetDlgItemTextA(hWnd, 120, "程序名不能空"); break; }
			char path[MAX_PATH * 2];
			sprintf(path, "D:\\win3.1\\%s.PIF", strrchr(prog, '\\') ? strrchr(prog, '\\') + 1 : prog);
			FILE* f = fopen(path, "wb");
			if (!f) { SetDlgItemTextA(hWnd, 120, "写文件失败"); break; }
			fprintf(f, "WIN31PIF 1\n"
					   "Program=%s\nArgs=%s\nStartDir=%s\n"
					   "MemoryKB=%d\nEMS_KB=%d\nXMS_KB=%d\n"
					   "Video=%d\nExec=%d\nCloseOnExit=%d\nHotKey=%s\n",
					prog, args, dir, mem, ems, xms, video, exec, closeExit, hot);
			fclose(f);
			char st[300];
			sprintf(st, "已保存 %s（含参数/内存/显示/优先级/关闭行为）", path);
			SetDlgItemTextA(hWnd, 120, st);
			InvalidateRect(hWnd, NULL, TRUE);
			break;
		}
		if (id == 7) {
			if (!prog[0]) { SetDlgItemTextA(hWnd, 120, "先填程序名"); break; }
			char cmd[MAX_PATH * 4];
			if (args[0]) sprintf(cmd, "\"%s\" %s", prog, args);
			else sprintf(cmd, "%s", prog);
			STARTUPINFOA si;
			PROCESS_INFORMATION pi;
			memset(&si, 0, sizeof(si));
			si.cb = sizeof(si);
			si.dwFlags = STARTF_USESHOWWINDOW;
			si.wShowWindow = (video == 1) ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL;
			char work[MAX_PATH * 2];
			strcpy(work, dir[0] ? dir : "C:\\");
			DWORD flags = 0;
			if (video == 2 || exec == 1) flags |= CREATE_NEW_CONSOLE;          // 后台
			if (exec == 2) flags |= CREATE_NEW_PROCESS_GROUP;                  // 独占
			if (CreateProcessA(NULL, cmd, NULL, NULL, FALSE, flags, NULL, work, &si, &pi)) {
				CloseHandle(pi.hProcess);
				CloseHandle(pi.hThread);
				char st[300];
				sprintf(st, "已启动：%s\n常规内存 %dKB，EMS %dKB，XMS %dKB，%s/%s%s",
						cmd, mem, ems, xms,
						video == 0 ? "窗口" : video == 1 ? "全屏" : "后台",
						exec == 0 ? "前台" : exec == 1 ? "后台" : "独占",
						closeExit ? "，关闭窗口即退出" : "");
				SetDlgItemTextA(hWnd, 120, st);
			} else {
				char st[300];
				sprintf(st, "启动失败，错误 %lu", (unsigned long)GetLastError());
				SetDlgItemTextA(hWnd, 120, st);
			}
			break;
		}
		return 0;
	}
	case WM_CLOSE:
		DestroyWindow(hWnd);
		return 0;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// ======================== 对象包装器（Object Packager） ========================
static char g_pkgFile[MAX_PATH * 2] = "";

static LRESULT CALLBACK PackagerWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_CREATE: {
		CreateWindowA("STATIC", "要包装的文件：", WS_CHILD | WS_VISIBLE, 12, 12, 130, 18,
					  hWnd, (HMENU)110, g_hInst, NULL);
		CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL, 12, 32, 330, 24,
					  hWnd, (HMENU)1, g_hInst, NULL);
		CreateWindowA("BUTTON", "选择…", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 350, 32, 100, 24,
					  hWnd, (HMENU)2, g_hInst, NULL);
		CreateWindowA("STATIC", "图标说明文字：", WS_CHILD | WS_VISIBLE, 12, 64, 130, 18,
					  hWnd, (HMENU)111, g_hInst, NULL);
		CreateWindowA("EDIT", "包装对象", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
					  12, 84, 330, 24, hWnd, (HMENU)3, g_hInst, NULL);
		CreateWindowA("BUTTON", "包装成 .PKG", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 12, 118, 110, 30,
					  hWnd, (HMENU)4, g_hInst, NULL);
		CreateWindowA("BUTTON", "打开被包装文件", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 130, 118, 120, 30,
					  hWnd, (HMENU)5, g_hInst, NULL);
		CreateWindowA("STATIC", "", WS_CHILD | WS_VISIBLE, 12, 158, 440, 80, hWnd, (HMENU)120, g_hInst, NULL);
		return 0;
	}
	case WM_COMMAND: {
		int id = LOWORD(wParam);
		if (id == 2) {
			char file[MAX_PATH * 2] = "";
			OPENFILENAMEA ofn;
			memset(&ofn, 0, sizeof(ofn));
			ofn.lStructSize = sizeof(ofn);
			ofn.hwndOwner = hWnd;
			ofn.lpstrFilter = "所有文件\0*.*\0\0";
			ofn.lpstrFile = file;
			ofn.nMaxFile = sizeof(file);
			ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
			if (GetOpenFileNameA(&ofn)) SetDlgItemTextA(hWnd, 1, file);
			break;
		}
		if (id == 4) {
			char file[MAX_PATH * 2] = "", label[128] = "";
			GetDlgItemTextA(hWnd, 1, file, sizeof(file));
			GetDlgItemTextA(hWnd, 3, label, sizeof(label));
			if (!file[0]) { SetDlgItemTextA(hWnd, 120, "先选一个文件"); break; }
			char base[MAX_PATH * 2];
			strcpy(base, strrchr(file, '\\') ? strrchr(file, '\\') + 1 : file);
			char* dot = strrchr(base, '.');
			if (dot) *dot = 0;
			char path[MAX_PATH * 2];
			sprintf(path, "D:\\win3.1\\%s.PKG", base);
			FILE* f = fopen(path, "wb");
			if (!f) { SetDlgItemTextA(hWnd, 120, "写文件失败"); break; }
			fprintf(f, "WIN31PKG 1\nTarget=%s\nLabel=%s\n", file, label);
			fclose(f);
			strcpy(g_pkgFile, path);
			char st[300];
			sprintf(st, "已生成 %s\r\n双击/“打开被包装文件”会用 ShellExecute 打开目标文件。", path);
			SetDlgItemTextA(hWnd, 120, st);
			break;
		}
		if (id == 5) {
			char file[MAX_PATH * 2] = "";
			if (g_pkgFile[0]) {
				FILE* f = fopen(g_pkgFile, "rb");
				if (f) {
					char line[1024];
					while (fgets(line, sizeof(line), f)) {
						if (strncmp(line, "Target=", 7) == 0) {
							std::string v = line + 7;
							while (!v.empty() && (v[v.size() - 1] == '\n' || v[v.size() - 1] == '\r')) v.erase(v.size() - 1);
							strcpy(file, v.c_str());
						}
					}
					fclose(f);
				}
			}
			if (!file[0]) GetDlgItemTextA(hWnd, 1, file, sizeof(file));
			if (!file[0]) { SetDlgItemTextA(hWnd, 120, "还没有包装对象"); break; }
			ShellExecuteA(hWnd, "open", file, NULL, NULL, SW_SHOWNORMAL);
			char st[300];
			sprintf(st, "已打开 %s", file);
			SetDlgItemTextA(hWnd, 120, st);
			break;
		}
		return 0;
	}
	case WM_CLOSE:
		DestroyWindow(hWnd);
		return 0;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// ======================== TrueType 字体查看器 ========================
static char g_fvFace[LF_FACESIZE] = "宋体";
static int  g_fvSize = 24;
static HWND g_fvWnd = NULL;
static std::vector<unsigned> g_fvCodes;   // 当前字体的码点

static int CALLBACK FvEnumProc(const LOGFONTA* lf, const TEXTMETRICA*, DWORD type, LPARAM lp) {
	if (type & TRUETYPE_FONTTYPE) {
		HWND cb = (HWND)lp;
		char buf[128];
		sprintf(buf, "%s", lf->lfFaceName);
		if (SendMessageA(cb, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)buf) == CB_ERR)
			SendMessageA(cb, CB_ADDSTRING, 0, (LPARAM)buf);
	}
	return 1;
}

static void FvLoadCodes() {
	g_fvCodes.clear();
	HDC hdc = GetDC(g_fvWnd);
	LOGFONTA lf;
	memset(&lf, 0, sizeof(lf));
	lf.lfHeight = 16;
	strcpy(lf.lfFaceName, g_fvFace);
	HFONT f = CreateFontIndirectA(&lf);
	SelectObject(hdc, f);
	// 用 GetFontUnicodeRanges 取该字体支持的码点
	// 原来这两行把 GLYPHSET 写进一个 DWORD（4 字节）里，栈被踩坏，建窗即崩，已移除
	// 直接按码点测试：逐段抽样判断是否可渲染（GetGlyphIndicesW 更准）
	WORD gi = 0;
	for (unsigned cp = 0x20; cp < 0x9FFF; cp++) {
		if (cp >= 0xD800 && cp <= 0xDFFF) continue;
		WCHAR w = (WCHAR)cp;
		DWORD r = GetGlyphIndicesW(hdc, &w, 1, &gi, GGI_MARK_NONEXISTING_GLYPHS);
		if (r != GDI_ERROR && gi != 0xFFFF) g_fvCodes.push_back(cp);
	}
	SelectObject(hdc, (HFONT)GetStockObject(SYSTEM_FONT));
	DeleteObject(f);
	ReleaseDC(g_fvWnd, hdc);
}

static LRESULT CALLBACK FontViewWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_CREATE: {
		g_fvWnd = hWnd;
		CreateWindowA("STATIC", "字体：", WS_CHILD | WS_VISIBLE, 12, 14, 44, 18, hWnd, (HMENU)100, g_hInst, NULL);
		HWND cb = CreateWindowA("COMBOBOX", "", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
								56, 10, 240, 300, hWnd, (HMENU)1, g_hInst, NULL);
		HDC hdc = GetDC(hWnd);
		EnumFontFamiliesA(hdc, NULL, (FONTENUMPROCA)FvEnumProc, (LPARAM)cb);
		ReleaseDC(hWnd, hdc);
		SendMessageA(cb, CB_SETCURSEL, 0, 0);
		int sel = (int)SendMessageA(cb, CB_GETCURSEL, 0, 0);
		if (sel != CB_ERR) {
			char t[128];
			SendMessageA(cb, CB_GETLBTEXT, sel, (LPARAM)t);
			strcpy(g_fvFace, t);
		}
		CreateWindowA("STATIC", "字号：", WS_CHILD | WS_VISIBLE, 310, 14, 44, 18, hWnd, (HMENU)101, g_hInst, NULL);
		CreateWindowA("EDIT", "24", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER, 356, 11, 50, 22,
					  hWnd, (HMENU)2, g_hInst, NULL);
		CreateWindowA("BUTTON", "刷新", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 420, 9, 70, 26,
					  hWnd, (HMENU)3, g_hInst, NULL);
		CreateWindowA("STATIC", "示例：", WS_CHILD | WS_VISIBLE, 12, 44, 44, 18, hWnd, (HMENU)102, g_hInst, NULL);
		CreateWindowA("EDIT", "The quick brown fox 0123 中文示例", WS_CHILD | WS_VISIBLE | WS_BORDER
					  | ES_AUTOHSCROLL, 56, 40, 540, 26, hWnd, (HMENU)4, g_hInst, NULL);
		CreateWindowA("STATIC", "", WS_CHILD | WS_VISIBLE | WS_BORDER, 12, 76, 584, 400,
					  hWnd, (HMENU)5, g_hInst, NULL);
		FvLoadCodes();
		SetWindowTextA(hWnd, "字体查看器 - 宋体");
		return 0;
	}
	case WM_COMMAND: {
		int id = LOWORD(wParam);
		if (id == 1 && HIWORD(wParam) == CBN_SELCHANGE) {
			int sel = (int)SendMessage(GetDlgItem(hWnd, 1), CB_GETCURSEL, 0, 0);
			char t[128];
			SendMessageA(GetDlgItem(hWnd, 1), CB_GETLBTEXT, sel, (LPARAM)t);
			strcpy(g_fvFace, t);
			FvLoadCodes();
			char cap[200];
			sprintf(cap, "字体查看器 - %s（%d 个可显示字符）", g_fvFace, (int)g_fvCodes.size());
			SetWindowTextA(hWnd, cap);
			InvalidateRect(GetDlgItem(hWnd, 5), NULL, TRUE);
		} else if (id == 3) {
			g_fvSize = GetDlgItemInt(hWnd, 2, NULL, FALSE);
			if (g_fvSize < 8) g_fvSize = 8;
			if (g_fvSize > 72) g_fvSize = 72;
			FvLoadCodes();
			char cap[200];
			sprintf(cap, "字体查看器 - %s %d 磅（%d 个可显示字符）", g_fvFace, g_fvSize, (int)g_fvCodes.size());
			SetWindowTextA(hWnd, cap);
			InvalidateRect(hWnd, NULL, TRUE);
		}
		return 0;
	}
	case WM_PAINT: {
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(hWnd, &ps);
		// 示例行用当前字体字号画
		HFONT f = CreateFontA(-g_fvSize, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
							  OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
							  DEFAULT_PITCH, g_fvFace);
		HFONT old = (HFONT)SelectObject(hdc, f);
		SetBkMode(hdc, TRANSPARENT);
		RECT rc = { 60, 42, 596, 68 };
		char sample[256];
		GetDlgItemTextA(hWnd, 4, sample, sizeof(sample));
		DrawTextA(hdc, sample, -1, &rc, DT_LEFT | DT_SINGLELINE | DT_VCENTER);
		SelectObject(hdc, old);
		DeleteObject(f);

		// 字符网格
		HWND grid = GetDlgItem(hWnd, 5);
		GetWindowRect(grid, &rc);
		MapWindowPoints(NULL, hWnd, (LPPOINT)&rc, 2);
		HDC gdc = GetDC(grid);
		RECT gc;
		GetClientRect(grid, &gc);
		FillRect(gdc, &gc, (HBRUSH)GetStockObject(WHITE_BRUSH));
		HFONT gf = CreateFontA(-14, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
							   OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
							   DEFAULT_PITCH, g_fvFace);
		SelectObject(gdc, gf);
		SetBkMode(gdc, TRANSPARENT);
		SetTextColor(gdc, RGB(0, 0, 0));
		int cell = 28, cols = gc.right / cell;
		int total = (int)g_fvCodes.size();
		int rows = (gc.bottom + cell - 1) / cell;
		int maxShow = cols * rows;
		if (maxShow > total) maxShow = total;
		for (int i = 0; i < maxShow; i++) {
			int cx = (i % cols) * cell, cy = (i / cols) * cell;
			WCHAR w = (WCHAR)g_fvCodes[i];
			TextOutW(gdc, cx + 6, cy + 4, &w, 1);
			if ((i % cols) == 0 || true) {
				HPEN pen = CreatePen(PS_SOLID, 1, RGB(200, 200, 200));
				HPEN op = (HPEN)SelectObject(gdc, pen);
				MoveToEx(gdc, cx, cy, NULL);
				LineTo(gdc, cx, cy + cell);
				MoveToEx(gdc, cx, cy, NULL);
				LineTo(gdc, cx + cell, cy);
				SelectObject(gdc, op);
				DeleteObject(pen);
			}
		}
		SelectObject(gdc, (HFONT)GetStockObject(SYSTEM_FONT));
		DeleteObject(gf);
		char info[128];
		sprintf(info, "显示 %d / %d 个字符（按 Unicode 码点顺序）", maxShow, total);
		SetTextColor(gdc, RGB(80, 80, 80));
		TextOutA(gdc, 4, gc.bottom - 18, info, (int)strlen(info));
		ReleaseDC(grid, gdc);
		EndPaint(hWnd, &ps);
		return 0;
	}
	case WM_CLOSE:
		DestroyWindow(hWnd);
		return 0;
	case WM_NCDESTROY:
		g_fvWnd = NULL;
		break;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// ======================== Chat 聊天（主机 / 客户端） ========================
// 每个 Chat 窗口独立一份 socket 状态（原来全局共用，两窗会互踢）
struct ChatState { SOCKET sock; SOCKET lst; bool host; bool conn; HWND wnd; std::string log; };
static ChatState g_chatTab[16];
static thread_local HWND g_chatCur = NULL;   // 每线程一份：接收线程与 UI 线程互不覆盖
static ChatState& ChatOf(HWND h) {
	for (int i = 0; i < 16; i++) if (g_chatTab[i].wnd == h) return g_chatTab[i];
	for (int i = 0; i < 16; i++) if (g_chatTab[i].wnd == NULL) {
		g_chatTab[i].wnd = h; g_chatTab[i].sock = INVALID_SOCKET;
		g_chatTab[i].lst = INVALID_SOCKET; g_chatTab[i].host = false; g_chatTab[i].conn = false;
		return g_chatTab[i];
	}
	return g_chatTab[0];
}
#define g_chatSock (ChatOf(g_chatCur).sock)
#define g_chatListen (ChatOf(g_chatCur).lst)
static HWND g_chatWnd = NULL;
#define g_chatHost (ChatOf(g_chatCur).host)
#define g_chatConnected (ChatOf(g_chatCur).conn)
#define g_chatLog (ChatOf(g_chatCur).log)
static int g_chatPort = 9009;

static void ChatAppend(const char* who, const char* text) {
	g_chatLog += "[";
	g_chatLog += who;
	g_chatLog += "] ";
	g_chatLog += text;
	g_chatLog += "\r\n";
	HWND cw = ChatOf(g_chatCur).wnd;      // 日志只写自己这个窗口
	if (cw) {
		SetDlgItemTextA(cw, 30, g_chatLog.c_str());
		SendMessageA(GetDlgItem(cw, 30), EM_SETSEL, (WPARAM)-1, (LPARAM)-1);
		SendMessageA(GetDlgItem(cw, 30), EM_SCROLLCARET, 0, 0);
	}
}

static void ChatCloseAll() {
	if (g_chatSock != INVALID_SOCKET) { closesocket(g_chatSock); g_chatSock = INVALID_SOCKET; }
	if (g_chatListen != INVALID_SOCKET) { closesocket(g_chatListen); g_chatListen = INVALID_SOCKET; }
	g_chatConnected = false;
}

static DWORD WINAPI ChatThread(LPVOID lp) {
	g_chatCur = (HWND)lp;
	HWND hWnd = (HWND)lp;
	if (g_chatHost) {
		g_chatListen = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
		int opt = 1;
		setsockopt(g_chatListen, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));
		sockaddr_in ad;
		memset(&ad, 0, sizeof(ad));
		ad.sin_family = AF_INET;
		ad.sin_port = htons((u_short)g_chatPort);
		ad.sin_addr.s_addr = INADDR_ANY;
		if (bind(g_chatListen, (sockaddr*)&ad, sizeof(ad)) != 0 || listen(g_chatListen, 1) != 0) {
			PostMessageA(hWnd, WM_APP + 60, 2, 0);
			return 0;
		}
		PostMessageA(hWnd, WM_APP + 60, 0, 0);
		g_chatSock = accept(g_chatListen, NULL, NULL);
		if (g_chatSock == INVALID_SOCKET) return 0;
		g_chatConnected = true;
		PostMessageA(hWnd, WM_APP + 60, 1, 0);
	} else {
		// 客户端：UI 里通常已经连好了，这里不能重新 socket 覆盖掉那条连接
		if (g_chatSock == INVALID_SOCKET) {
			g_chatSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
			sockaddr_in ad2;
			memset(&ad2, 0, sizeof(ad2));
			ad2.sin_family = AF_INET;
			ad2.sin_port = htons((u_short)g_chatPort);
			ad2.sin_addr.s_addr = inet_addr("127.0.0.1");
			if (connect(g_chatSock, (sockaddr*)&ad2, sizeof(ad2)) != 0) {
				closesocket(g_chatSock);
				g_chatSock = INVALID_SOCKET;
				PostMessageA(hWnd, WM_APP + 60, 4, 0);
				return 0;
			}
			g_chatConnected = true;
		}
	}
	char buf[512];
	while (g_chatSock != INVALID_SOCKET) {
		int n = recv(g_chatSock, buf, sizeof(buf) - 1, 0);
		if (n <= 0) break;
		buf[n] = 0;
		PostMessageA(hWnd, WM_APP + 61, 0, (LPARAM)strdup(buf));
	}
	PostMessageA(hWnd, WM_APP + 60, 3, 0);
	return 0;
}

static LRESULT CALLBACK ChatWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	g_chatCur = hWnd;
	switch (msg) {
	case WM_CREATE: {
		g_chatWnd = hWnd;
		CreateWindowA("EDIT", "等待连接…", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_MULTILINE
					  | ES_READONLY | WS_VSCROLL, 10, 10, 490, 240, hWnd, (HMENU)30, g_hInst, NULL);
		CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
					  10, 258, 400, 26, hWnd, (HMENU)31, g_hInst, NULL);
		CreateWindowA("BUTTON", "发送", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 418, 258, 82, 26,
					  hWnd, (HMENU)1, g_hInst, NULL);
		CreateWindowA("BUTTON", "作主机", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 10, 296, 90, 28,
					  hWnd, (HMENU)2, g_hInst, NULL);
		CreateWindowA("BUTTON", "连客户端", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 106, 296, 96, 28,
					  hWnd, (HMENU)3, g_hInst, NULL);
		CreateWindowA("STATIC", "端口：", WS_CHILD | WS_VISIBLE, 210, 302, 44, 18, hWnd, (HMENU)100, g_hInst, NULL);
		CreateWindowA("EDIT", "9009", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER, 256, 298, 60, 24,
					  hWnd, (HMENU)4, g_hInst, NULL);
		CreateWindowA("STATIC", "未连接", WS_CHILD | WS_VISIBLE, 330, 302, 170, 18, hWnd, (HMENU)32, g_hInst, NULL);
		CreateWindowA("STATIC", "主机 = 监听端口等对方连；客户端 = 连接 127.0.0.1（或对方 IP）",
					  WS_CHILD | WS_VISIBLE, 10, 330, 490, 34, hWnd, (HMENU)101, g_hInst, NULL);
		return 0;
	}
	case WM_APP + 60: {
		switch (wParam) {
		case 0: SetDlgItemTextA(hWnd, 32, "正在监听，等待客户端…"); break;
		case 1: SetDlgItemTextA(hWnd, 32, "已连接（主机）"); ChatAppend("系统", "对方已连上来"); break;
		case 2: SetDlgItemTextA(hWnd, 32, "监听失败（端口被占？）"); break;
		case 3: SetDlgItemTextA(hWnd, 32, "连接已断开"); ChatCloseAll(); break;
		case 4: SetDlgItemTextA(hWnd, 32, "正在连接…"); break;
		}
		return 0;
	}
	case WM_APP + 61: {
		char* t = (char*)lParam;
		if (t) { ChatAppend("对方", t); free(t); }
		return 0;
	}
	case WM_COMMAND: {
		int id = LOWORD(wParam);
		if (id == 2) {
			ChatCloseAll();
			g_chatPort = GetDlgItemInt(hWnd, 4, NULL, FALSE);
			if (g_chatPort <= 0 || g_chatPort > 65535) g_chatPort = 9009;
			g_chatHost = true;
			g_chatLog.clear();
			SetDlgItemTextA(hWnd, 30, "");
			CreateThread(NULL, 0, ChatThread, (LPVOID)hWnd, 0, NULL);
			break;
		}
		if (id == 3) {
			ChatCloseAll();
			g_chatPort = GetDlgItemInt(hWnd, 4, NULL, FALSE);
			if (g_chatPort <= 0 || g_chatPort > 65535) g_chatPort = 9009;
			g_chatHost = false;
			g_chatLog.clear();
			SetDlgItemTextA(hWnd, 30, "");
			SetDlgItemTextA(hWnd, 32, "正在连接 127.0.0.1…");
			SOCKET s2 = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
			sockaddr_in ad;
			memset(&ad, 0, sizeof(ad));
			ad.sin_family = AF_INET;
			ad.sin_port = htons((u_short)g_chatPort);
			ad.sin_addr.s_addr = inet_addr("127.0.0.1");
			if (connect(s2, (sockaddr*)&ad, sizeof(ad)) != 0) {
				closesocket(s2);
				SetDlgItemTextA(hWnd, 32, "连接失败（先让另一个窗口作主机）");
				break;
			}
			g_chatSock = s2;
			g_chatConnected = true;
			SetDlgItemTextA(hWnd, 32, "已连接（客户端）");
			CreateThread(NULL, 0, ChatThread, (LPVOID)hWnd, 0, NULL);
			break;
		}
		if (id == 1 || (id == 31 && HIWORD(wParam) == EN_MAXTEXT)) {
			char text[512] = "";
			GetDlgItemTextA(hWnd, 31, text, sizeof(text));
			if (!text[0]) break;
			if (!g_chatConnected || g_chatSock == INVALID_SOCKET) {
				ChatAppend("系统", "还没连上，先作主机或连客户端");
				break;
			}
			send(g_chatSock, text, (int)strlen(text), 0);
			ChatAppend("我", text);
			SetDlgItemTextA(hWnd, 31, "");
			break;
		}
		return 0;
	}
	case WM_CLOSE:
		ChatCloseAll();
		DestroyWindow(hWnd);
		return 0;
	case WM_NCDESTROY:
		ChatCloseAll();
		g_chatWnd = NULL;
		break;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// ======================== Alt+Tab 窗口切换器（缩略图） ========================
static HWND g_atWnd = NULL;
static int  g_atCount = 0, g_atSel = 0;
static HWND g_atList[40];
static HBITMAP g_atBmp[40];
struct AtEntry { HWND h; };
static int AT_CELL_W = 200, AT_CELL_H = 160, AT_PAD = 12;

static BOOL CALLBACK AtEnumProc(HWND h, LPARAM lp) {
	DWORD pid = 0;
	GetWindowThreadProcessId(h, &pid);
	if (pid != GetCurrentProcessId()) return TRUE;
	if (!IsWindowVisible(h)) return TRUE;
	char cls[128];
	GetClassNameA(h, cls, 128);
	if (strcmp(cls, "Win31Desktop") == 0) return TRUE;
	if (strcmp(cls, "Win31AltTab") == 0) return TRUE;
	if (strcmp(cls, "Win31Saver") == 0) return TRUE;
	if (GetWindowLongA(h, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) return TRUE;
	RECT rc;
	GetWindowRect(h, &rc);
	if (rc.right - rc.left < 40 || rc.bottom - rc.top < 30) return TRUE;
	if (g_atCount < 40) g_atList[g_atCount++] = h;
	return TRUE;
}

// ---------- #6 MRU：最近用过的窗口排前面，Alt+Tab 先切到它 ----------
static HWND g_mruList[64];
static int g_mruCount = 0;

static void AltTabTouch(HWND h) {
	if (!h || !IsWindow(h)) return;
	char cls[64] = "";
	GetClassNameA(h, cls, 64);
	if (!strcmp(cls, "Win31Desktop") || !strcmp(cls, "Win31AltTab") ||
		!strcmp(cls, "Win31Saver") || !strcmp(cls, "Win31ProgMan")) return;
	int i = 0;
	for (; i < g_mruCount; i++) if (g_mruList[i] == h) break;
	if (i >= g_mruCount) {
		if (g_mruCount < 64) g_mruCount++;
		else i = 63;
	}
	for (int k = i; k > 0; k--) g_mruList[k] = g_mruList[k - 1];
	g_mruList[0] = h;
}

static void AltTabForget(HWND h) {
	for (int i = 0; i < g_mruCount; i++) {
		if (g_mruList[i] != h) continue;
		for (int k = i; k < g_mruCount - 1; k++) g_mruList[k] = g_mruList[k + 1];
		g_mruCount--;
		return;
	}
}

static int AltTabRank(HWND h) {
	for (int i = 0; i < g_mruCount; i++) if (g_mruList[i] == h) return i;
	return 1000;
}

static void AltTabSortByMru() {
	// 插入排序：Z 序做基础顺序，MRU 里出现过的往前提
	for (int i = 1; i < g_atCount; i++) {
		HWND key = g_atList[i];
		int rk = AltTabRank(key);
		int j = i - 1;
		while (j >= 0 && AltTabRank(g_atList[j]) > rk) {
			g_atList[j + 1] = g_atList[j];
			j--;
		}
		g_atList[j + 1] = key;
	}
}

static void AltTabBuild(HWND panel) {
	HDC sc = GetDC(NULL);
	HDC mem = CreateCompatibleDC(sc);
	for (int i = 0; i < g_atCount; i++) {
		if (g_atBmp[i]) { DeleteObject(g_atBmp[i]); g_atBmp[i] = NULL; }
		HBITMAP bmp = CreateCompatibleBitmap(sc, AT_CELL_W, AT_CELL_H - 24);
		HGDIOBJ ob = SelectObject(mem, bmp);
		RECT r = { 0, 0, AT_CELL_W, AT_CELL_H - 24 };
		FillRect(mem, &r, (HBRUSH)GetStockObject(GRAY_BRUSH));
		PrintWindow(g_atList[i], mem, 0);
		SelectObject(mem, ob);
		g_atBmp[i] = bmp;
	}
	DeleteDC(mem);
	ReleaseDC(NULL, sc);
}

static void AltTabLayout() {
	int n = g_atCount;
	int cols = n <= 1 ? 1 : (n <= 4 ? n : (n <= 9 ? 3 : 4));
	int rows = (n + cols - 1) / cols;
	int w = AT_PAD * 2 + cols * AT_CELL_W + (cols - 1) * 8;
	int h = AT_PAD * 2 + rows * AT_CELL_H + (rows - 1) * 8 + 22;
	int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
	SetWindowPos(g_atWnd, HWND_TOPMOST, (sw - w) / 2, (sh - h) / 2, w, h, SWP_SHOWWINDOW);
}

static void AltTabShow() {
	if (!g_atWnd) {
		g_atCount = 0;
		EnumWindows(AtEnumProc, 0);
		if (g_atCount <= 0) return;
		AltTabSortByMru();   // #6 按 MRU 排，最近用的在最前
		char cls[128];
		char title[128] = "窗口切换";
		g_atWnd = CreateWindowExA(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, "Win31AltTab", title,
								  WS_POPUP, 0, 0, 10, 10, NULL, NULL, g_hInst, NULL);
		if (!g_atWnd) return;
		g_atSel = (g_atCount > 1) ? 1 : 0;
		AltTabBuild(g_atWnd);
		AltTabLayout();
	} else {
		g_atSel = (g_atSel + 1) % g_atCount;
	}
	InvalidateRect(g_atWnd, NULL, TRUE);
	UpdateWindow(g_atWnd);
}

static void AltTabCommit() {
	if (!g_atWnd) return;
	HWND target = (g_atSel >= 0 && g_atSel < g_atCount) ? g_atList[g_atSel] : NULL;
	for (int i = 0; i < g_atCount; i++) if (g_atBmp[i]) { DeleteObject(g_atBmp[i]); g_atBmp[i] = NULL; }
	DestroyWindow(g_atWnd);
	g_atWnd = NULL;
	if (target) {
		ShowWindow(target, SW_RESTORE);
		SetForegroundWindow(target);
		SetActiveWindow(target);
	}
}

static LRESULT CALLBACK AltTabWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_PAINT: {
		PAINTSTRUCT ps;
		HDC hdc = BeginPaint(hWnd, &ps);
		RECT rc;
		GetClientRect(hWnd, &rc);
		FillRect(hdc, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));
		HDC mem = CreateCompatibleDC(hdc);
		int cols = 1;
		int n = g_atCount;
		cols = n <= 1 ? 1 : (n <= 4 ? n : (n <= 9 ? 3 : 4));
		HFONT f = CreateFontA(14, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
							  CLEARTYPE_QUALITY, DEFAULT_PITCH, "宋体");
		HGDIOBJ of = SelectObject(hdc, f);
		SetBkMode(hdc, TRANSPARENT);
		for (int i = 0; i < n; i++) {
			int cx = AT_PAD + (i % cols) * (AT_CELL_W + 8);
			int cy = AT_PAD + (i / cols) * (AT_CELL_H + 8);
			if (g_atBmp[i]) {
				HGDIOBJ ob = SelectObject(mem, g_atBmp[i]);
				BitBlt(hdc, cx, cy + 22, AT_CELL_W, AT_CELL_H - 24, mem, 0, 0, SRCCOPY);
				SelectObject(mem, ob);
			}
			// 标题
			char cap[64];
			GetWindowTextA(g_atList[i], cap, sizeof(cap));
			if (!cap[0]) strcpy(cap, "(无标题)");
			SetTextColor(hdc, RGB(230, 230, 230));
			TextOutA(hdc, cx + 2, cy + 2, cap, (int)strlen(cap));
			// 选中框
			HPEN pen = CreatePen(PS_SOLID, (i == g_atSel) ? 3 : 1,
								 (i == g_atSel) ? RGB(0, 160, 160) : RGB(90, 90, 90));
			HPEN op = (HPEN)SelectObject(hdc, pen);
			Rectangle(hdc, cx - 2, cy - 2, cx + AT_CELL_W + 2, cy + AT_CELL_H);
			SelectObject(hdc, op);
			DeleteObject(pen);
		}
		SelectObject(hdc, of);
		DeleteObject(f);
		DeleteDC(mem);
		EndPaint(hWnd, &ps);
		return 0;
	}
	case WM_LBUTTONUP: {
		int x = LOWORD(lParam), y = HIWORD(lParam);
		int cols = g_atCount <= 1 ? 1 : (g_atCount <= 4 ? g_atCount : (g_atCount <= 9 ? 3 : 4));
		int cx = (x - AT_PAD) / (AT_CELL_W + 8);
		int cy = (y - AT_PAD) / (AT_CELL_H + 8);
		int idx = cy * cols + cx;
		if (idx >= 0 && idx < g_atCount) {
			g_atSel = idx;
			AltTabCommit();
		}
		return 0;
	}
	case WM_DESTROY:
		g_atWnd = NULL;
		return 0;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// ======================== 打印管理器（虚拟打印机 → .PRN） ========================
static void PmRefresh(HWND hWnd) {
	HWND lb = GetDlgItem(hWnd, 20);
	SendMessageA(lb, LB_RESETCONTENT, 0, 0);
	WIN32_FIND_DATAA fd;
	HANDLE h = FindFirstFileA("D:\\win3.1\\PRINT\\*.PRN", &fd);
	int n = 0;
	if (h != INVALID_HANDLE_VALUE) {
		do {
			SendMessageA(lb, LB_ADDSTRING, 0, (LPARAM)fd.cFileName);
			n++;
		} while (FindNextFileA(h, &fd));
		FindClose(h);
	}
	char st[128];
	sprintf(st, "队列中有 %d 个打印任务（D:\\win3.1\\PRINT\\*.PRN）", n);
	SetDlgItemTextA(hWnd, 21, st);
}

static void PmPrintFile(HWND hWnd) {
	char file[MAX_PATH * 2] = "";
	OPENFILENAMEA ofn;
	memset(&ofn, 0, sizeof(ofn));
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = hWnd;
	ofn.lpstrFilter = "文本文件\0*.txt;*.log;*.cpp;*.py\0所有文件\0*.*\0\0";
	ofn.lpstrFile = file;
	ofn.nMaxFile = sizeof(file);
	ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
	if (!GetOpenFileNameA(&ofn)) return;
	FILE* in = fopen(file, "rb");
	if (!in) { SetDlgItemTextA(hWnd, 21, "打不开源文件"); return; }
	char base[MAX_PATH * 2];
	strcpy(base, strrchr(file, '\\') ? strrchr(file, '\\') + 1 : file);
	char* dot = strrchr(base, '.');
	if (dot) *dot = 0;
	char out[MAX_PATH * 2];
	CreateDirectoryA("D:\\win3.1\\PRINT", NULL);
	sprintf(out, "D:\\win3.1\\PRINT\\%s.PRN", base);
	FILE* o = fopen(out, "wb");
	if (!o) { fclose(in); SetDlgItemTextA(hWnd, 21, "写 .PRN 失败"); return; }
	SYSTEMTIME st;
	Win31Now(&st);
	int page = 1, lineOnPage = 0;
	const int LINES_PER_PAGE = 60;
	fprintf(o, "Windows 3.1 虚拟打印机 · 打印作业\r\n文件：%s\r\n日期：%04d-%02d-%02d %02d:%02d\r\n第 %d 页\r\n\r\n",
			file, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, page);
	char line[1024];
	while (fgets(line, sizeof(line), in)) {
		fputs(line, o);
		if (++lineOnPage >= LINES_PER_PAGE) {
			lineOnPage = 0;
			page++;
			fprintf(o, "\r\n\f\r\nWindows 3.1 虚拟打印机 · 打印作业\r\n文件：%s\r\n第 %d 页\r\n\r\n", file, page);
		}
	}
	fprintf(o, "\r\n\r\n--- 共 %d 页 ---\r\n", page);
	fclose(o);
	fclose(in);
	char st2[300];
	sprintf(st2, "已打印到 %s（%d 页）", out, page);
	SetDlgItemTextA(hWnd, 21, st2);
	PmRefresh(hWnd);
}

static LRESULT CALLBACK PrintManWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_CREATE: {
		CreateWindowA("STATIC", "队列：", WS_CHILD | WS_VISIBLE, 10, 8, 60, 18, hWnd, (HMENU)100, g_hInst, NULL);
		CreateWindowA("LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL,
					  10, 28, 490, 250, hWnd, (HMENU)20, g_hInst, NULL);
		CreateWindowA("BUTTON", "打印文件…", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 10, 288, 110, 30,
					  hWnd, (HMENU)1, g_hInst, NULL);
		CreateWindowA("BUTTON", "从队列移除", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 126, 288, 110, 30,
					  hWnd, (HMENU)2, g_hInst, NULL);
		CreateWindowA("BUTTON", "清空队列", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 242, 288, 100, 30,
					  hWnd, (HMENU)3, g_hInst, NULL);
		CreateWindowA("STATIC", "", WS_CHILD | WS_VISIBLE, 10, 326, 490, 30, hWnd, (HMENU)21, g_hInst, NULL);
		PmRefresh(hWnd);
		return 0;
	}
	case WM_COMMAND: {
		int id = LOWORD(wParam);
		if (id == 1) PmPrintFile(hWnd);
		if (id == 2) {
			HWND lb = GetDlgItem(hWnd, 20);
			int sel = (int)SendMessageA(lb, LB_GETCURSEL, 0, 0);
			if (sel < 0) { SetDlgItemTextA(hWnd, 21, "先选中一个队列项"); break; }
			char name[MAX_PATH * 2];
			SendMessageA(lb, LB_GETTEXT, sel, (LPARAM)name);
			char path[MAX_PATH * 2];
			sprintf(path, "D:\\win3.1\\PRINT\\%s", name);
			DeleteFileA(path);
			PmRefresh(hWnd);
			break;
		}
		if (id == 3) {
			WIN32_FIND_DATAA fd;
			HANDLE h = FindFirstFileA("D:\\win3.1\\PRINT\\*.PRN", &fd);
			if (h != INVALID_HANDLE_VALUE) {
				do {
					char path[MAX_PATH * 2];
					sprintf(path, "D:\\win3.1\\PRINT\\%s", fd.cFileName);
					DeleteFileA(path);
				} while (FindNextFileA(h, &fd));
				FindClose(h);
			}
			PmRefresh(hWnd);
			break;
		}
		return 0;
	}
	case WM_CLOSE:
		DestroyWindow(hWnd);
		return 0;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}

// ======================== 虚拟打印机（.PRN + 打印队列） ========================
// 一份分页结果：每页就是若干行正文。打印落盘与打印预览共用它，页数必然一致。
struct PrnPage { std::vector<std::string> lines; };

static void PrnPaginate(const char* text, std::vector<PrnPage>& pages, int perPage) {
	pages.clear();
	if (perPage < 1) perPage = 55;
	PrnPage cur;
	const char* p = text;
	while (p && *p) {
		const char* eol = strchr(p, '\n');
		int len = eol ? (int)(eol - p) : (int)strlen(p);
		if (len > 0 && p[len - 1] == '\r') len--;
		std::string line(p, len);
		if ((int)cur.lines.size() >= perPage && !line.empty()) {
			pages.push_back(cur);
			cur.lines.clear();
		}
		cur.lines.push_back(line);
		if (!eol) break;
		p = eol + 1;
	}
	pages.push_back(cur);
	if (pages.size() > 1 && pages.back().lines.size() == 1 && pages.back().lines[0].empty())
		pages.pop_back();
	if (pages.empty()) pages.push_back(cur);
}

// #14 纸张/方向/页边距：写字板打印与预览共用这一份尺寸计算
static void WrPaperCm(double& pw, double& ph) {
	if (_stricmp(g_wrPaper, "Letter") == 0) { pw = 21.59; ph = 27.94; }
	else { pw = 21.00; ph = 29.70; }          // A4
	if (g_wrOrient) { double t = pw; pw = ph; ph = t; }
}
static void WrMarginsCm(double& ml, double& mr, double& mt, double& mb) {
	ml = mr = mt = mb = 2.5;
	sscanf(g_wrMargins, "%lf,%lf,%lf,%lf", &ml, &mr, &mt, &mb);
	if (ml < 0) ml = 0; if (mr < 0) mr = 0; if (mt < 0) mt = 0; if (mb < 0) mb = 0;
}
static int PrnLinesPerPage(const char* appName) {
	if (strcmp(appName, "写字板") != 0) return 55;
	double pw, ph, ml, mr, mt, mb;
	WrPaperCm(pw, ph);
	WrMarginsCm(ml, mr, mt, mb);
	double usable = ph - mt - mb;
	int lines = (int)(usable / 0.5);          // 一行按 0.5cm 估算
	if (lines < 20) lines = 20;
	if (lines > 80) lines = 80;
	return lines;
}

static void PrintDocToPrn(HWND hWnd, const char* appName, const char* text, const char* curFile) {
	CreateDirectoryA("D:\\win3.1\\PRINT", NULL);
	static int seq = 0;
	char path[MAX_PATH * 2];
	FILE* q = fopen("D:\\win3.1\\PRINT\\QUEUE.TXT", "rb");
	int n = 0;
	if (q) {
		char line[1024];
		while (fgets(line, sizeof(line), q)) n++;
		fclose(q);
	}
	sprintf(path, "D:\\win3.1\\PRINT\\PRINT_%03d.PRN", n + 1);

	FILE* f = fopen(path, "wb");
	if (!f) {
		MessageBoxA(hWnd, "打不开 D:\\win3.1\\PRINT，打印失败", "虚拟打印机", MB_ICONERROR);
		return;
	}
	SYSTEMTIME st;
	Win31Now(&st);
	// #21 打印子系统：按已装打印机的型号模拟 PCL / PostScript / ESC-P 输出
	char prnList[512] = "";
	IniGetStr("printers", "Installed", "", prnList, sizeof(prnList));
	if (!prnList[0]) strcpy(prnList, "HP LaserJet II 在 LPT1");   // 没装打印机时按 Win3.1 默认的 HP LaserJet II 走 PCL
	char prnName[128] = "", prnModel[128] = "", prnPort[32] = "";
	{
		const char* p = prnList;
		const char* bar = strchr(p, '|');
		std::string first = bar ? std::string(p, bar) : std::string(p);
		// 格式 "名称 在 LPT1"
		size_t at = first.find(" 在 ");
		if (at != std::string::npos) {
			strncpy(prnName, first.substr(0, at).c_str(), sizeof(prnName) - 1);
			strncpy(prnPort, first.substr(at + 4).c_str(), sizeof(prnPort) - 1);
			strncpy(prnModel, prnName, sizeof(prnModel) - 1);
		} else strncpy(prnModel, first.c_str(), sizeof(prnModel) - 1);
	}
	int prnLang = 0;    // 0 = 纯文本, 1 = PCL, 2 = PostScript, 3 = ESC/P
	if (strstr(prnModel, "PostScript") || strstr(prnModel, "PS ")) prnLang = 2;
	else if (strstr(prnModel, "LaserJet") || strstr(prnModel, "PCL")) prnLang = 1;
	else if (strstr(prnModel, "Epson") || strstr(prnModel, "LQ")) prnLang = 3;
	if (prnLang == 2) fprintf(f, "%%!PS-Adobe-3.0\r\n%%%%Creator: Win31Desktop Print\r\n%%%%Pages: (atend)\r\n%%%%EndComments\r\n/Courier findfont 10 scalefont setfont\r\n");
	else if (prnLang == 1) fprintf(f, "\x1b" "E\x1b" "&l0O\x1b" "&l6D\x1b" "(s0p10h12v0s3b4099T\r\n");
	else if (prnLang == 3) fprintf(f, "\x1b" "@\x1b" "M\x1b" "P\r\n");

	fprintf(f, "========================================================================\r\n");
	fprintf(f, "  %s\r\n", appName);
	fprintf(f, "  文档：%s\r\n", (curFile && curFile[0]) ? curFile : "(未命名)");
	fprintf(f, "  打印时间：%04d-%02d-%02d %02d:%02d:%02d\r\n",
			st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
	fprintf(f, "  打印机：Win31 Virtual Printer (D:\\win3.1\\PRINT)\r\n");
	if (prnModel[0])
		fprintf(f, "  目标打印机：%s%s%s，语言：%s\r\n", prnModel,
				prnPort[0] ? " @ " : "", prnPort,
				prnLang == 1 ? "PCL 5" : prnLang == 2 ? "PostScript Level 2" : prnLang == 3 ? "ESC/P" : "纯文本");
	if (strcmp(appName, "写字板") == 0) {
		fprintf(f, "  纸张：%s %s，页边距(左/右/上/下)：%s cm\r\n",
				g_wrPaper, g_wrOrient ? "横向" : "纵向", g_wrMargins);
	}
	fprintf(f, "========================================================================\r\n\r\n");

	// 每 55 行分一页（分页由 PrnPaginate 统一算，打印预览看到的就是这个页数）
	std::vector<PrnPage> pages;
	PrnPaginate(text, pages, PrnLinesPerPage(appName));
	int page = (int)pages.size();
	bool useHF = (strcmp(appName, "写字板") == 0) && (g_wrHeader[0] || g_wrFooter[0]);
	auto ExpandHF = [&](const char* tpl, int no) -> std::string {
		std::string out;
		char base[128] = "";
		if (curFile && curFile[0]) {
			const char* bs = strrchr(curFile, '\\');
			strcpy(base, bs ? bs + 1 : curFile);
		}
		for (const char* p = tpl; *p; p++) {
			if (*p == '&') {
				p++;
				if (*p == 'f') out += base;
				else if (*p == 'p') out += std::to_string(no + 1);
				else if (*p == 'P') out += std::to_string(page);
				else if (*p == 'd') { char d[32]; sprintf(d, "%04d-%02d-%02d", st.wYear, st.wMonth, st.wDay); out += d; }
				else if (*p == 't') { char tm[32]; sprintf(tm, "%02d:%02d", st.wHour, st.wMinute); out += tm; }
				else if (*p == '&') out += '&';
				else if (*p) out += *p;
			} else out += *p;
		}
		return out;
	};
	for (size_t i = 0; i < pages.size(); i++) {
		fprintf(f, "  [第 %d 页]\r\n", (int)i + 1);
		if (useHF && g_wrHeader[0]) {
			std::string hf = ExpandHF(g_wrHeader, (int)i);
			if (!hf.empty())
				fprintf(f, "  %s\r\n  %s\r\n", hf.c_str(),
						"--------------------------------------------------------------------");
		}
		for (size_t k = 0; k < pages[i].lines.size(); k++)
			fprintf(f, "  %s\r\n", pages[i].lines[k].c_str());
		if (useHF && g_wrFooter[0]) {
			std::string ff = ExpandHF(g_wrFooter, (int)i);
			if (!ff.empty())
				fprintf(f, "  %s\r\n  %s\r\n", "--------------------------------------------------------------------",
						ff.c_str());
		}
		fprintf(f, "\r\n  —— 第 %d 页 ——\r\n\r\n", (int)i + 1);
	}
	fprintf(f, "  共 %d 页\r\n", page);
	if (prnLang == 1) fprintf(f, "\x1b" "E\r\n");                     // PCL 复位
	else if (prnLang == 2) fprintf(f, "showpage\r\n%%%%EOF\r\n");      // PS 出页
	else if (prnLang == 3) fprintf(f, "\x1b" "@\r\n");                 // ESC/P 复位
	fclose(f);

	// 入队
	q = fopen("D:\\win3.1\\PRINT\\QUEUE.TXT", "ab");
	if (q) {
		fprintf(q, "%04d-%02d-%02d %02d:%02d:%02d\t%s\t%s\r\n",
				st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, appName, path);
		fclose(q);
	}

	char msg[512];
	sprintf(msg, "已送往虚拟打印机：\r\n%s\r\n共 %d 页。\r\n\r\n队列记录：D:\\win3.1\\PRINT\\QUEUE.TXT",
			path, page);
	MessageBoxA(hWnd, msg, "打印", MB_ICONINFORMATION | MB_OK);
}

// ======================== 窗口层叠 / 平铺 ========================
static HWND g_arrWnds[64];
static int g_arrN = 0;
static DWORD g_arrPid = 0;

static BOOL CALLBACK ArrangeEnumProc(HWND h, LPARAM) {
	DWORD pid = 0;
	GetWindowThreadProcessId(h, &pid);
	if (pid != g_arrPid) return TRUE;
	if (!IsWindowVisible(h) || IsIconic(h)) return TRUE;
	char cls[64] = "";
	GetClassNameA(h, cls, sizeof(cls));
	if (!strcmp(cls, "Win31Desktop")) return TRUE;
	if (g_arrN < 64) g_arrWnds[g_arrN++] = h;
	return TRUE;
}

static void ArrangeWin31Windows(int mode) {
	g_arrN = 0;
	g_arrPid = GetCurrentProcessId();
	EnumWindows(ArrangeEnumProc, 0);
	if (g_arrN == 0) return;

	RECT wa;
	SystemParametersInfoA(SPI_GETWORKAREA, 0, &wa, 0);
	int wx = wa.left, wy = wa.top, ww = wa.right - wa.left, wh = wa.bottom - wa.top;

	if (mode == 0) {
		int off = 26;
		int cw = (ww * 62) / 100, chh = (wh * 68) / 100;
		for (int i = 0; i < g_arrN; i++) {
			int x = wx + off * (i % 10), y = wy + off * (i % 10);
			if (x + cw > wa.right) x = wa.right - cw;
			if (y + chh > wa.bottom) y = wa.bottom - chh;
			SetWindowPos(g_arrWnds[i], HWND_TOP, x, y, cw, chh, 0);
		}
		SetForegroundWindow(g_arrWnds[g_arrN - 1]);
	} else if (mode == 1) {           // 横向平铺：上下切条
		for (int i = 0; i < g_arrN; i++)
			SetWindowPos(g_arrWnds[i], NULL, wx, wy + i * (wh / g_arrN), ww, wh / g_arrN, SWP_NOZORDER);
	} else {                          // 纵向平铺：左右切条
		for (int i = 0; i < g_arrN; i++)
			SetWindowPos(g_arrWnds[i], NULL, wx + i * (ww / g_arrN), wy, ww / g_arrN, wh, SWP_NOZORDER);
	}
	InvalidateRect(NULL, NULL, TRUE);
}

// ======================== 注册表编辑器（RegEdit） ========================
struct RegEntry { std::string key, name, type, data; };
static std::vector<RegEntry> g_reg;

static void RegLoad(void) {
	g_reg.clear();
	FILE* f = fopen("D:\\win3.1\\REGISTRY.DAT", "rb");
	if (!f) {
		// 首次运行给一棵种子树
		RegEntry e;
		e.key = "HKEY_CURRENT_USER\\Software\\Win31"; e.name = "Version"; e.type = "SZ"; e.data = "3.10"; g_reg.push_back(e);
		e.name = "Registered"; e.type = "SZ"; e.data = "yes"; g_reg.push_back(e);
		e.key = "HKEY_LOCAL_MACHINE\\Software\\Win31\\Desktop"; e.name = "Wallpaper"; e.type = "SZ"; e.data = "(无)"; g_reg.push_back(e);
		e.key = "HKEY_LOCAL_MACHINE\\Software\\Win31\\Desktop"; e.name = "DragFullWindows"; e.type = "DWORD"; e.data = "0"; g_reg.push_back(e);
		return;
	}
	char line[512];
	while (fgets(line, sizeof(line), f)) {
		std::string ln = line;
		while (!ln.empty() && (ln.back() == '\r' || ln.back() == '\n')) ln.pop_back();
		if (ln.empty()) continue;
		size_t p1 = ln.find('|');
		if (p1 == std::string::npos) continue;
		size_t p2 = ln.find('|', p1 + 1);
		size_t p3 = (p2 == std::string::npos) ? std::string::npos : ln.find('|', p2 + 1);
		RegEntry e;
		e.key = ln.substr(0, p1);
		e.name = ln.substr(p1 + 1, (p2 == std::string::npos ? ln.size() : p2) - p1 - 1);
		e.type = (p2 == std::string::npos) ? "SZ" : ln.substr(p2 + 1, (p3 == std::string::npos ? ln.size() : p3) - p2 - 1);
		e.data = (p3 == std::string::npos) ? "" : ln.substr(p3 + 1);
		g_reg.push_back(e);
	}
	fclose(f);
}

static void RegSave(void) {
	FILE* f = fopen("D:\\win3.1\\REGISTRY.DAT", "wb");
	if (!f) return;
	for (size_t i = 0; i < g_reg.size(); i++)
		fprintf(f, "%s|%s|%s|%s\r\n", g_reg[i].key.c_str(), g_reg[i].name.c_str(), g_reg[i].type.c_str(), g_reg[i].data.c_str());
	fclose(f);
}

static void RegFillKeys(HWND hEdit) {
	HWND lb = GetDlgItem(hEdit, 1001);
	SendMessageA(lb, LB_RESETCONTENT, 0, 0);
	std::vector<std::string> keys;
	for (size_t i = 0; i < g_reg.size(); i++) {
		bool dup = false;
		for (size_t j = 0; j < keys.size(); j++) if (keys[j] == g_reg[i].key) dup = true;
		if (!dup) keys.push_back(g_reg[i].key);
	}
	for (size_t i = 0; i < keys.size(); i++) SendMessageA(lb, LB_ADDSTRING, 0, (LPARAM)keys[i].c_str());
	SendMessageA(lb, LB_SETCURSEL, 0, 0);
}

static void RegFillValues(HWND hEdit) {
	HWND keys = GetDlgItem(hEdit, 1001);
	HWND vals = GetDlgItem(hEdit, 1002);
	SendMessageA(vals, LB_RESETCONTENT, 0, 0);
	int sel = (int)SendMessageA(keys, LB_GETCURSEL, 0, 0);
	if (sel < 0) return;
	char kb[512] = "";
	SendMessageA(keys, LB_GETTEXT, sel, (LPARAM)kb);
	for (size_t i = 0; i < g_reg.size(); i++) {
		if (g_reg[i].key != kb) continue;
		char buf[600];
		sprintf(buf, "%s\t%s\t%s", g_reg[i].name.c_str(), g_reg[i].type.c_str(), g_reg[i].data.c_str());
		SendMessageA(vals, LB_ADDSTRING, 0, (LPARAM)buf);
	}
}

static LRESULT CALLBACK RegEditProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_CREATE: {
		CreateWindowA("LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | LBS_NOTIFY,
					  8, 8, 300, 300, hWnd, (HMENU)1001, g_hInst, NULL);
		CreateWindowA("LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | LBS_NOTIFY,
					  316, 8, 330, 300, hWnd, (HMENU)1002, g_hInst, NULL);
		CreateWindowA("STATIC", "键（左）与值（右，名称 / 类型 / 数据）", WS_CHILD | WS_VISIBLE,
					  8, 314, 640, 18, hWnd, (HMENU)1008, g_hInst, NULL);
		CreateWindowA("BUTTON", "新建键", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 8, 338, 80, 26, hWnd, (HMENU)1003, g_hInst, NULL);
		CreateWindowA("BUTTON", "新建字符串值", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 94, 338, 110, 26, hWnd, (HMENU)1004, g_hInst, NULL);
		CreateWindowA("BUTTON", "新建 DWORD", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 210, 338, 100, 26, hWnd, (HMENU)1005, g_hInst, NULL);
		CreateWindowA("BUTTON", "删除", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 316, 338, 70, 26, hWnd, (HMENU)1006, g_hInst, NULL);
		CreateWindowA("BUTTON", "导出 .REG", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 392, 338, 100, 26, hWnd, (HMENU)1007, g_hInst, NULL);
		RegLoad();
		RegFillKeys(hWnd);
		RegFillValues(hWnd);
		return 0;
	}
	case WM_COMMAND: {
		int id = LOWORD(wParam);
		if (id == 1001 && HIWORD(wParam) == LBN_SELCHANGE) { RegFillValues(hWnd); break; }
		if (id == 1003) {          // 新建键
			char name[256] = "";
			HWND hP = GetForegroundWindow();
			(void)hP;
			// 用输入框太麻烦，直接在选中键下追加一个子键
			HWND keys = GetDlgItem(hWnd, 1001);
			int sel = (int)SendMessageA(keys, LB_GETCURSEL, 0, 0);
			std::string base = "HKEY_CURRENT_USER\\Software\\Win31";
			if (sel >= 0) {
				char kb[512] = "";
				SendMessageA(keys, LB_GETTEXT, sel, (LPARAM)kb);
				base = kb;
			}
			// 自动编号：第二次点“新建键”不再造出两条同名的“新键”
			std::string kp = base + "\\新键";
			{
				int n = 1;
				bool used = true;
				while (used) {
					used = false;
					for (size_t i = 0; i < g_reg.size(); i++)
						if (g_reg[i].type == "KEY" && g_reg[i].key == kp) { used = true; break; }
					if (used) { char b3[512]; sprintf(b3, "\\新键%d", n++); kp = base + b3; }
				}
			}
			RegEntry e;
			e.key = kp; e.name = ""; e.type = "KEY"; e.data = "";
			g_reg.push_back(e);
			RegSave(); RegFillKeys(hWnd); RegFillValues(hWnd);
			break;
		}
		if (id == 1004 || id == 1005) {     // 新建字符串值 / DWORD
			HWND keys = GetDlgItem(hWnd, 1001);
			int sel = (int)SendMessageA(keys, LB_GETCURSEL, 0, 0);
			if (sel < 0) break;
			char kb[512] = "";
			SendMessageA(keys, LB_GETTEXT, sel, (LPARAM)kb);
			RegEntry e;
			e.key = kb;
			// 同名的值也自动编号，避免列表里出现两条一模一样的值
			{
				std::string vn = (id == 1004) ? "新值" : "新DWORD";
				std::string tryn = vn;
				int n = 1;
				bool used = true;
				while (used) {
					used = false;
					for (size_t i = 0; i < g_reg.size(); i++)
						if (g_reg[i].type != "KEY" && g_reg[i].key == kb && g_reg[i].name == tryn) { used = true; break; }
					if (used) { char b4[256]; sprintf(b4, "%s%d", vn.c_str(), n++); tryn = b4; }
				}
				e.name = tryn;
			}
			e.type = (id == 1004) ? "SZ" : "DWORD";
			e.data = (id == 1004) ? "数据" : "0";
			g_reg.push_back(e);
			RegSave(); RegFillValues(hWnd);
			break;
		}
		if (id == 1006) {          // 删除选中的值
			HWND keys = GetDlgItem(hWnd, 1001);
			HWND vals = GetDlgItem(hWnd, 1002);
			int vsel = (int)SendMessageA(vals, LB_GETCURSEL, 0, 0);
			int ksel = (int)SendMessageA(keys, LB_GETCURSEL, 0, 0);
			if (ksel < 0) break;
			char kb[512] = "";
			SendMessageA(keys, LB_GETTEXT, ksel, (LPARAM)kb);
			for (size_t i = g_reg.size(); i-- > 0;) {
				if (g_reg[i].key != kb) continue;
				if (vsel >= 0) {
					std::string target;
					for (size_t j = 0, n = 0; j < g_reg.size(); j++) {
						if (g_reg[j].key != kb) continue;
						if ((int)n == vsel) { target = g_reg[j].name; break; }
						n++;
					}
					if (g_reg[i].name == target) g_reg.erase(g_reg.begin() + i);
					break;
				} else {
					if (g_reg[i].type == "KEY") g_reg.erase(g_reg.begin() + i);
				}
			}
			RegSave(); RegFillKeys(hWnd); RegFillValues(hWnd);
			break;
		}
		if (id == 1007) {          // 导出 .REG
			FILE* f = fopen("D:\\win3.1\\EXPORT.REG", "wb");
			if (!f) break;
			fputs("REGEDIT4\r\n\r\n", f);
			std::string cur;
			for (size_t i = 0; i < g_reg.size(); i++) {
				if (g_reg[i].key != cur) {
					cur = g_reg[i].key;
					fprintf(f, "\r\n[%s]\r\n", cur.c_str());
				}
				if (g_reg[i].name.empty()) continue;
				if (g_reg[i].type == "DWORD") fprintf(f, "\"%s\"=dword:%08x\r\n", g_reg[i].name.c_str(), atoi(g_reg[i].data.c_str()));
				else fprintf(f, "\"%s\"=\"%s\"\r\n", g_reg[i].name.c_str(), g_reg[i].data.c_str());
			}
			fclose(f);
			MessageBoxA(hWnd, "已导出到 D:\\win3.1\\EXPORT.REG", "注册表编辑器", MB_OK);
			break;
		}
		break;
	}
	case WM_CLOSE: DestroyWindow(hWnd); return 0;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}

static void RegEditOpen(void) {
	static bool regd = false;
	if (!regd) {
		WNDCLASSA wc;
		memset(&wc, 0, sizeof(wc));
		wc.lpfnWndProc = RegEditProc;
		wc.hInstance = g_hInst;
		wc.hCursor = LoadCursor(NULL, IDC_ARROW);
		wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
		wc.lpszClassName = "Win31RegEdit";
		RegisterClassA(&wc);
		regd = true;
	}
	HWND prev = FindWindowA("Win31RegEdit", NULL);
	if (prev) { ShowWindow(prev, SW_RESTORE); SetForegroundWindow(prev); return; }
	CreateWindowExA(0, "Win31RegEdit", "注册表编辑器 - REGEDIT.EXE",
					WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, 680, 420,
					NULL, NULL, g_hInst, NULL);
}

// ======================== 多语言（中/英/日） ========================
static void TranslateAppCaptions(int lang);
static void ApplyLanguage(int lang) {
	if (lang < 0 || lang > 2) lang = 0;
	g_lang = lang;
	IniSetInt("language", "Current", g_lang);

	static const char* topZh[5] = { "文件(&F)", "应用程序(&A)", "选项(&O)", "网络共享(&N)", "帮助(&H)" };
	static const char* topEn[5] = { "File(&F)", "Applications(&A)", "Options(&O)", "Network(&N)", "Help(&H)" };
	static const char* topJa[5] = { "ファイル(&F)", "アプリケーション(&A)", "オプション(&O)",
									"ネットワーク(&N)", "ヘルプ(&H)" };
	const char** top = (lang == 1) ? topEn : (lang == 2 ? topJa : topZh);

	HMENU root = GetMenu(g_hDesktop);
	if (!root) return;
	int n = GetMenuItemCount(root);
	for (int i = 0; i < 5 && i < n; i++) {
		HMENU sub = GetSubMenu(root, i);
		ModifyMenuA(root, i, MF_BYPOSITION | MF_STRING | MF_POPUP, (UINT_PTR)sub, top[i]);
	}

	// 完整映射表：文件 / 应用 / 选项 / 网络 / 帮助 五个菜单里的每一条都翻
	struct LgEnt { int id; const char* zh; const char* en; const char* ja; };
	static const LgEnt tbl[] = {
		{ 100, "运行...", "Run...", "実行..." },
		{ 101, "退出 Windows...", "Exit Windows...", "Windows の終了..." },
		{ 200, "程序管理器", "Program Manager", "プログラム マネージャ" },
		{ 201, "时钟", "Clock", "時計" },
		{ 202, "记事本", "Notepad", "メモ帳" },
		{ 203, "计算器", "Calculator", "電卓" },
		{ 211, "写字板", "WordPad", "ワードパッド" },
		{ 212, "画图", "Paint", "ペイント" },
		{ 204, "纸牌", "Solitaire", "ソリティア" },
		{ 205, "扫雷", "Minesweeper", "マインスイーパ" },
		{ 206, "任务管理器", "Task Manager", "タスク マネージャ" },
		{ 210, "文件管理器", "File Manager", "ファイル マネージャ" },
		{ 213, "终端", "Terminal", "ターミナル" },
		{ 217, "控制面板", "Control Panel", "コントロール パネル" },
		{ 208, "黑白棋", "Reversi", "リバーシ" },
		{ 209, "字符映射表", "Character Map", "文字コード表" },
		{ 218, "剪贴板查看器", "Clipboard Viewer", "クリップボード ビューア" },
		{ 219, "SysEdit 系统配置", "SysEdit (System Config)", "SysEdit システム構成" },
		{ 230, "录音机（Sound Recorder）", "Sound Recorder", "サウンド レコーダー" },
		{ 231, "宏录制器（Recorder）", "Recorder (Macros)", "レコーダー" },
		{ 232, "卡片文件（Cardfile）", "Cardfile", "カードファイル" },
		{ 233, "日历（Calendar）", "Calendar", "カレンダー" },
		{ 234, "媒体播放器（Media Player）", "Media Player", "メディア プレーヤー" },
		{ 235, "系统信息（Setup）", "System Info (Setup)", "システム情報 (Setup)" },
		{ 236, "PIF 编辑器", "PIF Editor", "PIF エディタ" },
		{ 237, "对象包装器（Object Packager）", "Object Packager", "オブジェクト パッケージャ" },
		{ 238, "字体查看器（TrueType）", "Font Viewer (TrueType)", "フォント ビューア (TrueType)" },
		{ 239, "聊天（Chat）", "Chat", "チャット" },
		{ 240, "打印管理器（Print Manager）", "Print Manager", "印刷マネージャ" },
		{ 220, "IE 浏览器（Chromium 内核）", "IE Browser (Chromium)", "IE ブラウザー (Chromium)" },
		{ 214, "PowerShell", "PowerShell", "PowerShell" },
		{ 215, "C++ 编辑器", "C++ Editor", "C++ エディター" },
		{ 216, "Python 编辑器", "Python Editor", "Python エディター" },
		{ 341, "磁盘碎片整理（Defrag）", "Disk Defragmenter", "ディスク デフラグ" },
		{ 342, "磁盘扫描（ScanDisk）", "ScanDisk", "スキャンディスク" },
		{ 343, "声音方案编辑器", "Sound Scheme Editor", "サウンド スキーム エディタ" },
		{ 344, "系统监视器", "System Monitor", "システム モニタ" },
		{ 345, "Dr. Watson 崩溃报告", "Dr. Watson Crash Report", "Dr. Watson クラッシュ レポート" },
		{ 346, "字体安装 / 删除", "Install / Remove Fonts", "フォントの追加と削除" },
		{ 347, "游戏统计（排行榜）", "Game Stats (Ranking)", "ゲーム統計（ランキング）" },
		{ 400, "设置壁纸...", "Set Wallpaper...", "壁紙の設定..." },
		{ 401, "显示壁纸", "Show Wallpaper", "壁紙を表示" },
		{ 402, "隐藏壁纸", "Hide Wallpaper", "壁紙を隠す" },
		{ 403, "控制面板（全部设置）...", "Control Panel (all settings)...", "コントロール パネル（すべての設定）..." },
		{ 404, "屏幕保护设置...", "Screen Saver Setup...", "スクリーン セーバーの設定..." },
		{ 405, "立即启动屏幕保护", "Start Screen Saver Now", "スクリーン セーバーを今すぐ開始" },
		{ 4001, "开启局域网共享", "Start LAN Share", "LAN 共有を開始" },
		{ 4002, "关闭局域网共享", "Stop LAN Share", "LAN 共有を停止" },
		{ 4003, "查看 / 复制访问地址", "View / Copy Access URL", "アクセス URL の表示 / コピー" },
		{ 4004, "浏览器打开本机测试页", "Open Local Test Page", "ローカル テスト ページを開く" },
		{ 4006, "网络邻居（局域网发现）...", "Network Neighborhood...", "ネットワーク コンピュータ..." },
		{ 500, "帮助目录(&C)...", "Help Contents(&C)...", "ヘルプ 目次(&C)..." },
		{ 302, "安全…（Ctrl+Alt+Ins）", "Security...(Ctrl+Alt+Ins)", "セキュリティ...(Ctrl+Alt+Ins)" },
		{ 320, "语言：中文", "Language: Chinese", "言語：中国語" },
		{ 321, "语言：英语", "Language: English", "言語：英語" },
		{ 322, "语言：日语", "Language: Japanese", "言語：日本語" },
		{ 330, "窗口：层叠(&C)", "Windows: Cascade(&C)", "ウィンドウ：重ね合わせ(&C)" },
		{ 331, "窗口：横向平铺(&T)", "Windows: Tile Horizontal(&T)", "ウィンドウ：横に並べて表示(&T)" },
		{ 332, "窗口：纵向平铺(&V)", "Windows: Tile Vertical(&V)", "ウィンドウ：縦に並べて表示(&V)" },
		{ 340, "注册表编辑器(&R)", "Registry Editor(&R)", "レジストリ エディタ(&R)" },
		{ 300, "关于 Windows 3.1...", "About Windows 3.1...", "Windows 3.1 について..." },
		{ 301, "关于模拟器...", "About This Emulator...", "このエミュレータについて..." },
	};
	int nTbl = (int)(sizeof(tbl) / sizeof(tbl[0]));
	for (int i = 0; i < n; i++) {
		HMENU sub = GetSubMenu(root, i);
		if (!sub) continue;
		int m = GetMenuItemCount(sub);
		for (int j = 0; j < m; j++) {
			UINT id = GetMenuItemID(sub, j);
			if (!id) continue;
			for (int k = 0; k < nTbl; k++) {
				if ((UINT)tbl[k].id == id) {
					const char* lb = (lang == 1) ? tbl[k].en : (lang == 2 ? tbl[k].ja : tbl[k].zh);
					ModifyMenuA(sub, j, MF_BYPOSITION | MF_STRING, id, lb);
					break;
				}
			}
		}
	}

	// 「最近打开」是 popup（ID=0），按位置单独改
	HMENU fileSub = GetSubMenu(root, 0);
	if (fileSub) {
		static const char* rec[3] = { "最近打开(&R)", "Recent(&R)", "最近使ったファイル(&R)" };
		int m = GetMenuItemCount(fileSub);
		for (int j = 0; j < m; j++) {
			if (GetMenuItemID(fileSub, j) == 0 && GetSubMenu(fileSub, j) == g_hRecentMenu) {
				ModifyMenuA(fileSub, j, MF_BYPOSITION | MF_STRING | MF_POPUP,
							(UINT_PTR)g_hRecentMenu, rec[lang]);
			}
		}
	}
	DrawMenuBar(g_hDesktop);
	TranslateAppCaptions(g_lang);
}

// #26 多语言：把各应用窗口的标题栏也一起翻（对话框标题仍按创建时写死）
struct LangCap { const char* cls; const char* zh; const char* en; const char* ja; };
static const LangCap g_langCaps[] = {
	{ "Win31ProgMan", "程序管理器", "Program Manager", "プログラム マネージャ" },
	{ "Win31FileMan", "文件管理器", "File Manager", "ファイル マネージャ" },
	{ "Win31Notepad", "记事本", "Notepad", "メモ帳" },
	{ "Win31Write", "写字板", "WordPad", "ワードパッド" },
	{ "Win31Paint", "画图", "Paint", "ペイント" },
	{ "Win31Control", "控制面板", "Control Panel", "コントロール パネル" },
	{ "Win31Title", "时钟", "Clock", "時計" },
	{ "Win31Cardfile", "卡片文件", "Cardfile", "カードファイル" },
	{ "Win31Calendar", "日历", "Calendar", "カレンダー" },
	{ "Win31PrintMgr", "打印管理器", "Print Manager", "印刷マネージャ" },
	{ "Win31PIF", "PIF 编辑器", "PIF Editor", "PIF エディタ" },
	{ "Win31SysInfo", "系统信息", "System Info", "システム情報" },
};
// #26 多语言：对话框标题也翻（按标题文本精确匹配，不动带文件名的文档标题）
struct LangDlgCap { const char* zh; const char* en; const char* ja; };
static const LangDlgCap g_langDlgCaps[] = {
	{ "运行", "Run", "実行" },
	{ "关于 Windows 3.1", "About Windows 3.1", "Windows 3.1 について" },
	{ "关于模拟器", "About this Simulator", "シミュレータについて" },
	{ "任务列表", "Task List", "タスク一覧" },
	{ "关闭 Windows", "Exit Windows", "Windows の終了" },
	{ "设置壁纸", "Set Wallpaper", "壁紙の設定" },
	{ "屏幕保护设置", "Screen Saver Settings", "スクリーンセーバの設定" },
	{ "控制面板", "Control Panel", "コントロール パネル" },
	{ "颜色", "Color", "色" },
	{ "桌面图案", "Desktop Pattern", "デスクトップの模様" },
	{ "鼠标", "Mouse", "マウス" },
	{ "键盘", "Keyboard", "キーボード" },
	{ "声音", "Sound", "サウンド" },
	{ "字体", "Fonts", "フォント" },
	{ "日期 / 时间", "Date / Time", "日付と時刻" },
	{ "国际", "International", "国別の設定" },
	{ "386 增强模式", "386 Enhanced", "386 拡張モード" },
	{ "驱动程序", "Drivers", "ドライバ" },
	{ "打印机", "Printers", "プリンタ" },
	{ "查找文件", "Find File", "ファイルの検索" },
	{ "页面设置", "Page Setup", "ページ設定" },
	{ "打印", "Print", "印刷" },
	{ "格式化磁盘", "Format Disk", "ディスクのフォーマット" },
	{ "复制磁盘", "Copy Disk", "ディスクのコピー" },
	{ "设置卷标", "Set Volume Label", "ボリューム ラベルの設定" },
	{ "选择驱动器", "Select Drive", "ドライブの選択" },
	{ "网络驱动器", "Network Drive", "ネットワーク ドライブ" },
	{ "系统信息", "System Information", "システム情報" },
	{ "字体管理器", "Font Manager", "フォント マネージャ" },
	{ "字体安装 / 删除", "Fonts Install / Remove", "フォントのインストール / 削除" },
	{ "字体安装", "Fonts Install", "フォントのインストール" },
	{ "插件管理器（DLL）", "Plugin Manager (DLL)", "プラグイン マネージャ (DLL)" },
	{ "脚本播放器（W31S）", "Script Player (W31S)", "スクリプト プレーヤ (W31S)" },
	{ "帮助目录", "Help Contents", "ヘルプ目次" },
	{ "Windows 帮助", "Windows Help", "Windows ヘルプ" },
	{ "记事本", "Notepad", "メモ帳" },
	{ "写字板", "WordPad", "ワードパッド" },
	{ "画图", "Paint", "ペイント" },
	{ "计算器", "Calculator", "電卓" },
	{ "日历", "Calendar", "カレンダー" },
	{ "卡片文件", "Cardfile", "カードファイル" },
	{ "PIF 编辑器", "PIF Editor", "PIF エディタ" },
	{ "下载管理器", "Download Manager", "ダウンロード マネージャ" },
	{ "网络邻居", "Network Neighborhood", "ネットワーク コンピュータ" },
	{ "局域网共享", "LAN Sharing", "LAN 共有" },
	{ "脚本提示", "Script Message", "スクリプト メッセージ" },
	{ "插件", "Plugin", "プラグイン" },
};
static BOOL CALLBACK LangCaptionEnum(HWND h, LPARAM lp) {
	int lang = (int)lp;
	DWORD pid = 0;
	GetWindowThreadProcessId(h, &pid);
	if (pid != GetCurrentProcessId()) return TRUE;
	char title[512] = "";
	GetWindowTextA(h, title, sizeof(title));
	char cls[64] = "";
	GetClassNameA(h, cls, sizeof(cls));
	// 1) 应用主窗口：按类名换，保留「- 文件名」这类后缀
	for (int i = 0; i < (int)(sizeof(g_langCaps) / sizeof(g_langCaps[0])); i++) {
		if (strcmp(cls, g_langCaps[i].cls) != 0) continue;
		const char* t = (lang == 1) ? g_langCaps[i].en : (lang == 2 ? g_langCaps[i].ja : g_langCaps[i].zh);
		const char* zh = g_langCaps[i].zh;
		size_t zl = strlen(zh);
		if (strncmp(title, zh, zl) == 0 && title[zl] != 0) {
			char buf[512];
			snprintf(buf, sizeof(buf), "%s%s", t, title + zl);
			SetWindowTextA(h, buf);
		} else if (strcmp(title, t) != 0) {
			SetWindowTextA(h, t);
		}
		return TRUE;
	}
	// 2) 对话框：按标题精确匹配（只认表里的，不会改「记事本 - 无标题」这种）
	if (!title[0]) return TRUE;
	for (int i = 0; i < (int)(sizeof(g_langDlgCaps) / sizeof(g_langDlgCaps[0])); i++) {
		const char* zh = g_langDlgCaps[i].zh;
		const char* t = (lang == 1) ? g_langDlgCaps[i].en : (lang == 2 ? g_langDlgCaps[i].ja : g_langDlgCaps[i].zh);
		if (!strcmp(title, zh) || !strcmp(title, g_langDlgCaps[i].en) || !strcmp(title, g_langDlgCaps[i].ja)) {
			if (strcmp(title, t) != 0) SetWindowTextA(h, t);
			return TRUE;
		}
	}
	// 2b) 前缀匹配：标题形如「字体安装 / 删除 - FONTS.CPL」，翻前半段、保留「 - xxx」后缀
	int bestI = -1;
	size_t bestL = 0;
	for (int i = 0; i < (int)(sizeof(g_langDlgCaps) / sizeof(g_langDlgCaps[0])); i++) {
		const char* zh = g_langDlgCaps[i].zh;
		size_t zl = strlen(zh);
		if (zl < 6 || zl <= bestL || strncmp(title, zh, zl) != 0) continue;
		if (title[zl] != ' ') continue;
		bestI = i; bestL = zl;
	}
	if (bestI >= 0) {
		const char* t = (lang == 1) ? g_langDlgCaps[bestI].en
						: (lang == 2 ? g_langDlgCaps[bestI].ja : g_langDlgCaps[bestI].zh);
		char buf[512];
		snprintf(buf, sizeof(buf), "%s%s", t, title + bestL);
		if (strcmp(title, buf) != 0) SetWindowTextA(h, buf);
		return TRUE;
	}
	// 2c) 反向前缀：当前标题是英文/日文前缀（切回中文时用）
	bestI = -1; bestL = 0;
	for (int i = 0; i < (int)(sizeof(g_langDlgCaps) / sizeof(g_langDlgCaps[0])); i++) {
		const char* en = g_langDlgCaps[i].en;
		size_t el = strlen(en);
		if (el < 6 || el <= bestL || strncmp(title, en, el) != 0) continue;
		if (title[el] != ' ') continue;
		bestI = i; bestL = el;
	}
	if (bestI >= 0) {
		const char* t = (lang == 1) ? g_langDlgCaps[bestI].en
						: (lang == 2 ? g_langDlgCaps[bestI].ja : g_langDlgCaps[bestI].zh);
		char buf[512];
		snprintf(buf, sizeof(buf), "%s%s", t, title + bestL);
		if (strcmp(title, buf) != 0) SetWindowTextA(h, buf);
	}
	return TRUE;
}
static void TranslateAppCaptions(int lang) {
	EnumWindows(LangCaptionEnum, (LPARAM)lang);
}
// 每 2 秒由桌面定时器调用：非中文界面时把新弹出的对话框标题也翻掉
void LangAutoTranslateTick() {
	if (g_lang != 0) TranslateAppCaptions(g_lang);
}

// ======================== 附件补齐：系统工具窗口 ========================
// 新增工具窗口统一入口：注册类、挂 Win3.1 自绘框架、登记任务列表、可选接受拖放
static HWND CreateWin31Tool(const char* cls, const char* title, int w, int hh,
							WNDPROC proc, int param, bool acceptDrops) {
	WNDCLASSA wc;
	if (!GetClassInfoA(g_hInst, cls, &wc)) {
		ZeroMemory(&wc, sizeof(wc));
		wc.lpfnWndProc = proc;
		wc.hInstance = g_hInst;
		wc.hCursor = g_curArrow ? g_curArrow : LoadCursor(NULL, IDC_ARROW);
		wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
		wc.lpszClassName = cls;
		RegisterClassA(&wc);
	}
	int sx = GetSystemMetrics(SM_CXSCREEN), sy = GetSystemMetrics(SM_CYSCREEN);
	HWND h = CreateWindowExA(0, cls, title, WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_CLIPCHILDREN,
							 (sx - w) / 2, (sy - hh) / 3, w, hh, g_hDesktop, NULL, g_hInst,
							 (LPVOID)(INT_PTR)param);
	if (!h) return NULL;
	SubRec rec;
	rec.hWnd = h;
	rec.orig = (WNDPROC)SetWindowLongPtr(h, GWLP_WNDPROC, (LONG_PTR)AppChromeProc);
	g_subs.push_back(rec);
	LONG_PTR st = GetWindowLongPtr(h, GWL_STYLE);
	SetWindowLongPtr(h, GWL_STYLE, (st & ~(LONG_PTR)WS_CAPTION) | WS_THICKFRAME);
	SetWindowPos(h, NULL, 0, 0, 0, 0,
				 SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
	g_appWindows.push_back(h);
	if (acceptDrops) DragAcceptFiles(h, TRUE);
	ShowWindow(h, SW_SHOW);
	UpdateWindow(h);
	return h;
}

// 递归列出虚拟盘里的真实文件（Defrag / ScanDisk 共用）
struct VolFile { std::string path, name; unsigned long long size; DWORD attr; };
static void CollectVolumeFiles(const char* dir, std::vector<VolFile>& out, int depth) {
	if (depth > 8) return;
	char pat[MAX_PATH * 2];
	sprintf(pat, "%s\\*", dir);
	WIN32_FIND_DATAA fd;
	HANDLE h = FindFirstFileA(pat, &fd);
	if (h == INVALID_HANDLE_VALUE) return;
	do {
		if (!strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, "..")) continue;
		std::string full = dir;
		full += "\\";
		full += fd.cFileName;
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
			CollectVolumeFiles(full.c_str(), out, depth + 1);
		} else {
			VolFile f;
			f.path = full;
			f.name = fd.cFileName;
			f.size = ((unsigned long long)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
			f.attr = fd.dwFileAttributes;
			out.push_back(f);
		}
	} while (FindNextFileA(h, &fd));
	FindClose(h);
}

// ---- 统计一串格子里“同一文件被拆成几段”（碎片处数）----
static int DfCountFrag(const std::vector<int>& grid) {
	int runs = 0, files = 0;
	int maxId = -1;
	for (size_t i = 0; i < grid.size(); i++) if (grid[i] > maxId) maxId = grid[i];
	std::vector<int> seen(maxId + 1, 0);
	int prev = -2;
	for (size_t i = 0; i < grid.size(); i++) {
		int id = grid[i];
		if (id < 0) { prev = -2; continue; }
		if (id != prev) {
			if (!seen[id]) { files++; seen[id] = 1; }
			else runs++;
			prev = id;
		}
	}
	return runs;               // 同一文件第二次及以后出现的段数 = 碎片处
}

// ======================== 1. Defrag 磁盘碎片整理 ========================
#define DF_COLS 60
#define DF_ROWS 20
#define DF_TOTAL (DF_COLS * DF_ROWS)

struct DefragState {
	std::vector<int> grid;         // 每格归属的文件序号，-1 = 空闲
	std::vector<int> target;       // 整理后每格应有的文件序号（各文件连续）
	int used, need, moved, percent;
	int fragBefore, fragAfter;
	int flashAt, flashFrom;
	bool running, done;
	int files, skipped, t0;
	unsigned long long bytes, cellBytes;
};

static DefragState* DfOf(HWND h, bool create) {
	DefragState* S = (DefragState*)GetWindowLongPtr(h, GWLP_USERDATA);
	if (!S && create) {
		S = new DefragState(); StateReg(h, "磁盘碎片整理");
		S->used = S->need = S->moved = S->percent = 0;
		S->fragBefore = S->fragAfter = 0; S->flashAt = S->flashFrom = -1;
		S->running = S->done = false; S->files = 0; S->skipped = 0; S->t0 = 0;
		S->bytes = 0; S->cellBytes = 0;
		SetWindowLongPtr(h, GWLP_USERDATA, (LONG_PTR)S);
	}
	return S;
}

static unsigned DfHash(const std::string& s) {
	unsigned h = 2166136261u;
	for (size_t i = 0; i < s.size(); i++) h = (h ^ (unsigned char)s[i]) * 16777619u;
	return h;
}

// 生成一个“碎片化的卷”：文件按名字哈希散布在格子里，同一文件多格时常常不相邻，
// 目标布局则是每个文件的格子首尾相接。碎片数、搬动数、百分比都按这两份真实布局算。
static void DfBuild(DefragState* S) {
	std::vector<VolFile> vf;
	CollectVolumeFiles(g_virtualRoot, vf, 0);
	S->files = (int)vf.size();
	S->bytes = 0;
	for (size_t i = 0; i < vf.size(); i++) S->bytes += vf[i].size;
	S->grid.assign(DF_TOTAL, -1);
	// 每格折算的字节数：让全部文件大致铺满网格
	S->cellBytes = S->bytes / (DF_TOTAL - 10);
	if (S->cellBytes < 65536ULL) S->cellBytes = 65536ULL;

	// 大文件优先落位，避免全是小文件把格子占满
	std::vector<int> order;
	order.reserve(vf.size());
	for (size_t i = 0; i < vf.size(); i++) order.push_back((int)i);
	std::sort(order.begin(), order.end(), [&](int a, int b) {
		if (vf[a].size != vf[b].size) return vf[a].size > vf[b].size;
		return a < b;
	});

	S->skipped = 0;
	for (size_t oi = 0; oi < order.size(); oi++) {
		int fi = order[oi];
		int n = (int)((vf[fi].size + S->cellBytes - 1) / S->cellBytes);
		if (n < 1) n = 1;
		if (n > 12) n = 12;
		unsigned st = DfHash(vf[fi].path) % DF_TOTAL;
		int placed = 0;
		for (int k = 0; k < DF_TOTAL && placed < n; k++) {
			int slot = (int)((st + (unsigned)k) % DF_TOTAL);
			if (S->grid[slot] < 0) { S->grid[slot] = fi; placed++; }
		}
		if (placed < n) S->skipped++;
	}

	// 目标布局：按目录顺序把各文件的格子拼成连续的一段
	S->target.assign(DF_TOTAL, -1);
	int c = 0;
	for (int f = 0; f < S->files; f++) {
		int n = 0;
		for (int k = 0; k < DF_TOTAL; k++) if (S->grid[k] == f) n++;
		for (int k = 0; k < n && c < DF_TOTAL; k++) S->target[c++] = f;
	}

	S->used = 0;
	for (int i = 0; i < DF_TOTAL; i++) if (S->grid[i] >= 0) S->used++;
	S->fragBefore = DfCountFrag(S->grid);
	// 搬动次数 = 把 grid 排成 target 需要的交换次数（先空跑一遍）
	std::vector<int> sim = S->grid;
	S->need = 0;
	for (int i = 0; i < DF_TOTAL; i++) {
		if (sim[i] == S->target[i]) continue;
		for (int j = i + 1; j < DF_TOTAL; j++) {
			if (sim[j] == S->target[i]) {
				std::swap(sim[i], sim[j]);
				S->need++;
				break;
			}
		}
	}
	S->moved = 0;
	S->percent = 0;
	S->done = false;
	S->flashAt = S->flashFrom = -1;
	S->fragAfter = 0;
	S->t0 = GetTickCount();
}

static void DfReport(DefragState* S, bool final) {
	FILE* f = fopen("D:\\win3.1\\DEFRAG.RPT", final ? "ab" : "wb");
	if (!f) return;
	if (!final) {
		fprintf(f, "================================================================\r\n");
		fprintf(f, " Microsoft Defrag for Windows 3.1\r\n");
		fprintf(f, " 卷标：Win31_C   驱动器 C:（映射到 %s）\r\n", g_virtualRoot);
		SYSTEMTIME st;
		Win31Now(&st);
		fprintf(f, " 开始时间：%04d-%02d-%02d %02d:%02d:%02d\r\n",
				st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
		fprintf(f, " 文件数：%d    占用：%llu KB    分配单元：%d 个（每格约 %llu KB）\r\n",
				S->files, S->bytes / 1024ULL, DF_TOTAL, S->cellBytes / 1024ULL);
		fprintf(f, " 已映射文件：%d 个（另有 %d 个文件未能完整映射：空间不足，只映射了部分块）\r\n",
				S->files - S->skipped, S->skipped);
		fprintf(f, " 整理前碎片：%d 处，需要搬动的块：%d\r\n", S->fragBefore, S->need);
		fprintf(f, "================================================================\r\n");
	} else {
		DWORD ms = GetTickCount() - (DWORD)S->t0;
		fprintf(f, "\r\n 已完成：%d%%    搬动 %d 块    整理后碎片：%d 处    用时 %lu ms\r\n",
				S->percent, S->moved, S->fragAfter, (unsigned long)ms);
		fprintf(f, " 结论：%s\r\n", S->fragAfter == 0 ? "卷已整理，无碎片" : "仍有碎片，建议再跑一次");
		fprintf(f, "================================================================\r\n");
	}
	fclose(f);
}

static bool DfStep(DefragState* S) {
	if (S->done) return false;
	int i = -1;
	for (int k = 0; k < DF_TOTAL; k++) if (S->grid[k] != S->target[k]) { i = k; break; }
	if (i < 0) {
		S->done = true; S->percent = 100; S->fragAfter = DfCountFrag(S->grid);
		return false;
	}
	int j = -1;
	for (int k = i + 1; k < DF_TOTAL; k++)
		if (S->grid[k] == S->target[i]) { j = k; break; }
	if (j < 0) {
		S->done = true; S->percent = 100; S->fragAfter = DfCountFrag(S->grid);
		return false;
	}
	std::swap(S->grid[i], S->grid[j]);
	S->flashAt = i;
	S->flashFrom = j;
	S->moved++;
	S->percent = S->need > 0 ? (S->moved * 100 / S->need) : 100;
	if (S->percent > 100) S->percent = 100;
	if (S->percent >= 100) {
		S->done = true;
		S->percent = 100;
		S->fragAfter = DfCountFrag(S->grid);
	}
	return true;
}

static void DfPaint(HWND hWnd) {
	DefragState* S = DfOf(hWnd, false);
	if (!S) return;
	PAINTSTRUCT ps;
	HDC hdc = BeginPaint(hWnd, &ps);
	RECT cr;
	GetClientRect(hWnd, &cr);
	FillRect(hdc, &cr, GetCachedBrush(RGB(0, 0, 128)));
	SetBkMode(hdc, TRANSPARENT);
	SetTextColor(hdc, RGB(255, 255, 255));

	HFONT f1 = GetCachedFont(20, FW_BOLD, false, "Arial");
	HFONT f2 = GetCachedFont(13, FW_NORMAL, false, "SimSun");
	HFONT oldF = (HFONT)SelectObject(hdc, f1);
	RECT t = {14, 8, cr.right - 14, 34};
	DrawTextA(hdc, "Microsoft Defrag", -1, &t, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
	SelectObject(hdc, f2);
	t.top = 36; t.bottom = 56;
	DrawTextA(hdc, "正在整理驱动器 C:  (D:\\win3.1)   按“暂停”可中止", -1, &t,
			  DT_LEFT | DT_VCENTER | DT_SINGLELINE);

	// 方块网格
	int gx = 14, gy = 62, cell = 8;
	for (int r = 0; r < DF_ROWS; r++) {
		for (int c = 0; c < DF_COLS; c++) {
			int idx = r * DF_COLS + c;
			RECT b = {gx + c * cell, gy + r * cell, gx + c * cell + cell - 1, gy + r * cell + cell - 1};
			COLORREF col;
			if (S->grid[idx] < 0) col = RGB(0, 0, 64);
			else if (idx == S->flashAt || idx == S->flashFrom) col = RGB(255, 255, 0);
			else col = ((S->grid[idx] & 1) ? RGB(176, 176, 176) : RGB(208, 208, 208));
			FillRect(hdc, &b, GetCachedBrush(col));
		}
	}
	int gb = gy + DF_ROWS * cell + 8;
	RECT legend = {gx, gb, cr.right - 14, gb + 18};
	SetTextColor(hdc, RGB(192, 192, 192));
	DrawTextA(hdc, "灰 = 已存放的文件块    深蓝 = 空闲    黄 = 正在搬动", -1, &legend,
			  DT_LEFT | DT_VCENTER | DT_SINGLELINE);

	// 进度条（Win3.1 分段条）
	RECT bar = {gx, gb + 22, cr.right - 14, gb + 44};
	FillRect(hdc, &bar, GetCachedBrush(RGB(0, 0, 64)));
	FrameRect(hdc, &bar, GetCachedBrush(RGB(255, 255, 255)));
	int segs = 40, inner = (bar.right - bar.left - 4);
	int onSeg = S->percent * segs / 100;
	for (int i = 0; i < segs; i++) {
		RECT s = {bar.left + 2 + i * inner / segs, bar.top + 3,
				  bar.left + 2 + (i + 1) * inner / segs - 1, bar.bottom - 3};
		FillRect(hdc, &s, GetCachedBrush(i < onSeg ? RGB(192, 192, 192) : RGB(0, 0, 96)));
	}
	char buf[256];
	SetTextColor(hdc, RGB(255, 255, 255));
	RECT st = {gx, bar.bottom + 4, cr.right - 14, bar.bottom + 24};
	sprintf(buf, "已整理 %d%%    搬动 %d / %d 块    碎片 %d 处 -> %d 处",
			S->percent, S->moved, S->need, S->fragBefore, S->fragAfter);
	DrawTextA(hdc, buf, -1, &st, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
	RECT st2 = {gx, st.bottom, cr.right - 14, st.bottom + 20};
	sprintf(buf, "%d 个文件，共 %llu KB；状态：%s", S->files, S->bytes / 1024ULL,
			S->done ? "整理完成" : (S->running ? "正在搬动文件块…" : "已暂停"));
	DrawTextA(hdc, buf, -1, &st2, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

	SelectObject(hdc, oldF);
	EndPaint(hWnd, &ps);
}

static LRESULT CALLBACK DefragWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	DefragState* S = DfOf(hWnd, msg == WM_CREATE);
	switch (msg) {
	case WM_CREATE: {
		CreateWindowA("BUTTON", "开始", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
					  300, 300, 78, 28, hWnd, (HMENU)1, g_hInst, NULL);
		CreateWindowA("BUTTON", "暂停", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
					  384, 300, 78, 28, hWnd, (HMENU)2, g_hInst, NULL);
		CreateWindowA("BUTTON", "关闭", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
					  468, 300, 78, 28, hWnd, (HMENU)3, g_hInst, NULL);
		DfBuild(S);
		DfReport(S, false);
		S->running = true;
		SetTimer(hWnd, 1, 25, NULL);
		return 0;
	}
	case WM_SIZE: {
		RECT cr;
		GetClientRect(hWnd, &cr);
		MoveWindow(GetDlgItem(hWnd, 1), cr.right - 260, cr.bottom - 40, 78, 28, TRUE);
		MoveWindow(GetDlgItem(hWnd, 2), cr.right - 176, cr.bottom - 40, 78, 28, TRUE);
		MoveWindow(GetDlgItem(hWnd, 3), cr.right - 92, cr.bottom - 40, 78, 28, TRUE);
		InvalidateRect(hWnd, NULL, TRUE);
		return 0;
	}
	case WM_TIMER: {
		if (!S->running || S->done) {
			if (S->done) {
				KillTimer(hWnd, 1);
				DfReport(S, true);
				MessageBeep(MB_OK);
				SetWindowTextA(hWnd, "磁盘碎片整理 - 整理完成");
			}
			InvalidateRect(hWnd, NULL, TRUE);
			return 0;
		}
		for (int k = 0; k < 6; k++) if (!DfStep(S)) break;
		InvalidateRect(hWnd, NULL, TRUE);
		if (S->done) {
			KillTimer(hWnd, 1);
			DfReport(S, true);
			MessageBeep(MB_OK);
			SetWindowTextA(hWnd, "磁盘碎片整理 - 整理完成");
		}
		return 0;
	}
	case WM_COMMAND: {
		int id = LOWORD(wParam);
		if (id == 1) {
			if (S->done) {
				DfBuild(S);
				DfReport(S, false);
			}
			S->running = true;
			SetTimer(hWnd, 1, 25, NULL);
			InvalidateRect(hWnd, NULL, TRUE);
		} else if (id == 2) {
			S->running = false;
			KillTimer(hWnd, 1);
			InvalidateRect(hWnd, NULL, TRUE);
		} else if (id == 3) {
			DestroyWindow(hWnd);
		}
		return 0;
	}
	case WM_PAINT:
		DfPaint(hWnd);
		return 0;
	case WM_DESTROY: {
		KillTimer(hWnd, 1);
		for (auto it = g_appWindows.begin(); it != g_appWindows.end(); ++it)
			if (*it == hWnd) { g_appWindows.erase(it); break; }
		SetWindowLongPtr(hWnd, GWLP_USERDATA, 0);
		StateUnreg(hWnd); delete S;
		return 0;
	}
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}

static void DfOpen(void) {
	HWND prev = FindWindowA("Win31Defrag", NULL);
	if (prev) { ShowWindow(prev, SW_RESTORE); SetForegroundWindow(prev); return; }
	CreateWin31Tool("Win31Defrag", "磁盘碎片整理 - DEFRAG.EXE", 560, 400,
					DefragWndProc, 0, false);
}

// ======================== 2. ScanDisk 磁盘扫描 ========================
// 卷分配表：D:\win3.1\VOLUME.FAT，行格式 偏移|字节数|路径
// 每次扫描都会把当前真实文件表登记进去；文件被删掉后它在表里留下的那段 = 丢失簇，
// 两个文件在簇粒度上覆盖同一簇 = 交叉链接（本模拟卷不做簇对齐，会真实出现）。
struct FatEntry { unsigned long long off, size; std::string path; };

// 一条分配表记录占用的簇区间；0 字节文件不占簇，返回 false
static bool SdSpan(const FatEntry& e, int& c0, int& c1) {
	if (e.size == 0) return false;
	c0 = (int)(e.off / 4096);
	c1 = (int)((e.off + e.size + 4095) / 4096);
	if (c1 <= c0) c1 = c0 + 1;
	return true;
}

struct ScanState {
	std::vector<VolFile> files;
	std::vector<FatEntry> fat;
	std::vector<int> fileFat;
	int pos, total, cross, lost, lostClusters, bad, mismatch;
	bool scanning, done, repaired;
	std::vector<std::string> crossList;
	HWND hLog, hPrg, hStat;
	int logLines;
};

static ScanState* SdOf(HWND h, bool create) {
	ScanState* S = (ScanState*)GetWindowLongPtr(h, GWLP_USERDATA);
	if (!S && create) {
		S = new ScanState(); StateReg(h, "磁盘扫描");
		S->pos = S->total = 0; S->cross = S->lost = 0; S->lostClusters = 0;
		S->bad = S->mismatch = 0; S->scanning = S->done = S->repaired = false;
		S->hLog = S->hPrg = S->hStat = NULL; S->logLines = 0;
		SetWindowLongPtr(h, GWLP_USERDATA, (LONG_PTR)S);
	}
	return S;
}

static void SdLogRaw(ScanState* S, const char* line) {
	if (!S->hLog) return;
	int len = GetWindowTextLengthA(S->hLog);
	SendMessageA(S->hLog, EM_SETSEL, (WPARAM)len, (LPARAM)len);
	std::string s = line;
	s += "\r\n";
	SendMessageA(S->hLog, EM_REPLACESEL, FALSE, (LPARAM)s.c_str());
	SendMessageA(S->hLog, EM_SCROLLCARET, 0, 0);
	S->logLines++;
}

static void SdLog(ScanState* S, const char* fmt, ...) {
	char buf[600];
	va_list ap;
	va_start(ap, fmt);
	_vsnprintf(buf, sizeof(buf) - 1, fmt, ap);
	va_end(ap);
	buf[sizeof(buf) - 1] = 0;
	SdLogRaw(S, buf);
}

static void SdLoadFat(std::vector<FatEntry>& fat) {
	fat.clear();
	FILE* f = fopen("D:\\win3.1\\VOLUME.FAT", "rb");
	if (!f) return;
	char line[1200];
	while (fgets(line, sizeof(line), f)) {
		std::string ln = line;
		while (!ln.empty() && (ln.back() == '\r' || ln.back() == '\n')) ln.pop_back();
		if (ln.empty()) continue;
		size_t p1 = ln.find('|');
		if (p1 == std::string::npos) continue;
		size_t p2 = ln.find('|', p1 + 1);
		if (p2 == std::string::npos) continue;
		FatEntry e;
		e.off = _strtoui64(ln.substr(0, p1).c_str(), NULL, 10);
		e.size = _strtoui64(ln.substr(p1 + 1, p2 - p1 - 1).c_str(), NULL, 10);
		e.path = ln.substr(p2 + 1);
		fat.push_back(e);
	}
	fclose(f);
}

static void SdSaveFat(const std::vector<FatEntry>& fat) {
	FILE* f = fopen("D:\\win3.1\\VOLUME.FAT", "wb");
	if (!f) return;
	for (size_t i = 0; i < fat.size(); i++)
		fprintf(f, "%llu|%llu|%s\r\n", fat[i].off, fat[i].size, fat[i].path.c_str());
	fclose(f);
}

static void SdStartScan(HWND hWnd, ScanState* S) {
	S->files.clear();
	CollectVolumeFiles(g_virtualRoot, S->files, 0);
	SdLoadFat(S->fat);
	S->fileFat.assign(S->files.size(), -1);
	S->pos = 0;
	S->total = (int)S->files.size();
	S->cross = S->lost = 0;
	S->lostClusters = 0;
	S->bad = S->mismatch = 0;
	S->crossList.clear();
	S->done = S->repaired = false;
	S->scanning = true;
	S->logLines = 0;

	// 给还没登记过的新文件分配位置（紧接在上次末尾之后，不做簇对齐）
	unsigned long long cursor = 0;
	for (size_t i = 0; i < S->fat.size(); i++)
		if (S->fat[i].off + S->fat[i].size > cursor) cursor = S->fat[i].off + S->fat[i].size;
	for (size_t i = 0; i < S->files.size(); i++) {
		for (size_t k = 0; k < S->fat.size(); k++) {
			if (S->fat[k].path == S->files[i].path) {
				S->fileFat[i] = (int)k;
				S->fat[k].size = S->files[i].size;      // 以真实大小为准
				break;
			}
		}
		if (S->fileFat[i] < 0) {
			FatEntry e;
			if (S->files[i].size > 0) {
				cursor = (cursor + 4095ULL) / 4096ULL * 4096ULL;   // 真实 FAT 按簇对齐
				e.off = cursor;
				e.size = S->files[i].size;
				cursor += e.size;
			} else {
				e.off = cursor;          // 0 字节文件不占簇
				e.size = 0;
			}
			e.path = S->files[i].path;
			S->fat.push_back(e);
			S->fileFat[i] = (int)S->fat.size() - 1;
		}
	}

	if (S->hLog) SendMessageA(S->hLog, WM_SETTEXT, 0, (LPARAM)"");
	SdLog(S, "Microsoft ScanDisk  for  Windows 3.1");
	SdLog(S, "卷：Win31_C（%s）  簇大小 4096 字节", g_virtualRoot);
	SdLog(S, "文件表条目：%d   分配表条目：%d", S->total, (int)S->fat.size());
	SdLog(S, "------------------------------------------------------------");
	SetTimer(hWnd, 1, 40, NULL);
	if (S->hPrg) SendMessageA(S->hPrg, PBM_SETPOS, 0, 0);
}

// 每 tick 检查 8 个文件，日志边扫边滚
static void SdTickStep(HWND hWnd, ScanState* S) {
	if (!S->scanning) return;
	for (int n = 0; n < 8 && S->pos < S->total; n++, S->pos++) {
		VolFile& vf = S->files[S->pos];
		FatEntry& fe = S->fat[S->fileFat[S->pos]];
		// 1) 文件名合法性
		bool badName = false;
		for (size_t k = 0; k < vf.name.size(); k++) {
			unsigned char c = (unsigned char)vf.name[k];
			if (c < 0x20 || c == '*' || c == '?' || c == '<' || c == '>' || c == '|' || c == '"') {
				badName = true;
				break;
			}
		}
		if (badName) S->bad++;
		// 2) 登记大小与真实大小不一致
		if (fe.size != vf.size) {
			S->mismatch++;
			SdLog(S, "  [长度] %s  登记 %llu 字节，实际 %llu 字节（已按实际修正）",
				  vf.name.c_str(), fe.size, vf.size);
			fe.size = vf.size;
		}
		// 3) 簇区间与已扫过的文件重叠 → 交叉链接（文件在上次扫描后长大就会撞车）
		int c0 = 0, c1 = 0;
		bool hasSpan = SdSpan(fe, c0, c1);
		for (size_t j = 0; hasSpan && j < S->pos; j++) {
			FatEntry& o = S->fat[S->fileFat[j]];
			if (o.path == fe.path) continue;
			int o0 = 0, o1 = 0;
			if (!SdSpan(o, o0, o1)) continue;
			if (c1 > o0 && o1 > c0) {
				char line[400];
				sprintf(line, "  [交叉链接] %s 与 %s 覆盖同一簇（簇 %d-%d / %d-%d）",
						vf.name.c_str(), o.path.substr(o.path.find_last_of('\\') + 1).c_str(),
						c0, c1 - 1, o0, o1 - 1);
				S->cross++;
				S->crossList.push_back(vf.path + "\t" + o.path);
				SdLogRaw(S, line);
				break;
			}
		}
		if (S->pos % 16 == 0)
			SdLog(S, "  扫描 %s  (%d 簇)", vf.path.c_str() + strlen(g_virtualRoot) + 1, c1 - c0);
	}
	if (S->hPrg) {
		int pct = S->total > 0 ? S->pos * 100 / S->total : 100;
		SendMessageA(S->hPrg, PBM_SETPOS, pct, 0);
	}
	if (S->hStat) {
		char b[128];
		sprintf(b, "已检查 %d / %d 个文件，交叉链接 %d，丢失簇 %d", S->pos, S->total,
				S->cross, S->lostClusters);
		SetWindowTextA(S->hStat, b);
	}
	if (S->pos >= S->total) {
		// 4) 分配表里有、文件表里没有 → 丢失簇
		for (size_t k = 0; k < S->fat.size(); k++) {
			bool alive = false;
			for (size_t j = 0; j < S->files.size(); j++)
				if (S->files[j].path == S->fat[k].path) { alive = true; break; }
			if (alive) continue;
			int clusters = S->fat[k].size == 0 ? 0
						: (int)((S->fat[k].size + 4095) / 4096);
			if (clusters < 0) clusters = 0;
			S->lost++;
			S->lostClusters += clusters;
			SdLog(S, "  [丢失簇] 分配表登记 %s 的 %d 簇，文件表里已不存在", 
				  S->fat[k].path.c_str(), clusters);
		}
		S->scanning = false;
		S->done = true;
		KillTimer(hWnd, 1);
		SdLog(S, "------------------------------------------------------------");
		SdLog(S, "扫描完成：交叉链接 %d 处，丢失簇 %d 处（共 %d 簇），坏文件名 %d 个，长度不符 %d 个",
			  S->cross, S->lost, S->lostClusters, S->bad, S->mismatch);
		char title[256];
		sprintf(title, "磁盘扫描 - 完成（交叉链接 %d / 丢失簇 %d）", S->cross, S->lost);
		SetWindowTextA(hWnd, title);
		FILE* f = fopen("D:\\win3.1\\SCANDISK.RPT", "wb");
		if (f) {
			SYSTEMTIME st;
			Win31Now(&st);
			fprintf(f, "ScanDisk 报告  %04d-%02d-%02d %02d:%02d:%02d\r\n",
					st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
			fprintf(f, "卷 %s  文件 %d 个  分配表 %d 条\r\n", g_virtualRoot, S->total, (int)S->fat.size());
			fprintf(f, "交叉链接 %d 处\r\n", S->cross);
			for (size_t i = 0; i < S->crossList.size(); i++)
				fprintf(f, "  CROSSLINK\t%s\r\n", S->crossList[i].c_str());
			fprintf(f, "丢失簇 %d 处，共 %d 簇\r\n", S->lost, S->lostClusters);
			fprintf(f, "坏文件名 %d 个，登记长度不符 %d 个\r\n", S->bad, S->mismatch);
			fclose(f);
		}
		SdSaveFat(S->fat);
		MessageBeep(MB_ICONASTERISK);
	}
}

static void SdRepair(HWND hWnd, ScanState* S) {
	if (!S->done) {
		MessageBoxA(hWnd, "请先完成一次扫描，再执行修复。", "磁盘扫描", MB_OK | MB_ICONINFORMATION);
		return;
	}
	if (S->repaired) {
		SdLog(S, "  [修复] 本轮已修复过，重新扫描可再检查一次");
		SetWindowTextA(hWnd, "磁盘扫描 - 已修复");
		return;
	}
	CreateDirectoryA("D:\\win3.1\\FOUND.000", NULL);
	int madeChk = 0, realign = 0, freedClusters = 0;
	// 丢失簇 → FOUND.000\FILE000x.CHK，并从分配表里摘掉
	for (size_t k = S->fat.size(); k-- > 0;) {
		bool alive = false;
		for (size_t j = 0; j < S->files.size(); j++)
			if (S->files[j].path == S->fat[k].path) { alive = true; break; }
		if (alive) continue;
		char p[MAX_PATH * 2];
		sprintf(p, "D:\\win3.1\\FOUND.000\\FILE%04d.CHK", ++madeChk);
		FILE* f = fopen(p, "wb");
		if (f) {
			fprintf(f, "恢复的丢失簇链（ScanDisk）\r\n原登记路径：%s\r\n字节数：%llu\r\n簇数：%llu\r\n",
					S->fat[k].path.c_str(), S->fat[k].size, (S->fat[k].size + 4095) / 4096);
			fclose(f);
		}
		freedClusters += S->fat[k].size == 0 ? 0 : (int)((S->fat[k].size + 4095) / 4096);
		SdLog(S, "  [修复] 丢失簇 %s → FOUND.000\\FILE%04d.CHK", S->fat[k].path.c_str(), madeChk);
		S->fat.erase(S->fat.begin() + k);
	}
	// 交叉链接 → 把后一个文件挪到所有撞车区间之后，簇边界对齐
	// 同一个文件可能在多个簇上跟别人重叠，去重后再搬，否则会被反复搬、realign 也会多算
	std::set<std::string> crossDone;
	for (size_t i = 0; i < S->crossList.size(); i++) {
		size_t tab = S->crossList[i].find('\t');
		if (tab == std::string::npos) continue;
		std::string b = S->crossList[i].substr(tab + 1);
		if (crossDone.count(b)) continue;
		crossDone.insert(b);
		int kb = -1;
		for (size_t k = 0; k < S->fat.size(); k++)
			if (S->fat[k].path == b) { kb = (int)k; break; }
		if (kb < 0) continue;
		unsigned long long maxEnd = S->fat[kb].off + S->fat[kb].size;
		for (size_t k = 0; k < S->fat.size(); k++) {
			if ((int)k == kb) continue;
			unsigned long long e2 = S->fat[k].off + S->fat[k].size;
			if (S->fat[k].off < maxEnd && e2 > S->fat[kb].off && e2 > maxEnd) maxEnd = e2;
		}
		unsigned long long no = (maxEnd + 4095ULL) / 4096ULL * 4096ULL;
		if (no <= S->fat[kb].off) no = S->fat[kb].off + 4096ULL;
		S->fat[kb].off = no;
		realign++;
		SdLog(S, "  [修复] %s 重新对齐到偏移 %llu，解除簇覆盖", b.c_str(), no);
	}
	SdSaveFat(S->fat);
	S->repaired = true;
	SdLog(S, "------------------------------------------------------------");
	SdLog(S, "修复完成：生成 %d 个 FOUND.000\\*.CHK（回收 %d 簇），重新对齐 %d 个文件",
		  madeChk, freedClusters, realign);
	FILE* rf = fopen("D:\\win3.1\\SCANDISK.RPT", "ab");
	if (rf) {
		fprintf(rf, "\r\n[修复] %d 个 CHK 文件，回收 %d 簇，重新对齐 %d 个文件\r\n",
				madeChk, freedClusters, realign);
		fclose(rf);
	}
	char title[256];
	sprintf(title, "磁盘扫描 - 已修复（CHK %d / 对齐 %d）", madeChk, realign);
	SetWindowTextA(hWnd, title);
	if (S->hStat) SetWindowTextA(S->hStat, "修复完成，重新扫描可复核");
	MessageBeep(MB_OK);
}

static LRESULT CALLBACK ScanDiskWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	ScanState* S = SdOf(hWnd, msg == WM_CREATE);
	switch (msg) {
	case WM_CREATE: {
		S->hLog = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
								  WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY |
								  WS_VSCROLL | ES_AUTOVSCROLL,
								  8, 8, 520, 230, hWnd, (HMENU)10, g_hInst, NULL);
		SendMessageA(S->hLog, WM_SETFONT, (WPARAM)GetCachedFont(13, FW_NORMAL, false, "Consolas"), TRUE);
		S->hPrg = CreateWindowA("msctls_progress32", "", WS_CHILD | WS_VISIBLE,
								8, 246, 520, 18, hWnd, (HMENU)11, g_hInst, NULL);
		SendMessageA(S->hPrg, PBM_SETRANGE, 0, MAKELPARAM(0, 100));
		S->hStat = CreateWindowA("STATIC", "就绪", WS_CHILD | WS_VISIBLE | SS_SUNKEN,
								 8, 268, 520, 20, hWnd, (HMENU)12, g_hInst, NULL);
		SendMessageA(S->hStat, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
		CreateWindowA("BUTTON", "开始扫描", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
					  8, 296, 100, 28, hWnd, (HMENU)1, g_hInst, NULL);
		CreateWindowA("BUTTON", "修复", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
					  116, 296, 100, 28, hWnd, (HMENU)2, g_hInst, NULL);
		CreateWindowA("BUTTON", "关闭", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
					  428, 296, 100, 28, hWnd, (HMENU)3, g_hInst, NULL);
		SdStartScan(hWnd, S);
		return 0;
	}
	case WM_SIZE: {
		RECT cr;
		GetClientRect(hWnd, &cr);
		MoveWindow(S->hLog, 8, 8, cr.right - 16, cr.bottom - 110, TRUE);
		MoveWindow(S->hPrg, 8, cr.bottom - 96, cr.right - 16, 18, TRUE);
		MoveWindow(S->hStat, 8, cr.bottom - 72, cr.right - 16, 20, TRUE);
		MoveWindow(GetDlgItem(hWnd, 1), 8, cr.bottom - 44, 100, 28, TRUE);
		MoveWindow(GetDlgItem(hWnd, 2), 116, cr.bottom - 44, 100, 28, TRUE);
		MoveWindow(GetDlgItem(hWnd, 3), cr.right - 108, cr.bottom - 44, 100, 28, TRUE);
		return 0;
	}
	case WM_TIMER:
		if (wParam == 1) SdTickStep(hWnd, S);
		return 0;
	case WM_COMMAND: {
		int id = LOWORD(wParam);
		if (id == 1) {
			KillTimer(hWnd, 1);
			SdStartScan(hWnd, S);
		} else if (id == 2) {
			SdRepair(hWnd, S);
		} else if (id == 3) {
			DestroyWindow(hWnd);
		}
		return 0;
	}
	case WM_DESTROY: {
		KillTimer(hWnd, 1);
		for (auto it = g_appWindows.begin(); it != g_appWindows.end(); ++it)
			if (*it == hWnd) { g_appWindows.erase(it); break; }
		SetWindowLongPtr(hWnd, GWLP_USERDATA, 0);
		StateUnreg(hWnd); delete S;
		return 0;
	}
	case WM_ERASEBKGND:
		return 1;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}

static void SdOpen(void) {
	HWND prev = FindWindowA("Win31ScanDisk", NULL);
	if (prev) { ShowWindow(prev, SW_RESTORE); SetForegroundWindow(prev); return; }
	CreateWin31Tool("Win31ScanDisk", "磁盘扫描 - SCANDISK.EXE", 552, 348,
					ScanDiskWndProc, 0, false);
}

// ======================== 8. 声音方案编辑器 ========================
// 事件 → WAV 文件映射，存 WIN.INI 的 [sounds] 段，格式一行一个：Event=D:\win3.1\SOUND\xxx.wav
static const int SND_EVENT_COUNT = 12;
static const char* SND_EVENTS[] = {
	"Startup", "Exit", "Error", "Warning", "Information", "MenuPopup",
	"Minimize", "Maximize", "Restore", "Open", "Save", "Close"
};
static const char* SND_EVENTS_CN[] = {
	"启动 Windows", "退出 Windows", "错误提示", "警告", "信息", "菜单弹出",
	"最小化", "最大化", "还原窗口", "打开文件", "保存文件", "关闭窗口"
};

static std::vector<std::string> g_sndFiles;

static void SndLoad(void) {
	g_sndFiles.assign(SND_EVENT_COUNT, "");
	std::string ini = ReadTextFileAuto("D:\\win3.1\\WIN.INI");
	// 逐行扫，只取 [sounds] 段
	size_t p = 0;
	bool inSec = false;
	while (p <= ini.size()) {
		size_t e = ini.find('\n', p);
		std::string line = (e == std::string::npos) ? ini.substr(p) : ini.substr(p, e - p);
		p = (e == std::string::npos) ? ini.size() + 1 : e + 1;
		while (!line.empty() && (line[line.size() - 1] == '\r' || line[line.size() - 1] == ' ')) line.erase(line.size() - 1);
		size_t s = line.find_first_not_of(" \t");
		if (s != std::string::npos && s > 0) line = line.substr(s);
		if (line.empty()) continue;
		if (line[0] == '[') {
			inSec = (line.find("[sounds]") == 0 || line.find("[Sounds]") == 0);
			continue;
		}
		if (!inSec) continue;
		size_t eq = line.find('=');
		if (eq == std::string::npos) continue;
		std::string key = line.substr(0, eq);
		std::string val = line.substr(eq + 1);
		while (!key.empty() && key[key.size() - 1] == ' ') key.erase(key.size() - 1);
		while (!val.empty() && val[0] == ' ') val.erase(0, 1);
		for (int i = 0; i < SND_EVENT_COUNT; i++) {
			if (_stricmp(key.c_str(), SND_EVENTS[i]) == 0) { g_sndFiles[i] = val; break; }
		}
	}
}

static bool SndSave(void) {
	std::string ini = ReadTextFileAuto("D:\\win3.1\\WIN.INI");
	// 去掉原 [sounds] 段（到下一个 [ 段头为止），再把新内容接在末尾
	std::string out;
	size_t p = 0;
	bool skipping = false;
	while (p <= ini.size()) {
		size_t e = ini.find('\n', p);
		std::string line = (e == std::string::npos) ? ini.substr(p) : ini.substr(p, e - p);
		p = (e == std::string::npos) ? ini.size() + 1 : e + 1;
		size_t s = line.find_first_not_of(" \t\r");
		if (s != std::string::npos && line[s] == '[') skipping = (line.find("[sounds]") == s || line.find("[Sounds]") == s);
		if (skipping) continue;
		out += line;
		out += "\n";
	}
	if (!out.empty() && out[out.size() - 1] == '\n') out.erase(out.size() - 1);
	out += "\r\n[sounds]\r\n";
	for (int i = 0; i < SND_EVENT_COUNT; i++) {
		if (g_sndFiles[i].empty()) continue;
		out += SND_EVENTS[i];
		out += "=";
		out += g_sndFiles[i];
		out += "\r\n";
	}
	return WriteTextFileUtf8("D:\\win3.1\\WIN.INI", out);
}

static bool SndPlayEvent(const char* ev) {
	int idx = -1;
	for (int i = 0; i < SND_EVENT_COUNT; i++)
		if (_stricmp(ev, SND_EVENTS[i]) == 0) { idx = i; break; }
	if (idx < 0 || g_sndFiles.empty()) return false;
	if (g_sndFiles[idx].empty()) return false;
	if (GetFileAttributesA(g_sndFiles[idx].c_str()) == INVALID_FILE_ATTRIBUTES) return false;
	PlaySoundA(g_sndFiles[idx].c_str(), NULL, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
	return true;
}

static void SsRefreshList(HWND hWnd) {
	HWND lb = GetDlgItem(hWnd, 10);
	if (!lb) return;
	SendMessageA(lb, LB_RESETCONTENT, 0, 0);
	for (int i = 0; i < SND_EVENT_COUNT; i++) {
		char line[420];
		if (g_sndFiles[i].empty())
			sprintf(line, "%-14s = （未设置）", SND_EVENTS_CN[i]);
		else
			sprintf(line, "%-14s = %s", SND_EVENTS_CN[i], g_sndFiles[i].c_str());
		SendMessageA(lb, LB_ADDSTRING, 0, (LPARAM)line);
	}
	if (SendMessageA(lb, LB_GETCURSEL, 0, 0) == LB_ERR) {
		SendMessageA(lb, LB_SETCURSEL, 0, 0);
		SendMessageA(lb, LB_SETSEL, TRUE, 0);
	}
}

static LRESULT CALLBACK SoundSchemeWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	static int sndTestIdx = 0;
	switch (msg) {
		case WM_CREATE: {
			CreateWindowA("LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | LBS_NOTIFY,
						  10, 34, 540, 210, hWnd, (HMENU)10, g_hInst, NULL);
			SendMessageA(GetDlgItem(hWnd, 10), WM_SETFONT, (WPARAM)GetCachedFont(15, FW_NORMAL, false, "Consolas"), TRUE);
			CtrlStatic(hWnd, "事件 → 声音文件（写入 D:\\win3.1\\WIN.INI 的 [sounds] 段）", 10, 10, 540, 20, 100);
			CtrlStatic(hWnd, "", 10, 246, 540, 20, 101);
			CtrlButton(hWnd, "浏览 WAV...", 10, 272, 110, 28, 1);
			CtrlButton(hWnd, "播放", 128, 272, 80, 28, 2);
			CtrlButton(hWnd, "清除", 216, 272, 80, 28, 3);
			CtrlButton(hWnd, "测试全部", 304, 272, 100, 28, 4);
			CtrlButton(hWnd, "保存", 412, 272, 80, 28, 5);
			CtrlButton(hWnd, "关闭", 500, 272, 60, 28, 6);
			SndLoad();
			SsRefreshList(hWnd);
			break;
		}
		case WM_COMMAND: {
			int id = LOWORD(wParam);
			int sel = (int)SendMessageA(GetDlgItem(hWnd, 10), LB_GETCURSEL, 0, 0);
			if (id == 1 && sel >= 0 && sel < SND_EVENT_COUNT) {
				char file[MAX_PATH] = "";
				if (!g_sndFiles[sel].empty()) strcpy(file, g_sndFiles[sel].c_str());
				OPENFILENAME ofn = {};
				ofn.lStructSize = sizeof(ofn);
				ofn.hwndOwner = hWnd;
				ofn.lpstrFilter = "Wave 音频\0*.wav\0所有文件\0*.*\0";
				ofn.lpstrFile = file;
				ofn.nMaxFile = MAX_PATH;
				ofn.lpstrTitle = "选择该事件的声音";
				ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
				if (GetOpenFileNameA(&ofn)) {
					g_sndFiles[sel] = file;
					SsRefreshList(hWnd);
					SetDlgItemTextA(hWnd, 101, "已设置，记得点「保存」写进 WIN.INI");
				}
			} else if (id == 2 && sel >= 0 && sel < SND_EVENT_COUNT) {
				if (!SndPlayEvent(SND_EVENTS[sel])) {
					MessageBeep(MB_ICONASTERISK);
					SetDlgItemTextA(hWnd, 101, "该事件没有有效 WAV，已用系统提示音代替");
				} else {
					char m[420];
					sprintf(m, "正在播放：%s", g_sndFiles[sel].c_str());
					SetDlgItemTextA(hWnd, 101, m);
				}
			} else if (id == 3 && sel >= 0 && sel < SND_EVENT_COUNT) {
				g_sndFiles[sel] = "";
				SsRefreshList(hWnd);
				SetDlgItemTextA(hWnd, 101, "已清除该事件的声音（点「保存」生效）");
			} else if (id == 4) {
				int played = 0;
				for (int i = 0; i < SND_EVENT_COUNT; i++)
					if (!g_sndFiles[i].empty() && GetFileAttributesA(g_sndFiles[i].c_str()) != INVALID_FILE_ATTRIBUTES) played++;
				char m[400];
				sprintf(m, "%d / %d 个事件有可用声音文件，逐个试听中…", played, SND_EVENT_COUNT);
				SetDlgItemTextA(hWnd, 101, m);
				sndTestIdx = 0;          // 每 700ms 播一个，播完自动停
				SetTimer(hWnd, 7, 700, NULL);
			} else if (id == 5) {
				if (SndSave()) SetDlgItemTextA(hWnd, 101, "已保存到 D:\\win3.1\\WIN.INI [sounds]");
				else SetDlgItemTextA(hWnd, 101, "保存失败：WIN.INI 写不进去");
			} else if (id == 6) {
				DestroyWindow(hWnd);
			}
			break;
		}
		case WM_TIMER:
			if (wParam == 7) {
				bool anyLeft = false;
				while (sndTestIdx < SND_EVENT_COUNT) {
					int i = sndTestIdx++;
					if (g_sndFiles[i].empty()) continue;
					if (GetFileAttributesA(g_sndFiles[i].c_str()) == INVALID_FILE_ATTRIBUTES) continue;
					SndPlayEvent(SND_EVENTS[i]);
					anyLeft = true;
					break;
				}
				if (!anyLeft) {
					KillTimer(hWnd, 7);
					sndTestIdx = 0;
					SetDlgItemTextA(hWnd, 101, "试听结束");
				}
			}
			return 0;
		case WM_DESTROY:
			KillTimer(hWnd, 7);
			for (auto it = g_appWindows.begin(); it != g_appWindows.end(); ++it)
				if (*it == hWnd) { g_appWindows.erase(it); break; }
			break;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}

static void SsOpen(void) {
	HWND prev = FindWindowA("Win31SoundScheme", NULL);
	if (prev) { ShowWindow(prev, SW_RESTORE); SetForegroundWindow(prev); return; }
	CreateWin31Tool("Win31SoundScheme", "声音方案编辑器 - SOUNDS.CPL", 572, 348,
					SoundSchemeWndProc, 0, false);
}

// ======================== 10. 字体安装 / 删除 ========================
// 字体存 D:\win3.1\Fonts，用 AddFontResourceEx(FR_PRIVATE) 只注册给本程序，不动系统字体表
static std::vector<std::string> g_fontInstalled;

static void FontLog(const char* fmt, ...) {
	FILE* f = fopen("D:\\win3.1\\FONTS.LOG", "ab");
	if (!f) return;
	SYSTEMTIME st;
	Win31Now(&st);
	char buf[600];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);
	fprintf(f, "%04d-%02d-%02d %02d:%02d:%02d %s\r\n", st.wYear, st.wMonth, st.wDay,
			st.wHour, st.wMinute, st.wSecond, buf);
	fclose(f);
}

static void FontMgrLoad(void) {
	CreateDirectoryA("D:\\win3.1\\Fonts", NULL);
	g_fontInstalled.clear();
	WIN32_FIND_DATAA fd;
	int loaded = 0;
	HANDLE h = FindFirstFileA("D:\\win3.1\\Fonts\\*", &fd);
	if (h != INVALID_HANDLE_VALUE) {
		do {
			if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
			char p[MAX_PATH];
			sprintf(p, "D:\\win3.1\\Fonts\\%s", fd.cFileName);
			if (AddFontResourceExA(p, FR_PRIVATE, 0) > 0) loaded++;
			g_fontInstalled.push_back(fd.cFileName);
		} while (FindNextFileA(h, &fd));
		FindClose(h);
	}
	if (loaded > 0) SendMessageTimeoutA(HWND_BROADCAST, WM_FONTCHANGE, 0, 0,
										SMTO_ABORTIFHUNG, 2000, NULL);
	FontLog("LOAD 启动加载字体：文件 %d 个，成功注册字形 %d 个", (int)g_fontInstalled.size(), loaded);
}

// ======================== #38 插件（外部 DLL） ========================
// 宿主回调表：插件通过可选导出 Win31PluginSetHost 拿到它，就不用自己去找窗口、猜 Ini 路径
typedef struct Win31HostApi {
	int      size;                                       // 本结构大小，插件据此判断字段是否可用
	void (__cdecl *Toast)(const char* text, int ms);     // 右下角气泡
	void (__cdecl *Log)(const char* text);               // 写 D:\win3.1\PLUGINS.LOG
	int  (__cdecl *IniGet)(const char* sec, const char* key, int def);
	HWND     desktop;                                    // 桌面窗口句柄，可当父窗口
	const char* version;                                 // 宿主版本
} Win31HostApi;
typedef void (__cdecl *PFN_PLUGIN_SETHOST)(const Win31HostApi*);
typedef void (__cdecl *PFN_PLUGIN_ABOUT)(HWND);

struct PluginInfo {
	std::string path;
	std::string name;
	std::string err;
	HMODULE hmod = NULL;
	int ver = 0;
	bool inited = false;
	PFN_PLUGIN_ABOUT about = NULL;
	bool hasHost = false;
};
static std::vector<PluginInfo> g_plugins;
static HWND g_pluginWnd = NULL;
static Win31HostApi g_hostApi;
static bool g_hostApiReady = false;

typedef int (__cdecl *PFN_PLUGIN_INIT)(void);
typedef const char* (__cdecl *PFN_PLUGIN_NAME)(void);
typedef void (__cdecl *PFN_PLUGIN_RUN)(HWND);

static void HostLogText(const char* text) {
	FILE* f = fopen("D:\\win3.1\\PLUGINS.LOG", "ab");
	if (f) { fprintf(f, "[插件] %s\r\n", text ? text : ""); fclose(f); }
}
static int HostIniGet(const char* sec, const char* key, int def) {
	return IniGetInt(sec, key, def);
}
static void HostApiInit() {
	if (g_hostApiReady) return;
	g_hostApi.size = (int)sizeof(Win31HostApi);
	g_hostApi.Toast = ShowToast;
	g_hostApi.Log = HostLogText;
	g_hostApi.IniGet = HostIniGet;
	g_hostApi.desktop = g_hDesktop;
	g_hostApi.version = "3.1.0.119";
	g_hostApiReady = true;
}

static void PluginLog(const char* fmt, ...) {
	char buf[1024];
	va_list ap;
	va_start(ap, fmt);
	_vsnprintf(buf, sizeof(buf) - 1, fmt, ap);
	va_end(ap);
	buf[sizeof(buf) - 1] = 0;
	FILE* f = fopen("D:\\win3.1\\PLUGINS.LOG", "ab");
	if (f) { fprintf(f, "%s\r\n", buf); fclose(f); }
}

static void PluginsScan() {
	for (size_t i = 0; i < g_plugins.size(); i++)
		if (g_plugins[i].hmod) FreeLibrary(g_plugins[i].hmod);
	g_plugins.clear();
	CreateDirectoryA("D:\\win3.1\\PLUGINS", NULL);
	WIN32_FIND_DATAA fd;
	HANDLE h = FindFirstFileA("D:\\win3.1\\PLUGINS\\*.DLL", &fd);
	if (h == INVALID_HANDLE_VALUE) { PluginLog("扫描：PLUGINS 目录里没有 DLL"); return; }
	do {
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
		PluginInfo pi;
		pi.path = std::string("D:\\win3.1\\PLUGINS\\") + fd.cFileName;
		pi.hmod = LoadLibraryA(pi.path.c_str());
		if (!pi.hmod) {
			char e[128];
			sprintf(e, "LoadLibrary 失败，错误码 %lu", GetLastError());
			pi.err = e;
			pi.name = fd.cFileName;
			PluginLog("加载失败：%s（%s）", pi.path.c_str(), e);
			g_plugins.push_back(pi);
			continue;
		}
		PFN_PLUGIN_NAME pn = (PFN_PLUGIN_NAME)GetProcAddress(pi.hmod, "Win31PluginName");
		PFN_PLUGIN_INIT pin = (PFN_PLUGIN_INIT)GetProcAddress(pi.hmod, "Win31PluginInit");
		PFN_PLUGIN_RUN prun = (PFN_PLUGIN_RUN)GetProcAddress(pi.hmod, "Win31PluginRun");
		pi.name = pn ? pn() : fd.cFileName;
		if (!pin && !prun) {
			pi.err = "没有导出 Win31PluginInit / Win31PluginRun，不是本程序的插件";
			PluginLog("跳过：%s（%s）", pi.path.c_str(), pi.err.c_str());
			g_plugins.push_back(pi);
			continue;
		}
		if (pin) { pi.ver = pin(); pi.inited = true; }
		PFN_PLUGIN_SETHOST psh = (PFN_PLUGIN_SETHOST)GetProcAddress(pi.hmod, "Win31PluginSetHost");
		if (psh) {
			HostApiInit();
			g_hostApi.desktop = g_hDesktop;
			psh(&g_hostApi);      // 插件拿到 Toast / Log / IniGet，不用自己发消息
			pi.hasHost = true;
		}
		pi.about = (PFN_PLUGIN_ABOUT)GetProcAddress(pi.hmod, "Win31PluginAbout");
		PluginLog("加载成功：%s -> %s（Init 返回 %d，宿主回调 %s，About %s）", pi.path.c_str(),
				  pi.name.c_str(), pi.ver, pi.hasHost ? "已注入" : "未使用",
				  pi.about ? "有" : "无");
		g_plugins.push_back(pi);
	} while (FindNextFileA(h, &fd));
	FindClose(h);
	char m[128];
	sprintf(m, "扫描完成：共 %d 个 DLL", (int)g_plugins.size());
	PluginLog("%s", m);
}

static void PluginFillList(HWND hWnd) {
	HWND lb = GetDlgItem(hWnd, 10);
	if (!lb) return;
	SendMessageA(lb, LB_RESETCONTENT, 0, 0);
	for (size_t i = 0; i < g_plugins.size(); i++) {
		char line[512];
		const PluginInfo& p = g_plugins[i];
		if (!p.err.empty())
			sprintf(line, "[失败] %s —— %s", p.name.c_str(), p.err.c_str());
		else
			sprintf(line, "%s  (v%d)  %s", p.name.c_str(), p.ver, p.path.c_str());
		int idx = (int)SendMessageA(lb, LB_ADDSTRING, 0, (LPARAM)line);
		SendMessageA(lb, LB_SETITEMDATA, idx, (LPARAM)i);
	}
	if (g_plugins.empty()) {
		int idx = (int)SendMessageA(lb, LB_ADDSTRING, 0,
									(LPARAM)"（D:\\win3.1\\PLUGINS 里还没有 DLL，放进去后点“重新扫描”）");
		SendMessageA(lb, LB_SETITEMDATA, idx, (LPARAM)-1);
	}
}

static LRESULT CALLBACK PluginProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE: {
			CreateWindowA("STATIC", "插件目录：D:\\win3.1\\PLUGINS\\*.DLL　导出：Win31PluginName / Init / Run，可选 SetHost / About",
						  WS_CHILD | WS_VISIBLE, 10, 8, 620, 20, hWnd, (HMENU)11, g_hInst, NULL);
			HWND lb = CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", "",
									  WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY,
									  10, 30, 620, 240, hWnd, (HMENU)10, g_hInst, NULL);
			SendMessageA(lb, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			CreateWindowA("BUTTON", "重新扫描", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
						  10, 282, 100, 30, hWnd, (HMENU)1, g_hInst, NULL);
			CreateWindowA("BUTTON", "运行选中插件", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
						  115, 282, 120, 30, hWnd, (HMENU)2, g_hInst, NULL);
			CreateWindowA("BUTTON", "关于插件", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
						  240, 282, 100, 30, hWnd, (HMENU)5, g_hInst, NULL);
			CreateWindowA("BUTTON", "打开插件目录", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
						  345, 282, 120, 30, hWnd, (HMENU)3, g_hInst, NULL);
			CreateWindowA("BUTTON", "关闭", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
						  500, 282, 130, 30, hWnd, (HMENU)4, g_hInst, NULL);
			for (int id = 1; id <= 5; id++)
				SendMessageA(GetDlgItem(hWnd, id), WM_SETFONT,
							 (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			SendMessageA(GetDlgItem(hWnd, 11), WM_SETFONT,
						 (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			PluginFillList(hWnd);
			g_pluginWnd = hWnd;
			break;
		}
		case WM_COMMAND: {
			int id = LOWORD(wParam);
			if (id == 1) { PluginsScan(); PluginFillList(hWnd); return 0; }
			if (id == 3) { ShellExecuteA(hWnd, "open", "D:\\win3.1\\PLUGINS", NULL, NULL, SW_SHOWNORMAL); return 0; }
			if (id == 4) { DestroyWindow(hWnd); return 0; }
			if (id == 5) {
				HWND lb = GetDlgItem(hWnd, 10);
				int sel = (int)SendMessageA(lb, LB_GETCURSEL, 0, 0);
				if (sel == LB_ERR) { MessageBoxA(hWnd, "先在列表里选一个插件。", "插件", MB_OK | MB_ICONINFORMATION); return 0; }
				int pi = (int)SendMessageA(lb, LB_GETITEMDATA, sel, 0);
				if (pi < 0 || pi >= (int)g_plugins.size()) return 0;
				PluginInfo& p = g_plugins[pi];
				if (p.about) { p.about(hWnd); return 0; }
				char m[600];
				sprintf(m, "%s\r\n版本：%d\r\n文件：%s\r\n宿主回调：%s\r\n\r\n这个插件没有导出 Win31PluginAbout，"
						   "所以只能显示这些基本信息。", p.name.c_str(), p.ver, p.path.c_str(),
						p.hasHost ? "已注入（Toast/Log/IniGet）" : "未使用");
				MessageBoxA(hWnd, m, "关于插件", MB_OK | MB_ICONINFORMATION);
				return 0;
			}
			if (id == 2 || (id == 10 && HIWORD(wParam) == LBN_DBLCLK)) {
				HWND lb = GetDlgItem(hWnd, 10);
				int sel = (int)SendMessageA(lb, LB_GETCURSEL, 0, 0);
				if (sel == LB_ERR) { MessageBoxA(hWnd, "先在列表里选一个插件。", "插件", MB_OK | MB_ICONINFORMATION); return 0; }
				int pi = (int)SendMessageA(lb, LB_GETITEMDATA, sel, 0);
				if (pi < 0 || pi >= (int)g_plugins.size()) return 0;
				PluginInfo& p = g_plugins[pi];
				if (p.err.size() || !p.hmod) {
					char m[512];
					sprintf(m, "这个 DLL 没加载成功：\r\n%s\r\n\r\n日志见 D:\\win3.1\\PLUGINS.LOG。", p.err.c_str());
					MessageBoxA(hWnd, m, "插件", MB_OK | MB_ICONWARNING);
					return 0;
				}
				PFN_PLUGIN_RUN prun = (PFN_PLUGIN_RUN)GetProcAddress(p.hmod, "Win31PluginRun");
				if (!prun) { MessageBoxA(hWnd, "这个插件没有导出 Win31PluginRun。", "插件", MB_OK | MB_ICONWARNING); return 0; }
				PluginLog("运行插件：%s", p.path.c_str());
				prun(g_hDesktop);
				return 0;
			}
			if (id == 10) break;
			break;
		}
		case WM_CLOSE:
			DestroyWindow(hWnd);
			return 0;
		case WM_DESTROY:
			g_pluginWnd = NULL;
			return 0;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}

void OpenPluginWindow(HWND owner) {
	if (IsWindow(g_pluginWnd)) { ShowWindow(g_pluginWnd, SW_SHOW); SetForegroundWindow(g_pluginWnd); return; }
	WNDCLASSA wc;
	if (!GetClassInfoA(g_hInst, "Win31Plugin", &wc)) {
		ZeroMemory(&wc, sizeof(wc));
		wc.lpfnWndProc = PluginProc;
		wc.hInstance = g_hInst;
		wc.hCursor = LoadCursor(NULL, IDC_ARROW);
		wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
		wc.lpszClassName = "Win31Plugin";
		RegisterClassA(&wc);
	}
	if (g_plugins.empty()) PluginsScan();
	int ox = 80, oy = 60;
	RECT dr;
	if (g_hDesktop) {
		GetWindowRect(g_hDesktop, &dr);
		// 桌面被最小化时坐标是 -32000，别跟着它跑到屏幕外面去
		if (dr.left > -1000 && dr.right > dr.left + 200) { ox = dr.left + 80; oy = dr.top + 60; }
	}
	g_pluginWnd = CreateWindowExA(WS_EX_DLGMODALFRAME, "Win31Plugin", "插件管理器（DLL）",
								  WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
								  ox, oy, 660, 360,
								  g_hDesktop, NULL, g_hInst, NULL);
	if (!g_pluginWnd) return;
	ShowWindow(g_pluginWnd, SW_SHOW);
	SetForegroundWindow(g_pluginWnd);
}

// ======================== #40 脚本（W31S 宏） ========================
static HWND g_scriptWnd = NULL;

static void ScriptLogTo(HWND out, const char* s) {
	if (out) {
		int n = GetWindowTextLengthA(out);
		SendMessageA(out, EM_SETSEL, (WPARAM)n, (LPARAM)n);
		SendMessageA(out, EM_REPLACESEL, FALSE, (LPARAM)s);
		SendMessageA(out, EM_REPLACESEL, FALSE, (LPARAM)"\r\n");
	}
	FILE* f = fopen("D:\\win3.1\\SCRIPTS.LOG", "ab");
	if (f) { fprintf(f, "%s\r\n", s); fclose(f); }
}

static void ScriptFillList(HWND hWnd) {
	HWND lb = GetDlgItem(hWnd, 10);
	if (!lb) return;
	SendMessageA(lb, LB_RESETCONTENT, 0, 0);
	CreateDirectoryA("D:\\win3.1\\SCRIPTS", NULL);
	WIN32_FIND_DATAA fd;
	HANDLE h = FindFirstFileA("D:\\win3.1\\SCRIPTS\\*.W31S", &fd);
	if (h == INVALID_HANDLE_VALUE) {
		SendMessageA(lb, LB_ADDSTRING, 0, (LPARAM)"（D:\\win3.1\\SCRIPTS 里没有 .W31S 脚本）");
		return;
	}
	do {
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
		SendMessageA(lb, LB_ADDSTRING, 0, (LPARAM)fd.cFileName);
	} while (FindNextFileA(h, &fd));
	FindClose(h);
}

static void ScriptTrim(char* s) {
	char* p = s;
	while (*p == ' ' || *p == '\t') p++;
	if (p != s) memmove(s, p, strlen(p) + 1);
	int n = (int)strlen(s);
	while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r' || s[n - 1] == '\n')) s[--n] = 0;
}

// 找标题里含关键字的可见窗口并关掉
struct CloseByTitleCtx { const char* kw; int closed; };
static BOOL CALLBACK ScriptCloseEnum(HWND h, LPARAM lp) {
	CloseByTitleCtx* c = (CloseByTitleCtx*)lp;
	if (!IsWindowVisible(h)) return TRUE;
	char t[256];
	GetWindowTextA(h, t, sizeof(t));
	if (t[0] && strstr(t, c->kw)) { PostMessageA(h, WM_CLOSE, 0, 0); c->closed++; }
	return TRUE;
}

// 变量替换：把 arg 里的 $名字 换成变量值
static std::string ScriptExpand(const std::string& in, std::map<std::string, std::string>& vars) {
	std::string out;
	for (size_t i = 0; i < in.size();) {
		if (in[i] == '$' && i + 1 < in.size() &&
			(isalnum((unsigned char)in[i + 1]) || in[i + 1] == '_')) {
			size_t j = i + 1;
			while (j < in.size() && (isalnum((unsigned char)in[j]) || in[j] == '_')) j++;
			std::string name = in.substr(i + 1, j - i - 1);
			std::map<std::string, std::string>::iterator it = vars.find(name);
			out += (it == vars.end()) ? std::string("") : it->second;
			i = j;
		} else {
			out += in[i++];
		}
	}
	return out;
}
// "IF A == B" / "IF A != B" / "IF EXIST 路径" / "IF NOT EXIST 路径"
static bool ScriptEvalIf(const std::string& cond, std::map<std::string, std::string>& vars) {
	std::string c = ScriptExpand(cond, vars);
	if (!strnicmp(c.c_str(), "EXIST ", 6)) return GetFileAttributesA(c.c_str() + 6) != INVALID_FILE_ATTRIBUTES;
	if (!strnicmp(c.c_str(), "NOT EXIST ", 10)) return GetFileAttributesA(c.c_str() + 10) == INVALID_FILE_ATTRIBUTES;
	auto trim = [](std::string& s) {
		while (!s.empty() && isspace((unsigned char)s[0])) s.erase(0, 1);
		while (!s.empty() && isspace((unsigned char)s[s.size() - 1])) s.erase(s.size() - 1);
	};
	size_t eq = c.find("==");
	if (eq != std::string::npos) {
		std::string a = c.substr(0, eq), b = c.substr(eq + 2);
		trim(a); trim(b);
		return a == b;
	}
	size_t ne = c.find("!=");
	if (ne != std::string::npos) {
		std::string a = c.substr(0, ne), b = c.substr(ne + 2);
		trim(a); trim(b);
		return a != b;
	}
	trim(c);
	return !c.empty() && c != "0" && c != "false";
}

// 带变量 / 条件 / 循环 / 跳转的脚本解释器
static int ScriptRunFile(HWND out, const char* path) {
	FILE* f = fopen(path, "rb");
	if (!f) { ScriptLogTo(out, "打不开脚本文件"); return 0; }
	std::vector<std::string> lines;
	char raw[1024];
	while (fgets(raw, sizeof(raw), f)) {
		ScriptTrim(raw);
		lines.push_back(raw);
	}
	fclose(f);

	std::map<std::string, std::string> vars;
	std::map<std::string, int> labels;
	std::vector<std::pair<int, int>> loops;   // (回到哪一行, 还剩几次)
	for (size_t i = 0; i < lines.size(); i++) {
		const char* s = lines[i].c_str();
		if (s[0] == ':' && s[1]) { labels[s + 1] = (int)i; continue; }
		if (!strnicmp(s, "LABEL ", 6)) { labels[s + 6] = (int)i; }
	}

	char head[512];
	sprintf(head, "=== 运行 %s（%d 行）===", strrchr(path, '\\') ? strrchr(path, '\\') + 1 : path, (int)lines.size());
	ScriptLogTo(out, head);

	int ok = 0, bad = 0;
	int pc = 0, guard = 0;
	while (pc >= 0 && pc < (int)lines.size()) {
		if (++guard > 20000) {   // 防死循环
			ScriptLogTo(out, "！循环次数过多，脚本强制停止（上限 20000 步）");
			bad++;
			break;
		}
		std::string line = lines[pc];
		int cur = pc;
		pc++;
		if (line.empty() || line[0] == ';' || line[0] == '#' || line[0] == ':') continue;
		char buf[1024];
		strncpy(buf, line.c_str(), sizeof(buf) - 1);
		buf[sizeof(buf) - 1] = 0;
		char cmd[32] = "", arg[900] = "";
		char* sp = strchr(buf, ' ');
		if (sp) { *sp = 0; strcpy(cmd, buf); strcpy(arg, sp + 1); ScriptTrim(arg); }
		else strcpy(cmd, buf);
		for (char* q = cmd; *q; q++) *q = (char)toupper((unsigned char)*q);

		char outbuf[1200];
		sprintf(outbuf, "[%d] %s", cur + 1, cmd);

		if (!strcmp(cmd, "SET")) {
			char name[64] = "", val[768] = "";
			sscanf(arg, "%63s", name);
			const char* rest = strchr(arg, ' ');
			if (rest) { strcpy(val, rest + 1); ScriptTrim(val); }
			vars[name] = ScriptExpand(val, vars);
			sprintf(outbuf, "[%d] SET %s = %s", cur + 1, name, vars[name].c_str());
			ok++;
		} else if (!strcmp(cmd, "ADD")) {
			char name[64] = "";
			int delta = 0;
			sscanf(arg, "%63s %d", name, &delta);
			int v = atoi(vars[name].c_str()) + delta;
			char nb[32];
			sprintf(nb, "%d", v);
			vars[name] = nb;
			sprintf(outbuf, "[%d] ADD %s -> %d", cur + 1, name, v);
			ok++;
		} else if (!strcmp(cmd, "IF")) {
			if (!ScriptEvalIf(arg, vars)) {
				// 跳到同层的 ELSE / ENDIF
				int depth = 0;
				int j = pc;
				for (; j < (int)lines.size(); j++) {
					const char* s2 = lines[j].c_str();
					if (!strnicmp(s2, "IF ", 3)) depth++;
					else if (!strnicmp(s2, "ENDIF", 5)) {
						if (depth == 0) { j++; break; }
						depth--;
					} else if (!strnicmp(s2, "ELSE", 4) && depth == 0) { j++; break; }
				}
				pc = j;
				sprintf(outbuf, "[%d] IF %s -> 否，跳到第 %d 行", cur + 1, arg, pc + 1);
				ok++;
			} else {
				sprintf(outbuf, "[%d] IF %s -> 是", cur + 1, arg);
				ok++;
			}
		} else if (!strcmp(cmd, "ELSE")) {
			// 走到 ELSE 说明上面的分支执行过了，跳到 ENDIF 之后
			int depth = 0;
			int j = pc;
			for (; j < (int)lines.size(); j++) {
				const char* s2 = lines[j].c_str();
				if (!strnicmp(s2, "IF ", 3)) depth++;
				else if (!strnicmp(s2, "ENDIF", 5)) {
					if (depth == 0) { j++; break; }
					depth--;
				}
			}
			pc = j;
			sprintf(outbuf, "[%d] ELSE -> 跳到第 %d 行", cur + 1, pc + 1);
			ok++;
		} else if (!strcmp(cmd, "ENDIF")) {
			sprintf(outbuf, "[%d] ENDIF", cur + 1);
			ok++;
		} else if (!strcmp(cmd, "LOOP")) {
			int n = atoi(ScriptExpand(arg, vars).c_str());
			if (n < 1) n = 1;
			if (n > 1000) n = 1000;
			loops.push_back(std::make_pair(pc, n));
			sprintf(outbuf, "[%d] LOOP %d 次", cur + 1, n);
			ok++;
		} else if (!strcmp(cmd, "ENDLOOP")) {
			if (loops.empty()) {
				sprintf(outbuf, "[%d] ENDLOOP 没有配对的 LOOP", cur + 1);
				bad++;
			} else {
				if (--loops.back().second > 0) pc = loops.back().first;
				else loops.pop_back();
				sprintf(outbuf, "[%d] ENDLOOP（还剩 %d 轮）", cur + 1,
						loops.empty() ? 0 : loops.back().second);
				ok++;
			}
		} else if (!strcmp(cmd, "GOTO")) {
			std::string lb = ScriptExpand(arg, vars);
			std::map<std::string, int>::iterator it = labels.find(lb);
			if (it == labels.end()) {
				sprintf(outbuf, "[%d] GOTO %s -> 找不到标签", cur + 1, lb.c_str());
				bad++;
			} else {
				pc = it->second + 1;
				sprintf(outbuf, "[%d] GOTO %s -> 第 %d 行", cur + 1, lb.c_str(), pc);
				ok++;
			}
		} else if (!strcmp(cmd, "LABEL")) {
			sprintf(outbuf, "[%d] LABEL %s", cur + 1, arg);
			ok++;
		} else if (!strcmp(cmd, "OPEN")) {
			std::string target = ScriptExpand(arg, vars);
			bool hit = false;
			for (int i = 0; i < g_pmBuiltinCount && !hit; i++) {
				if (target != g_pmBuiltins[i].name) continue;
				hit = true;
				if (g_pmBuiltins[i].appType >= 0) CreateApplication(g_pmBuiltins[i].appType, g_hDesktop, 60, 60, 0, 0);
				else PostMessageA(g_hDesktop, WM_COMMAND, g_pmBuiltins[i].cmd, 0);
			}
			if (!hit) {
				for (size_t i = 0; i < g_pmGroups.size() && !hit; i++)
					for (size_t k = 0; k < g_pmGroups[i].items.size() && !hit; k++) {
						if (g_pmGroups[i].items[k].name != target) continue;
						hit = true;
						int saved = g_pmActive;
						g_pmActive = (int)i;
						PMLaunchItem((int)k);
						g_pmActive = saved;
					}
			}
			sprintf(outbuf, "[%d] OPEN %s -> %s", cur + 1, target.c_str(), hit ? "已启动" : "没找到同名程序项");
			if (hit) ok++; else bad++;
		} else if (!strcmp(cmd, "CLOSE")) {
			std::string kw = ScriptExpand(arg, vars);
			CloseByTitleCtx c = { kw.c_str(), 0 };
			EnumWindows(ScriptCloseEnum, (LPARAM)&c);
			sprintf(outbuf, "[%d] CLOSE %s -> 关了 %d 个窗口", cur + 1, kw.c_str(), c.closed);
			ok++;
		} else if (!strcmp(cmd, "MSG")) {
			std::string t = ScriptExpand(arg, vars);
			MessageBoxA(g_hDesktop, t.c_str(), "脚本提示", MB_OK | MB_ICONINFORMATION);
			sprintf(outbuf, "[%d] MSG 已弹出", cur + 1);
			ok++;
		} else if (!strcmp(cmd, "TOAST")) {
			std::string t = ScriptExpand(arg, vars);
			ShowToast(t.c_str(), 3000);
			sprintf(outbuf, "[%d] TOAST %s", cur + 1, t.c_str());
			ok++;
		} else if (!strcmp(cmd, "WAIT")) {
			int ms = atoi(ScriptExpand(arg, vars).c_str());
			if (ms < 0) ms = 0;
			if (ms > 10000) ms = 10000;
			Sleep(ms);
			sprintf(outbuf, "[%d] WAIT %d ms", cur + 1, ms);
			ok++;
		} else if (!strcmp(cmd, "CAPTURE")) {
			CaptureDesktopShot();
			Sleep(200);
			sprintf(outbuf, "[%d] CAPTURE -> D:\\win3.1\\SCREEN", cur + 1);
			ok++;
		} else if (!strcmp(cmd, "SHARE")) {
			std::string a2 = ScriptExpand(arg, vars);
			bool on = (a2[0] == '1' || toupper((unsigned char)a2[0]) == 'O' || toupper((unsigned char)a2[0]) == 'Y');
			PostMessageA(g_hDesktop, WM_COMMAND, on ? 4001 : 4002, 0);
			sprintf(outbuf, "[%d] SHARE %s", cur + 1, on ? "开" : "关");
			ok++;
		} else if (!strcmp(cmd, "LANG")) {
			std::string a2 = ScriptExpand(arg, vars);
			int code = 320;
			if (toupper((unsigned char)a2[0]) == 'E') code = 321;
			else if (a2[0] == 'j' || a2[0] == 'J') code = 322;
			PostMessageA(g_hDesktop, WM_COMMAND, code, 0);
			sprintf(outbuf, "[%d] LANG %s", cur + 1, a2.c_str());
			ok++;
		} else if (!strcmp(cmd, "THEME")) {
			std::string a2 = ScriptExpand(arg, vars);
			ThemeApply(a2.c_str(), true);
			sprintf(outbuf, "[%d] THEME %s", cur + 1, a2.c_str());
			ok++;
		} else if (!strcmp(cmd, "RUN")) {
			std::string a2 = ScriptExpand(arg, vars);
			ShellExecuteA(g_hDesktop, "open", a2.c_str(), NULL, NULL, SW_SHOWNORMAL);
			sprintf(outbuf, "[%d] RUN %s", cur + 1, a2.c_str());
			ok++;
		} else if (!strcmp(cmd, "INI")) {
			char sec[128] = "", key[128] = "", val[512] = "";
			char* sp2 = strchr(arg, ' ');
			if (sp2) { *sp2 = 0; strcpy(sec, arg); strcpy(key, sp2 + 1); }
			else strcpy(sec, arg);
			IniGetStr(sec, key, "", val, sizeof(val));
			sprintf(outbuf, "[%d] INI [%s] %s = %s", cur + 1, sec, key, val);
			ok++;
		} else if (!strcmp(cmd, "LOG")) {
			std::string t = ScriptExpand(arg, vars);
			sprintf(outbuf, "[%d] %s", cur + 1, t.c_str());
			ok++;
		} else {
			sprintf(outbuf, "[%d] 未知命令：%s", cur + 1, cmd);
			bad++;
		}
		ScriptLogTo(out, outbuf);
	}
	char sum[200];
	sprintf(sum, "=== 结束：成功 %d 步，失败/未知 %d 步 ===", ok, bad);
	ScriptLogTo(out, sum);
	return ok;
}

static LRESULT CALLBACK ScriptProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE: {
			CreateWindowA("STATIC", "脚本目录：D:\\win3.1\\SCRIPTS\\*.W31S　命令：OPEN/CLOSE/MSG/TOAST/WAIT/CAPTURE/SHARE/LANG/THEME/RUN/INI/LOG",
						  WS_CHILD | WS_VISIBLE, 10, 8, 640, 20, hWnd, (HMENU)11, g_hInst, NULL);
			HWND lb = CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", "",
									  WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY,
									  10, 30, 250, 300, hWnd, (HMENU)10, g_hInst, NULL);
			SendMessageA(lb, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			HWND ed = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
									  WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY |
									  WS_VSCROLL | ES_AUTOVSCROLL,
									  270, 30, 380, 300, hWnd, (HMENU)12, g_hInst, NULL);
			SendMessageA(ed, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			CreateWindowA("BUTTON", "运行选中脚本", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
						  10, 340, 120, 30, hWnd, (HMENU)1, g_hInst, NULL);
			CreateWindowA("BUTTON", "刷新列表", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
						  140, 340, 100, 30, hWnd, (HMENU)2, g_hInst, NULL);
			CreateWindowA("BUTTON", "打开脚本目录", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
						  250, 340, 120, 30, hWnd, (HMENU)3, g_hInst, NULL);
			CreateWindowA("BUTTON", "关闭", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
						  530, 340, 120, 30, hWnd, (HMENU)4, g_hInst, NULL);
			for (int id = 1; id <= 4; id++)
				SendMessageA(GetDlgItem(hWnd, id), WM_SETFONT,
							 (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			SendMessageA(GetDlgItem(hWnd, 11), WM_SETFONT,
						 (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
			ScriptFillList(hWnd);
			g_scriptWnd = hWnd;
			break;
		}
		case WM_COMMAND: {
			int id = LOWORD(wParam);
			if (id == 2) { ScriptFillList(hWnd); return 0; }
			if (id == 3) { ShellExecuteA(hWnd, "open", "D:\\win3.1\\SCRIPTS", NULL, NULL, SW_SHOWNORMAL); return 0; }
			if (id == 4) { DestroyWindow(hWnd); return 0; }
			if (id == 1 || (id == 10 && HIWORD(wParam) == LBN_DBLCLK)) {
				HWND lb = GetDlgItem(hWnd, 10);
				int sel = (int)SendMessageA(lb, LB_GETCURSEL, 0, 0);
				if (sel == LB_ERR) { MessageBoxA(hWnd, "先选一个脚本。", "脚本", MB_OK | MB_ICONINFORMATION); return 0; }
				char name[256] = "";
				SendMessageA(lb, LB_GETTEXT, sel, (LPARAM)name);
				if (!strstr(name, ".W31S")) return 0;
				char full[MAX_PATH];
				sprintf(full, "D:\\win3.1\\SCRIPTS\\%s", name);
				ScriptRunFile(GetDlgItem(hWnd, 12), full);
				return 0;
			}
			break;
		}
		case WM_CLOSE:
			DestroyWindow(hWnd);
			return 0;
		case WM_DESTROY:
			g_scriptWnd = NULL;
			return 0;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}

void OpenScriptWindow(HWND owner) {
	if (IsWindow(g_scriptWnd)) { ShowWindow(g_scriptWnd, SW_SHOW); SetForegroundWindow(g_scriptWnd); return; }
	WNDCLASSA wc;
	if (!GetClassInfoA(g_hInst, "Win31Script", &wc)) {
		ZeroMemory(&wc, sizeof(wc));
		wc.lpfnWndProc = ScriptProc;
		wc.hInstance = g_hInst;
		wc.hCursor = LoadCursor(NULL, IDC_ARROW);
		wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
		wc.lpszClassName = "Win31Script";
		RegisterClassA(&wc);
	}
	int ox = 70, oy = 50;
	RECT dr;
	if (g_hDesktop) {
		GetWindowRect(g_hDesktop, &dr);
		if (dr.left > -1000 && dr.right > dr.left + 200) { ox = dr.left + 70; oy = dr.top + 50; }
	}
	g_scriptWnd = CreateWindowExA(WS_EX_DLGMODALFRAME, "Win31Script", "脚本播放器（W31S）",
								  WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
								  ox, oy, 680, 420,
								  g_hDesktop, NULL, g_hInst, NULL);
	if (!g_scriptWnd) return;
	ShowWindow(g_scriptWnd, SW_SHOW);
	SetForegroundWindow(g_scriptWnd);
}

// ============================================================================
// part08.inc
// ============================================================================
// #22 真·字体族：直接读 TTF/OTF/TTC 的 name 表拿族名与字重，.FON 位图字体读不了就算了
static unsigned TtfBE16(const unsigned char* p) { return ((unsigned)p[0] << 8) | p[1];
 }
static unsigned TtfBE32(const unsigned char* p) {
	return ((unsigned)p[0] << 24) | ((unsigned)p[1] << 16) | ((unsigned)p[2] << 8) | p[3];
}
static std::string TtfGetName(const unsigned char* base, size_t total, size_t nameOff, size_t nameLen, int wantId) {
	if (nameOff + 6 > total) return "";
	const unsigned char* t = base + nameOff;
	int count = (int)TtfBE16(t + 2), strOff = (int)TtfBE16(t + 4);
	std::string best;
	int bestScore = -1;
	for (int i = 0;
 i < count;
 i++) {
		size_t recOff = nameOff + 6 + (size_t)i * 12;

	if (recOff + 12 > total) break;

	const unsigned char* rec = base + recOff;

	int pid = (int)TtfBE16(rec), lid = (int)TtfBE16(rec + 4), nid = (int)TtfBE16(rec + 6);

	int len = (int)TtfBE16(rec + 8), off = (int)TtfBE16(rec + 10);

	if (nid != wantId || len <= 0) continue;

	size_t sOff = nameOff + strOff + (size_t)off;

	if (sOff + len > total) continue;

	int score = 0;

	if (pid == 3 && lid == 0x409) score = 100;

	else if (pid == 3 && (lid == 0x804 || lid == 0x404)) score = 90;

	else if (pid == 1 && lid == 0) score = 80;

	else if (pid == 3) score = 60;

	if (score <= bestScore) continue;

	const unsigned char* s = base + sOff;

	std::string v;

	if (pid == 3 || pid == 0) {

	std::wstring w;

		for (int k = 0;
 k + 1 < len;
 k += 2) w.push_back((wchar_t)((s[k] << 8) | s[k + 1]));

		char gb[512] = "";

		WideCharToMultiByte(CP_ACP, 0, w.c_str(), (int)w.size(), gb, sizeof(gb) - 1, NULL, NULL);

		v = gb;

	}
 else {

	v.assign((const char*)s, len);

	}

	best = v;

	bestScore = score;
	}
	return best;
}
// 解析一个 sfnt（TTF/OTF）的族名/字重// 注意：TTC 里每个 face 的表偏移是相对「文件开头」的，所以 base 必须是文件起点，faceOff 才是 face 起点
static bool TtfParseFaceAt(const unsigned char* base, size_t total, size_t faceOff,

		   std::string& fam, std::string& sty) {
	if (faceOff + 12 > total) return false;
	const unsigned char* p = base + faceOff;
	unsigned ver = TtfBE32(p);
	if (ver != 0x00010000 && ver != 0x74727565 && ver != 0x4F54544F) return false;
	int numTables = (int)TtfBE16(p + 4);
	for (int i = 0;
 i < numTables;
 i++) {
		size_t recOff = faceOff + 12 + (size_t)i * 16;

	if (recOff + 16 > total) break;

	const unsigned char* rec = base + recOff;

	if (memcmp(rec, "name", 4) != 0) continue;

	size_t off = TtfBE32(rec + 8), len = TtfBE32(rec + 12);

	if (off + len > total) return false;

	fam = TtfGetName(base, total, off, len, 1);

	sty = TtfGetName(base, total, off, len, 2);

	if (fam.empty()) fam = TtfGetName(base, total, off, len, 4);

	return !fam.empty();
	}
	return false;
}
// 读一个字体文件，返回若干 (族名, 字重)，TTC 会有多组
static void TtfReadFamilies(const char* path, std::vector<std::pair<std::string, std::string>>& out) {
	FILE* f = fopen(path, "rb");
	if (!f) return;
	fseek(f, 0, SEEK_END);
	long sz = ftell(f);
	fseek(f, 0, SEEK_SET);
	if (sz <= 0 || sz > 64L * 1024 * 1024) { fclose(f);
 return;
 }
	std::vector<unsigned char> buf((size_t)sz);
	size_t rd = fread(buf.data(), 1, (size_t)sz, f);
	fclose(f);
	if (rd != (size_t)sz || sz < 16) return;
	std::string fam, sty;
	if (memcmp(buf.data(), "ttcf", 4) == 0) {
		unsigned nf = TtfBE32(buf.data() + 8);

	if (nf > 64) nf = 64;

	for (unsigned i = 0;
 i < nf;
 i++) {

	if (12 + (size_t)i * 4 + 4 > buf.size()) break;

		size_t off = TtfBE32(buf.data() + 12 + i * 4);

		if (TtfParseFaceAt(buf.data(), buf.size(), off, fam, sty))

		out.push_back(std::make_pair(fam, sty));

	}
	}
 else if (TtfParseFaceAt(buf.data(), buf.size(), 0, fam, sty)) {
		out.push_back(std::make_pair(fam, sty));
	}
}
static void FontMgrRefresh(HWND hWnd) {
	HWND lb = GetDlgItem(hWnd, 10);
	SendMessageA(lb, LB_RESETCONTENT, 0, 0);
	struct FE { std::string fam, sty, file, kind;
 unsigned long size;
 }
;
	std::vector<FE> items;
	WIN32_FIND_DATAA fd;
	HANDLE h = FindFirstFileA("D:\\win3.1\\Fonts\\*", &fd);
	int n = 0;
	if (h != INVALID_HANDLE_VALUE) {
		do {

	if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;

		FE fe;

		fe.file = fd.cFileName;

		fe.size = fd.nFileSizeLow;

		const char* ext = strrchr(fd.cFileName, '.');

		fe.kind = "TrueType/OpenType";

		if (ext && _stricmp(ext, ".fon") == 0) fe.kind = "位图字体 .FON";

		else if (ext && _stricmp(ext, ".ttc") == 0) fe.kind = "字体集合 .TTC";

		if (!ext || _stricmp(ext, ".fon") != 0) {

		char p[MAX_PATH];

	sprintf(p, "D:\\win3.1\\Fonts\\%s", fd.cFileName);

	std::vector<std::pair<std::string, std::string>> fams;

	TtfReadFamilies(p, fams);

	if (!fams.empty()) {

	fe.fam = fams[0].first;

		fe.sty = fams[0].second;

		for (size_t k = 1;
 k < fams.size();
 k++) {

		if (fams[k].first == fe.fam) continue;

	fe.fam += " / ";

	fe.fam += fams[k].first;

		}

	}

		}

		if (fe.fam.empty()) { fe.fam = "（读不出族名：位图字体或不带 name 表）";
 fe.sty = "";
 }

		items.push_back(fe);

		n++;

	}
 while (FindNextFileA(h, &fd));

	FindClose(h);
	}
	// 按族名排序，同族相邻——这就是“分组”
	std::
sort(items.begin(), items.end(), [](const FE& a, const FE& b) {
		int c = _stricmp(a.fam.c_str(), b.fam.c_str());

	if (c != 0) return c < 0;

	return _stricmp(a.file.c_str(), b.file.c_str()) < 0;
	}
);
	char curFam[512] = "";
	for (size_t i = 0;
 i < items.size();
 i++) {
		if (strcmp(curFam, items[i].fam.c_str()) != 0) {

	strcpy(curFam, items[i].fam.c_str());

		char head[600];

		sprintf(head, "── %s ──", curFam);

		SendMessageA(lb, LB_ADDSTRING, 0, (LPARAM)head);

	}

	char line[700];

	if (items[i].sty.empty())

	sprintf(line, "    %-24s  %8lu 字节  %s", items[i].file.c_str(), items[i].size, items[i].kind.c_str());

	else

	sprintf(line, "    %-24s  %8lu 字节  %s  [%s]", items[i].file.c_str(), items[i].size,

	items[i].kind.c_str(), items[i].sty.c_str());

	SendMessageA(lb, LB_ADDSTRING, 0, (LPARAM)line);
	}
	int famCount = 0;
	for (size_t i = 0;
 i < items.size();
 i++)
		if (i == 0 || strcmp(items[i].fam.c_str(), items[i - 1].fam.c_str()) != 0) famCount++;
	char st[300];
	sprintf(st, "已安装字体文件 %d 个 / %d 个族（目录 D:\\win3.1\\Fonts，仅注册给本程序）", n, famCount);
	SetDlgItemTextA(hWnd, 100, st);
	if (n && SendMessageA(lb, LB_GETCURSEL, 0, 0) == LB_ERR) {
		SendMessageA(lb, LB_SETCURSEL, 0, 0);

	SendMessageA(lb, LB_SETSEL, TRUE, 0);
	}
}
static LRESULT CALLBACK FontMgrWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE: {

	CtrlStatic(hWnd, "已安装的字体（按字体族分组，族名/字重直接读字体文件的 name 表）：", 10, 8, 550, 20, 101);

		CreateWindowA("LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | LBS_NOTIFY,

		  10, 32, 520, 190, hWnd, (HMENU)10, g_hInst, NULL);

		SendMessageA(GetDlgItem(hWnd, 10), WM_SETFONT, (WPARAM)GetCachedFont(15, FW_NORMAL, false, "Consolas"), TRUE);

		CtrlStatic(hWnd, "", 10, 230, 520, 22, 100);

		CtrlButton(hWnd, "安装字体文件...", 10, 258, 150, 30, 1);

		CtrlButton(hWnd, "删除选中", 168, 258, 110, 30, 2);

		CtrlButton(hWnd, "刷新", 286, 258, 90, 30, 3);

		CtrlButton(hWnd, "打开字体目录", 386, 258, 110, 30, 4);

		CtrlButton(hWnd, "关闭", 500, 258, 60, 30, 5);

		FontMgrRefresh(hWnd);

		break;

	}

	case WM_COMMAND: {

	int id = LOWORD(wParam);

		if (id == 1) {

		char file[MAX_PATH] = "";

	OPENFILENAME ofn = {}
;

	ofn.lStructSize = sizeof(ofn);

	ofn.hwndOwner = hWnd;

	ofn.lpstrFilter = "字体文件\0*.ttf;*.otf;*.ttc;*.fon\0所有文件\0*.*\0";

	ofn.lpstrFile = file;

	ofn.nMaxFile = MAX_PATH;

	ofn.lpstrTitle = "选择要安装的字体文件";

	ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

	if (GetOpenFileNameA(&ofn)) {

	CreateDirectoryA("D:\\win3.1\\Fonts", NULL);

		const char* name = strrchr(file, '\\');

		name = name ? name + 1 : file;

		char dst[MAX_PATH];

		sprintf(dst, "D:\\win3.1\\Fonts\\%s", name);

		bool existed = GetFileAttributesA(dst) != INVALID_FILE_ATTRIBUTES;

		bool copied = (_stricmp(file, dst) == 0) ? existed : (CopyFileA(file, dst, FALSE) != 0);

		if (!copied) {

		MessageBoxA(hWnd, "复制字体文件到 D:\\win3.1\\Fonts 失败", "字体安装", MB_OK | MB_ICONERROR);

	break;

		}

		int added = AddFontResourceExA(dst, FR_PRIVATE, 0);

		SendMessageTimeoutA(HWND_BROADCAST, WM_FONTCHANGE, 0, 0, SMTO_ABORTIFHUNG, 2000, NULL);

		FontLog("INSTALL %s -> %s added=%d", file, dst, added);

		FontMgrRefresh(hWnd);

		char st[400];

		sprintf(st, "已安装 %s（注册字形 %d 个）", name, added);

		SetDlgItemTextA(hWnd, 100, st);

	}

		}
 else if (id == 2) {

		int sel = (int)SendMessageA(GetDlgItem(hWnd, 10), LB_GETCURSEL, 0, 0);

	char line[400] = "";

	if (sel != LB_ERR) SendMessageA(GetDlgItem(hWnd, 10), LB_GETTEXT, sel, (LPARAM)line);

	if (strstr(line, "──")) {

	MessageBoxA(hWnd, "这是一个字体族的分组标题，不能删除。选下面那一行文件。", "字体安装", MB_OK | MB_ICONINFORMATION);

		break;

	}

	if (line[0]) {

	char name[260] = "";

		sscanf(line, "%259s", name);

		char dst[MAX_PATH];

		sprintf(dst, "D:\\win3.1\\Fonts\\%s", name);

		int rm = RemoveFontResourceExA(dst, FR_PRIVATE, 0);

		DeleteFileA(dst);

		SendMessageTimeoutA(HWND_BROADCAST, WM_FONTCHANGE, 0, 0, SMTO_ABORTIFHUNG, 2000, NULL);

		FontLog("REMOVE %s removed=%d deleted=%d", dst, rm, 1);

		FontMgrRefresh(hWnd);

		char st[400];

		sprintf(st, "已删除 %s（卸载 %d 个字形）", name, rm);

		SetDlgItemTextA(hWnd, 100, st);

	}

		}
 else if (id == 3) {

		FontMgrRefresh(hWnd);

		}
 else if (id == 4) {

		ShellExecuteA(hWnd, "open", "D:\\win3.1\\Fonts", NULL, NULL, SW_SHOWNORMAL);

		}
 else if (id == 5) {

		DestroyWindow(hWnd);

		}

		break;

	}

	case WM_DESTROY:

	for (auto it = g_appWindows.begin();
 it != g_appWindows.end();
 ++it)

		if (*it == hWnd) { g_appWindows.erase(it);
 break;
 }

		break;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}
static void FontMgrOpen(void) {
	HWND prev = FindWindowA("Win31FontMgr", NULL);
	if (prev) { ShowWindow(prev, SW_RESTORE);
 SetForegroundWindow(prev);
 return;
 }
	CreateWin31Tool("Win31FontMgr", "字体安装 / 删除 - FONTS.CPL", 580, 310,

	FontMgrWndProc, 0, false);
}
// ======================== 11. Dr.Watson 崩溃报告 ========================// SetUnhandledExceptionFilter + CONTEXT 快照 + 栈扫描，报告写 D:\win3.1\DRWATSON.LOGstatic
void DrBuildReport(EXCEPTION_POINTERS* ep, std::string& out) {
	char line[512];
	SYSTEMTIME st;
	Win31Now(&st);
	sprintf(line, "Dr.Watson 崩溃报告\r\n时间：%04d-%02d-%02d %02d:%02d:%02d\r\n",

	st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
	out += line;
	if (!ep || !ep->ExceptionRecord || !ep->ContextRecord) {
		out += "（没有异常记录）\r\n";

	return;
	}
	EXCEPTION_RECORD* er = ep->ExceptionRecord;
	CONTEXT* ctx = ep->ContextRecord;
	sprintf(line, "异常代码：0x%08lX  异常地址：0x%p  异常标志：0x%08lX\r\n",

	(unsigned long)er->ExceptionCode, er->ExceptionAddress, (unsigned long)er->ExceptionFlags);
	out += line;
	const char* codeName = "未知";
	switch (er->ExceptionCode) {
		case EXCEPTION_ACCESS_VIOLATION: codeName = "EXCEPTION_ACCESS_VIOLATION（访问违例）";
 break;

	case EXCEPTION_INT_DIVIDE_BY_ZERO: codeName = "EXCEPTION_INT_DIVIDE_BY_ZERO（整数除零）";
 break;

	case EXCEPTION_STACK_OVERFLOW: codeName = "EXCEPTION_STACK_OVERFLOW（栈溢出）";
 break;

	case EXCEPTION_ILLEGAL_INSTRUCTION: codeName = "EXCEPTION_ILLEGAL_INSTRUCTION（非法指令）";
 break;

	case EXCEPTION_PRIV_INSTRUCTION: codeName = "EXCEPTION_PRIV_INSTRUCTION（特权指令）";
 break;

	case EXCEPTION_BREAKPOINT: codeName = "EXCEPTION_BREAKPOINT（断点）";
 break;
	}
	sprintf(line, "含义：%s\r\n", codeName);
	out += line;
	if (er->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && er->NumberParameters >= 2) {
		sprintf(line, "访问类型：%s  访问地址：0x%p\r\n",

		er->ExceptionInformation[0] == 0 ? "读取" :

		(er->ExceptionInformation[0] == 1 ? "写入" : "执行"),

		(void*)er->ExceptionInformation[1]);

	out += line;
	}
	out += "\r\n寄存器快照（CONTEXT，x64）：\r\n";
	sprintf(line, "  RAX=%016llX  RBX=%016llX\r\n",

	(unsigned long long)ctx->Rax, (unsigned long long)ctx->Rbx);
	out += line;
	sprintf(line, "  RCX=%016llX  RDX=%016llX\r\n",

	(unsigned long long)ctx->Rcx, (unsigned long long)ctx->Rdx);
	out += line;
	sprintf(line, "  RSI=%016llX  RDI=%016llX\r\n",

	(unsigned long long)ctx->Rsi, (unsigned long long)ctx->Rdi);
	out += line;
	sprintf(line, "  RBP=%016llX  RSP=%016llX\r\n",

	(unsigned long long)ctx->Rbp, (unsigned long long)ctx->Rsp);
	out += line;
	sprintf(line, "  RIP=%016llX  EFLAGS=%08lX\r\n",

	(unsigned long long)ctx->Rip, (unsigned long)ctx->EFlags);
	out += line;
	sprintf(line, "  CS=%04lX DS=%04lX ES=%04lX SS=%04lX FS=%04lX GS=%04lX\r\n",

	(unsigned long)ctx->SegCs, (unsigned long)ctx->SegDs, (unsigned long)ctx->SegEs,

	(unsigned long)ctx->SegSs, (unsigned long)ctx->SegFs, (unsigned long)ctx->SegGs);
	out += line;
	// 栈扫描：把落在本模块映像范围内的返回地址挑出来，当作调用栈线索

HMODULE base = GetModuleHandleA(NULL);
	DWORD imgSize = 0;
	if (base) {
		PIMAGE_DOS_HEADER dos = (PIMAGE_DOS_HEADER)base;

	if (dos->e_magic == IMAGE_DOS_SIGNATURE) {

	PIMAGE_NT_HEADERS nt = (PIMAGE_NT_HEADERS)((BYTE*)base + dos->e_lfanew);

		if (nt->Signature == IMAGE_NT_SIGNATURE) imgSize = nt->OptionalHeader.SizeOfImage;

	}
	}
	out += "\r\n栈扫描（疑似返回地址）：\r\n";
	int frames = 0;
	unsigned long long baseAddr = (unsigned long long)(ULONG_PTR)base;
	unsigned long long* sp = (unsigned long long*)(ULONG_PTR)ctx->Rsp;
	for (int i = 0;
 i < 1024 && frames < 24;
 i++) {
		if (IsBadReadPtr(sp + i, sizeof(unsigned long long))) break;

	unsigned long long v = sp[i];

	if (base && v >= baseAddr && v < baseAddr + imgSize) {

	sprintf(line, "  #%02d 栈+%04d = %016llX  （本程序映像 +0x%llX）\r\n",

	frames + 1, i * 8, v, v - baseAddr);

		out += line;

		frames++;

	}
	}
	if (frames == 0) out += "  （栈里没有找到落在本模块的可信返回地址）\r\n";
	sprintf(line, "\r\n模块基址：0x%p  映像大小：0x%lX\r\n进程 ID：%lu\r\n",

	(void*)base, (unsigned long)imgSize, GetCurrentProcessId());
	out += line;
	out += "\r\n（报告结束）\r\n";
}
static std::string g_dwWindowText;
static LRESULT CALLBACK DrWatsonWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE: {

	CtrlStatic(hWnd, "Dr.Watson —— 未处理异常记录（D:\\win3.1\\DRWATSON.LOG）", 10, 8, 560, 20, 101);

		CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_MULTILINE | ES_READONLY |

		  WS_VSCROLL | WS_HSCROLL | ES_AUTOVSCROLL,

		  10, 32, 620, 330, hWnd, (HMENU)10, g_hInst, NULL);

		SendMessageA(GetDlgItem(hWnd, 10), WM_SETFONT,

		 (WPARAM)GetCachedFont(14, FW_NORMAL, false, "Consolas"), TRUE);

		CtrlButton(hWnd, "刷新报告", 10, 372, 120, 30, 1);

		CtrlButton(hWnd, "模拟一次未处理异常", 138, 372, 190, 30, 2);

		CtrlButton(hWnd, "清空日志", 336, 372, 100, 30, 3);

		CtrlButton(hWnd, "关闭", 580, 372, 50, 30, 5);

		if (!g_dwWindowText.empty()) {

		SetDlgItemTextA(hWnd, 10, g_dwWindowText.c_str());

	g_dwWindowText.clear();

		}
 else {

		std::string log = ReadTextFileAuto("D:\\win3.1\\DRWATSON.LOG");

	if (log.empty()) log = "还没有崩溃记录。点「模拟一次未处理异常」可以现场验证这套机制。";

	SetDlgItemTextA(hWnd, 10, log.c_str());

		}

		break;

	}

	case WM_COMMAND: {

	int id = LOWORD(wParam);

		if (id == 1) {

		std::string log = ReadTextFileAuto("D:\\win3.1\\DRWATSON.LOG");

	if (log.empty()) log = "还没有崩溃记录。";

	SetDlgItemTextA(hWnd, 10, log.c_str());

		}
 else if (id == 2) {

		// 真的抛一个未处理异常，走 SetUnhandledExceptionFilter 那条路

SetFocus(hWnd);

	RaiseException(0xE0000001, 0, 0, NULL);

		}
 else if (id == 3) {

		FILE* f = fopen("D:\\win3.1\\DRWATSON.LOG", "wb");

	if (f) fclose(f);

	SetDlgItemTextA(hWnd, 10, "日志已清空。");

		}
 else if (id == 5) {

		DestroyWindow(hWnd);

		}

		break;

	}

	case WM_DESTROY:

	for (auto it = g_appWindows.begin();
 it != g_appWindows.end();
 ++it)

		if (*it == hWnd) { g_appWindows.erase(it);
 break;
 }

		break;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}
static LONG WINAPI DrWatsonFilter(EXCEPTION_POINTERS* ep) {
	std::string rep;
	DrBuildReport(ep, rep);
	// 追加写日志（保留历史崩溃）
	FILE* f =
fopen("D:\\win3.1\\DRWATSON.LOG", "ab");
	if (f) {
		fwrite(rep.c_str(), 1, rep.size(), f);

	fwrite("\r\n============================================\r\n\r\n", 1, 46, f);

	fclose(f);
	}
	// 现场弹一个 Win3.1 风格窗口看报告，4 秒后进程退出
	g_dwWindowText = rep;

HWND w = CreateWin31Tool("Win31DrWatson", "Dr.Watson - 程序遇到未处理异常", 650, 440,

	 DrWatsonWndProc, 0, false);
	if (w) {
		DWORD start = GetTickCount();

	MSG m;

	while (GetTickCount() - start < 4000) {

	while (PeekMessageA(&m, NULL, 0, 0, PM_REMOVE)) {

		TranslateMessage(&m);

	DispatchMessageA(&m);

		}

		Sleep(10);

	}
	}
	TerminateProcess(GetCurrentProcess(), 2);
	return EXCEPTION_EXECUTE_HANDLER;
}
static void DrWatsonOpen(void) {
	HWND prev = FindWindowA("Win31DrWatson", NULL);
	if (prev) { ShowWindow(prev, SW_RESTORE);
 SetForegroundWindow(prev);
 return;
 }
	CreateWin31Tool("Win31DrWatson", "Dr.Watson - 崩溃记录", 650, 440,

	DrWatsonWndProc, 0, false);
}
// ======================== 15. 系统监视器（CPU / 内存 / 磁盘 三条 30 秒滚动曲线） ========================
#define SYSMON_SAMPLES 60
          // 500ms 一个点 → 30 秒
struct SysMonState {
	int cpu[SYSMON_SAMPLES];
	int mem[SYSMON_SAMPLES];
	int dsk[SYSMON_SAMPLES];
	int count;
                     // 已填充点数

bool showCpu, showMem, showDsk;
	bool paused;
	unsigned long long prevIdle, prevKernel, prevUser;
	int curCpu, curMem, curDsk;
}
;
static SysMonState* SmOf(HWND h) {
	return (SysMonState*)GetWindowLongPtrA(h, GWLP_USERDATA);
}
static int SmDiskUsedPercent(void) {
	ULARGE_INTEGER avail, total, freeb;
	if (!GetDiskFreeSpaceExA("D:\\", &avail, &total, &freeb)) return 0;
	if (total.QuadPart == 0) return 0;
	double used = (double)(total.QuadPart - freeb.QuadPart) / (double)total.QuadPart;
	int p = (int)(used * 100.0);
	return p < 0 ? 0 : (p > 100 ? 100 : p);
}
static void SmSample(HWND hWnd) {
	SysMonState* S = SmOf(hWnd);
	if (!S) return;
	// CPU：GetSystemTimes 差值
	FILETIME idle, kern, user;
	if (
GetSystemTimes(&idle, &kern, &user)) {
		unsigned long long i2 = ((unsigned long long)idle.dwHighDateTime << 32) | idle.dwLowDateTime;

	unsigned long long k2 = ((unsigned long long)kern.dwHighDateTime << 32) | kern.dwLowDateTime;

	unsigned long long u2 = ((unsigned long long)user.dwHighDateTime << 32) | user.dwLowDateTime;

	if (S->prevKernel || S->prevUser) {

	unsigned long long dIdle = i2 - S->prevIdle;

		unsigned long long dAll = (k2 - S->prevKernel) + (u2 - S->prevUser);

		int cpu = dAll ? (int)((dAll - dIdle) * 100 / dAll) : 0;

		S->curCpu = cpu < 0 ? 0 : (cpu > 100 ? 100 : cpu);

	}

	S->prevIdle = i2;
 S->prevKernel = k2;
 S->prevUser = u2;
	}
	MEMORYSTATUSEX ms = {}
;
	ms.dwLength = sizeof(ms);
	if (GlobalMemoryStatusEx(&ms)) S->curMem = (int)ms.dwMemoryLoad;
	S->curDsk = SmDiskUsedPercent();
	for (int i = 0;
 i < SYSMON_SAMPLES - 1;
 i++) {
		S->cpu[i] = S->cpu[i + 1];

	S->mem[i] = S->mem[i + 1];

	S->dsk[i] = S->dsk[i + 1];
	}
	S->cpu[SYSMON_SAMPLES - 1] = S->curCpu;
	S->mem[SYSMON_SAMPLES - 1] = S->curMem;
	S->dsk[SYSMON_SAMPLES - 1] = S->curDsk;
	if (S->count < SYSMON_SAMPLES) S->count++;
	char st[300];
	sprintf(st, "CPU %d%%    内存 %d%%    磁盘 D: 占用 %d%%    （每 0.5 秒采样，窗口 30 秒）",

	S->curCpu, S->curMem, S->curDsk);
	SetDlgItemTextA(hWnd, 100, st);
	InvalidateRect(hWnd, NULL, FALSE);
}
static void SmDrawCurve(HDC hdc, RECT plot, SysMonState* S, int which, COLORREF col) {
	int* data = (which == 0) ? S->cpu : (which == 1 ? S->mem : S->dsk);
	HPEN pen = CreatePen(PS_SOLID, 2, col);
	HGDIOBJ oldP = SelectObject(hdc, pen);
	int w = plot.right - plot.left, hgt = plot.bottom - plot.top;
	int x0 = -1, y0 = -1;
	for (int i = 0;
 i < SYSMON_SAMPLES;
 i++) {
		int x = plot.left + (int)((double)i * w / (SYSMON_SAMPLES - 1));

	int y = plot.bottom - (int)((double)data[i] * hgt / 100.0);

	if (x0 >= 0) MoveToEx(hdc, x0, y0, NULL), LineTo(hdc, x, y);

	x0 = x;
 y0 = y;
	}
	SelectObject(hdc, oldP);
	DeleteObject(pen);
}
static LRESULT CALLBACK SysMonWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE: {

	SysMonState* S = new SysMonState();
 StateReg(hWnd, "系统监视器");

		ZeroMemory(S, sizeof(SysMonState));

		S->showCpu = S->showMem = S->showDsk = true;

		SetWindowLongPtrA(hWnd, GWLP_USERDATA, (LONG_PTR)S);

		CtrlCheck(hWnd, "CPU 使用率", 12, 8, 110, 22, 30, true);

		CtrlCheck(hWnd, "内存占用率", 128, 8, 110, 22, 31, true);

		CtrlCheck(hWnd, "磁盘占用率 (D:)", 244, 8, 130, 22, 32, true);

		CtrlButton(hWnd, "暂停", 500, 6, 70, 24, 1);

		CtrlButton(hWnd, "清空", 574, 6, 60, 24, 2);

		CtrlButton(hWnd, "关闭", 638, 6, 50, 24, 5);

		CtrlStatic(hWnd, "", 12, 390, 640, 22, 100);

		{

		char hint[420];

	sprintf(hint, "· CPU 来自 GetSystemTimes 差值   · 内存来自 GlobalMemoryStatusEx   · 磁盘来自 GetDiskFreeSpaceEx(D:)");

	CtrlStatic(hWnd, hint, 12, 358, 640, 22, 101);

		}

		SmSample(hWnd);

		SetTimer(hWnd, 1, 500, NULL);

		break;

	}

	case WM_TIMER:

	if (wParam == 1) {

		SysMonState* S = SmOf(hWnd);

	if (S && !S->paused) SmSample(hWnd);

		}

		return 0;

	case WM_PAINT: {

	PAINTSTRUCT ps;

		HDC hdc = BeginPaint(hWnd, &ps);

		RECT cr;

		GetClientRect(hWnd, &cr);

		SysMonState* S = SmOf(hWnd);

		HBRUSH bg = GetCachedBrush(COLOR_BUTTON_FACE);

		FillRect(hdc, &cr, bg);

		if (!S) { EndPaint(hWnd, &ps);
 return 0;
 }

		// 绘图区

	RECT plot = {12, 36, cr.right - 12, cr.bottom - 62
};

		// 网格 + 坐标

HPEN gpen = CreatePen(PS_DOT, 1, RGB(110, 130, 110));

		HGDIOBJ oldP = SelectObject(hdc, gpen);

		for (int i = 0;
 i <= 4;
 i++) {

		int y = plot.top + (plot.bottom - plot.top) * i / 4;

	MoveToEx(hdc, plot.left, y, NULL);

	LineTo(hdc, plot.right, y);

		}

		for (int i = 0;
 i <= 6;
 i++) {

		int x = plot.left + (plot.right - plot.left) * i / 6;

	MoveToEx(hdc, x, plot.top, NULL);

	LineTo(hdc, x, plot.bottom);

		}

		SelectObject(hdc, oldP);

		DeleteObject(gpen);

		HFONT f = GetCachedFont(12, FW_NORMAL, false, "SimSun");

		HGDIOBJ oldF = SelectObject(hdc, f);

		SetBkMode(hdc, TRANSPARENT);

		SetTextColor(hdc, RGB(30, 30, 30));

		for (int i = 0;
 i <= 4;
 i++) {

		char lb[8];

	sprintf(lb, "%d%%", 100 - i * 25);

	int y = plot.top + (plot.bottom - plot.top) * i / 4;

	int ty = y - 14;

	if (ty < plot.top + 2) ty = plot.top + 2;
   // 最上面那个标签别画到边框外面

TextOutA(hdc, plot.left + 2, ty, lb, (int)strlen(lb));

		}

		SelectObject(hdc, oldF);

		DeleteObject(f);

		if (S->showCpu) SmDrawCurve(hdc, plot, S, 0, RGB(0, 0, 200));

		if (S->showMem) SmDrawCurve(hdc, plot, S, 1, RGB(200, 0, 0));

		if (S->showDsk) SmDrawCurve(hdc, plot, S, 2, RGB(0, 140, 0));

		// 图例

int ly = plot.bottom + 8, lx = plot.left;

		const char* names[3] = {"CPU", "内存", "磁盘"}
;

		COLORREF cols[3] = {RGB(0, 0, 200), RGB(200, 0, 0), RGB(0, 140, 0)}
;

		bool show[3] = {S->showCpu, S->showMem, S->showDsk}
;

		for (int i = 0;
 i < 3;
 i++) {

		HBRUSH b = CreateSolidBrush(cols[i]);

	RECT r = {lx, ly + 6, lx + 18, ly + 14}
;

	FillRect(hdc, &r, b);

	DeleteObject(b);

	TextOutA(hdc, lx + 22, ly, names[i], (int)strlen(names[i]));

	if (!show[i]) {

	RECT r2 = {lx + 22, ly + 12, lx + 22 + 40, ly + 14}
;

		HBRUSH bb = CreateSolidBrush(COLOR_BUTTON_FACE);

		FillRect(hdc, &r2, bb);

		DeleteObject(bb);

	}

	lx += 110;

		}

		EndPaint(hWnd, &ps);

		return 0;

	}

	case WM_COMMAND: {

	SysMonState* S = SmOf(hWnd);

		int id = LOWORD(wParam);

		if (id == 1 && S) {

		S->paused = !S->paused;

	SetDlgItemTextA(hWnd, 1, S->paused ? "继续" : "暂停");

		}
 else if (id == 2 && S) {

		ZeroMemory(S->cpu, sizeof(S->cpu));

	ZeroMemory(S->mem, sizeof(S->mem));

	ZeroMemory(S->dsk, sizeof(S->dsk));

	S->count = 0;

	InvalidateRect(hWnd, NULL, FALSE);

		}
 else if (id == 5) {

		DestroyWindow(hWnd);

		}
 else if ((id == 30 || id == 31 || id == 32) && S) {

		S->showCpu = (SendMessageA(GetDlgItem(hWnd, 30), BM_GETCHECK, 0, 0) == BST_CHECKED);

	S->showMem = (SendMessageA(GetDlgItem(hWnd, 31), BM_GETCHECK, 0, 0) == BST_CHECKED);

	S->showDsk = (SendMessageA(GetDlgItem(hWnd, 32), BM_GETCHECK, 0, 0) == BST_CHECKED);

	InvalidateRect(hWnd, NULL, FALSE);

		}

		break;

	}

	case WM_DESTROY: {

	KillTimer(hWnd, 1);

		SysMonState* S = SmOf(hWnd);

		StateUnreg(hWnd);
 delete S;

		SetWindowLongPtrA(hWnd, GWLP_USERDATA, 0);

		for (auto it = g_appWindows.begin();
 it != g_appWindows.end();
 ++it)

		if (*it == hWnd) { g_appWindows.erase(it);
 break;
 }

		break;

	}
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}
static void SysMonOpen(void) {
	HWND prev = FindWindowA("Win31SysMon", NULL);
	if (prev) { ShowWindow(prev, SW_RESTORE);
 SetForegroundWindow(prev);
 return;
 }
	CreateWin31Tool("Win31SysMon", "系统监视器 - SYSMON", 700, 430,

	SysMonWndProc, 0, false);
}
// ======================== 14. 游戏统计窗口（扫雷排行榜 / 纸牌胜率 / 黑白棋战绩） ========================
static void GameStatsRefresh(HWND hWnd) {
	std::string t;
	char buf[400];
	t += "【扫雷】最快时间排行榜\r\n";
	for (int i = 0;
 i < 3;
 i++) {
		char key[32];

	sprintf(key, "Best%d", i);

	int best = GameStatGet("minesweeper", key);

	if (best > 0) sprintf(buf, "    %s：%d 秒\r\n", MS_LEVEL_CN[i], best);

	else sprintf(buf, "    %s：暂无纪录（通关一次就会写进排行榜）\r\n", MS_LEVEL_CN[i]);

	t += buf;
	}
	sprintf(buf, "    累计开局 %d 局，通关 %d 局\r\n\r\n",

	GameStatGet("minesweeper", "Games"), GameStatGet("minesweeper", "Wins"));
	t += buf;
	t += "【纸牌】\r\n";
	{
		int games = GameStatGet("solitaire", "Games");

	int wins = GameStatGet("solitaire", "Wins");

	sprintf(buf, "    发牌 %d 局，胜 %d 局，胜率 %.1f%%\r\n", games, wins,

		games > 0 ? 100.0 * wins / games : 0.0);

	t += buf;

	sprintf(buf, "    最高分：%d\r\n\r\n", GameStatGet("solitaire", "HighScore"));

	t += buf;
	}
	t += "【黑白棋】\r\n";
	{
		int w = GameStatGet("reversi", "Wins"), l = GameStatGet("reversi", "Losses"),

	d = GameStatGet("reversi", "Draws");

	sprintf(buf, "    胜 %d 局 / 负 %d 局 / 平 %d 局（共 %d 局）\r\n",

		w, l, d, GameStatGet("reversi", "Games"));

	t += buf;
	}
	t += "\r\n统计数据保存在 WIN.INI 的 [minesweeper] / [solitaire] / [reversi] 段。";
	SetDlgItemTextA(hWnd, 10, t.c_str());
}
static LRESULT CALLBACK GameStatsWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE: {

	CtrlStatic(hWnd, "游戏统计 / 排行榜（GAMES.TXT 对应的就是这些数据）", 10, 8, 480, 20, 101);

		CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_MULTILINE | ES_READONLY |

		  WS_VSCROLL, 10, 32, 520, 300, hWnd, (HMENU)10, g_hInst, NULL);

		SendMessageA(GetDlgItem(hWnd, 10), WM_SETFONT,

		 (WPARAM)GetCachedFont(15, FW_NORMAL, false, "SimSun"), TRUE);

		CtrlButton(hWnd, "刷新", 10, 342, 100, 30, 1);

		CtrlButton(hWnd, "清除全部记录", 120, 342, 130, 30, 2);

		CtrlButton(hWnd, "关闭", 480, 342, 50, 30, 5);

		GameStatsRefresh(hWnd);

		break;

	}

	case WM_COMMAND: {

	int id = LOWORD(wParam);

		if (id == 1) GameStatsRefresh(hWnd);

		else if (id == 2) {

		if (MessageBoxA(hWnd, "确定清除扫雷/纸牌/黑白棋的全部统计？", "游戏统计",

		MB_YESNO | MB_ICONQUESTION) == IDYES) {

	static const char* secs[3] = {"minesweeper", "solitaire", "reversi"}
;

		static const char* keys[][6] = {

		{"Games", "Wins", "Best0", "Best1", "Best2", NULL}
,

		{"Games", "Wins", "HighScore", NULL, NULL, NULL}
,

		{"Games", "Wins", "Losses", "Draws", NULL, NULL}

		}
;

		for (int i = 0;
 i < 3;
 i++)

		for (int k = 0;
 keys[i][k];
 k++) IniSetInt(secs[i], keys[i][k], 0);

		GameStatsRefresh(hWnd);

	}

		}
 else if (id == 5) {

		DestroyWindow(hWnd);

		}

		break;

	}

	case WM_DESTROY:

	for (auto it = g_appWindows.begin();
 it != g_appWindows.end();
 ++it)

		if (*it == hWnd) { g_appWindows.erase(it);
 break;
 }

		break;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}
static void GameStatsOpen(void) {
	HWND prev = FindWindowA("Win31GameStats", NULL);
	if (prev) { ShowWindow(prev, SW_RESTORE);
 SetForegroundWindow(prev);
 return;
 }
	CreateWin31Tool("Win31GameStats", "游戏统计 / 排行榜", 560, 400,

	GameStatsWndProc, 0, false);
}
// ======================== 7. 增强查找替换（下一个/上一个/区分大小写/全字匹配/正则） ========================
struct FrState {
	HWND owner;
	HWND edit;
}
;
static FrState* FrOf(HWND h) {
	return (FrState*)GetWindowLongPtrA(h, GWLP_USERDATA);
}
static void FrStatus(HWND hWnd, const char* fmt, ...) {
	char buf[600];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);
	SetDlgItemTextA(hWnd, 100, buf);
}
static void FrGetText(HWND hEdit, std::string& t) {
	int len = GetWindowTextLengthA(hEdit) + 1;
	t.assign("");
	t.resize(len > 1 ? len : 1);
	if (len > 1) GetWindowTextA(hEdit, &t[0], len);
	t.resize(strlen(t.c_str()));
}
static bool FrEqAt(const std::string& text, int pos, const char* pat, bool cs) {
	size_t n = strlen(pat);
	if (pos < 0 || (size_t)pos + n > text.size()) return false;
	if (cs) return text.compare(pos, n, pat) == 0;
	return _strnicmp(text.c_str() + pos, pat, n) == 0;
}
static bool FrWordOk(const std::string& text, int pos, int len) {
	auto isw = [](unsigned char c) { return isalnum(c) || c == '_' || c >= 0x80;
 }
;
	if (pos > 0 && isw((unsigned char)text[pos - 1])) return false;
	if ((size_t)(pos + len) < text.size() && isw((unsigned char)text[pos + len])) return false;
	return true;
}
// 找一处匹配；forward 决定方向；返回起点，len 出长度
static int FrSearch(const std::string& text, int from, const char* pat,

	bool cs, bool word, bool useRe, bool forward, int* outLen) {
	*outLen = 0;
	size_t n = strlen(pat);
	if (!useRe) {
		if (n == 0) return -1;

	if (forward) {

	for (int i = from;
 i >= 0 && (size_t)i + n <= text.size();
 i++)

		if (FrEqAt(text, i, pat, cs) && (!word || FrWordOk(text, i, (int)n))) { *outLen = (int)n;
 return i;
 }

		for (int i = 0;
 i < from && (size_t)i + n <= text.size();
 i++)

		if (FrEqAt(text, i, pat, cs) && (!word || FrWordOk(text, i, (int)n))) { *outLen = (int)n;
 return i;
 }

	}
 else {

	for (int i = (from > 0 ? from - 1 : (int)text.size() - (int)n);
 i >= 0;
 i--)

		if (FrEqAt(text, i, pat, cs) && (!word || FrWordOk(text, i, (int)n))) { *outLen = (int)n;
 return i;
 }

		for (int i = (int)text.size() - (int)n;
 i > from;
 i--)

		if (FrEqAt(text, i, pat, cs) && (!word || FrWordOk(text, i, (int)n))) { *outLen = (int)n;
 return i;
 }

	}

	return -1;
	}
	try {
		std::regex::flag_type fl = std::regex::ECMAScript;

	if (!cs) fl |= std::regex::icase;

	std::regex rx(pat, fl);

	if (forward) {

	size_t start = (from > 0) ? (size_t)from : 0;

		std::smatch m;

		std::string tail = text.substr(start);

		if (std::regex_search(tail, m, rx) && m.length(0) > 0) {

		*outLen = (int)m.length(0);

	return (int)start + (int)m.position(0);

		}

		std::string head = text.substr(0, start);

		if (std::regex_search(head, m, rx) && m.length(0) > 0) {

		*outLen = (int)m.length(0);

	return (int)m.position(0);

		}

		return -1;

	}

	// 反向：把 from 之前的文本里所有匹配都过一遍，取最后一个

	std::string head = text.
substr(0, (from > 0) ? (size_t)from : 0);

	int last = -1, lastLen = 0;

	std::smatch m;

	while (std::regex_search(head, m, rx) && m.length(0) > 0) {

	last = (int)m.position(0) + (last < 0 ? 0 : last + lastLen);

		lastLen = (int)m.length(0);

		head = m.suffix().str();

	}

	if (last >= 0) *outLen = lastLen;

	return last;
	}
 catch (std::regex_error&) {
		return -2;
   // 正则语法错误

}}
// 查找/替换的目标编辑框可能已经被销毁（先在记事本开查找、关掉记事本、再在写字板开，// S->edit 就指向一个死 HWND），统一在这里校验一次
static bool FrTargetOk(HWND hWnd, FrState* S) {
	if (!S) return false;
	if (!S->edit || !IsWindow(S->edit)) {
		FrStatus(hWnd, "目标窗口已关闭，请在要编辑的窗口里重新打开查找");

	S->edit = NULL;

	return false;
	}
	return true;
}
static void FrDoFind(HWND hWnd, bool forward) {
	FrState* S = FrOf(hWnd);
	if (!FrTargetOk(hWnd, S)) return;
	char pat[512] = "";
	GetDlgItemTextA(hWnd, 20, pat, sizeof(pat));
	if (!pat[0]) { FrStatus(hWnd, "先填查找内容");
 return;
 }
	bool cs = (SendMessageA(GetDlgItem(hWnd, 30), BM_GETCHECK, 0, 0) == BST_CHECKED);
	bool word = (SendMessageA(GetDlgItem(hWnd, 31), BM_GETCHECK, 0, 0) == BST_CHECKED);
	bool re = (SendMessageA(GetDlgItem(hWnd, 32), BM_GETCHECK, 0, 0) == BST_CHECKED);
	std::string text;
	FrGetText(S->edit, text);
	int s = 0, e = 0;
	SendMessageA(S->edit, EM_GETSEL, (WPARAM)&s, (LPARAM)&e);
	int len = 0;
	int pos = FrSearch(text, forward ? (e > 0 ? e : 0) : s, pat, cs, word, re, forward, &len);
	if (pos == -2) { FrStatus(hWnd, "正则表达式语法错误：%s", pat);
 MessageBeep(MB_ICONHAND);
 return;
 }
	if (pos < 0) {
		FrStatus(hWnd, "找不到 \"%s\"（方向：%s）", pat, forward ? "下一个" : "上一个");

	MessageBeep(MB_ICONASTERISK);

	return;
	}
	SendMessageA(S->edit, EM_SETSEL, (WPARAM)pos, (LPARAM)(pos + len));
	SendMessageA(S->edit, EM_SCROLLCARET, 0, 0);
	SetFocus(S->edit);
	FrStatus(hWnd, "找到于偏移 %d，长度 %d（%s / %s%s%s）", pos, len,

	 forward ? "向下" : "向上", cs ? "区分大小写" : "忽略大小写",

	 word ? " / 全字匹配" : "", re ? " / 正则" : "");
}
static void FrDoReplace(HWND hWnd) {
	FrState* S = FrOf(hWnd);
	if (!FrTargetOk(hWnd, S)) return;
	char pat[512] = "", rep[512] = "";
	GetDlgItemTextA(hWnd, 20, pat, sizeof(pat));
	GetDlgItemTextA(hWnd, 21, rep, sizeof(rep));
	if (!pat[0]) { FrStatus(hWnd, "先填查找内容");
 return;
 }
	bool cs = (SendMessageA(GetDlgItem(hWnd, 30), BM_GETCHECK, 0, 0) == BST_CHECKED);
	bool word = (SendMessageA(GetDlgItem(hWnd, 31), BM_GETCHECK, 0, 0) == BST_CHECKED);
	bool re = (SendMessageA(GetDlgItem(hWnd, 32), BM_GETCHECK, 0, 0) == BST_CHECKED);
	std::string text;
	FrGetText(S->edit, text);
	int s = 0, e = 0;
	SendMessageA(S->edit, EM_GETSEL, (WPARAM)&s, (LPARAM)&e);
	// 当前选中就是目标就直接换掉，否则先找下一个

bool selIsMatch = false;
	if (e > s) {
		if (re) {

	try {

		std::regex rx(pat, std::regex::ECMAScript | (cs ? (std::regex::flag_type)0 : std::regex::icase));

	selIsMatch = std::regex_match(text.substr(s, e - s), rx);

		}
 catch (std::regex_error&) {}

	}
 else {

	selIsMatch = ((e - s) == (int)strlen(pat)) && FrEqAt(text, s, pat, cs);

	}
	}
	if (!selIsMatch) { FrDoFind(hWnd, true);
 return;
 }
	SendMessageA(S->edit, EM_REPLACESEL, TRUE, (LPARAM)rep);
	FrStatus(hWnd, "已替换 1 处");
	FrDoFind(hWnd, true);
}
static void FrDoReplaceAll(HWND hWnd) {
	FrState* S = FrOf(hWnd);
	if (!FrTargetOk(hWnd, S)) return;
	char pat[512] = "", rep[512] = "";
	GetDlgItemTextA(hWnd, 20, pat, sizeof(pat));
	GetDlgItemTextA(hWnd, 21, rep, sizeof(rep));
	if (!pat[0]) { FrStatus(hWnd, "先填查找内容");
 return;
 }
	bool cs = (SendMessageA(GetDlgItem(hWnd, 30), BM_GETCHECK, 0, 0) == BST_CHECKED);
	bool word = (SendMessageA(GetDlgItem(hWnd, 31), BM_GETCHECK, 0, 0) == BST_CHECKED);
	bool re = (SendMessageA(GetDlgItem(hWnd, 32), BM_GETCHECK, 0, 0) == BST_CHECKED);
	std::string text;
	FrGetText(S->edit, text);
	int count = 0;
	if (re) {
		try {

	std::regex::flag_type fl = std::regex::ECMAScript;

		if (!cs) fl |= std::regex::icase;

		std::regex rx(pat, fl);

		std::string out;

		int lastEnd = 0;

		std::smatch m;

		std::string cur = text;

		std::string matched;

		while (std::regex_search(cur, m, rx) && m.length(0) > 0) {

		out += std::string(cur.c_str(), m.position(0));

	out += m.format(rep);

	count++;

	lastEnd = (int)m.position(0) + (int)m.length(0);

	cur = m.suffix().str();

		}

		if (count == 0) { FrStatus(hWnd, "找不到 \"%s\"", pat);
 MessageBeep(MB_ICONASTERISK);
 return;
 }

		std::string rest = text.substr(text.size() - cur.size());

		out += rest;

		SetWindowTextA(S->edit, out.c_str());

		FrStatus(hWnd, "全部替换完成：%d 处（正则）", count);

	}
 catch (std::regex_error&) {

	FrStatus(hWnd, "正则表达式语法错误：%s", pat);

		MessageBeep(MB_ICONHAND);

	}

	return;
	}
	size_t n = strlen(pat);
	if (n == 0) { FrStatus(hWnd, "先填查找内容");
 return;
 }
	std::string out;
	size_t i = 0;
	while (i < text.size()) {
		if (i + n <= text.size() && FrEqAt(text, (int)i, pat, cs) && (!word || FrWordOk(text, (int)i, (int)n))) {

	out += rep;

		i += n;

		count++;

	}
 else {

	out += text[i];

		i++;

	}
	}
	if (count == 0) { FrStatus(hWnd, "找不到 \"%s\"", pat);
 MessageBeep(MB_ICONASTERISK);
 return;
 }
	SetWindowTextA(S->edit, out.c_str());
	FrStatus(hWnd, "全部替换完成：%d 处", count);
}
static LRESULT CALLBACK FindReplaceWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE: {

	FrState* S = new FrState();
 StateReg(hWnd, "查找替换");

		S->owner = GetParent(hWnd);

		// CreateWin31Tool 的 param 走 lpCreateParams 传进来，第一次打开就能带目标编辑框

	S->edit = (HWND)(INT_PTR)((CREATESTRUCTA*)lParam)->lpCreateParams;

SetWindowLongPtrA(hWnd, GWLP_USERDATA, (LONG_PTR)S);

		CtrlStatic(hWnd, "查找内容：", 12, 14, 70, 20, 10);

		CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,

		  86, 10, 350, 24, hWnd, (HMENU)20, g_hInst, NULL);

		CtrlStatic(hWnd, "替换为：", 12, 50, 70, 20, 11);

		CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,

		  86, 46, 350, 24, hWnd, (HMENU)21, g_hInst, NULL);

		CtrlCheck(hWnd, "区分大小写", 86, 78, 112, 22, 30, true);

		CtrlCheck(hWnd, "全字匹配", 206, 78, 100, 22, 31, false);

		CtrlCheck(hWnd, "正则表达式", 314, 78, 112, 22, 32, false);

		CtrlButton(hWnd, "查找下一个", 12, 110, 110, 28, 1);

		CtrlButton(hWnd, "查找上一个", 128, 110, 110, 28, 2);

		CtrlButton(hWnd, "替换", 244, 110, 90, 28, 3);

		CtrlButton(hWnd, "全部替换", 340, 110, 96, 28, 4);

		CtrlButton(hWnd, "关闭", 12, 146, 90, 26, 5);

		CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_MULTILINE | ES_READONLY | WS_VSCROLL,

		  12, 180, 424, 78, hWnd, (HMENU)100, g_hInst, NULL);

		FrStatus(hWnd, "选中要查找的窗口后点「查找下一个」。C++ / Python 编辑器同样可以用本对话框。");

		break;

	}

	case WM_COMMAND: {

	int id = LOWORD(wParam);

		if (id == 1) FrDoFind(hWnd, true);

		else if (id == 2) FrDoFind(hWnd, false);

		else if (id == 3) FrDoReplace(hWnd);

		else if (id == 4) FrDoReplaceAll(hWnd);

		else if (id == 5) DestroyWindow(hWnd);

		break;

	}

	case WM_DESTROY: {

	FrState* S = FrOf(hWnd);

		StateUnreg(hWnd);
 delete S;

		SetWindowLongPtrA(hWnd, GWLP_USERDATA, 0);

		for (auto it = g_appWindows.begin();
 it != g_appWindows.end();
 ++it)

		if (*it == hWnd) { g_appWindows.erase(it);
 break;
 }

		break;

	}
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}
static void FindReplaceOpen(HWND owner, HWND hEdit) {
	HWND dlg = FindWindowA("Win31FindDlg", NULL);
	if (!dlg) {
		dlg = CreateWin31Tool("Win31FindDlg", "查找 / 替换", 460, 300,

	  FindReplaceWndProc, (int)(INT_PTR)hEdit, false);
	}
	if (!dlg) return;
	FrState* S = FrOf(dlg);
	if (!S) return;
	if (hEdit && IsWindow(hEdit)) S->edit = hEdit;
   // 目标窗口可能已经被关掉了

ShowWindow(dlg, SW_SHOW);
	SetForegroundWindow(dlg);
	SetFocus(GetDlgItem(dlg, 20));
}
// ======================== 3. 打印预览（与 PrintDocToPrn 共用分页） ========================// 分页函数 PrnPaginate 定义在“虚拟打印机”一节（PrintDocToPrn 之前），两处共用同一份页数
static std::string g_prevApp, g_prevFile, g_prevText;
static SYSTEMTIME g_prevJobTime;
   // 这份文档实际送打印机的时间，预览页上就印它
struct PrevState {
	std::vector<PrnPage> pages;
	int cur;
	HWND hStat;
	SYSTEMTIME st;
}
;
static PrevState* PvOf(HWND h, bool create) {
	PrevState* S = (PrevState*)GetWindowLongPtr(h, GWLP_USERDATA);
	if (!S && create) {
		S = new PrevState();
 StateReg(h, "打印预览");

	S->cur = 0;

	S->hStat = NULL;

	S->st = g_prevJobTime;
   // 与实际打印作业一致，而不是“打开预览的时刻”

SetWindowLongPtr(h, GWLP_USERDATA, (LONG_PTR)S);
	}
	return S;
}
static RECT PvPageRect(HWND hWnd) {
	RECT cr;
	GetClientRect(hWnd, &cr);
	int w = 420, ht = 380;
	// #14 写字板按所选纸张/方向算长宽比（A4 210×297、Letter 216×279，横向对调）
	if (g_prevApp == "写字板") {

double pw, ph;

	WrPaperCm(pw, ph);

	ht = (int)(w * (ph / pw));

	if (ht > cr.bottom - 80) {

	ht = cr.bottom - 80;

		w = (int)(ht * (pw / ph));

	}
	}
	if (w > cr.right - 140) w = cr.right - 140;
	if (ht > cr.bottom - 80) ht = cr.bottom - 80;
	RECT r;
	r.left = 24;
	r.top = 24;
	r.right = r.left + w;
	r.bottom = r.top + ht;
	return r;
}
static void PvPaint(HWND hWnd) {
	PrevState* S = PvOf(hWnd, false);
	if (!S) return;
	PAINTSTRUCT ps;
	HDC hdc = BeginPaint(hWnd, &ps);
	RECT cr;
	GetClientRect(hWnd, &cr);
	FillRect(hdc, &cr, GetCachedBrush(COLOR_BUTTON_FACE));
	SetBkMode(hdc, TRANSPARENT);
	RECT pg = PvPageRect(hWnd);
	// 纸张 + 阴影
	RECT sh = pg;

OffsetRect(&sh, 4, 4);
	FillRect(hdc, &sh, GetCachedBrush(RGB(64, 64, 64)));
	FillRect(hdc, &pg, GetCachedBrush(RGB(255, 255, 255)));
	FrameRect(hdc, &pg, GetCachedBrush(RGB(0, 0, 0)));
	HFONT fTitle = GetCachedFont(11, FW_BOLD, false, "SimSun");
	HFONT fBody = GetCachedFont(9, FW_NORMAL, false, "SimSun");
	HFONT old = (HFONT)SelectObject(hdc, fTitle);
	SetTextColor(hdc, RGB(0, 0, 0));
	char buf[400];
	int y = pg.top + 6, x = pg.left + 8;
	sprintf(buf, "  %s", g_prevApp.c_str());
	TextOutA(hdc, x, y, buf, (int)strlen(buf));
 y += 12;
	sprintf(buf, "  文档：%s", g_prevFile.c_str());
	TextOutA(hdc, x, y, buf, (int)strlen(buf));
 y += 11;
	sprintf(buf, "  打印时间：%04d-%02d-%02d %02d:%02d   第 %d 页 / 共 %d 页",

	S->st.wYear, S->st.wMonth, S->st.wDay, S->st.wHour, S->st.wMinute,

	S->cur + 1, (int)S->pages.size());
	TextOutA(hdc, x, y, buf, (int)strlen(buf));
 y += 7;
	HPEN pen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
	HPEN oldPen = (HPEN)SelectObject(hdc, pen);
	MoveToEx(hdc, pg.left + 8, y, NULL);
	LineTo(hdc, pg.right - 8, y);
	SelectObject(hdc, oldPen);
	DeleteObject(pen);
	y += 4;
	SelectObject(hdc, fBody);
	if (S->cur < (int)S->pages.size()) {
		std::vector<std::string>& lines = S->pages[S->cur].lines;

	for (size_t i = 0;
 i < lines.size() && y < pg.bottom - 12;
 i++) {

	const char* s = lines[i].c_str();

		int maxChars = (pg.right - pg.left - 16) / 6;

		if ((int)lines[i].size() > maxChars) {

		std::string cut = lines[i].substr(0, maxChars > 3 ? maxChars - 3 : maxChars);

	cut += "...";

	TextOutA(hdc, x, y, cut.c_str(), (int)cut.size());

		}
 else {

		TextOutA(hdc, x, y, s, (int)strlen(s));

		}

		y += 6;

	}
	}
	SelectObject(hdc, old);
	// 页码缩略条

int stripY = cr.bottom - 24;
	int sx = 14;
	for (size_t i = 0;
 i < S->pages.size() && i < 24;
 i++) {
		RECT b = {sx + (int)i * 26, stripY, sx + (int)i * 26 + 22, stripY + 16}
;

	FillRect(hdc, &b, GetCachedBrush((int)i == S->cur ? RGB(0, 0, 128) : RGB(255, 255, 255)));

	FrameRect(hdc, &b, GetCachedBrush(RGB(0, 0, 0)));

	SetTextColor(hdc, (int)i == S->cur ? RGB(255, 255, 255) : RGB(0, 0, 0));

	sprintf(buf, "%d", (int)i + 1);

	DrawTextA(hdc, buf, -1, &b, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
	}
	SetTextColor(hdc, RGB(0, 0, 0));
	EndPaint(hWnd, &ps);
}
static void PvSync(HWND hWnd, PrevState* S) {
	char b[128];
	sprintf(b, "第 %d 页 / 共 %d 页", S->cur + 1, (int)S->pages.size());
	if (S->hStat) SetWindowTextA(S->hStat, b);
	EnableWindow(GetDlgItem(hWnd, 1), S->cur > 0);
	EnableWindow(GetDlgItem(hWnd, 2), S->cur + 1 < (int)S->pages.size());
	InvalidateRect(hWnd, NULL, TRUE);
}
static LRESULT CALLBACK PreviewWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	PrevState* S = PvOf(hWnd, msg == WM_CREATE);
	switch (msg) {
	case WM_CREATE: {
		PrnPaginate(g_prevText.c_str(), S->pages, PrnLinesPerPage(g_prevApp.c_str()));

	CreateWindowA("BUTTON", "上一页", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,

	  10, 10, 96, 30, hWnd, (HMENU)1, g_hInst, NULL);

	CreateWindowA("BUTTON", "下一页", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,

	  112, 10, 96, 30, hWnd, (HMENU)2, g_hInst, NULL);

	CreateWindowA("BUTTON", "打印", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,

	  214, 10, 96, 30, hWnd, (HMENU)3, g_hInst, NULL);

	CreateWindowA("BUTTON", "关闭", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,

	  316, 10, 96, 30, hWnd, (HMENU)4, g_hInst, NULL);

	S->hStat = CreateWindowA("STATIC", "", WS_CHILD | WS_VISIBLE | SS_SUNKEN,

		 10, 46, 402, 20, hWnd, (HMENU)5, g_hInst, NULL);

	SendMessageA(S->hStat, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);

	PvSync(hWnd, S);

	return 0;
	}
	case WM_SIZE: {
		RECT cr;

	GetClientRect(hWnd, &cr);

	MoveWindow(S->hStat, 10, cr.bottom - 52, cr.right - 20, 20, TRUE);

	InvalidateRect(hWnd, NULL, TRUE);

	return 0;
	}
	case WM_COMMAND: {
		int id = LOWORD(wParam);

	if (id == 1 && S->cur > 0) { S->cur--;
 PvSync(hWnd, S);
 }

	else if (id == 2 && S->cur + 1 < (int)S->pages.size()) { S->cur++;
 PvSync(hWnd, S);
 }

	else if (id == 3) {

	PrintDocToPrn(hWnd, g_prevApp.c_str(), g_prevText.c_str(), g_prevFile.c_str());

	}
 else if (id == 4) {

	DestroyWindow(hWnd);

	}

	return 0;
	}
	case WM_LBUTTONDOWN: {
		POINT pt = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)}
;

	RECT cr;

	GetClientRect(hWnd, &cr);

	int stripY = cr.bottom - 24, sx = 14;

	for (size_t i = 0;
 i < S->pages.size() && i < 24;
 i++) {

	RECT b = {sx + (int)i * 26, stripY, sx + (int)i * 26 + 22, stripY + 16}
;

		if (PtInRect(&b, pt)) { S->cur = (int)i;
 PvSync(hWnd, S);
 break;
 }

	}

	return 0;
	}
	case WM_APP + 50: {                 // 复用已有预览窗口：按新的 g_prevText 重建分页

PrnPaginate(g_prevText.c_str(), S->pages, PrnLinesPerPage(g_prevApp.c_str()));

	S->cur = 0;

	GetLocalTime(&S->st);

	PvSync(hWnd, S);

	InvalidateRect(hWnd, NULL, TRUE);

	return 0;
	}
	case WM_PAINT:
		PvPaint(hWnd);

	return 0;
	case WM_DESTROY: {
		for (auto it = g_appWindows.begin();
 it != g_appWindows.end();
 ++it)

	if (*it == hWnd) { g_appWindows.erase(it);
 break;
 }

	SetWindowLongPtr(hWnd, GWLP_USERDATA, 0);

	StateUnreg(hWnd);
 delete S;

	return 0;
	}
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}
static void PrintPreviewOpen(HWND owner, const char* appName, const char* text, const char* curFile) {
	(void)owner;
	g_prevApp = appName ? appName : "文档";
	g_prevFile = (curFile && curFile[0]) ? curFile : "(未命名)";
	g_prevText = text ? text : "";
	GetLocalTime(&g_prevJobTime);
	char title[300];
	sprintf(title, "打印预览 - %s", g_prevFile.c_str());
	// 单实例：连点三次“打印预览”不再开三个窗口，复用已有窗口并重建分页

HWND ex = FindWindowA("Win31Preview", NULL);
	if (ex && IsWindow(ex)) {
		SetWindowTextA(ex, title);

	SendMessageA(ex, WM_APP + 50, 0, 0);

	ShowWindow(ex, SW_SHOW);

	SetForegroundWindow(ex);

	return;
	}
	CreateWin31Tool("Win31Preview", title, 600, 500, PreviewWndProc, 0, false);
}
// ======================== 4. 拖放（外部文件 → 窗口，文件管理器内部拖到目录） ========================
static void DispatchOpenPath(const char* path, HWND owner) {
	if (!path || !path[0]) return;
	DWORD attr = GetFileAttributesA(path);
	if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY)) {
		strcpy(g_openDirPath, path);

	HWND h = CreateApplication(APP_FILEMAN, g_hDesktop, 80, 80, 500, 400);

	if (h) PostMessageA(h, WM_COMMAND, 1200, 0);

	return;
	}
	const char* dot = strrchr(path, '.');
	int assoc = AssocLookup(path);
	if (dot && (_stricmp(dot, ".cpp") == 0 || _stricmp(dot, ".c") == 0 ||

		_stricmp(dot, ".h") == 0 || _stricmp(dot, ".hpp") == 0)) {
		strcpy(g_openCppPath, path);

	CreateApplication(APP_CPPEDIT, g_hDesktop, 90, 90, 640, 460);

	return;
	}
	if (dot && _stricmp(dot, ".py") == 0) {
		strcpy(g_openPyPath, path);

	CreateApplication(APP_PYEDIT, g_hDesktop, 90, 90, 640, 460);

	return;
	}
	switch (assoc) {
	case 202:
		strcpy(g_openDocPath, path);

	CreateApplication(APP_NOTEPAD, g_hDesktop, 90, 90, 500, 400);

	break;
	case 211:
		strcpy(g_openWritePath, path);

	CreateApplication(APP_WRITE, g_hDesktop, 90, 90, 600, 450);

	break;
	case 212:
		strcpy(g_openBmpPath, path);

	CreateApplication(APP_PAINT, g_hDesktop, 90, 90, 500, 400);

	break;
	case 234:
		strcpy(g_openMediaPath, path);

	CreateApplication(APP_MPLAYER, g_hDesktop, 90, 90, 520, 420);

	break;
	default:
		ShellExecuteA(owner ? owner : g_hDesktop, "open", path, NULL, NULL, SW_SHOWNORMAL);

	break;
	}
}
static void HandleDroppedFiles(HWND hWnd, HDROP hDrop) {
	int n = DragQueryFileA(hDrop, 0xFFFFFFFF, NULL, 0);
	char dcls[64] = "";
	GetClassNameA(hWnd, dcls, sizeof(dcls));
	// 落在桌面 / 程序管理器空白处：给每个文件建一个桌面快捷方式
	if (n > 0 && (!
strcmp(dcls, "Win31Desktop") || !strcmp(dcls, "Win31ProgMan"))) {
		int made = 0;

	for (int i = 0;
 i < n && i < 12;
 i++) {

	char dp[MAX_PATH] = "";

		DragQueryFileA(hDrop, i, dp, MAX_PATH);

		if (!dp[0]) continue;

		if (DeskLinkCreateFromPath(dp, NULL)) made++;

	}

	DragFinish(hDrop);

	if (made) {

	DeskLinksLoad();

		if (g_hDesktop) InvalidateRect(g_hDesktop, NULL, TRUE);

	}

	return;
	}
	char path[MAX_PATH] = "";
	if (n > 0) DragQueryFileA(hDrop, 0, path, MAX_PATH);
	DragFinish(hDrop);
	if (!path[0]) return;
	DWORD attr = GetFileAttributesA(path);
	bool isDir = attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY);
	char cls[64] = "";
	GetClassNameA(hWnd, cls, sizeof(cls));
	// 记事本 / 写字板 / 画图：就地读入；文件管理器：导航到目录
	if (!isDir && !
strcmp(cls, "Win31Notepad")) {
		strcpy(g_openDocPath, path);

	PostMessageA(hWnd, WM_COMMAND, 1201, 0);

	return;
	}
	if (!isDir && !strcmp(cls, "Win31Write")) {
		strcpy(g_openWritePath, path);

	PostMessageA(hWnd, WM_COMMAND, 1201, 0);

	return;
	}
	if (!isDir && !strcmp(cls, "Win31Paint")) {
		strcpy(g_openBmpPath, path);

	PostMessageA(hWnd, WM_COMMAND, 1201, 0);

	return;
	}
	if (!strcmp(cls, "Win31FileMan")) {
		if (isDir) {

	strcpy(g_openDirPath, path);

		PostMessageA(hWnd, WM_COMMAND, 1200, 0);

	}
 else {

	DispatchOpenPath(path, hWnd);

	}

	return;
	}
	DispatchOpenPath(path, hWnd);
}
// ---- 文件管理器内部拖拽：按在文件上拖动，松手落在某个目录条目上就搬过去 ----
static bool g_fmDragOn = false;
static int g_fmDragSrc = -1;
static POINT g_fmDragStart = {0, 0}
;
static bool FmMoveToDir(const char* src, const char* dir, std::string& dstOut) {
	dstOut.clear();
	if (!src || !dir) return false;
	// 不许把目录搬进自己或自己的子目录
	if (
_strnicmp(dir, src, strlen(src)) == 0 && dir[strlen(src)] == '\\') return false;
	char name[300];
	const char* bs = strrchr(src, '\\');
	strcpy(name, bs ? bs + 1 : src);
	std::string dst = dir;
	while (!dst.empty() && dst.back() == '\\') dst.pop_back();
	dst += "\\";
	dst += name;
	dstOut = dst;
	if (MoveFileA(src, dst.c_str())) return true;
	// 跨卷 / 占用：手工复制后删源

DWORD a = GetFileAttributesA(src);
	if (a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY)) {
		FILE* in = fopen(src, "rb");

	if (!in) return false;

	FILE* out = fopen(dst.c_str(), "wb");

	if (!out) { fclose(in);
 return false;
 }

	char buf[8192];

	size_t n;

	bool ok = true;

	while ((n = fread(buf, 1, sizeof(buf), in)) > 0)

	if (fwrite(buf, 1, n, out) != n) { ok = false;
 break;
 }

	fclose(in);

	fclose(out);

	if (ok) DeleteFileA(src);

	return ok;
	}
	return false;
}
static void FmDragDrop(HWND hList, int idx, POINT pt) {
	LRESULT r = SendMessageA(hList, LB_ITEMFROMPOINT, 0, MAKELPARAM(pt.x, pt.y));
	if (HIWORD(r)) return;
                       // 松手时不在任何条目上

int target = (int)r;
	if (target < 0 || target >= (int)g_filemanItems.size()) return;
	if (target == g_fmDragSrc) return;
	if (g_fmDragSrc < 0 || g_fmDragSrc >= (int)g_filemanItems.size()) return;
	std::string src = g_filemanItems[g_fmDragSrc];
	std::string dstItem = g_filemanItems[target];
	if (dstItem == "::RECYCLED") return;
	DWORD ta = GetFileAttributesA(dstItem.c_str());
	if (ta == INVALID_FILE_ATTRIBUTES || !(ta & FILE_ATTRIBUTE_DIRECTORY)) return;
	std::string dst;
	bool ok = FmMoveToDir(src.c_str(), dstItem.c_str(), dst);
	// 落盘留痕，验证脚本可以直接读
	FILE* lf =
fopen("D:\\win3.1\\FMDRAG.LOG", "ab");
	if (lf) {
		SYSTEMTIME st;

	Win31Now(&st);

	fprintf(lf, "%04d-%02d-%02d %02d:%02d:%02d\t%s\t->\t%s\t%s\r\n",

		st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond,

		src.c_str(), dst.c_str(), ok ? "OK" : "FAIL");

	fclose(lf);
	}
	// 刷新列表（复用“刷新”命令，currentDir 是文件管理器内部状态）

HWND parent = GetParent(hList);
	if (ok) PostMessageA(parent, WM_COMMAND, 101, 0);
}
// WNDPROC 存在 std::map 里，不再用 SetPropA 把函数指针塞进窗口属性// （64 位下指针转 HANDLE 理论上有丢位的风险，属性名也是全局共享的）
static std::map<HWND, WNDPROC> g_fmListOld;
static LRESULT CALLBACK FmListSubProc(HWND hList, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_LBUTTONDOWN: {
		POINT pt = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)}
;

	LRESULT r = SendMessageA(hList, LB_ITEMFROMPOINT, 0, MAKELPARAM(pt.x, pt.y));

	g_fmDragStart = pt;

	g_fmDragSrc = HIWORD(r) ? -1 : (int)r;

	g_fmDragOn = false;

	break;
	}
	case WM_MOUSEMOVE: {
		if ((wParam & MK_LBUTTON) && g_fmDragSrc >= 0 && !g_fmDragOn) {

	int dx = GET_X_LPARAM(lParam) - g_fmDragStart.x;

		int dy = GET_Y_LPARAM(lParam) - g_fmDragStart.y;

		if (abs(dx) > 4 || abs(dy) > 4) {

		g_fmDragOn = true;

	SetCursor(LoadCursor(NULL, IDC_SIZEALL));

		}

	}

	break;
	}
	case WM_LBUTTONUP: {
		POINT pt = {GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)}
;

	if (g_fmDragOn && g_fmDragSrc >= 0) FmDragDrop(hList, g_fmDragSrc, pt);

	g_fmDragOn = false;

	g_fmDragSrc = -1;

	SetCursor(LoadCursor(NULL, IDC_ARROW));

	break;
	}
	}
	std::map<HWND, WNDPROC>::iterator ito = g_fmListOld.find(hList);
	WNDPROC old = ito == g_fmListOld.end() ? NULL : ito->second;
	if (msg == WM_NCDESTROY) g_fmListOld.erase(hList);
	return CallWindowProcA(old ? old : DefWindowProcA, hList, msg, wParam, lParam);
}
static void FmListDragInstall(HWND hList) {
	// 旧过程挂在窗口属性上，每个文件管理器窗口各自记账：
	// 早先用的全局 g_fmListOld 会让“关掉再开一个”的新窗口永远装不上拖放
	if (!hList || g_fmListOld.
count(hList)) return;
	WNDPROC old = (WNDPROC)SetWindowLongPtrA(hList, GWLP_WNDPROC, (LONG_PTR)FmListSubProc);
	g_fmListOld[hList] = old;
}
// ======================== 我的电脑（命令 348） ========================
static void DriveIconRect(int i, RECT* r) {
	r->left = 30 + i * 140;
	r->top = 46;
	r->right = r->left + 110;
	r->bottom = r->top + 118;
}
static LRESULT CALLBACK MyComputerWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_PAINT: {

	PAINTSTRUCT ps;

		HDC hdc = BeginPaint(hWnd, &ps);

		RECT cr;
 GetClientRect(hWnd, &cr);

		FillRect(hdc, &cr, GetCachedBrush(RGB(192, 192, 192)));

		SetBkMode(hdc, TRANSPARENT);

		SetTextColor(hdc, RGB(0, 0, 0));

		HFONT f = GetCachedFont(13, FW_NORMAL, false, "SimSun");

		HGDIOBJ oldF = SelectObject(hdc, f);

		RECT head = { 12, 12, cr.right - 12, 34 }
;

		DrawTextA(hdc, "我的电脑 —— 双击驱动器打开文件管理器", -1, &head, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

		struct { const char* label;
 const char* sub;
 }
 drv[2] = {

		{ "C:", "虚拟盘" }
, { "D:", "本机磁盘" }

		}
;

		for (int i = 0;
 i < 2;
 i++) {

		RECT r;
 DriveIconRect(i, &r);

	// 显示器造型：机箱 + 屏幕

	RECT scr = { r.left + 12, r.top + 6, r.right - 12, r.top + 62
};

	FillRect(hdc, &scr, GetCachedBrush(RGB(0, 0, 0)));

	RECT bez = { r.left + 8, r.top + 2, r.right - 8, r.top + 68 }
;

	FrameRect(hdc, &bez, (HBRUSH)GetStockObject(GRAY_BRUSH));

	RECT dsk = { r.left + 30, r.top + 74, r.right - 30, r.top + 96 }
;

	FillRect(hdc, &dsk, GetCachedBrush(RGB(192, 192, 192)));

	FrameRect(hdc, &dsk, (HBRUSH)GetStockObject(BLACK_BRUSH));

	RECT slot = { dsk.left + 6, dsk.top + 5, dsk.right - 6, dsk.top + 8 }
;

	FillRect(hdc, &slot, GetCachedBrush(RGB(64, 64, 64)));

	SetTextColor(hdc, RGB(230, 230, 230));

	RECT big = { scr.left, scr.top, scr.right, scr.bottom }
;

	HFONT fb = GetCachedFont(22, FW_BOLD, false, "Arial");

	HGDIOBJ ofb = SelectObject(hdc, fb);

	DrawTextA(hdc, drv[i].label, -1, &big, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

	SelectObject(hdc, ofb);

	SetTextColor(hdc, RGB(0, 0, 0));

	RECT lab = { r.left, r.top + 100, r.right, r.top + 118 }
;

	DrawTextA(hdc, drv[i].sub, -1, &lab, DT_CENTER | DT_TOP | DT_SINGLELINE | DT_END_ELLIPSIS);

		}

		SelectObject(hdc, oldF);

		EndPaint(hWnd, &ps);

		break;

	}

	case WM_LBUTTONDBLCLK: {

	POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) }
;

		for (int i = 0;
 i < 2;
 i++) {

		RECT r;
 DriveIconRect(i, &r);

	if (PtInRect(&r, pt)) {

	strcpy(g_openDirPath, i == 0 ? g_virtualRoot : "D:\\");

		HWND fm = CreateApplication(APP_FILEMAN, g_hDesktop, 80, 80, 520, 420);

		if (fm) PostMessageA(fm, WM_COMMAND, 1200, 0);

		return 0;

	}

		}

		break;

	}
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}
static void MyComputerOpen() {
	if (IsWindow(FindWindowA("Win31MyComputer", NULL))) {
		SetForegroundWindow(FindWindowA("Win31MyComputer", NULL));

	return;
	}
	CreateWin31Tool("Win31MyComputer", "我的电脑", 340, 230, MyComputerWndProc, 0, false);
}
// ======================== 十六进制编辑器（命令 349） ========================
#define HEX_COLS 16
struct HexState {
	std::string path;
	std::vector<unsigned char> data;
	int sel = 0;
	int top = 0;
	int nib = 0;
        // 已输入的高半字节数（0/1）

unsigned char pend = 0;
}
;
static std::map<HWND, HexState*> g_hexStates;
static HexState* HexOf(HWND h, UINT msg) {
	if (msg == WM_CREATE) {
		HexState* s = new HexState();
 StateReg(h, "十六进制编辑器");

	g_hexStates[h] = s;

	return s;
	}
	std::map<HWND, HexState*>::iterator it = g_hexStates.find(h);
	return it == g_hexStates.end() ? NULL : it->second;
}
static void HexFree(HWND h) {
	std::map<HWND, HexState*>::iterator it = g_hexStates.find(h);
	if (it != g_hexStates.end()) { StateUnreg(it->first);
 delete it->second;
 g_hexStates.erase(it);
 }
}
static bool HexLoadFile(HexState* S, const char* path) {
	FILE* f = fopen(path, "rb");
	if (!f) return false;
	S->data.clear();
	unsigned char buf[4096];
	size_t n;
	while ((n = fread(buf, 1, sizeof(buf), f)) > 0)
		S->data.insert(S->data.end(), buf, buf + n);
	fclose(f);
	S->path = path;
	S->sel = 0;
	S->top = 0;
	return true;
}
static bool HexSaveFile(HexState* S, const char* path) {
	FILE* f = fopen(path, "wb");
	if (!f) return false;
	if (!S->data.empty()) fwrite(&S->data[0], 1, S->data.size(), f);
	fclose(f);
	S->path = path;
	return true;
}
static LRESULT CALLBACK HexEditWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	HexState* S = HexOf(hWnd, msg);
	if (!S) return DefWindowProcA(hWnd, msg, wParam, lParam);
	switch (msg) {
		case WM_CREATE:

	CreateWindowA("BUTTON", "打开…", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,

		  8, 6, 76, 26, hWnd, (HMENU)1, g_hInst, NULL);

		CreateWindowA("BUTTON", "保存", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,

		  90, 6, 76, 26, hWnd, (HMENU)2, g_hInst, NULL);

		CreateWindowA("BUTTON", "另存为…", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,

		  172, 6, 90, 26, hWnd, (HMENU)3, g_hInst, NULL);

		CreateWindowA("BUTTON", "关闭", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,

		  268, 6, 76, 26, hWnd, (HMENU)4, g_hInst, NULL);

		for (int id = 1;
 id <= 4;
 id++)

		SendMessageA(GetDlgItem(hWnd, id), WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);

		SetFocus(hWnd);

		break;

	case WM_PAINT: {

	PAINTSTRUCT ps;

		HDC hdc = BeginPaint(hWnd, &ps);

		RECT cr;
 GetClientRect(hWnd, &cr);

		FillRect(hdc, &cr, GetCachedBrush(RGB(255, 255, 255)));

		HFONT fm = CreateFontA(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,

		   OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,

		   FIXED_PITCH | FF_MODERN, "Consolas");

		HGDIOBJ oldF = SelectObject(hdc, fm);

		SetBkMode(hdc, TRANSPARENT);

		SetTextColor(hdc, RGB(0, 0, 0));

		char head[128];

		int total = (int)S->data.size();

		sprintf(head, "偏移     00 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F   ASCII");

		TextOutA(hdc, 10, 40, head, (int)strlen(head));

		sprintf(head, "%s  —  %d 字节", S->path.empty() ? "(未打开文件)" : S->path.c_str(), total);

		TextOutA(hdc, 10, 60, head, (int)strlen(head));

		int lineH = 18, y = 84;

		int rows = (cr.bottom - y - 8) / lineH;

		if (rows < 1) rows = 1;

		for (int r = 0;
 r < rows;
 r++) {

		int off = (S->top + r) * HEX_COLS;

	if (off >= total) break;

	char line[200] = "";

	sprintf(line, "%08X ", off);

	int pos = 9;

	std::string asc;

	for (int c = 0;
 c < HEX_COLS;
 c++) {

	int idx = off + c;

		if (idx < total) {

		sprintf(line + pos, "%02X ", (unsigned)S->data[idx]);

	pos += 3;

	unsigned char b = S->data[idx];

	asc += (b >= 32 && b < 127) ? (char)b : '.';

		}
 else {

		strcat(line, "   ");

	asc += ' ';

		}

	}

	// 选中字节反白

	if (S->sel >= off && S->sel < off + HEX_COLS) {

int col = S->sel - off;

		char hl[4] = "";

		sprintf(hl, "%02X", (unsigned)S->data[S->sel]);

		RECT hr = { 10 + 9 * 8 + col * 3 * 8, y + r * lineH,

		10 + 9 * 8 + col * 3 * 8 + 16, y + r * lineH + lineH }
;

		FillRect(hdc, &hr, GetCachedBrush(RGB(0, 0, 128)));

		SetTextColor(hdc, RGB(255, 255, 255));

		TextOutA(hdc, hr.left, y + r * lineH, hl, 2);

		SetTextColor(hdc, RGB(0, 0, 0));

	}

	strcat(line, " ");

	strcat(line, asc.c_str());

	TextOutA(hdc, 10, y + r * lineH, line, (int)strlen(line));

		}

		SelectObject(hdc, oldF);

		DeleteObject(fm);

		EndPaint(hWnd, &ps);

		break;

	}

	case WM_COMMAND: {

	int id = LOWORD(wParam);

		if (id == 1) {

		char file[MAX_PATH * 2] = "";

	OPENFILENAMEA ofn;

	memset(&ofn, 0, sizeof(ofn));

	ofn.lStructSize = sizeof(ofn);

	ofn.hwndOwner = hWnd;

	ofn.lpstrFilter = "所有文件\0*.*\0\0";

	ofn.lpstrFile = file;

	ofn.nMaxFile = sizeof(file);

	ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

	if (GetOpenFileNameA(&ofn)) {

	if (HexLoadFile(S, file)) {

		char tt[300];

	sprintf(tt, "十六进制编辑器 - %s", file);

	SetWindowTextA(hWnd, tt);

		}

		InvalidateRect(hWnd, NULL, TRUE);

	}

		}
 else if (id == 2) {

		if (S->path.empty()) { PostMessageA(hWnd, WM_COMMAND, 3, 0);
 break;
 }

	HexSaveFile(S, S->path.c_str());

	MessageBeep(MB_OK);

		}
 else if (id == 3) {

		char file[MAX_PATH * 2] = "";

	OPENFILENAMEA ofn;

	memset(&ofn, 0, sizeof(ofn));

	ofn.lStructSize = sizeof(ofn);

	ofn.hwndOwner = hWnd;

	ofn.lpstrFilter = "所有文件\0*.*\0\0";

	ofn.lpstrFile = file;

	ofn.nMaxFile = sizeof(file);

	ofn.Flags = OFN_OVERWRITEPROMPT;

	if (GetSaveFileNameA(&ofn)) {

	HexSaveFile(S, file);

		char tt[300];

		sprintf(tt, "十六进制编辑器 - %s", file);

		SetWindowTextA(hWnd, tt);

	}

		}
 else if (id == 4) {

		DestroyWindow(hWnd);

		}

		return 0;

	}

	case WM_LBUTTONDOWN: {

	int x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam);

		if (y >= 84) {

		int row = (y - 84) / 18;

	int col = (x - (10 + 9 * 8)) / 24;

	if (col >= 0 && col < HEX_COLS) {

	int idx = (S->top + row) * HEX_COLS + col;

		if (idx >= 0 && idx < (int)S->data.size()) {

		S->sel = idx;

	S->nib = 0;

	InvalidateRect(hWnd, NULL, FALSE);

		}

	}

		}

		break;

	}

	case WM_MOUSEWHEEL: {

	int delta = GET_WHEEL_DELTA_WPARAM(wParam);

		int rows = (int)S->data.size() / HEX_COLS + 1;

		S->top -= (delta > 0 ? 3 : -3);

		if (S->top < 0) S->top = 0;

		if (S->top > rows - 1) S->top = rows > 0 ? rows - 1 : 0;

		InvalidateRect(hWnd, NULL, FALSE);

		break;

	}

	case WM_CHAR: {

	char c = (char)wParam;

		if (c == 0x1B) { DestroyWindow(hWnd);
 break;
 }

		int v = -1;

		if (c >= '0' && c <= '9') v = c - '0';

		else if (c >= 'a' && c <= 'f') v = c - 'a' + 10;

		else if (c >= 'A' && c <= 'F') v = c - 'A' + 10;

		if (v < 0) break;

		if (S->sel < 0 || S->sel >= (int)S->data.size()) break;

		if (S->nib == 0) {

		S->pend = (unsigned char)(v << 4);

	S->nib = 1;

		}
 else {

		S->data[S->sel] = (unsigned char)(S->pend | (unsigned char)v);

	S->nib = 0;

	S->sel++;

		}

		InvalidateRect(hWnd, NULL, FALSE);

		break;

	}

	case WM_NCDESTROY:

	HexFree(hWnd);

		break;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}
static void HexEditOpen() {
	HWND ex = FindWindowA("Win31HexEdit", NULL);
	if (IsWindow(ex)) { SetForegroundWindow(ex);
 return;
 }
	CreateWin31Tool("Win31HexEdit", "十六进制编辑器", 760, 520, HexEditWndProc, 0, true);
}
// ======================== 俄罗斯方块（命令 351） ========================
struct TetState {
	int board[20][10];
      // 0 空，1 已落定

int piece, rot, px, py;
 // 当前方块

int next;
	int score, lines, level;
	bool paused, over;
	int dropMs;
}
;
static const char* TET_SHAPES[7][4] = {
	{ "....", "XXXX", "....", "...." }
,   // I
	{ "....", ".XX.", ".XX.", "...."
},   // O
	{ "....", ".XXX", "..X.", "...."
},   // T
	{ "....", ".XX.", "XX..", "...."
},   // S
	{ "....", "XX..", ".XX.", "...."
},   // Z
	{ "....", "XXX.", "..X.", "...."
},   // J
	{ "....", "XXX.", "X...", "...."
}    // L
};
static bool TetCell(int piece, int rot, int x, int y) {
	if (x < 0 || x > 3 || y < 0 || y > 3) return false;
	const char* s;
	switch (rot & 3) {
		case 0: return TET_SHAPES[piece][y][x] == 'X';

	case 1: s = TET_SHAPES[piece][3 - x];
 return s[y] == 'X';

	case 2: s = TET_SHAPES[piece][3 - y];
 return s[3 - x] == 'X';

	default: s = TET_SHAPES[piece][x];
 return s[3 - y] == 'X';
	}
}
static bool TetCollide(TetState* S, int piece, int rot, int px, int py) {
	for (int y = 0;
 y < 4;
 y++)
		for (int x = 0;
 x < 4;
 x++) {

	if (!TetCell(piece, rot, x, y)) continue;

		int bx = px + x, by = py + y;

		if (bx < 0 || bx > 9 || by > 19) return true;

		if (by >= 0 && S->board[by][bx]) return true;

	}
	return false;
}
static void TetNewPiece(TetState* S) {
	S->piece = S->next;
	S->next = rand() % 7;
	S->rot = 0;
	S->px = 3;
	S->py = 0;
	if (TetCollide(S, S->piece, S->rot, S->px, S->py)) S->over = true;
}
static void TetLock(TetState* S) {
	for (int y = 0;
 y < 4;
 y++)
		for (int x = 0;
 x < 4;
 x++)

	if (TetCell(S->piece, S->rot, x, y)) {

		int by = S->py + y, bx = S->px + x;

	if (by >= 0 && by < 20 && bx >= 0 && bx < 10) S->board[by][bx] = 1;

		}
	int cleared = 0;
	for (int y = 19;
 y >= 0;
 y--) {
		bool full = true;

	for (int x = 0;
 x < 10;
 x++) if (!S->board[y][x]) { full = false;
 break;
 }

	if (!full) continue;

	cleared++;

	for (int yy = y;
 yy > 0;
 yy--)

	for (int x = 0;
 x < 10;
 x++) S->board[yy][x] = S->board[yy - 1][x];

	for (int x = 0;
 x < 10;
 x++) S->board[0][x] = 0;

	y++;
	}
	if (cleared) {
		S->lines += cleared;

	S->score += (cleared == 1 ? 100 : cleared == 2 ? 300 : cleared == 3 ? 600 : 1000)

	* (S->level + 1);

	S->level = S->lines / 10;

	S->dropMs = 500 - S->level * 40;

	if (S->dropMs < 90) S->dropMs = 90;
	}
	TetNewPiece(S);
}
static void TetReset(HWND hWnd, TetState* S) {
	memset(S->board, 0, sizeof(S->board));
	S->score = 0;
 S->lines = 0;
 S->level = 0;
	S->paused = false;
 S->over = false;
	S->dropMs = 500;
	S->next = rand() % 7;
	TetNewPiece(S);
	SetTimer(hWnd, 1, S->dropMs, NULL);
	InvalidateRect(hWnd, NULL, TRUE);
}
static void TetDrawCell(HDC hdc, int x, int y, int cell, COLORREF col, bool bevel) {
	RECT r = { x, y, x + cell, y + cell }
;
	HBRUSH b = CreateSolidBrush(col);
	FillRect(hdc, &r, b);
	DeleteObject(b);
	if (bevel) Draw3DRect(hdc, &r, true);
}
LRESULT CALLBACK TetrisWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	TetState* S = (TetState*)GetWindowLongPtrA(hWnd, GWLP_USERDATA);
	switch (msg) {
		case WM_CREATE:

	S = new TetState();
 StateReg(hWnd, "俄罗斯方块");

		SetWindowLongPtrA(hWnd, GWLP_USERDATA, (LONG_PTR)S);

		SeedGameRandomOnce();

		TetReset(hWnd, S);

		break;

	case WM_TIMER:

	if (!S || S->paused || S->over) break;

		if (wParam == 1) {

		if (!TetCollide(S, S->piece, S->rot, S->px, S->py + 1)) S->py++;

	else TetLock(S);

	InvalidateRect(hWnd, NULL, FALSE);

		}

		break;

	case WM_KEYDOWN: {

	if (!S) break;

		int vk = (int)wParam;

		if (vk == VK_LEFT && !TetCollide(S, S->piece, S->rot, S->px - 1, S->py)) S->px--;

		else if (vk == VK_RIGHT && !TetCollide(S, S->piece, S->rot, S->px + 1, S->py)) S->px++;

		else if (vk == VK_DOWN) {

		if (!TetCollide(S, S->piece, S->rot, S->px, S->py + 1)) S->py++;

	else TetLock(S);

		}

		else if (vk == VK_UP) {

		int nr = (S->rot + 1) & 3;

	if (!TetCollide(S, S->piece, nr, S->px, S->py)) S->rot = nr;

	else if (!TetCollide(S, S->piece, nr, S->px - 1, S->py)) { S->rot = nr;
 S->px--;
 }

	else if (!TetCollide(S, S->piece, nr, S->px + 1, S->py)) { S->rot = nr;
 S->px++;
 }

		}

		else if (vk == VK_SPACE) {

		while (!TetCollide(S, S->piece, S->rot, S->px, S->py + 1)) S->py++;

	TetLock(S);

		}

		else if (vk == 'P') S->paused = !S->paused;

		else if (vk == VK_RETURN && S->over) TetReset(hWnd, S);

		InvalidateRect(hWnd, NULL, FALSE);

		break;

	}

	case WM_PAINT: {

	PAINTSTRUCT ps;

		HDC hdc = BeginPaint(hWnd, &ps);

		RECT cr;
 GetClientRect(hWnd, &cr);

		FillRect(hdc, &cr, GetCachedBrush(RGB(192, 192, 192)));

		if (!S) { EndPaint(hWnd, &ps);
 break;
 }

		int cell = 20, BX = 20, BY = 20;

		RECT field = { BX - 4, BY - 4, BX + 10 * cell + 4, BY + 20 * cell + 4 }
;

		HBRUSH hb = CreateSolidBrush(RGB(0, 0, 0));

		FillRect(hdc, &field, hb);

		DeleteObject(hb);

		for (int y = 0;
 y < 20;
 y++)

		for (int x = 0;
 x < 10;
 x++) {

	if (!S->board[y][x]) continue;

		TetDrawCell(hdc, BX + x * cell, BY + y * cell, cell, RGB(128, 128, 192), true);

	}

		for (int y = 0;
 y < 4;
 y++)

		for (int x = 0;
 x < 4;
 x++)

	if (TetCell(S->piece, S->rot, x, y)) {

		int by = S->py + y, bx = S->px + x;

	if (by >= 0) TetDrawCell(hdc, BX + bx * cell, BY + by * cell, cell, RGB(255, 255, 255), true);

		}

		int PX = BX + 10 * cell + 24;

		HFONT f = GetCachedFont(14, FW_BOLD, false, "SimSun");

		HGDIOBJ of = SelectObject(hdc, f);

		SetBkMode(hdc, TRANSPARENT);

		SetTextColor(hdc, RGB(0, 0, 0));

		char buf[96];

		sprintf(buf, "分数 %d", S->score);

		TextOutA(hdc, PX, BY, buf, (int)strlen(buf));

		sprintf(buf, "行数 %d", S->lines);

		TextOutA(hdc, PX, BY + 22, buf, (int)strlen(buf));

		sprintf(buf, "等级 %d", S->level + 1);

		TextOutA(hdc, PX, BY + 44, buf, (int)strlen(buf));

		TextOutA(hdc, PX, BY + 78, "下一个", 6);

		RECT nb = { PX - 2, BY + 98, PX + 4 * 14 + 4, BY + 98 + 4 * 14 + 4 }
;

		HBRUSH nbb = CreateSolidBrush(RGB(0, 0, 0));

		FillRect(hdc, &nb, nbb);

		DeleteObject(nbb);

		for (int y = 0;
 y < 4;
 y++)

		for (int x = 0;
 x < 4;
 x++)

	if (TetCell(S->next, 0, x, y))

		TetDrawCell(hdc, PX + x * 14, BY + 100 + y * 14, 14, RGB(255, 255, 255), false);

		TextOutA(hdc, PX, BY + 176, "← →  左右移", (int)strlen("← →  左右移"));

		TextOutA(hdc, PX, BY + 196, "↑     旋转", (int)strlen("↑     旋转"));

		TextOutA(hdc, PX, BY + 216, "空格  直接落底", (int)strlen("空格  直接落底"));

		TextOutA(hdc, PX, BY + 236, "P     暂停", (int)strlen("P     暂停"));

		TextOutA(hdc, PX, BY + 256, "回车  重新开始", (int)strlen("回车  重新开始"));

		if (S->paused) {

		SetTextColor(hdc, RGB(255, 255, 0));

	TextOutA(hdc, BX + 24, BY + 180, "已暂停", 6);

		}

		if (S->over) {

		SetTextColor(hdc, RGB(255, 64, 64));

	TextOutA(hdc, BX + 8, BY + 180, "游戏结束 - 按回车", 15);

		}

		SelectObject(hdc, of);

		EndPaint(hWnd, &ps);

		break;

	}

	case WM_DESTROY:

	KillTimer(hWnd, 1);

		if (S) { StateUnreg(hWnd);
 delete S;
 SetWindowLongPtrA(hWnd, GWLP_USERDATA, 0);
 }

		break;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}
static void TetrisOpen() {
	HWND w = FindWindowA("Win31Tetris", NULL);
	if (IsWindow(w)) { SetForegroundWindow(w);
 return;
 }
	CreateWin31Tool("Win31Tetris", "俄罗斯方块", 470, 470, TetrisWndProc, 0, false);
}
// ======================== 贪吃蛇（命令 352） ========================
#define SN_COLS 30
#define SN_ROWS 20
struct SnakeState {
	unsigned char body[SN_ROWS][SN_COLS];
	std::deque<std::pair<int, int> > seg;
   // 有序身体：seg.
	// front() 是头

int hx, hy;
	int dir;
           // 0 右 1 下 2 左 3 上

int len, score;
	int foodX, foodY;
	bool over, paused;
}
;
static void SnakePlaceFood(SnakeState* S) {
	for (int tries = 0;
 tries < 400;
 tries++) {
		int x = rand() % SN_COLS, y = rand() % SN_ROWS;

	if (!S->body[y][x]) { S->foodX = x;
 S->foodY = y;
 return;
 }
	}
}
static void SnakeReset(HWND hWnd, SnakeState* S) {
	memset(S->body, 0, sizeof(S->body));
	S->hx = 10;
 S->hy = 10;
	S->dir = 0;
 S->len = 3;
 S->score = 0;
	S->over = false;
 S->paused = false;
	S->seg.clear();
	for (int i = 0;
 i < 3;
 i++) {
		S->body[S->hy][S->hx - i] = 1;

	S->seg.push_back(std::make_pair(S->hx - i, S->hy));
	}
	SnakePlaceFood(S);
	SetTimer(hWnd, 1, 120, NULL);
	InvalidateRect(hWnd, NULL, TRUE);
}
LRESULT CALLBACK SnakeWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	SnakeState* S = (SnakeState*)GetWindowLongPtrA(hWnd, GWLP_USERDATA);
	switch (msg) {
		case WM_CREATE:

	S = new SnakeState();
 StateReg(hWnd, "贪吃蛇");

		SetWindowLongPtrA(hWnd, GWLP_USERDATA, (LONG_PTR)S);

		SeedGameRandomOnce();

		SnakeReset(hWnd, S);

		break;

	case WM_TIMER: {

	if (!S || S->over || S->paused || wParam != 1) break;

		if (S->len <= 2) break;

		int nx = S->hx + (S->dir == 0 ? 1 : S->dir == 2 ? -1 : 0);

		int ny = S->hy + (S->dir == 1 ? 1 : S->dir == 3 ? -1 : 0);

		if (nx < 0 || nx >= SN_COLS || ny < 0 || ny >= SN_ROWS) { S->over = true;
 break;
 }

		// 撞自己（尾巴这一格在没吃到食物时会腾出来，所以允许）

bool ate = (nx == S->foodX && ny == S->foodY);

		int tailX = S->seg.back().first, tailY = S->seg.back().second;

		if (S->body[ny][nx] && !(nx == tailX && ny == tailY && !ate)) { S->over = true;
 break;
 }

		S->hx = nx;
 S->hy = ny;

		S->body[ny][nx] = 1;

		S->seg.push_front(std::make_pair(nx, ny));

		if (ate) {

		S->score += 10;

	S->len++;

	SnakePlaceFood(S);

		}
 else {

		int tx = S->seg.back().first, ty = S->seg.back().second;

	S->seg.pop_back();

	S->body[ty][tx] = 0;

		}

		InvalidateRect(hWnd, NULL, FALSE);

		break;

	}

	case WM_KEYDOWN: {

	if (!S) break;

		int vk = (int)wParam;

		if (vk == VK_LEFT && S->dir != 0) S->dir = 2;

		else if (vk == VK_RIGHT && S->dir != 2) S->dir = 0;

		else if (vk == VK_UP && S->dir != 1) S->dir = 3;

		else if (vk == VK_DOWN && S->dir != 3) S->dir = 1;

		else if (vk == 'P') S->paused = !S->paused;

		else if (vk == VK_RETURN && S->over) SnakeReset(hWnd, S);

		break;

	}

	case WM_PAINT: {

	PAINTSTRUCT ps;

		HDC hdc = BeginPaint(hWnd, &ps);

		RECT cr;
 GetClientRect(hWnd, &cr);

		FillRect(hdc, &cr, GetCachedBrush(RGB(192, 192, 192)));

		if (!S) { EndPaint(hWnd, &ps);
 break;
 }

		int cell = 16, BX = 14, BY = 40;

		RECT field = { BX - 3, BY - 3, BX + SN_COLS * cell + 3, BY + SN_ROWS * cell + 3 }
;

		HBRUSH hb = CreateSolidBrush(RGB(0, 0, 0));

		FillRect(hdc, &field, hb);

		DeleteObject(hb);

		for (int y = 0;
 y < SN_ROWS;
 y++)

		for (int x = 0;
 x < SN_COLS;
 x++) {

	if (!S->body[y][x]) continue;

		bool head = (x == S->hx && y == S->hy);

		TetDrawCell(hdc, BX + x * cell, BY + y * cell, cell,

		head ? RGB(255, 255, 255) : RGB(96, 192, 96), false);

	}

		TetDrawCell(hdc, BX + S->foodX * cell, BY + S->foodY * cell, cell, RGB(255, 64, 64), false);

		HFONT f = GetCachedFont(14, FW_BOLD, false, "SimSun");

		HGDIOBJ of = SelectObject(hdc, f);

		SetBkMode(hdc, TRANSPARENT);

		SetTextColor(hdc, RGB(0, 0, 0));

		char buf[120];

		sprintf(buf, "得分 %d    长度 %d    ←→↑↓ 转向，P 暂停", S->score, S->len);

		TextOutA(hdc, BX, 12, buf, (int)strlen(buf));

		if (S->over) {

		SetTextColor(hdc, RGB(255, 0, 0));

	TextOutA(hdc, BX + 120, BY + 150, "撞了！按回车重来", 16);

		}

		if (S->paused) {

		SetTextColor(hdc, RGB(255, 255, 0));

	TextOutA(hdc, BX + 150, BY + 150, "暂停", 4);

		}

		SelectObject(hdc, of);

		EndPaint(hWnd, &ps);

		break;

	}

	case WM_DESTROY:

	KillTimer(hWnd, 1);

		if (S) { StateUnreg(hWnd);
 delete S;
 SetWindowLongPtrA(hWnd, GWLP_USERDATA, 0);
 }

		break;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}
static void SnakeOpen() {
	HWND w = FindWindowA("Win31Snake", NULL);
	if (IsWindow(w)) { SetForegroundWindow(w);
 return;
 }
	CreateWin31Tool("Win31Snake", "贪吃蛇", 520, 400, SnakeWndProc, 0, false);
}
// ======================== 写字板导出 PDF ========================// 每页文字先离屏画成 A4 位图，用 GDI+ 编码成 JPEG，再当 DCTDecode 图像塞进 PDF。// 这样中文不必嵌入字体，输出在任何 PDF 阅读器里都长得跟屏幕一样。
static bool WritePdfExport(const char* path, const std::string& text) {
	const int PW = 794, PH = 1123, LH = 22, TOP = 56, PER = 46;
	std::vector<std::string> lines;
	{
		HDC ref = CreateCompatibleDC(NULL);

	HFONT f = CreateFontA(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,

	  OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,

	  DEFAULT_PITCH | FF_DONTCARE, "SimSun");

	HGDIOBJ old = SelectObject(ref, f);

	std::string line;

	int width = 0;

	for (size_t i = 0;
 i <= text.size();
 i++) {

	char c = (i < text.size()) ? text[i] : '\n';

		if (c == '\r') continue;

		if (c == '\n') { lines.push_back(line);
 line.clear();
 width = 0;
 continue;
 }

		int need = ((unsigned char)c >= 0x80) ? 16 : 8;

		if (width + need > PW - 2 * 56) {

		lines.push_back(line);

	line.clear();

	width = 0;

		}

		line += c;

		width += need;

	}

	SelectObject(ref, old);

	DeleteObject(f);

	DeleteDC(ref);
	}
	int pageCount = (int)((lines.size() + PER - 1) / PER);
	if (pageCount < 1) pageCount = 1;
	std::vector<std::string> jpgs;
	HDC screen = GetDC(NULL);
	for (int p = 0;
 p < pageCount;
 p++) {
		HDC mdc = CreateCompatibleDC(screen);

	HBITMAP bmp = CreateCompatibleBitmap(screen, PW, PH);

	HGDIOBJ oldb = SelectObject(mdc, bmp);

	RECT full = { 0, 0, PW, PH }
;

	FillRect(mdc, &full, GetCachedBrush(RGB(255, 255, 255)));

	HFONT f = CreateFontA(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,

	  OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,

	  DEFAULT_PITCH | FF_DONTCARE, "SimSun");

	HGDIOBJ oldf = SelectObject(mdc, f);

	SetBkMode(mdc, TRANSPARENT);

	SetTextColor(mdc, RGB(0, 0, 0));

	for (int i = 0;
 i < PER;
 i++) {

	int idx = p * PER + i;

		if (idx >= (int)lines.size()) break;

		TextOutA(mdc, 56, TOP + i * LH, lines[idx].c_str(), (int)lines[idx].size());

	}

	char foot[64];

	sprintf(foot, "- %d -", p + 1);

	SIZE fsz = { 0, 0 }
;

	GetTextExtentPoint32A(mdc, foot, (int)strlen(foot), &fsz);

	TextOutA(mdc, (PW - fsz.cx) / 2, PH - 60, foot, (int)strlen(foot));

	SelectObject(mdc, oldf);

	DeleteObject(f);

	char tmp[MAX_PATH];

	GetTempPathA(MAX_PATH, tmp);

	sprintf(tmp + strlen(tmp), "win31pdf_%d.jpg", p);

	ImgSaveHBITMAP(bmp, tmp, "image/jpeg");

	jpgs.push_back(std::string(tmp));

	SelectObject(mdc, oldb);

	DeleteObject(bmp);

	DeleteDC(mdc);
	}
	ReleaseDC(NULL, screen);
	FILE* fp = fopen(path, "wb");
	if (!fp) return false;
	int totalObj = 2 + pageCount * 3;
	long* offs = new long[totalObj + 1];
	for (int i = 0;
 i <= totalObj;
 i++) offs[i] = 0;
	long pos = 0;
	char buf[512];
	fputs("%PDF-1.4\r\n", fp);
	pos = 8;
	offs[1] = pos;
	sprintf(buf, "1 0 obj\r\n<< /Type /Catalog /Pages 2 0 R >>\r\nendobj\r\n");
	fputs(buf, fp);
 pos += (long)strlen(buf);
	std::string kids;
	for (int p = 0;
 p < pageCount;
 p++) { sprintf(buf, "%d 0 R ", 3 + p * 3);
 kids += buf;
 }
	offs[2] = pos;
	sprintf(buf, "2 0 obj\r\n<< /Type /Pages /Count %d /Kids [ %s] >>\r\nendobj\r\n", pageCount, kids.c_str());
	fputs(buf, fp);
 pos += (long)strlen(buf);
	for (int p = 0;
 p < pageCount;
 p++) {
		int pageObj = 3 + p * 3, imgObj = 4 + p * 3, cntObj = 5 + p * 3;

	offs[pageObj] = pos;

	sprintf(buf, "%d 0 obj\r\n<< /Type /Page /Parent 2 0 R /MediaBox [0 0 595 842] "

	 "/Resources << /XObject << /Im0 %d 0 R >> >> /Contents %d 0 R >>\r\nendobj\r\n",

		pageObj, imgObj, cntObj);

	fputs(buf, fp);
 pos += (long)strlen(buf);

	FILE* jf = fopen(jpgs[p].c_str(), "rb");

	if (!jf) { fclose(fp);
 delete[] offs;
 return false;
 }

	fseek(jf, 0, SEEK_END);

	long jlen = ftell(jf);

	fseek(jf, 0, SEEK_SET);

	unsigned char* jbuf = new unsigned char[jlen];

	fread(jbuf, 1, jlen, jf);

	fclose(jf);

	offs[imgObj] = pos;

	sprintf(buf, "%d 0 obj\r\n<< /Type /XObject /Subtype /Image /Width %d /Height %d "

	 "/ColorSpace /DeviceRGB /BitsPerComponent 8 /Filter /DCTDecode /Length %ld >>\r\nstream\r\n",

		imgObj, PW, PH, jlen);

	fputs(buf, fp);
 pos += (long)strlen(buf);

	fwrite(jbuf, 1, jlen, fp);
 pos += jlen;

	fputs("\r\nendstream\r\nendobj\r\n", fp);
 pos += 25;

	delete[] jbuf;

	std::string content = "q 595 0 0 842 0 0 cm /Im0 Do Q\r\n";

	offs[cntObj] = pos;

	sprintf(buf, "%d 0 obj\r\n<< /Length %d >>\r\nstream\r\n", cntObj, (int)content.size());

	fputs(buf, fp);
 pos += (long)strlen(buf);

	fputs(content.c_str(), fp);
 pos += (long)content.size();

	fputs("endstream\r\nendobj\r\n", fp);
 pos += 20;
	}
	long xref = pos;
	fprintf(fp, "xref\r\n0 %d\r\n", totalObj + 1);
	fputs("0000000000 65535 f \r\n", fp);
	for (int i = 1;
 i <= totalObj;
 i++) fprintf(fp, "%010ld 00000 n \r\n", offs[i]);
	fprintf(fp, "trailer\r\n<< /Size %d /Root 1 0 R >>\r\nstartxref\r\n%ld\r\n%%%%EOF\r\n", totalObj + 1, xref);
	fclose(fp);
	delete[] offs;
	for (size_t i = 0;
 i < jpgs.size();
 i++) DeleteFileA(jpgs[i].c_str());
	return true;
}
// ======================== 通用输入框（模态） ========================
static HWND g_promptWnd = NULL, g_promptEdit = NULL;
static bool g_promptOK = false;
static std::string g_promptVal, g_promptInit;
static const char* g_promptLabel = "";
static LRESULT CALLBACK PromptEditProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	WNDPROC op = (WNDPROC)GetPropA(hWnd, "op");
	if (msg == WM_KEYDOWN && (wParam == VK_RETURN || wParam == VK_ESCAPE)) {
		PostMessageA(GetParent(hWnd), WM_COMMAND, wParam == VK_RETURN ? 1 : 2, 0);

	return 0;
	}
	return CallWindowProcA(op, hWnd, msg, wParam, lParam);
}
static LRESULT CALLBACK Win31PromptProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE: {

	RECT cr;
 GetClientRect(hWnd, &cr);

		CreateWindowA("STATIC", g_promptLabel, WS_CHILD | WS_VISIBLE,

		  14, 12, cr.right - 28, 20, hWnd, NULL, g_hInst, NULL);

		g_promptEdit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",

		   WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,

		   14, 36, cr.right - 28, 26, hWnd, (HMENU)10, g_hInst, NULL);

		SendMessageA(g_promptEdit, WM_SETFONT, (WPARAM)GetCachedFont(14, FW_NORMAL, false, "SimSun"), TRUE);

		SetWindowTextA(g_promptEdit, g_promptInit.c_str());

		SendMessageA(g_promptEdit, EM_SETSEL, 0, -1);

		WNDPROC op = (WNDPROC)SetWindowLongPtrA(g_promptEdit, GWLP_WNDPROC, (LONG_PTR)PromptEditProc);

		SetPropA(g_promptEdit, "op", (HANDLE)op);

		CreateWindowA("BUTTON", "确定", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,

		  cr.right - 196, cr.bottom - 46, 84, 30, hWnd, (HMENU)1, g_hInst, NULL);

		CreateWindowA("BUTTON", "取消", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,

		  cr.right - 100, cr.bottom - 46, 84, 30, hWnd, (HMENU)2, g_hInst, NULL);

		SetFocus(g_promptEdit);

		break;

	}

	case WM_COMMAND: {

	int id = LOWORD(wParam);

		if (id == 1) {

		char buf[1200] = "";

	GetDlgItemTextA(hWnd, 10, buf, sizeof(buf));

	g_promptVal = std::string(buf);

	g_promptOK = true;

	DestroyWindow(hWnd);

		}
 else if (id == 2) {

		g_promptOK = false;

	DestroyWindow(hWnd);

		}

		break;

	}

	case WM_CLOSE:

	g_promptOK = false;

		DestroyWindow(hWnd);

		break;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}
static std::string Win31Prompt(HWND owner, const char* title, const char* label, const char* init) {
	g_promptLabel = label;
	g_promptInit = init ? init : "";
	g_promptOK = false;
	g_promptVal.clear();
	g_promptWnd = CreateWin31Tool("Win31Prompt", title, 400, 178, Win31PromptProc, 0, false);
	if (!g_promptWnd) return std::string();
	if (owner) EnableWindow(owner, FALSE);
	ShowWindow(g_promptWnd, SW_SHOW);
	SetForegroundWindow(g_promptWnd);
	MSG msg;
	while (IsWindow(g_promptWnd) && GetMessageA(&msg, NULL, 0, 0)) {
		if (!IsDialogMessageA(g_promptWnd, &msg)) {

	TranslateMessage(&msg);

		DispatchMessageA(&msg);

	}
	}
	if (owner) { EnableWindow(owner, TRUE);
 SetForegroundWindow(owner);
 }
	return g_promptOK ? g_promptVal : std::string();
}
// ======================== 下载管理器（命令 353） ========================
#define DL_DIR "D:\\win3.1\\DOWNLOAD"
static HWND g_dlWnd = NULL;
static std::vector<std::string> g_dlFiles;
static void DlRefreshList(HWND hWnd) {
	HWND lb = GetDlgItem(hWnd, 20);
	if (!lb) return;
	SendMessageA(lb, LB_RESETCONTENT, 0, 0);
	g_dlFiles.clear();
	CreateDirectoryA(DL_DIR, NULL);
	WIN32_FIND_DATAA fd;
	HANDLE hf = FindFirstFileA(DL_DIR "\\*", &fd);
	if (hf != INVALID_HANDLE_VALUE) {
		do {

	if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;

		char line[320];

		char sz[40];

		unsigned long long by = (unsigned long long)fd.nFileSizeHigh * 4294967296ULL + fd.nFileSizeLow;

		if (by < 1024) sprintf(sz, "%llu B", by);

		else if (by < 1024ULL * 1024) sprintf(sz, "%.1f KB", (double)by / 1024.0);

		else sprintf(sz, "%.1f MB", (double)by / 1048576.0);

		sprintf(line, "%-26s  %6s", fd.cFileName, sz);

		SendMessageA(lb, LB_ADDSTRING, 0, (LPARAM)line);

		char full[MAX_PATH];

		sprintf(full, "%s\\%s", DL_DIR, fd.cFileName);

		g_dlFiles.push_back(std::string(full));

	}
 while (FindNextFileA(hf, &fd));

	FindClose(hf);
	}
	char st[400];
	sprintf(st, "下载目录：%s（%d 个文件）", DL_DIR, (int)g_dlFiles.size());
	SetDlgItemTextA(hWnd, 31, st);
}
static void DlDoDownload(HWND hWnd) {
	char url[2048] = "", name[256] = "";
	GetDlgItemTextA(hWnd, 10, url, sizeof(url));
	GetDlgItemTextA(hWnd, 11, name, sizeof(name));
	if (!url[0]) { SetDlgItemTextA(hWnd, 31, "先在上面填网址（http / https / ftp 都行）");
 return;
 }
	if (!name[0]) {
		const char* q = strrchr(url, '/');

	if (q && q[1]) strcpy(name, q + 1);

	else strcpy(name, "download.bin");

	char* qm = strchr(name, '?');

	if (qm) *qm = 0;

	if (!name[0]) strcpy(name, "download.bin");
	}
	char save[MAX_PATH];
	sprintf(save, "%s\\%s", DL_DIR, name);
	CreateDirectoryA(DL_DIR, NULL);
	SetDlgItemTextA(hWnd, 31, "正在下载...");
	HRESULT hr = URLDownloadToFileA(NULL, url, save, 0, NULL);
	char st[600];
	if (hr == S_OK) sprintf(st, "下载完成：%s", save);
	else sprintf(st, "下载失败（0x%08X）：%s", (unsigned)hr, url);
	SetDlgItemTextA(hWnd, 31, st);
	DlRefreshList(hWnd);
}
static LRESULT CALLBACK DownloadMgrProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE: {

	RECT cr;
 GetClientRect(hWnd, &cr);

		CreateWindowA("STATIC", "网址", WS_CHILD | WS_VISIBLE, 10, 16, 40, 18, hWnd, NULL, g_hInst, NULL);

		CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",

	   WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,

	   54, 10, cr.right - 64, 26, hWnd, (HMENU)10, g_hInst, NULL);

		CreateWindowA("STATIC", "保存为", WS_CHILD | WS_VISIBLE, 10, 50, 48, 18, hWnd, NULL, g_hInst, NULL);

		CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",

	   WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,

	   56, 44, cr.right - 254, 26, hWnd, (HMENU)11, g_hInst, NULL);

		SetWindowTextA(GetDlgItem(hWnd, 10), "http://");

		CreateWindowA("BUTTON", "下载", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,

		  cr.right - 184, 44, 76, 26, hWnd, (HMENU)1, g_hInst, NULL);

		CreateWindowA("BUTTON", "清空网址", WS_CHILD | WS_VISIBLE,

		  cr.right - 102, 44, 92, 26, hWnd, (HMENU)9, g_hInst, NULL);

		CreateWindowA("STATIC", "", WS_CHILD | WS_VISIBLE | SS_PATHELLIPSIS,

		  10, 76, cr.right - 20, 20, hWnd, (HMENU)31, g_hInst, NULL);

		CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", "",

		   WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,

		   10, 100, cr.right - 20, cr.bottom - 148, hWnd, (HMENU)20, g_hInst, NULL);

		CreateWindowA("BUTTON", "打开", WS_CHILD | WS_VISIBLE, 10, cr.bottom - 42, 76, 28, hWnd, (HMENU)2, g_hInst, NULL);

		CreateWindowA("BUTTON", "删除", WS_CHILD | WS_VISIBLE, 92, cr.bottom - 42, 76, 28, hWnd, (HMENU)3, g_hInst, NULL);

		CreateWindowA("BUTTON", "刷新", WS_CHILD | WS_VISIBLE, 174, cr.bottom - 42, 76, 28, hWnd, (HMENU)4, g_hInst, NULL);

		CreateWindowA("BUTTON", "打开文件夹", WS_CHILD | WS_VISIBLE, 256, cr.bottom - 42, 110, 28, hWnd, (HMENU)5, g_hInst, NULL);

		CreateWindowA("BUTTON", "关闭", WS_CHILD | WS_VISIBLE, cr.right - 86, cr.bottom - 42, 76, 28, hWnd, (HMENU)6, g_hInst, NULL);

		DlRefreshList(hWnd);

		SetFocus(GetDlgItem(hWnd, 10));

		break;

	}

	case WM_SIZE: {

	RECT cr;
 GetClientRect(hWnd, &cr);

		HWND lb = GetDlgItem(hWnd, 20);

		if (lb) MoveWindow(lb, 10, 100, cr.right - 20, cr.bottom - 148, TRUE);

		break;

	}

	case WM_COMMAND: {

	int id = LOWORD(wParam);

		if (id == 1) DlDoDownload(hWnd);

		else if (id == 9) SetDlgItemTextA(hWnd, 10, "");

		else if (id == 2 || id == 3) {

		int sel = (int)SendDlgItemMessageA(hWnd, 20, LB_GETCURSEL, 0, 0);

	if (sel < 0 || sel >= (int)g_dlFiles.size()) { SetDlgItemTextA(hWnd, 31, "先在列表里选一个文件");
 break;
 }

	std::string p = g_dlFiles[sel];

	if (id == 2) ShellExecuteA(hWnd, "open", p.c_str(), NULL, NULL, SW_SHOWNORMAL);

	else {

	if (MessageBoxA(hWnd, ("确定删除这个文件？\n\n" + p).c_str(), "下载管理器", MB_YESNO | MB_ICONQUESTION) == IDYES) {

		DeleteFileA(p.c_str());

	DlRefreshList(hWnd);

		}

	}

		}

		else if (id == 4) DlRefreshList(hWnd);

		else if (id == 5) {

		CreateDirectoryA(DL_DIR, NULL);

	ShellExecuteA(hWnd, "open", DL_DIR, NULL, NULL, SW_SHOWNORMAL);

		}

		else if (id == 6) DestroyWindow(hWnd);

		break;

	}

	case WM_DESTROY:

	g_dlWnd = NULL;

		break;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}
static void DownloadMgrOpen() {
	if (g_dlWnd && IsWindow(g_dlWnd)) {
		ShowWindow(g_dlWnd, SW_RESTORE);

	SetForegroundWindow(g_dlWnd);

	return;
	}
	g_dlWnd = CreateWin31Tool("Win31DlMgr", "下载管理器", 600, 460, DownloadMgrProc, 0, false);
}
// ======================== C++ 多文件项目（命令 354） ========================
static HWND g_projWnd = NULL;
static std::vector<std::string> g_projFiles;
static char g_projPath[MAX_PATH] = "";
static void ProjRefresh(HWND hWnd) {
	HWND lb = GetDlgItem(hWnd, 20);
	if (!lb) return;
	SendMessageA(lb, LB_RESETCONTENT, 0, 0);
	for (size_t i = 0;
 i < g_projFiles.size();
 i++)
		SendMessageA(lb, LB_ADDSTRING, 0, (LPARAM)g_projFiles[i].c_str());
	char st[420];
	sprintf(st, "项目：%s（%d 个源文件）", g_projPath[0] ? g_projPath : "(未保存)", (int)g_projFiles.size());
	SetDlgItemTextA(hWnd, 31, st);
}
static bool ProjSave(const char* path) {
	FILE* f = fopen(path, "wb");
	if (!f) return false;
	fprintf(f, "# Win31 C++ Project v1\r\n");
	for (size_t i = 0;
 i < g_projFiles.size();
 i++)
		fprintf(f, "%s\r\n", g_projFiles[i].c_str());
	fclose(f);
	strcpy(g_projPath, path);
	return true;
}
static bool ProjLoad(const char* path) {
	FILE* f = fopen(path, "rb");
	if (!f) return false;
	g_projFiles.clear();
	char line[1200];
	while (fgets(line, sizeof(line), f)) {
		std::string s(line);

	while (!s.empty() && (s[s.size()-1] == '\r' || s[s.size()-1] == '\n')) s.erase(s.size()-1);

	if (s.empty() || s[0] == '#' || s[0] == ';') continue;

	g_projFiles.push_back(s);
	}
	fclose(f);
	strcpy(g_projPath, path);
	return true;
}
static std::string ProjExePath() {
	char exe[MAX_PATH] = "";
	if (g_projPath[0]) {
		strcpy(exe, g_projPath);

	char* dot = strrchr(exe, '.');

	if (dot) *dot = 0;

	strcat(exe, ".exe");
	}
 else if (!g_projFiles.empty()) {
		strcpy(exe, g_projFiles[0].c_str());

	char* dot = strrchr(exe, '.');

	if (dot) *dot = 0;

	strcat(exe, ".exe");
	}
	return std::string(exe);
}
static void ProjAddFile(HWND hWnd) {
	char path[MAX_PATH] = "";
	OPENFILENAMEA ofn;
	ZeroMemory(&ofn, sizeof(ofn));
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = hWnd;
	ofn.lpstrFilter = "C/C++ 源文件\0*.cpp;*.cc;*.cxx;*.c\0所有文件\0*.*\0";
	ofn.lpstrFile = path;
	ofn.nMaxFile = MAX_PATH;
	ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
	if (!GetOpenFileNameA(&ofn)) return;
	for (size_t i = 0;
 i < g_projFiles.size();
 i++)
		if (_stricmp(g_projFiles[i].c_str(), path) == 0) return;
	g_projFiles.push_back(std::string(path));
	ProjRefresh(hWnd);
}
static void ProjCompile(HWND hWnd, bool runAfter) {
	if (g_projFiles.empty()) { SetDlgItemTextA(hWnd, 31, "项目里还没有源文件，先“添加文件”");
 return;
 }
	std::string exe = ProjExePath();
	if (exe.empty()) { SetDlgItemTextA(hWnd, 31, "无法确定输出 exe 路径，请先保存项目");
 return;
 }
	std::string cmd = "\"" + std::string(g_gppPath) + "\"";
	for (size_t i = 0;
 i < g_projFiles.size();
 i++) cmd += " \"" + g_projFiles[i] + "\"";
	cmd += " -o \"" + exe + "\" -std=c++17 -Wall";
	SetDlgItemTextA(hWnd, 31, "正在编译...");
	SetDlgItemTextA(hWnd, 30, "");
	std::string result = RunCmdCapture(cmd.c_str());
	SetDlgItemTextA(hWnd, 30, result.c_str());
	if (result.find("error:") == std::string::npos) {
		char st[420];

	sprintf(st, "编译成功 -> %s", exe.c_str());

	SetDlgItemTextA(hWnd, 31, st);

	if (runAfter) ShellExecuteA(hWnd, "open", exe.c_str(), NULL, NULL, SW_SHOWNORMAL);
	}
 else {
		SetDlgItemTextA(hWnd, 31, "编译失败，错误见下方输出");
	}
}
static LRESULT CALLBACK ProjectMgrProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_CREATE: {

	RECT cr;
 GetClientRect(hWnd, &cr);

		CreateWindowA("STATIC", "", WS_CHILD | WS_VISIBLE | SS_PATHELLIPSIS,

		  10, 8, cr.right - 20, 20, hWnd, (HMENU)31, g_hInst, NULL);

		CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", "",

		   WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY,

		   10, 32, cr.right - 20, 120, hWnd, (HMENU)20, g_hInst, NULL);

		CreateWindowA("BUTTON", "新建项目", WS_CHILD | WS_VISIBLE, 10, 158, 96, 28, hWnd, (HMENU)1, g_hInst, NULL);

		CreateWindowA("BUTTON", "打开项目", WS_CHILD | WS_VISIBLE, 112, 158, 96, 28, hWnd, (HMENU)2, g_hInst, NULL);

		CreateWindowA("BUTTON", "添加文件", WS_CHILD | WS_VISIBLE, 214, 158, 96, 28, hWnd, (HMENU)3, g_hInst, NULL);

		CreateWindowA("BUTTON", "移除", WS_CHILD | WS_VISIBLE, 316, 158, 76, 28, hWnd, (HMENU)4, g_hInst, NULL);

		CreateWindowA("BUTTON", "编译", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 398, 158, 76, 28, hWnd, (HMENU)5, g_hInst, NULL);

		CreateWindowA("BUTTON", "编译并运行", WS_CHILD | WS_VISIBLE, 480, 158, 110, 28, hWnd, (HMENU)6, g_hInst, NULL);

		CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",

		   WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | ES_READONLY,

		   10, 194, cr.right - 20, cr.bottom - 248, hWnd, (HMENU)30, g_hInst, NULL);

		CreateWindowA("BUTTON", "关闭", WS_CHILD | WS_VISIBLE, cr.right - 86, cr.bottom - 42, 76, 28, hWnd, (HMENU)7, g_hInst, NULL);

		HFONT mono = GetCachedFont(14, FW_NORMAL, false, "Consolas");

		SendMessageA(GetDlgItem(hWnd, 30), WM_SETFONT, (WPARAM)mono, TRUE);

		ProjRefresh(hWnd);

		break;

	}

	case WM_SIZE: {

	RECT cr;
 GetClientRect(hWnd, &cr);

		HWND lb = GetDlgItem(hWnd, 20), ed = GetDlgItem(hWnd, 30);

		if (lb) MoveWindow(lb, 10, 32, cr.right - 20, 120, TRUE);

		if (ed) MoveWindow(ed, 10, 194, cr.right - 20, cr.bottom - 248, TRUE);

		HWND cbtn = GetDlgItem(hWnd, 7);

		if (cbtn) MoveWindow(cbtn, cr.right - 86, cr.bottom - 42, 76, 28, TRUE);

		break;

	}

	case WM_COMMAND: {

	int id = LOWORD(wParam);

		if (id == 1) {

		char path[MAX_PATH] = "";

	OPENFILENAMEA ofn;
 ZeroMemory(&ofn, sizeof(ofn));

	ofn.lStructSize = sizeof(ofn);
 ofn.hwndOwner = hWnd;

	ofn.lpstrFilter = "Win31 C++ 项目\0*.w31p;*.W31P\0所有文件\0*.*\0";

	ofn.lpstrFile = path;
 ofn.nMaxFile = MAX_PATH;

	ofn.lpstrDefExt = "w31p";

	ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;

	if (!GetSaveFileNameA(&ofn)) break;

	g_projFiles.clear();

	ProjSave(path);

	ProjRefresh(hWnd);

		}

		else if (id == 2) {

		char path[MAX_PATH] = "";

	OPENFILENAMEA ofn;
 ZeroMemory(&ofn, sizeof(ofn));

	ofn.lStructSize = sizeof(ofn);
 ofn.hwndOwner = hWnd;

	ofn.lpstrFilter = "Win31 C++ 项目\0*.w31p;*.W31P\0所有文件\0*.*\0";

	ofn.lpstrFile = path;
 ofn.nMaxFile = MAX_PATH;

	ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

	if (!GetOpenFileNameA(&ofn)) break;

	if (ProjLoad(path)) ProjRefresh(hWnd);

		}

		else if (id == 3) ProjAddFile(hWnd);

		else if (id == 4) {

		int sel = (int)SendDlgItemMessageA(hWnd, 20, LB_GETCURSEL, 0, 0);

	if (sel >= 0 && sel < (int)g_projFiles.size()) {

	g_projFiles.erase(g_projFiles.begin() + sel);

		ProjRefresh(hWnd);

	}

		}

		else if (id == 5) ProjCompile(hWnd, false);

		else if (id == 6) ProjCompile(hWnd, true);

		else if (id == 7) DestroyWindow(hWnd);

		break;

	}

	case WM_DESTROY:

	g_projWnd = NULL;

		break;
	}
	return DefWindowProcA(hWnd, msg, wParam, lParam);
}
static void ProjectMgrOpen() {
	if (g_projWnd && IsWindow(g_projWnd)) {
		ShowWindow(g_projWnd, SW_RESTORE);

	SetForegroundWindow(g_projWnd);

	return;
	}
	g_projWnd = CreateWin31Tool("Win31Proj", "C++ 项目", 640, 500, ProjectMgrProc, 0, false);
}
// __APPEND_ANCHOR__// ---- Tab 焦点：只处理 Tab/Shift+Tab，不碰 Esc/Enter，免得更早的逻辑被 IsDialogMessage 吃掉 ----
struct TabCtx { HWND arr[128];
 int n;
 }
;
static BOOL CALLBACK TabEnumProc(HWND h, LPARAM lp) {
	TabCtx* c = (TabCtx*)lp;
	if (!IsWindowVisible(h) || !IsWindowEnabled(h)) return TRUE;
	LONG st = GetWindowLong(h, GWL_STYLE);
	if (st & WS_DISABLED) return TRUE;
	{ char cls0[64] = "";
 GetClassNameA(h, cls0, 64);
 if (!_stricmp(cls0, "Static")) return TRUE;
 }
	// 老控件不一定带 WS_TABSTOP，按类名兜一层，Tab 才能真正走起来

char cls[64] = "";
	GetClassNameA(h, cls, 64);
	bool byClass = (!_stricmp(cls, "BUTTON") || !_stricmp(cls, "EDIT") ||

		!strncmp(cls, "COMBOBOX", 8) || !_stricmp(cls, "LISTBOX") ||

		!_stricmp(cls, "SysListView32") || !_stricmp(cls, "SysTreeView32") ||

		!strncmp(cls, "RichEdit", 8) || !_stricmp(cls, "msctls_trackbar32") ||

		!_stricmp(cls, "msctls_updown32"));
	if ((st & WS_TABSTOP) || byClass) {
		if (c->n < 128) c->arr[c->n++] = h;
	}
	return TRUE;
}
static bool TabMoveFocus(HWND top, bool shift) {
	TabCtx c;
	c.n = 0;
	EnumChildWindows(top, TabEnumProc, (LPARAM)&c);
	if (c.n <= 0) return false;
	HWND cur = GetFocus();
	int idx = -1;
	for (int i = 0;
 i < c.n;
 i++) if (c.arr[i] == cur) { idx = i;
 break;
 }
	int next;
	if (shift) next = (idx <= 0) ? c.n - 1 : idx - 1;
	else next = (idx < 0 || idx + 1 >= c.n) ? 0 : idx + 1;
	SetFocus(c.arr[next]);
	return true;
}
static bool TopIsWin31(HWND top) {
	char cls[64] = "";
	GetClassNameA(top, cls, 64);
	return strncmp(cls, "Win31", 5) == 0;
}
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,

		   LPSTR lpCmdLine, int nCmdShow) {
	SetConsoleOutputCP(CP_UTF8);
	// 主线程按 STA 初始化 COM：WebView2（IE 窗口）、Shell 对话框、拖放都要 COM 单元。
	// 原来只有下载工作线程
	// CoInitializeEx(MTA)，主线程从未初始化，靠碰巧能跑。
	HRESULT hrCom =
CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
	// 命令行参数：/saver 直接进屏保、/open:文件 启动后打开、/noini 不读配置、/reset 重置配置

bool bootSaver = false, bootNoIni = false, bootReset = false;
	std::string cliPdfSrc, cliPdfDst, cliHtmlSrc, cliHtmlDst;
	std::string bootOpen;
	{
		std::string cmd = lpCmdLine ? lpCmdLine : "";

	// 按空格分词（支持带引号的路径）

	std::vector<std::string> toks;

	std::string cur;

bool inQuote = false;

	for (size_t i = 0;
 i < cmd.size();
 i++) {

	char c = cmd[i];

		if (c == '"') { inQuote = !inQuote;
 continue;
 }

		if (c == ' ' && !inQuote) {

		if (!cur.empty()) { toks.push_back(cur);
 cur.clear();
 }

	continue;

		}

		cur += c;

	}

	if (!cur.empty()) toks.push_back(cur);

	for (size_t i = 0;
 i < toks.size();
 i++) {

	std::string t = toks[i];

		std::string low = t;

		for (size_t k = 0;
 k < low.size();
 k++) low[k] = (char)tolower((unsigned char)low[k]);

		if (low == "/saver" || low == "-saver") bootSaver = true;

		else if (low == "/noini" || low == "-noini") bootNoIni = true;

		else if (low == "/reset" || low == "-reset") bootReset = true;

		else if (low.compare(0, 6, "/open:") == 0 || low.compare(0, 6, "-open:") == 0)

		bootOpen = t.substr(6);

		else if (low.compare(0, 7, "/open:\"") == 0)

		bootOpen = t.substr(6);

	else if (low == "/pdf" && i + 2 < toks.size()) {

		cliPdfSrc = toks[i + 1];
 cliPdfDst = toks[i + 2];

		}

		else if (low == "/html" && i + 2 < toks.size()) {

		cliHtmlSrc = toks[i + 1];
 cliHtmlDst = toks[i + 2];

		}

	}

	FILE* blog = fopen("D:\\win3.1\\BOOT.LOG", "ab");

	if (blog) {

	fprintf(blog, "cmdline=[%s]\r\n", cmd.c_str());

		fprintf(blog, "  parsed: saver=%d noini=%d reset=%d open=[%s]\r\n",

	bootSaver ? 1 : 0, bootNoIni ? 1 : 0, bootReset ? 1 : 0, bootOpen.c_str());

		fclose(blog);

	}

	if (bootReset) {

	DeleteFileA("D:\\win3.1\\WIN.INI");

		FILE* b2 = fopen("D:\\win3.1\\BOOT.LOG", "ab");

		if (b2) { fprintf(b2, "reset: WIN.INI removed (下次用默认配置启动)\r\n");
 fclose(b2);
 }

	}
	}
	// GDI+ 初始化（用于加载 jpg/png 壁纸）
	GdiplusStartupInput gdiplusStartupInput;
	ULONG_PTR gdiplusToken = 0;

GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);
// 命令行导出（无需开窗口）： Win31Desktop.exe /pdf 源.md 目标.pdf ，/html 同理
	if (!cliPdfSrc.
empty() || !cliHtmlSrc.empty()) {
		std::string src = cliPdfSrc.empty() ? cliHtmlSrc : cliPdfSrc;

	std::string text;

	{

	FILE* f = fopen(src.c_str(), "rb");

		if (!f) { GdiplusShutdown(gdiplusToken);
 return 2;
 }

		char buf[4096];

		size_t n;

		while ((n = fread(buf, 1, sizeof(buf), f)) > 0) text.append(buf, n);

		fclose(f);

	}

	int rc = 0;

	if (!cliPdfSrc.empty()) rc = WritePdfExport(cliPdfDst.c_str(), text) ? 0 : 3;

	else {

	std::string html = IEMdToHtml(text, "文档");

		FILE* f = fopen(cliHtmlDst.c_str(), "wb");

		if (!f) rc = 3;

		else { if (!html.empty()) fwrite(html.data(), 1, html.size(), f);
 fclose(f);
 }

	}

	GdiplusShutdown(gdiplusToken);

	return rc;
	}
	// 单实例：已有实例时把 /open 的文件转给正在运行的那个，然后退出
	{

HANDLE hSingle = CreateMutexA(NULL, FALSE, "Win31Desktop_SingleInstance_Mutex");

	if (hSingle && GetLastError() == ERROR_ALREADY_EXISTS) {

	HWND prev = FindWindowA(DESKTOP_CLASS, NULL);

		if (prev) {

		if (!bootOpen.empty()) {

	FILE* f = fopen("D:\\win3.1\\OPENREQ.TXT", "wb");

		if (f) {

		fputs(bootOpen.c_str(), f);

	fclose(f);

		}

		BOOL ok = PostMessageA(prev, WM_APP + 99, 0, 0);

		FILE* bf2 = fopen("D:\\win3.1\\BOOT.LOG", "ab");

		if (bf2) {

		fprintf(bf2, "forward: prev=0x%p posted=%d err=%lu\r\n",

		(void*)prev, ok ? 1 : 0, GetLastError());

	fclose(bf2);

		}

	}

	ShowWindow(prev, SW_RESTORE);

	SetForegroundWindow(prev);

		}
 else {

		FILE* bf3 = fopen("D:\\win3.1\\BOOT.LOG", "ab");

	if (bf3) { fprintf(bf3, "forward: 找不到正在运行的桌面窗口\r\n");
 fclose(bf3);
 }

		}

		return 0;

	}
	}
	// 高 DPI：按显示器 DPI 真实绘制，避免系统拉伸造成的模糊；老系统退回系统级感知
	{

typedef BOOL (WINAPI* PfnSetCtx)(void*);

	typedef BOOL (WINAPI* PfnSetAware)(void);

	HMODULE u32 = GetModuleHandleA("user32.dll");

	if (u32) {

	PfnSetCtx setCtx = (PfnSetCtx)GetProcAddress(u32, "SetProcessDpiAwarenessContext");

		if (setCtx) setCtx((void*)-4);
          // PER_MONITOR_AWARE_V2

	else {

	PfnSetAware setAware = (PfnSetAware)
GetProcAddress(u32, "SetProcessDPIAware");

	if (setAware) setAware();

		}

	}
	}

	g_hInst = hInstance;
	SeedGameRandomOnce();

		// 加载 RichEdit 控件库（代码高亮编辑器用）

LoadLibraryA("Riched20.dll");

	// 创建虚拟 C 盘目录（文件管理器的唯一根目录）

CreateDirectoryA(g_virtualRoot, NULL);

	INITCOMMONCONTROLSEX icex;
	icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
	icex.dwICC = ICC_WIN95_CLASSES | ICC_LISTVIEW_CLASSES;
	InitCommonControlsEx(&icex);

	if (!RegisterWindowClasses(hInstance)) {
		MessageBox(NULL, "注册窗口类失败！", "错误", MB_OK | MB_ICONERROR);

	return 1;
	}
	W31RegisterPart09Classes(hInstance);   // #12 程序项属性对话框的窗口类

	// 桌面本身就是主窗：也剥掉系统标题栏，和所有应用窗一样自绘 Win3.1 标题栏
	g_hDesktop =
CreateWindowEx(0, DESKTOP_CLASS, "Windows 3.1 桌面模拟器",

		WS_POPUP | WS_THICKFRAME | WS_CLIPCHILDREN | WS_SYSMENU |

		WS_MINIMIZEBOX | WS_MAXIMIZEBOX,

		CW_USEDEFAULT, CW_USEDEFAULT, 1000, 700,

		NULL, NULL, hInstance, NULL);

	if (!g_hDesktop) {
		MessageBox(NULL, "创建窗口失败！", "错误", MB_OK | MB_ICONERROR);

	return 1;
	}

	if (g_hDesktop) {
		SubRec rec;

	rec.hWnd = g_hDesktop;

	rec.orig = (WNDPROC)SetWindowLongPtr(g_hDesktop, GWLP_WNDPROC, (LONG_PTR)AppChromeProc);

	g_subs.push_back(rec);

	SetWindowPos(g_hDesktop, NULL, 0, 0, 0, 0,

	 SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
	}
	EnsureWin31Wallpaper();
	{
		// #30 多显示器：开启时把桌面铺到整个虚拟屏幕（SM_XVIRTUALSCREEN…），否则只占主屏工作区

	RECT r;

bool multi = IniGetInt("display", "MultiMonitor", 1) != 0;

	if (multi) {

	r.left = GetSystemMetrics(SM_XVIRTUALSCREEN);

		r.top = GetSystemMetrics(SM_YVIRTUALSCREEN);

		r.right = r.left + GetSystemMetrics(SM_CXVIRTUALSCREEN);

		r.bottom = r.top + GetSystemMetrics(SM_CYVIRTUALSCREEN);

	}

	if (!multi || (r.right - r.left) <= 0 || (r.bottom - r.top) <= 0) {

	RECT wa;

		if (SystemParametersInfoA(SPI_GETWORKAREA, 0, &wa, 0)) r = wa;

	}

	SetWindowPos(g_hDesktop, NULL, r.left, r.top, r.right - r.left, r.bottom - r.top,

	 SWP_NOZORDER | SWP_NOACTIVATE);
	}
	// 启动先过 MS-DOS 风格命令行：输 win 才进桌面（复刻 3.x 必须从 DOS 引导的历史行为）；
	// 直通参数（屏保 / 重置 / 打开文件 / pdf / html）不弹引导壳，直接进桌面。
	if (!bootSaver && !bootReset && bootOpen.empty() && cliPdfSrc.empty() && cliHtmlSrc.empty())
		RunBootDOSShell();

	ShowWindow(g_hDesktop, nCmdShow);
	// 从最小化的父进程（控制台/脚本）启动时会继承 SW_SHOWMINIMIZED，桌面一上来就是 -32000，
	// 这里统一按正常窗口显示，免得用户看到“点开没反应”
	if (
IsIconic(g_hDesktop)) ShowWindow(g_hDesktop, SW_RESTORE);
	UpdateWindow(g_hDesktop);
	// 桌面显示后再显示预置的程序窗口（WM_CREATE 阶段创建会因桌面未显示而被系统隐藏）
	for (
HWND hw : g_appWindows) {
		ShowWindow(hw, SW_SHOW);

	UpdateWindow(hw);
	}

	// 读取 WIN.INI 中的壁纸、配色、图案、屏保、窗口位置
	if (!bootNoIni) {

LoadSettings();
	}
 else {
		FILE* b3 = fopen("D:\\win3.1\\BOOT.LOG", "ab");

	if (b3) { fprintf(b3, "noini: 跳过 WIN.INI，使用默认桌面设置\r\n");
 fclose(b3);
 }

	BuildPatternBitmap();
	}
	SndLoad();
                  // 声音方案（[sounds] 段）

CurLoadSettings();
          // 光标方案（只改本程序窗口类）

FontMgrLoad();
              // 把 D:\win3.1\Fonts 里装过的字体重新加载
	if (g_soundOn) {

	if (!
SndPlayEvent("Startup"))

	PlaySoundA("D:\\win3.1\\START.WAV", NULL, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
	}
	if (g_showWallpaper && g_currentWallpaper[0]) {
		if (g_hWallpaper) DeleteObject(g_hWallpaper);

	g_hWallpaper = LoadWallpaper(g_currentWallpaper);
	}
	BuildPatternBitmap();
	InvalidateRect(g_hDesktop, NULL, TRUE);
	// #31 主题文件初始化并套用上次主题；#29 深色模式跟随系统；#32 托盘图标；#24 WEP 退出链注册（按逆序执行）

ThemeInit();
	ApplyColorScheme();
	TrayInit(g_hDesktop);
	WepRegister("移除托盘图标", TrayRemove);
	WepRegister("关闭网络邻居广播", NbStop);
	WepRegister("关闭局域网共享", ShareStop);
	WepRegister("保存 WIN.INI", SaveSettings);
	WepRegister("保存会话布局", W31SessionSave);
	ImeInit();
	SetTimer(g_hDesktop, 9200, 2000, NULL);
   // #26 对话框标题跟随语言

	// 局域网共享：上次开启过就接着开
	if (
IniGetInt("share", "Enabled", 0) != 0) {
		int sp = IniGetInt("share", "Port", 8080);

	if (sp < 1024 || sp > 65000) sp = 8080;

	if (!ShareStart(sp)) {

	char b2[256];

		sprintf(b2, "局域网共享端口 %d 监听失败（可能被占用）。菜单“网络共享”里关掉再开启即可换端口。", sp);

		MessageBoxA(g_hDesktop, b2, "网络共享", MB_OK | MB_ICONWARNING);

	}
	}
	// Dr.Watson：尽早装上未处理异常过滤器（恢复对话框、/open 打开文件时崩了也要能记录）

SetUnhandledExceptionFilter(DrWatsonFilter);
	// 系统保留组合（Ctrl+Esc / Win+L）只能靠低级键盘钩子拦
	g_hKbHook =
SetWindowsHookEx(WH_KEYBOARD_LL, LowLevelKbProc, GetModuleHandle(NULL), 0);
	g_hMsHook2 = SetWindowsHookEx(WH_MOUSE_LL, LowLevelMsProc, GetModuleHandle(NULL), 0);
	BuildAccelTables();

	// 启动画面（/saver 直接进屏保时不显示）
	if (!bootSaver)
ShowBootSplash();
	// “启动”组里的程序项逐个跑起来（Win3.1 真实行为）

PMRunStartupGroup();
	N1InstallAll();        // #3 菜单循环 / #7 位置校正 / #10 键盘 / 助记符冲突检测
	// #13 会话恢复：上次退出时开着的程序窗口，这次摆回原位（/noini 时不恢复）
	if (!bootNoIni) W31SessionRestore();
	// /open:文件 —— 启动后直接打开（按扩展名分派到记事本/写字板/画图/文件管理器）
	if (!bootOpen.
empty()) {
		FILE* b4 = fopen("D:\\win3.1\\BOOT.LOG", "ab");

	if (b4) { fprintf(b4, "open: %s\r\n", bootOpen.c_str());
 fclose(b4);
 }

	DispatchOpenPath(bootOpen.c_str(), g_hDesktop);
	}
	// /reset —— 用默认配置重新落一份干净的 WIN.INI
	if (bootReset) {

SaveSettings();

	FILE* b6 = fopen("D:\\win3.1\\BOOT.LOG", "ab");

	if (b6) { fprintf(b6, "reset: 已写回默认 WIN.INI\r\n");
 fclose(b6);
 }
	}
	// 自动保存崩溃恢复提示（有快照且上次不是正常退出时弹一次）

RecoverPromptRestore(g_hDesktop);
	// /saver —— 启动后立刻进屏保（按当前屏保类型）
	if (bootSaver) {

	FILE* b5 =
fopen("D:\\win3.1\\BOOT.LOG", "ab");

	if (b5) { fprintf(b5, "saver: 立即启动屏幕保护\r\n");
 fclose(b5);
 }

	StartScreenSaver();
	}
	// Dr.Watson：过滤器已在主窗口建好之后、恢复提示之前安装

	MSG msg;
	while (
GetMessage(&msg, NULL, 0, 0)) {
		// 系统级加速键表（ACCEL）：按消息所属窗口的类名选表，命中则转成 WM_COMMAND

bool done = false;

	if (msg.hwnd) {

	HACCEL ha = AccelForClass(msg.hwnd);

		if (ha) done = TranslateAcceleratorA(msg.hwnd, ha, &msg) != 0;

	}

	if (!done && g_hAccelGlobal && g_hDesktop)

	done = TranslateAcceleratorA(g_hDesktop, g_hAccelGlobal, &msg) != 0;

	if (done) continue;

	// Tab / Shift+Tab 在我们自己的窗口里换焦点

	if (msg.message == WM_KEYDOWN && msg.wParam == VK_TAB && msg.hwnd) {

HWND top = GetAncestor(msg.hwnd, GA_ROOT);

		if (top && TopIsWin31(top) && TabMoveFocus(top, (GetKeyState(VK_SHIFT) & 0x8000) != 0))

		continue;

	}

	TranslateMessage(&msg);

	DispatchMessage(&msg);
	}

	if (g_hKbHook) UnhookWindowsHookEx(g_hKbHook);
	if (g_hMsHook2) UnhookWindowsHookEx(g_hMsHook2);
   // 鼠标钩子也要卸载，别残留在系统里
	if (g_soundOn)
PlaySoundA("D:\\win3.1\\EXIT.WAV", NULL, SND_FILENAME | SND_SYNC | SND_NODEFAULT);
	WepRunAll();
     // #24 按注册逆序跑退出回调，过程写 D:\win3.1\WEP.LOG

ShareStop();

	GdiplusShutdown(gdiplusToken);
	if (SUCCEEDED(hrCom)) CoUninitialize();
	return (int)msg.wParam;
}
// ======================== #14 窗口操作日志（CBT 钩子，可开关） ========================
static bool g_wlogOn = false;
static HHOOK g_wlogHook = NULL;
static void WLogLine(const char* fmt, ...) {
	if (!g_wlogOn) return;
	char msg[600];
	va_list ap;
	va_start(ap, fmt);
	_vsnprintf(msg, sizeof(msg) - 1, fmt, ap);
	va_end(ap);
	msg[sizeof(msg) - 1] = 0;
	FILE* f = fopen("D:\\win3.1\\WINDOW.LOG", "ab");
	if (!f) return;
	SYSTEMTIME st;
	GetLocalTime(&st);
	fprintf(f, "%02d:%02d:%02d.%03d  %s\r\n", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds, msg);
	fclose(f);
}
static const char* WLogClsName(HWND h, char* cls, int n) {
	cls[0] = 0;
	if (h) GetClassNameA(h, cls, n);
	return cls;
}
static LRESULT CALLBACK WLogCbtProc(int nCode, WPARAM wParam, LPARAM lParam) {
	if (g_wlogOn && nCode >= 0) {
		HWND h = (HWND)wParam;

	char cls[80], t[160];

	WLogClsName(h, cls, sizeof(cls));

	t[0] = 0;

	if (h) GetWindowTextA(h, t, sizeof(t));

	if (nCode == HCBT_CREATEWND)

	WLogLine("create   %p  %-24s \"%s\"", (void*)h, cls, t);

	else if (nCode == HCBT_DESTROYWND)

	WLogLine("destroy  %p  %-24s \"%s\"", (void*)h, cls, t);

	else if (nCode == HCBT_ACTIVATE)

	WLogLine("activate %p  %-24s \"%s\"", (void*)h, cls, t);

	else if (nCode == HCBT_MOVESIZE) {

	RECT r = {0, 0, 0, 0}
;

		if (h) GetWindowRect(h, &r);

		WLogLine("move     %p  %-24s \"%s\"  %ld,%ld %ldx%ld", (void*)h, cls, t,

	 (long)r.left, (long)r.top, (long)(r.right - r.left), (long)(r.bottom - r.top));

	}
	}
	return CallNextHookEx(g_wlogHook, nCode, wParam, lParam);
}
static bool WLogIsOn() { return g_wlogOn;
 }
static void WLogSetOn(bool on) {
	if (on == g_wlogOn) return;
	g_wlogOn = on;
	if (on) {
		FILE* f = fopen("D:\\win3.1\\WINDOW.LOG", "ab");

	if (f) { fprintf(f, "=== 窗口操作日志开始 ===\r\n");
 fclose(f);
 }

	g_wlogHook = SetWindowsHookExA(WH_CBT, WLogCbtProc, NULL, GetCurrentThreadId());
	}
 else if (g_wlogHook) {
		UnhookWindowsHookEx(g_wlogHook);

	g_wlogHook = NULL;
	}
}
// ======================== #2 关闭全部窗口 ========================
struct CloseAllState { int closed, skipped, failed;
 std::string failNames;
 }
;
static bool CloseAllIsTextDoc(const char* cls) {
	return !strcmp(cls, "Win31Notepad") || !strcmp(cls, "Win31Write");
}
// 文档窗口里有没有东西（没有脏标记，用编辑框非空当近似判据）
static bool CloseAllHasContent(HWND h) {
	HWND e = FindWindowExA(h, NULL, "Edit", NULL);
	if (!e) e = FindWindowExA(h, NULL, "RichEdit20A", NULL);
	if (!e) e = FindWindowExA(h, NULL, "RICHEDIT", NULL);
	if (!e) return false;
	int n = (int)SendMessageA(e, WM_GETTEXTLENGTH, 0, 0);
	return n > 0;
}
static void CloseAllAppWindows(HWND owner) {
	std::vector<HWND> v;
	HWND h = GetWindow(GetDesktopWindow(), GW_CHILD);
	(void)h;
	// 本进程的顶层窗口全部过一遍（桌面、程序管理器、任务列表、输入法候选条不关）
	for (
HWND w = GetTopWindow(NULL);
 w;
 w = GetWindow(w, GW_HWNDNEXT)) {
		DWORD pid = 0;

	GetWindowThreadProcessId(w, &pid);

	if (pid != GetCurrentProcessId()) continue;

	if (!IsWindowVisible(w)) continue;

	char cls[80] = "", t[160] = "";

	GetClassNameA(w, cls, sizeof(cls));

	GetWindowTextA(w, t, sizeof(t));

	if (!t[0]) continue;

	if (!strcmp(cls, "Win31Desktop") || !strcmp(cls, "Win31ProgMan")) continue;

	if (!strcmp(cls, "Win31TaskList") || !strcmp(cls, "Win31TaskBlack")) continue;

	if (!strcmp(cls, "Win31ImeCand")) continue;

	if (w == owner) continue;

	v.push_back(w);
	}
	if (v.empty()) {
		ShowToast("没有可关闭的窗口", 1800);

	return;
	}
	CloseAllState st = {0, 0, 0};
	int ask = MessageBoxA(owner, "要关闭所有应用程序窗口吗？\r\n有内容的记事本 / 写字板会逐个确认。",

		  "关闭全部窗口", MB_YESNO | MB_ICONQUESTION);
	if (ask != IDYES) return;
	for (size_t i = 0;
 i < v.size();
 i++) {
		HWND w = v[i];

	if (!IsWindow(w)) continue;

	char cls[80] = "", t[160] = "";

	GetClassNameA(w, cls, sizeof(cls));

	GetWindowTextA(w, t, sizeof(t));

	if (CloseAllIsTextDoc(cls) && CloseAllHasContent(w)) {

	char q[400];

		_snprintf(q, sizeof(q) - 1, "「%s」里的内容可能还没保存。\r\n仍然关闭这个窗口吗？", t);

		if (MessageBoxA(owner, q, "关闭全部窗口", MB_YESNO | MB_ICONWARNING) != IDYES) {

		st.skipped++;

	continue;

		}

	}

	PostMessageA(w, WM_CLOSE, 0, 0);

	for (int k = 0;
 k < 15 && IsWindow(w);
 k++) Sleep(20);
   // 给窗口 300 ms 收尾

	if (
IsWindow(w)) {

	DestroyWindow(w);
                                     // 同一进程，直接销毁兜底

	for (
int k = 0;
 k < 10 && IsWindow(w);
 k++) Sleep(20);

	}

	if (IsWindow(w)) {

	st.failed++;

		if (!st.failNames.empty()) st.failNames += "、";

		st.failNames += t;

	}
 else {

	st.closed++;

	}
	}
	// 任务列表同步刷新
	if (g_hTaskList &&
IsWindow(g_hTaskList)) {
		HWND lst = GetDlgItem(g_hTaskList, 10);

	if (lst) TaskListRefresh(lst);
	}
	char msg[600];
	_snprintf(msg, sizeof(msg) - 1, "关闭全部窗口：成功 %d 个，跳过 %d 个，失败 %d 个。%s%s",

	  st.closed, st.skipped, st.failed,

	  st.failed ? "\r\n失败：" : "", st.failNames.c_str());
	MessageBoxA(owner, msg, "关闭全部窗口", MB_OK | (st.failed ? MB_ICONWARNING : MB_ICONINFORMATION));
}

// ============================================================================
// part09.inc
// ============================================================================
// ==================== part09.inc —— 80 项清单 N1（1–14）新增子系统 ====================
// 目的：把这一批里「新增能力」集中放在一个干净的分片里，尽量少动 part01/part08 这些
// 历史分片（它们体量大、互相耦合深）。这里只依赖前面已经存在的公开函数。
//
//   #3  菜单键盘循环 + 助记符冲突检测
//   #4  统一输入校验框架（W31Validate）
//   #7  窗口位置恢复的多显示器边界校正
//   #9  菜单状态统一表（启用/勾选/单选/默认项）
//   #10 全键盘可达性（Tab 顺序规整、容器传递、焦点可见）
//   #11 统一拖放目标注册
//   #12 程序项属性专用对话框（命令行/工作目录/快捷键/运行方式）
//   #13 会话恢复（退出记录窗口，下次启动摆回去）

// ==================== #7 多显示器/分辨率边界校正 ====================
static void W31ClampRectToWorkArea(RECT* r) {
	if (!r) return;
	RECT wa = { 0, 0, 1024, 768 };
	MONITORINFO mi;
	mi.cbSize = sizeof(mi);
	HMONITOR mon = MonitorFromRect(r, MONITOR_DEFAULTTONEAREST);
	if (mon && GetMonitorInfoA(mon, &mi)) wa = mi.rcWork;
	int w = r->right - r->left, h = r->bottom - r->top;
	int maxW = wa.right - wa.left, maxH = wa.bottom - wa.top;
	if (w > maxW) w = maxW;
	if (h > maxH) h = maxH;
	int x = r->left, y = r->top;
	if (x + w > wa.right) x = wa.right - w;
	if (y + h > wa.bottom) y = wa.bottom - h;
	if (x < wa.left) x = wa.left;
	if (y < wa.top) y = wa.top;
	r->left = x;
	r->top = y;
	r->right = x + w;
	r->bottom = y + h;
}

// 把窗口从屏幕外拉回来（保存的坐标来自另一台机器 / 显示器拔掉之后都靠这个兜底）
static void W31ClampWindowToWorkArea(HWND h) {
	if (!h || !IsWindow(h) || IsIconic(h) || !IsWindowVisible(h)) return;
	RECT r;
	GetWindowRect(h, &r);
	RECT c = r;
	W31ClampRectToWorkArea(&c);
	if (c.left != r.left || c.top != r.top || c.right != r.right || c.bottom != r.bottom) {
		SetWindowPos(h, NULL, c.left, c.top, c.right - c.left, c.bottom - c.top,
			SWP_NOZORDER | SWP_NOACTIVATE);
	}
}

// ==================== #10 全键盘可达性 ====================
// 按「先上后下、同一行先左后右」重排 WS_TABSTOP，并把不可见/禁用的控件排除出 Tab 链
struct W31TabEnt { HWND h; int x, y, idx; };
static int __cdecl W31CmpTab(const void* a, const void* b) {
	const W31TabEnt* p = (const W31TabEnt*)a;
	const W31TabEnt* q = (const W31TabEnt*)b;
	if (p->y != q->y) return p->y - q->y;
	if (p->x != q->x) return p->x - q->x;
	return p->idx - q->idx;
}
static void W31OrderTabStops(HWND parent) {
	if (!parent) return;
	std::vector<W31TabEnt> v;
	int idx = 0;
	for (HWND c = GetWindow(parent, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT), idx++) {
		if (!(GetWindowLongA(c, GWL_STYLE) & WS_TABSTOP)) continue;
		if (!IsWindowVisible(c) || !IsWindowEnabled(c)) {
			SetWindowLongA(c, GWL_STYLE, GetWindowLongA(c, GWL_STYLE) & ~WS_TABSTOP);
			continue;
		}
		RECT r;
		GetWindowRect(c, &r);
		MapWindowPoints(NULL, parent, (POINT*)&r, 2);
		W31TabEnt e = { c, r.left, r.top, idx };
		v.push_back(e);
	}
	if (v.size() < 2) return;
	qsort(&v[0], v.size(), sizeof(W31TabEnt), W31CmpTab);
	HWND prev = NULL;
	for (size_t i = 0; i < v.size(); i++) {
		SetWindowPos(v[i].h, prev, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
		prev = v[i].h;
	}
}
// 让自绘对话框里的方向键/Tab/回车都按标准对话框走
static void W31MakeKeyboardFriendly(HWND h) {
	if (!h) return;
	LONG ex = GetWindowLongA(h, GWL_EXSTYLE);
	SetWindowLongA(h, GWL_EXSTYLE, ex | WS_EX_CONTROLPARENT);
	W31OrderTabStops(h);
}

// 绘制焦点框（自绘按钮/列表用，保证键盘走位时能看见焦点）
static void W31DrawFocusRectIfFocused(HDC dc, HWND ctrl) {
	if (!dc || !ctrl) return;
	if (GetFocus() != ctrl) return;
	RECT r;
	GetClientRect(ctrl, &r);
	InflateRect(&r, -2, -2);
	DrawFocusRect(dc, &r);
}

// ==================== #9 菜单状态统一表 ====================
struct W31MenuState { int id; unsigned char enabled, checked, radio, isDefault; };

static void W31ApplyMenuStateRec(HMENU m, const W31MenuState* s, int n) {
	if (!m) return;
	int cnt = GetMenuItemCount(m);
	for (int i = 0; i < cnt; i++) {
		int id = GetMenuItemID(m, i);
		if (id > 0) {
			for (int k = 0; k < n; k++) {
				if (s[k].id != id) continue;
				UINT f = MF_BYCOMMAND;
				f |= s[k].enabled ? MF_ENABLED : MF_GRAYED;
				if (s[k].radio) {
					f |= MF_CHECKED * (s[k].checked ? 1 : 0);
				} else {
					f |= s[k].checked ? MF_CHECKED : MF_UNCHECKED;
				}
				if (s[k].isDefault) f |= MF_DEFAULT;
				EnableMenuItem(m, id, f);
				CheckMenuItem(m, id, s[k].checked ? MF_CHECKED : MF_UNCHECKED);
				SetMenuDefaultItem(m, s[k].isDefault ? id : 0, FALSE);
				break;
			}
		}
		HMENU sub = GetSubMenu(m, i);
		if (sub) W31ApplyMenuStateRec(sub, s, n);
	}
}
static void W31ApplyMenuState(HMENU m, const W31MenuState* s, int n) {
	if (!m || !s) return;
	W31ApplyMenuStateRec(m, s, n);
}

// ==================== #3 菜单键盘循环 ====================
// Windows 自带菜单到顶/到底就停住；这里在菜单消息循环里补上首尾回绕
static int W31MenuHiliteIndex(HMENU m) {
	int cnt = GetMenuItemCount(m);
	for (int i = 0; i < cnt; i++) {
		UINT st = GetMenuState(m, i, MF_BYPOSITION);
		if (st != (UINT)-1 && (st & MF_HILITE)) return i;
	}
	return -1;
}
static HWND W31FindMenuWindow(void) {
	HWND a = GetActiveWindow();
	if (a) {
		char cls[64] = "";
		GetClassNameA(a, cls, 64);
		if (!strcmp(cls, "#32768")) return a;
	}
	HWND f = FindWindowA("#32768", NULL);
	return f;
}
static LRESULT CALLBACK W31MenuLoopProc(int code, WPARAM wParam, LPARAM lParam) {
	if (code == MSGF_MENU && lParam) {
		MSG* msg = (MSG*)lParam;
		if (msg->message == WM_KEYDOWN && (msg->wParam == VK_UP || msg->wParam == VK_DOWN)) {
			HWND mw = W31FindMenuWindow();
			HMENU hm = mw ? GetMenu(mw) : NULL;
			if (hm) {
				int cnt = GetMenuItemCount(hm);
				int cur = W31MenuHiliteIndex(hm);
				if (cur < 0) cur = (msg->wParam == VK_UP) ? 0 : cnt - 1;
				if (msg->wParam == VK_UP && cur == 0) {
					PostMessageA(mw, WM_KEYDOWN, VK_END, 0);
					return 1;
				}
				if (msg->wParam == VK_DOWN && cur == cnt - 1) {
					PostMessageA(mw, WM_KEYDOWN, VK_HOME, 0);
					return 1;
				}
			}
		}
	}
	return CallNextHookEx(NULL, code, wParam, lParam);
}
static HHOOK g_hMenuHook = NULL;
static void W31MenuHookInstall() {
	if (!g_hMenuHook) g_hMenuHook = SetWindowsHookExA(WH_MSGFILTER, W31MenuLoopProc, NULL, GetCurrentThreadId());
}

// Alt 助记符冲突检测：同一个弹出菜单里两处用了同一个字母，键盘就只认第一个
static int W31MnemonicConflicts(HMENU m, char* report, size_t cap, int depth) {
	int found = 0;
	if (!m) return 0;
	int cnt = GetMenuItemCount(m), ids[64];
	memset(ids, 0, sizeof(ids));
	int used[26];
	memset(used, 0, sizeof(used));
	for (int i = 0; i < cnt && i < 64; i++) {
		char txt[128] = "";
		GetMenuStringA(m, i, txt, sizeof(txt), MF_BYPOSITION);
		for (int k = 0; txt[k]; k++) {
			if (txt[k] != '&' || !txt[k + 1]) continue;
			char c = txt[k + 1];
			int idx = (c >= 'A' && c <= 'Z') ? c - 'A' : ((c >= 'a' && c <= 'z') ? c - 'a' : ((c >= '0' && c <= '9') ? 26 : -1));
			if (idx < 0 || idx >= 26) continue;
			if (used[idx]) {
				found++;
				if (report && strlen(report) + 80 < cap)
					sprintf(report + strlen(report), "菜单里 &%c 重复（第 %d 项）\n", c, i + 1);
			}
			used[idx] = 1;
			break;
		}
	}
	for (int i = 0; i < cnt; i++) {
		HMENU sub = GetSubMenu(m, i);
		if (sub) found += W31MnemonicConflicts(sub, report, cap, depth + 1);
	}
	return found;
}
static void W31CheckMnemonicConflicts() {
	char rep[512] = "";
	int n = W31MnemonicConflicts(GetMenu(g_hDesktop), rep, sizeof(rep), 0);
	if (n <= 0) return;
	WLogLine("助记符冲突 %d 处：\n%s", n, rep);
	ShowToast("菜单助记符有冲突，已记入 WINDOW.LOG", 2600);
}

// ==================== #4 统一输入校验框架 ====================
enum {
	W31V_NONEMPTY = 1,
	W31V_LEN = 2,
	W31V_CHARSET = 4,
	W31V_RANGE = 8
};
struct W31Rule {
	int id;              // 控件 id
	unsigned need;       // W31V_* 组合
	int minLen, maxLen;  // W31V_LEN
	const char* charset; // W31V_CHARSET（允许出现的字符集合）
	int minVal, maxVal;  // W31V_RANGE
	const char* label;   // 出错时提示用的名字
};

static bool W31Validate(HWND dlg, const W31Rule* rules, int n, char* err, size_t errCap) {
	if (!dlg || !rules) return true;
	for (int i = 0; i < n; i++) {
		const W31Rule& r = rules[i];
		char buf[1024] = "";
		GetDlgItemTextA(dlg, r.id, buf, sizeof(buf));
		const char* label = r.label ? r.label : "输入框";
		if ((r.need & W31V_NONEMPTY) && !buf[0]) {
			sprintf(err, "“%s”不能为空。", label);
			goto bad;
		}
		if (r.need & W31V_LEN) {
			int len = (int)strlen(buf);
			if (r.minLen > 0 && len < r.minLen) {
				sprintf(err, "“%s”至少 %d 个字符。", label, r.minLen);
				goto bad;
			}
			if (r.maxLen > 0 && len > r.maxLen) {
				sprintf(err, "“%s”最多 %d 个字符。", label, r.maxLen);
				goto bad;
			}
		}
		if ((r.need & W31V_CHARSET) && r.charset && buf[0]) {
			if (strspn(buf, r.charset) != strlen(buf)) {
				sprintf(err, "“%s”含有不允许的字符。", label);
				goto bad;
			}
		}
		if ((r.need & W31V_RANGE) && buf[0]) {
			int v = atoi(buf);
			if (v < r.minVal || v > r.maxVal) {
				sprintf(err, "“%s”应在 %d 到 %d 之间。", label, r.minVal, r.maxVal);
				goto bad;
			}
		}
		continue;
	bad:
		{
			HWND c = GetDlgItem(dlg, r.id);
			if (c) {
				SetFocus(c);
				SendMessageA(c, EM_SETSEL, 0, -1);
			}
			return false;
		}
	}
	return true;
}

// ==================== #11 统一拖放目标注册 ====================
typedef bool (*W31DropFn)(HWND h, HDROP drop);
struct W31DropTarget { char cls[40]; W31DropFn fn; };
static std::vector<W31DropTarget> g_dropTargets;

static void W31DropRegister(const char* cls, W31DropFn fn) {
	if (!cls || !fn) return;
	for (size_t i = 0; i < g_dropTargets.size(); i++) {
		if (!strcmp(g_dropTargets[i].cls, cls)) { g_dropTargets[i].fn = fn; return; }
	}
	W31DropTarget t;
	strncpy(t.cls, cls, sizeof(t.cls) - 1);
	t.cls[sizeof(t.cls) - 1] = 0;
	t.fn = fn;
	g_dropTargets.push_back(t);
}
static bool W31DropDispatch(HWND h, HDROP drop) {
	if (!h || !drop) return false;
	char cls[64] = "";
	GetClassNameA(h, cls, 64);
	for (size_t i = 0; i < g_dropTargets.size(); i++) {
		if (!strcmp(g_dropTargets[i].cls, cls)) {
			bool ok = g_dropTargets[i].fn(h, drop);
			if (!ok) ShowToast("这个窗口不接受这种拖放内容", 2000);
			return true;
		}
	}
	// 没登记的窗口交回原来的分派逻辑，不在这里吞掉
	return false;
}

// ==================== #13 会话恢复 ====================
// 退出时记下「哪些程序窗口开着 + 位置」，下次启动摆回去（不恢复内容，只恢复窗口）
struct W31SessionEnt { int appType; RECT rc; };
static std::vector<W31SessionEnt> g_sessPending;

static int W31AppTypeOfWindow(HWND h) {
	char cls[64] = "";
	GetClassNameA(h, cls, 64);
	if (!strcmp(cls, "Win31Notepad")) return APP_NOTEPAD;
	if (!strcmp(cls, "Win31Write")) return APP_WRITE;
	if (!strcmp(cls, "Win31Paint")) return APP_PAINT;
	if (!strcmp(cls, "Win31Calc")) return APP_CALCULATOR;
	if (!strcmp(cls, "Win31Cardfile")) return APP_CARDFILE;
	if (!strcmp(cls, "Win31Calendar")) return APP_CALENDAR;
	if (!strcmp(cls, "Win31Terminal")) return APP_TERMINAL;
	if (!strcmp(cls, "Win31FileMan")) return APP_FILEMAN;
	if (!strcmp(cls, "Win31CtrlPanel")) return APP_CONTROL;
	if (!strcmp(cls, "Win31FredOS")) return APP_FREDOS;
	return -1;
}

// 会话写在独立文件里：WIN.INI 会被整套重写，放进去容易被覆盖掉
static const char* W31SessFile() { return "D:\\win3.1\\SESSION.INI"; }
static int W31SessGetInt(const char* key, int def) {
	return (int)GetPrivateProfileIntA("session", key, def, W31SessFile());
}
static void W31SessSetInt(const char* key, int v) {
	char b[32];
	sprintf(b, "%d", v);
	WritePrivateProfileStringA("session", key, b, W31SessFile());
}
static void W31SessGetStr(const char* key, const char* def, char* out, int cap) {
	GetPrivateProfileStringA("session", key, def, out, cap, W31SessFile());
}
static void W31SessSetStr(const char* key, const char* v) {
	WritePrivateProfileStringA("session", key, v, W31SessFile());
}

static void W31SessionSave() {
	if (W31SessGetInt("Restore", 1) == 0) { W31SessSetInt("Count", 0); return; }
	int n = 0;
	for (size_t i = 0; i < g_appWindows.size(); i++) {
		HWND h = g_appWindows[i];
		if (!IsWindow(h) || !IsWindowVisible(h)) continue;
		int t = W31AppTypeOfWindow(h);
		if (t < 0) continue;
		RECT r;
		GetWindowRect(h, &r);
		char k[48];
		sprintf(k, "W%d", n);
		char v[128];
		sprintf(v, "%d,%ld,%ld,%ld,%ld", t, r.left, r.top, r.right - r.left, r.bottom - r.top);
		W31SessSetStr(k, v);
		n++;
		if (n >= 24) break;
	}
	// 窗口全关掉时不要用 0 覆盖上一次的好快照（否则退出瞬间就把恢复信息擦掉了）
	if (n == 0) return;
	W31SessSetInt("Count", n);
	WLogLine("会话已保存：%d 个窗口", n);
}

// 常驻快照：定时器每 2 秒来一次，只有窗口集合真的变了才落盘
static std::string g_sessLastSig;
static void W31SessionSnapshot() {
	std::string sig;
	int n = 0;
	for (size_t i = 0; i < g_appWindows.size(); i++) {
		HWND h = g_appWindows[i];
		if (!IsWindow(h) || !IsWindowVisible(h)) continue;
		int t = W31AppTypeOfWindow(h);
		if (t < 0) continue;
		RECT r;
		GetWindowRect(h, &r);
		char b[128];
		sprintf(b, "%d@%ld,%ld,%ld,%ld;", t, r.left, r.top, r.right - r.left, r.bottom - r.top);
		sig += b;
		n++;
		if (n >= 24) break;
	}
	if (sig == g_sessLastSig) return;
	g_sessLastSig = sig;
	W31SessionSave();
}

static void W31SessionRestore() {
	if (W31SessGetInt("Restore", 1) == 0) return;
	int n = W31SessGetInt("Count", 0);
	if (n <= 0 || n > 24) return;
	for (int i = 0; i < n; i++) {
		char k[48], v[128] = "";
		sprintf(k, "W%d", i);
		W31SessGetStr(k, "", v, sizeof(v));
		if (!v[0]) continue;
		int t = 0;
		long x = 0, y = 0, w = 0, h = 0;
		if (sscanf(v, "%d,%ld,%ld,%ld,%ld", &t, &x, &y, &w, &h) != 5) continue;
		if (t < 0 || w <= 0 || h <= 0) continue;
		RECT r = { x, y, x + w, y + h };
		W31ClampRectToWorkArea(&r);
		W31SessionEnt e;
		e.appType = t;
		e.rc = r;
		g_sessPending.push_back(e);
	}
	if (g_sessPending.empty()) return;
	W31SessSetInt("Count", 0);   // 恢复过就清掉，避免每次开机反复弹出同一批窗口
	// 逐项启动后再摆位（启动后窗口才存在）
	for (size_t i = 0; i < g_sessPending.size(); i++) {
		RECT& r = g_sessPending[i].rc;
		HWND h = CreateApplication(g_sessPending[i].appType, g_hDesktop,
			r.left, r.top, r.right - r.left, r.bottom - r.top);
		if (h) ShowWindow(h, SW_SHOW);
	}
	ShowToast("已恢复上次的程序窗口", 2200);
}

// ==================== #12 程序项属性对话框 ====================
static HWND g_propWnd = NULL;
static int g_propGroup = -1, g_propIndex = -1;
static WNDPROC g_propHotProc = NULL;

static LRESULT CALLBACK W31PropHotProc(HWND h, UINT m, WPARAM w, LPARAM l) {
	if (m == WM_GETDLGCODE) return DLGC_WANTALLKEYS;
	return CallWindowProcA(g_propHotProc, h, m, w, l);
}

static void W31PropFill(HWND w) {
	if (g_propGroup < 0 || g_propGroup >= (int)g_pmGroups.size()) return;
	std::vector<PMItem>& v = g_pmGroups[g_propGroup].items;
	if (g_propIndex < 0 || g_propIndex >= (int)v.size()) return;
	PMItem& it = v[g_propIndex];
	SetDlgItemTextA(w, 101, it.name.c_str());
	SetDlgItemTextA(w, 102, it.exe.c_str());
	SetDlgItemTextA(w, 103, it.dir.c_str());
	SendDlgItemMessageA(w, 104, CB_SETCURSEL, it.runMode, 0);
	SendDlgItemMessageA(w, 105, HKM_SETHOTKEY, MAKEWORD(it.hotkey & 0xFF, (it.hotkey >> 8) & 0xFF), 0);
}

static void W31PropSave(HWND w) {
	if (g_propGroup < 0 || g_propGroup >= (int)g_pmGroups.size()) return;
	std::vector<PMItem>& v = g_pmGroups[g_propGroup].items;
	if (g_propIndex < 0 || g_propIndex >= (int)v.size()) return;
	char b[1024];
	PMItem& it = v[g_propIndex];
	GetDlgItemTextA(w, 101, b, sizeof(b));
	it.name = b;
	GetDlgItemTextA(w, 102, b, sizeof(b));
	it.exe = b;
	GetDlgItemTextA(w, 103, b, sizeof(b));
	it.dir = b;
	int rm = (int)SendDlgItemMessageA(w, 104, CB_GETCURSEL, 0, 0);
	it.runMode = (rm < 0) ? 0 : rm;
	LRESULT hk = SendDlgItemMessageA(w, 105, HKM_GETHOTKEY, 0, 0);
	it.hotkey = (WORD)hk;
	PMSaveGroups();
}

static void W31ShowItemProperties(int gi, int idx) {
	if (gi < 0 || gi >= (int)g_pmGroups.size()) return;
	if (idx < 0 || idx >= (int)g_pmGroups[gi].items.size()) return;
	if (g_propWnd && IsWindow(g_propWnd)) { SetForegroundWindow(g_propWnd); return; }
	g_propGroup = gi;
	g_propIndex = idx;
	g_propWnd = CreateWindowExA(WS_EX_DLGMODALFRAME, "Win31ItemProp", "程序项属性",
		WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
		CW_USEDEFAULT, CW_USEDEFAULT, 420, 300, g_pmWnd ? g_pmWnd : g_hDesktop, NULL, g_hInst, NULL);
	if (!g_propWnd) return;
	W31MakeKeyboardFriendly(g_propWnd);
	W31PropFill(g_propWnd);
	SetFocus(GetDlgItem(g_propWnd, 101));
}

LRESULT CALLBACK W31ItemPropProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_CREATE: {
		HFONT f = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
		struct { const char* t; int x, y, w, h; } labels[] = {
			{"名称(&N)：", 14, 16, 76, 20},
			{"命令行(&C)：", 14, 50, 76, 20},
			{"工作目录(&D)：", 14, 84, 76, 20},
			{"运行方式(&R)：", 14, 118, 76, 20},
			{"快捷键(&K)：", 14, 152, 76, 20}
		};
		for (int i = 0; i < 5; i++) {
			HWND s = CreateWindowA("STATIC", labels[i].t, WS_CHILD | WS_VISIBLE,
				labels[i].x, labels[i].y, labels[i].w, labels[i].h, hWnd, NULL, g_hInst, NULL);
			SendMessageA(s, WM_SETFONT, (WPARAM)f, TRUE);
		}
		HWND e1 = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
			96, 14, 300, 22, hWnd, (HMENU)101, g_hInst, NULL);
		HWND e2 = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
			96, 48, 300, 22, hWnd, (HMENU)102, g_hInst, NULL);
		HWND e3 = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
			96, 82, 300, 22, hWnd, (HMENU)103, g_hInst, NULL);
		HWND cb = CreateWindowA("COMBOBOX", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
			96, 116, 180, 120, hWnd, (HMENU)104, g_hInst, NULL);
		SendMessageA(cb, CB_ADDSTRING, 0, (LPARAM)"普通窗口");
		SendMessageA(cb, CB_ADDSTRING, 0, (LPARAM)"最小化运行");
		SendMessageA(cb, CB_ADDSTRING, 0, (LPARAM)"最大化运行");
		SendMessageA(cb, CB_SETCURSEL, 0, 0);
		HWND hk = CreateWindowExA(WS_EX_CLIENTEDGE, "msctls_hotkey32", "",
			WS_CHILD | WS_VISIBLE | WS_TABSTOP, 96, 150, 180, 24, hWnd, (HMENU)105, g_hInst, NULL);
		if (hk) g_propHotProc = (WNDPROC)SetWindowLongPtrA(hk, GWLP_WNDPROC, (LONG_PTR)W31PropHotProc);
		SendMessageA(e1, WM_SETFONT, (WPARAM)f, TRUE);
		SendMessageA(e2, WM_SETFONT, (WPARAM)f, TRUE);
		SendMessageA(e3, WM_SETFONT, (WPARAM)f, TRUE);
		SendMessageA(cb, WM_SETFONT, (WPARAM)f, TRUE);
		if (hk) SendMessageA(hk, WM_SETFONT, (WPARAM)f, TRUE);
		HWND b1 = CreateWindowA("BUTTON", "确定", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
			220, 196, 84, 28, hWnd, (HMENU)IDOK, g_hInst, NULL);
		HWND b2 = CreateWindowA("BUTTON", "取消", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
			312, 196, 84, 28, hWnd, (HMENU)IDCANCEL, g_hInst, NULL);
		SendMessageA(b1, WM_SETFONT, (WPARAM)f, TRUE);
		SendMessageA(b2, WM_SETFONT, (WPARAM)f, TRUE);
		break;
	}
	case WM_COMMAND: {
		int id = LOWORD(wParam);
		if (id == IDOK) {
			static const W31Rule rules[] = {
				{101, W31V_NONEMPTY | W31V_LEN, 1, 40, NULL, 0, 0, "名称"},
				{102, W31V_LEN, 0, 260, NULL, 0, 0, "命令行"}
			};
			char err[256] = "";
			if (!W31Validate(hWnd, rules, 2, err, sizeof(err))) {
				SetDlgItemTextA(hWnd, 106, err);
				MessageBeep(MB_ICONWARNING);
				break;
			}
			W31PropSave(hWnd);
			DestroyWindow(hWnd);
		} else if (id == IDCANCEL) {
			DestroyWindow(hWnd);
		}
		break;
	}
	case WM_PAINT: {
		PAINTSTRUCT ps;
		HDC dc = BeginPaint(hWnd, &ps);
		RECT rc;
		GetClientRect(hWnd, &rc);
		FillRect(dc, &rc, (HBRUSH)(COLOR_BTNFACE + 1));
		SetBkMode(dc, TRANSPARENT);
		char err[256] = "";
		GetDlgItemTextA(hWnd, 106, err, sizeof(err));
		if (err[0]) {
			SetTextColor(dc, RGB(160, 0, 0));
			RECT r = { 96, 172, 400, 194 };
			DrawTextA(dc, err, -1, &r, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
			SetTextColor(dc, RGB(0, 0, 0));
		}
		EndPaint(hWnd, &ps);
		break;
	}
	case WM_CLOSE:
		DestroyWindow(hWnd);
		break;
	case WM_DESTROY:
		g_propWnd = NULL;
		if (g_pmWnd && IsWindow(g_pmWnd)) { InvalidateRect(g_pmWnd, NULL, TRUE); SetFocus(g_pmWnd); }
		break;
	default:
		return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

// ==================== #14 极简文本控制台：DOS 引导壳 / FredOS 共用 ====================
#define WM_MINI_DONE (WM_APP + 21)

struct MiniData {
	HWND hEdit;
	WNDPROC oldEditProc;
	int promptPos;
	COLORREF fg;
	COLORREF bgColor;
	HBRUSH bg;
	HFONT font;
	int mode;          // 0 = DOS 引导壳，1 = FredOS 文本系统
	bool finished;
};

static void MiniAppend(HWND hEdit, const char* text) {
	SendMessageA(hEdit, EM_SETSEL, (WPARAM)-1, (LPARAM)-1);
	SendMessageA(hEdit, EM_REPLACESEL, FALSE, (LPARAM)text);
	SendMessageA(hEdit, EM_SETSEL, (WPARAM)-1, (LPARAM)-1);
	SendMessageA(hEdit, EM_SCROLLCARET, 0, 0);
}

static void MiniPrompt(MiniData* d) {
	const char* p = (d->mode == 1) ? "fredos> " : "C:\\> ";
	MiniAppend(d->hEdit, p);
	d->promptPos = GetWindowTextLengthA(d->hEdit);
}

static std::string MiniUpper(const std::string& s) {
	std::string r = s;
	for (size_t i = 0; i < r.size(); i++) r[i] = (char)toupper((unsigned char)r[i]);
	return r;
}

static void MiniDispatch(HWND hWnd, MiniData* d, std::string cmd) {
	// 去掉首尾空白与回车换行
	size_t a = cmd.find_first_not_of(" \t\r\n");
	size_t b = cmd.find_last_not_of(" \t\r\n");
	if (a == std::string::npos) cmd.clear(); else cmd = cmd.substr(a, b - a + 1);
	std::string up = MiniUpper(cmd);

	if (d->mode == 0) {   // ---- MS-DOS 风格引导壳 ----
		if (up == "WIN") {
			MiniAppend(d->hEdit, "\r\n正在启动 Windows 3.1...\r\n");
			d->finished = true;
			PostMessageA(hWnd, WM_MINI_DONE, 0, 0);
			return;
		} else if (up == "VER") {
			MiniAppend(d->hEdit, "MS-DOS 版本 6.22\r\n");
		} else if (up == "DIR") {
			MiniAppend(d->hEdit,
				"驱动器 C 中的磁盘没有卷标\r\n"
				"序列号: 1234-5678\r\n\r\n"
				"C:\\ 目录\r\n\r\n"
				"WIN31    <DIR>\r\n"
				"WINDOWS  <DIR>\r\n"
				"BORLAND  <DIR>\r\n"
				"AUTOEXEC BAT     128\r\n"
				"CONFIG   SYS      64\r\n\r\n");
		} else if (up == "HELP" || up == "?") {
			MiniAppend(d->hEdit,
				"可用命令:\r\n"
				"  WIN   启动 Windows 3.1 桌面\r\n"
				"  VER   显示 DOS 版本号\r\n"
				"  DIR   显示目录\r\n"
				"  HELP  显示本帮助\r\n"
				"  CLS   清屏\r\n"
				"  EXIT  退出程序\r\n\r\n");
		} else if (up == "CLS") {
			SetWindowTextA(d->hEdit, "");
		} else if (up == "EXIT") {
			PostQuitMessage(0);
			return;
		} else if (!cmd.empty()) {
			MiniAppend(d->hEdit, "Bad command or file name\r\n");
		}
	} else {              // ---- FredOS 16 位文本小系统 ----
		if (up == "HELP" || up == "?") {
			MiniAppend(d->hEdit,
				"FredOS 0.1 —— 16-bit hobby OS\r\n"
				"命令: HELP  VER  DIR  CLEAR  EXIT\r\n\r\n");
		} else if (up == "VER") {
			MiniAppend(d->hEdit, "FredOS 0.1 (16-bit, boot sector)\r\n");
		} else if (up == "DIR") {
			MiniAppend(d->hEdit, "(无文件)\r\n");
		} else if (up == "CLEAR" || up == "CLS") {
			SetWindowTextA(d->hEdit, "");
		} else if (up == "EXIT") {
			PostMessageA(hWnd, WM_CLOSE, 0, 0);
			return;
		} else if (!cmd.empty()) {
			MiniAppend(d->hEdit, "Work in Progress\r\n");
		}
	}
}

static void MiniDoEnter(HWND hWnd, MiniData* d) {
	int len = GetWindowTextLengthA(d->hEdit);
	std::string text;
	text.resize(len);
	if (len > 0) GetWindowTextA(d->hEdit, &text[0], len + 1);
	int p = (d->promptPos <= len) ? d->promptPos : 0;
	std::string cmd = text.substr(p);
	MiniAppend(d->hEdit, "\r\n");
	MiniDispatch(hWnd, d, cmd);
	if (!d->finished) MiniPrompt(d);
}

static LRESULT CALLBACK MiniEditProc(HWND hEdit, UINT msg, WPARAM wParam, LPARAM lParam) {
	HWND hWnd = GetParent(hEdit);
	MiniData* d = (MiniData*)GetWindowLongPtrA(hWnd, GWLP_USERDATA);
	switch (msg) {
		case WM_KEYDOWN:
			if (wParam == VK_RETURN) {
				if (d) MiniDoEnter(hWnd, d);
				return 0;
			}
			break;
		case WM_CHAR:
			if (wParam == '\r' || wParam == '\n') return 0;
			break;
	}
	if (d && d->oldEditProc) return CallWindowProcA(d->oldEditProc, hEdit, msg, wParam, lParam);
	return DefWindowProcA(hEdit, msg, wParam, lParam);
}

static LRESULT CALLBACK MiniCommonProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, int mode) {
	MiniData* d = (MiniData*)GetWindowLongPtrA(hWnd, GWLP_USERDATA);
	switch (msg) {
		case WM_CREATE: {
			d = new MiniData;
			memset(d, 0, sizeof(MiniData));
			d->mode = mode;
			d->finished = false;
			d->fg = RGB(220, 220, 220);
			d->bgColor = RGB(0, 0, 0);
			d->bg = CreateSolidBrush(d->bgColor);
			d->font = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
				DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
				CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, "Courier New");
			SetWindowLongPtrA(hWnd, GWLP_USERDATA, (LONG_PTR)d);

			RECT rect;
			GetClientRect(hWnd, &rect);
			d->hEdit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
				WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL |
				WS_VSCROLL | ES_WANTRETURN | ES_NOHIDESEL,
				4, 4, rect.right - 8, rect.bottom - 8, hWnd, (HMENU)100, g_hInst, NULL);
			SendMessage(d->hEdit, WM_SETFONT, (WPARAM)d->font, TRUE);
			d->oldEditProc = (WNDPROC)SetWindowLongPtrA(d->hEdit, GWLP_WNDPROC, (LONG_PTR)MiniEditProc);

			if (mode == 0) {
				MiniAppend(d->hEdit,
					"MS-DOS 6.22  [Win31Desktop 模拟器]\r\n"
					"(C) 版权所有 Microsoft Corp.\r\n\r\n"
					"键入 win 启动 Windows 3.1。\r\n\r\n");
			} else {
				MiniAppend(d->hEdit,
					"-=FredOS=-\r\n"
					"Work in Progress\r\n\r\n");
			}
			MiniPrompt(d);
			SetFocus(d->hEdit);
			break;
		}
		case WM_SIZE: {
			RECT rect;
			GetClientRect(hWnd, &rect);
			if (d && d->hEdit) SetWindowPos(d->hEdit, NULL, 4, 4, rect.right - 8, rect.bottom - 8, SWP_NOZORDER);
			break;
		}
		case WM_CTLCOLOREDIT: {
			if (d) {
				SetTextColor((HDC)wParam, d->fg);
				SetBkColor((HDC)wParam, d->bgColor);
				return (LRESULT)d->bg;
			}
			return (LRESULT)GetStockObject(BLACK_BRUSH);
		}
		case WM_CTLCOLORSTATIC: {
			if (d) {
				SetTextColor((HDC)wParam, d->fg);
				SetBkColor((HDC)wParam, d->bgColor);
				return (LRESULT)d->bg;
			}
			return (LRESULT)GetStockObject(BLACK_BRUSH);
		}
		case WM_DESTROY: {
			if (d) {
				if (d->bg) DeleteObject(d->bg);
				if (d->font) DeleteObject(d->font);
				SetWindowLongPtrA(hWnd, GWLP_USERDATA, 0);
				if (mode == 1) {
					for (auto it = g_appWindows.begin(); it != g_appWindows.end(); ++it) {
						if (*it == hWnd) { g_appWindows.erase(it); break; }
					}
				}
				delete d;
			}
			break;
		}
		default:
			return DefWindowProc(hWnd, msg, wParam, lParam);
	}
	return 0;
}

LRESULT CALLBACK FredOSWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	return MiniCommonProc(hWnd, msg, wParam, lParam, 1);
}

LRESULT CALLBACK BootDOSWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	return MiniCommonProc(hWnd, msg, wParam, lParam, 0);
}

// DOS 引导壳：模态消息循环，直到输入 win（或退出）
static void RunBootDOSShell() {
	HWND h = CreateWindowExA(0, "Win31BootDOS", "MS-DOS",
		WS_POPUP | WS_THICKFRAME,
		0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN),
		NULL, NULL, g_hInst, NULL);
	if (!h) return;
	ShowWindow(h, SW_SHOW);
	UpdateWindow(h);
	MiniData* d = (MiniData*)GetWindowLongPtrA(h, GWLP_USERDATA);
	MSG msg;
	while (true) {
		while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
			if (msg.message == WM_QUIT) return;
			TranslateMessage(&msg);
			DispatchMessageA(&msg);
		}
		d = (MiniData*)GetWindowLongPtrA(h, GWLP_USERDATA);
		if (d && d->finished) break;
		Sleep(5);
	}
	DestroyWindow(h);
}

static void W31RegisterPart09Classes(HINSTANCE hi) {
	WNDCLASSA wc;
	memset(&wc, 0, sizeof(wc));
	wc.lpfnWndProc = W31ItemPropProc;
	wc.hInstance = hi;
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
	wc.lpszClassName = "Win31ItemProp";
	RegisterClassA(&wc);
}

// ==================== CBT 钩子：位置校正 + MRU 记录 ====================
static LRESULT CALLBACK W31CbtProc(int code, WPARAM wParam, LPARAM lParam) {
	if (code == HCBT_ACTIVATE) {
		HWND h = (HWND)wParam;
		if (h) {
			AltTabTouch(h);
			W31ClampWindowToWorkArea(h);
		}
	} else if (code == HCBT_DESTROYWND) {
		AltTabForget((HWND)wParam);
	}
	return CallNextHookEx(NULL, code, wParam, lParam);
}
static HHOOK g_hCbt09 = NULL;
static void W31CbtInstall() {
	if (!g_hCbt09) g_hCbt09 = SetWindowsHookExA(WH_CBT, W31CbtProc, NULL, GetCurrentThreadId());
}

// ==================== 装起来 ====================
static void N1InstallAll() {
	W31MenuHookInstall();
	W31CbtInstall();
	W31CheckMnemonicConflicts();
}

