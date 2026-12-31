# CrosshairOverlayDemo：Win32 透明覆盖层逐行讲解

> 面向「很久没写 C++」的复习视角。对应当前版本代码（`Crosshair/Crosshair.cpp`，共 96 行），逐行解释，并在后面附上关键概念专题与英文单词表。
>
> 本项目仅用于 Win32 窗口机制、GDI 绘图与消息循环的学习交流：不读写任何第三方程序的内存，也不修改其行为，只是在桌面上叠加一层透明窗口。

---

## 一、先看整体：这个程序到底在做什么

它做的事情可以概括成「在桌面上盖一块透明的玻璃，玻璃正中间画一个小绿圆」：

1. 注册一个窗口类（`RegisterClass`），告诉 Windows：「我要创建这种窗口，消息交给 `WndProc` 处理」。
2. 创建一个覆盖整个屏幕的窗口（`CreateWindowEx`），并把它设为**分层窗口**（`WS_EX_LAYERED`）：把纯黑色设为透明色（`LWA_COLORKEY`），于是窗口背景看不见，只有画上去的绿色圆点可见。
3. 在 `WM_PAINT`（系统要求重绘时）用 GDI 画一个绿色实心圆。
4. 注册全局退出热键 `Ctrl+Shift+Q`（`RegisterHotKey`），进入消息循环（`GetMessage` / `DispatchMessage`），等待 Windows 发来的事件。

### Win32 程序和普通 C 程序最大的区别

普通 C 程序是「从上往下顺序执行到 `return` 结束」；Win32 程序是**事件驱动**的：

```
wWinMain() 注册窗口 → 创建窗口 → 注册热键 → 进入消息循环（阻塞等待）
                                              │
Windows 把事件放进消息队列 ───────────────────┘
                                              ↓
                              DispatchMessage → 调用 WndProc(hwnd, msg, ...)
                                                         ↓
                                             switch (msg) 分类处理
```

`WndProc` 不是由你主动调用的，而是 Windows 在收到消息后**回调（callback）**你的函数。

---

## 二、逐行对照

行号与 `Crosshair/Crosshair.cpp` 一致。

### 第 1~4 行：头文件、热键 ID 与窗口过程签名

| 行 | 代码 | 解释 |
|---|---|---|
| 1 | `#include <windows.h>` | 包含 Win32 API 的总头文件。它一次性引入了几千个类型定义（`HWND`、`UINT`…）、常量（`WM_PAINT`、`WS_EX_TOPMOST`…）和函数声明（`CreateWindowEx`、`Ellipse`…）。尖括号 `<>` 表示从系统/编译器包含路径查找。 |
| 2 | `#define HOTKEY_EXIT 1` | 预处理宏，给全局热键起一个 ID（`1`）。注册热键和响应 `WM_HOTKEY` 时都用这个 ID，避免两处硬编码数字不一致。 |
| 3 | （空行） | 排版分隔。 |
| 4 | `LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {` | 定义窗口过程（Window Procedure），**所有发给这个窗口的消息都会进到这里**。<br>• `LRESULT`：返回值类型，本质是指针宽度的有符号整数（x64 下 64 位），通常返回 0 表示「已处理」。<br>• `CALLBACK`：调用约定，展开为 `__stdcall`（x86 下由被调函数清理栈），因为 Windows 要按固定约定回调你。<br>• `HWND hwnd`：窗口句柄（handle to window），标识「是哪个窗口收到的消息」。<br>• `UINT msg`：消息编号，例如 `WM_PAINT`、`WM_HOTKEY`、`WM_DESTROY`。<br>• `WPARAM wParam` / `LPARAM lParam`：两个附加参数，含义随 `msg` 而变（`WM_HOTKEY` 中 `wParam` 是热键 ID，鼠标消息中 `lParam` 是坐标）。<br>这五个参数的类型和顺序是 Windows 规定的，不能自己改。 |

### 第 5~29 行：处理 `WM_PAINT`（绘制消息）

| 行 | 代码 | 解释 |
|---|---|---|
| 5 | `switch (msg) {` | 按消息编号分派。对每个不认识的消息，最后交给 `DefWindowProc` 默认处理。 |
| 6 | `case WM_PAINT: {` | `WM_PAINT` = "Window Message Paint"，Windows 认为窗口的某块区域「脏了」需要重画时发出（窗口首次显示、被遮挡后恢复、调用 `InvalidateRect` 等）。花括号 `{}` 为 `ps`、`hdc` 等局部变量限定作用域，避免和其他 `case` 的变量名冲突。 |
| 7 | `PAINTSTRUCT ps;` | 声明一个绘制信息结构体，供 `BeginPaint` 填写（包含需要重绘的矩形区域、是否擦除背景等）。 |
| 8 | `HDC hdc = BeginPaint(hwnd, &ps);` | `BeginPaint` 开始一次绘制：取得**设备上下文 `HDC`**（Device Context，即「画布/画笔状态对象」），同时把无效区域标记为已验证。`&ps` 是取 `ps` 的地址（传引用给 Windows 填数据）。所有 GDI 绘图都要通过 `HDC`。必须与 `EndPaint` 配对，且只能在 `WM_PAINT` 中调用。 |
| 9 | （空行） | 排版分隔。 |
| 10 | `int screenW = GetSystemMetrics(SM_CXSCREEN);` | `GetSystemMetrics` 查询系统尺寸/配置项。`SM_CXSCREEN` = System Metrics C(X) Screen，主显示器**宽度**（像素）。`CX` 指 X 方向（宽），`CY` 指 Y 方向（高）。 |
| 11 | `int screenH = GetSystemMetrics(SM_CYSCREEN);` | 同理，取主显示器**高度**（像素）。例如 1920 × 1080。 |
| 12 | （空行） | 排版分隔。 |
| 13 | `int dotSize = 6;` | 圆点直径（像素）。想更明显可改成 10 或 12。 |
| 14 | （空白行） | 排版分隔。 |
| 15 | `int x = (screenW - dotSize) / 2;` | 计算圆点左上角的 X 坐标：屏幕宽度减去圆点宽度再除以 2，即水平居中。整数除法会向下取整。 |
| 16 | `int y = (screenH - dotSize) / 2;` | 同理，垂直居中。注意这里的 `(x, y)` 是**窗口客户区坐标**，因为窗口从 `(0,0)` 开始且无边框，所以客户区坐标 ≈ 屏幕坐标。 |
| 17 | `HBRUSH greenBrush = CreateSolidBrush(RGB(0, 255, 0));` | 创建一个**纯色画刷**（HBRUSH = handle to brush），用于填充形状内部。<br>• `RGB(0, 255, 0)` 是宏，把红/绿/蓝三个 0–255 的分量打包成 `COLORREF`（格式 `0x00BBGGRR`，注意蓝色在高位）。这里是纯绿。<br>• GDI 对象用 `Create*` 创建后，必须 `DeleteObject` 释放，否则泄漏。 |
| 18 | `HPEN greenPen = CreatePen(PS_SOLID, 1, RGB(0, 255, 0));` | 创建一个**画笔**（HPEN = handle to pen），用于画轮廓线。<br>• `PS_SOLID` = Pen Style Solid（实线）；<br>• `1` = 线宽 1 像素；<br>• 颜色同绿色。画实心圆时轮廓和填充同色，看起来就是纯绿圆。 |
| 19 | `HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, greenBrush);` | `SelectObject` 把画刷「选进」设备上下文 `hdc`，并**返回之前选中的旧画刷**。`(HBRUSH)` 是 C 风格强制类型转换，因为 `SelectObject` 返回通用 `HGDIOBJ`。保存旧对象是为了稍后还原。 |
| 20 | `HPEN oldPen = (HPEN)SelectObject(hdc, greenPen);` | 同理，把绿色画笔选进 `hdc`，并保存旧画笔。 |
| 21 | `Ellipse(hdc, x, y, x + dotSize, y + dotSize);` | 画椭圆（宽高相等时就是圆）。参数是**外接矩形**的 `(left, top, right, bottom)`，不是圆心和半径。内部用当前画刷填充、边界用当前画笔描边。 |
| 22 | `SelectObject(hdc, oldBrush);` | 把旧画刷选回去。这一步很关键：**GDI 对象在被选中时不能删除**，必须先解除选中。 |
| 23 | `SelectObject(hdc, oldPen);` | 同理还原旧画笔。 |
| 24 | `DeleteObject(greenBrush);` | 释放自己创建的画刷，避免 GDI 对象泄漏（Windows 每进程 GDI 对象有上限，通常为 10000 个）。 |
| 25 | `DeleteObject(greenPen);` | 释放自己创建的画笔。 |
| 26 | （空行） | 排版分隔。 |
| 27 | `EndPaint(hwnd, &ps);` | 结束绘制，释放 `HDC` 并通知 Windows 该区域已画完。与第 8 行严格配对。 |
| 28 | `return 0;` | 告诉 Windows：这条 `WM_PAINT` 我已处理完毕，不需要默认处理。 |
| 29 | `}` | 结束 `case WM_PAINT` 块。 |

> 补充：为什么要用 `SelectObject` + 保存旧对象？可以把 `HDC` 想象成一张桌子，上面默认放着「系统自带的黑白画笔和画刷」。`SelectObject` 是把你的绿笔放到桌上；用完要先把原来的笔拿回来，才能把你的绿笔收走（`DeleteObject`）。

### 第 31~44 行：统一退出入口

| 行 | 代码 | 解释 |
|---|---|---|
| 30 | （空行） | 排版分隔。 |
| 31 | `case WM_HOTKEY: {` | 全局热键被按下时收到（无论本窗口有没有焦点，只要热键已注册且权限等级匹配）。 |
| 32 | `if (wParam == HOTKEY_EXIT) DestroyWindow(hwnd);` | `wParam` 是热键 ID，只有等于 `HOTKEY_EXIT` 时才销毁窗口，避免误响应同线程注册的其他热键。注意这里**不直接 `PostQuitMessage`**，而是统一走 `DestroyWindow` → `WM_DESTROY` 的清理链。 |
| 33 | `return 0;` | 表示已处理。 |
| 34 | `}` | 结束 `case WM_HOTKEY` 块。 |
| 35 | `case WM_CLOSE: {` | 系统发来的关闭请求（例如 Alt+F4 或 `CloseWindow` 相关路径）。 |
| 36 | `DestroyWindow(hwnd);` | 同样汇入 `DestroyWindow`，保证无论从哪个入口退出，清理逻辑都只写一份。 |
| 37 | `return 0;` | 表示已处理。 |
| 38 | `}` | 结束 `case WM_CLOSE` 块。 |
| 39 | （空白行） | 排版分隔。 |
| 40 | `case WM_DESTROY: {` | 窗口被销毁时收到，是**唯一的清理与退出点**。 |
| 41 | `UnregisterHotKey(hwnd, HOTKEY_EXIT);` | 释放全局热键注册，避免进程退出后仍占用 `Ctrl+Shift+Q`；与第 78 行 `RegisterHotKey` 配对。 |
| 42 | `PostQuitMessage(0);` | 向本线程消息队列投递一条 `WM_QUIT` 消息，参数 `0` 是退出码。它**不会立刻结束进程**，而是让第 90 行的 `GetMessage` 返回 0，从而自然退出消息循环。 |
| 43 | `return 0;` | 表示已处理。 |
| 44 | `}` | 结束 `case WM_DESTROY` 块。 |

### 第 46~48 行：兜底处理

| 行 | 代码 | 解释 |
|---|---|---|
| 45 | （空白行） | 排版分隔。 |
| 46 | `}` | 结束 `switch`。 |
| 47 | `return DefWindowProc(hwnd, msg, wParam, lParam);` | 对所有没处理的消息，交给 Windows 的默认窗口过程处理。**不写这句会导致窗口行为异常**（比如无法正常响应系统消息）。 |
| 48 | `}` | 结束 `WndProc` 函数。 |

### 第 50~59 行：程序入口与窗口类注册

| 行 | 代码 | 解释 |
|---|---|---|
| 49 | （空行） | 排版分隔。 |
| 50 | `int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {` | 程序入口。返回 `int` 作为进程退出码（0 表示正常）。项目链接为 **Windows 子系统**（`Crosshair.vcxproj` 中 `<SubSystem>Windows</SubSystem>`），所以入口是 `wWinMain` 而不是 `main`，双击运行时不会弹出黑色控制台窗口。<br>• `WINAPI`：调用约定，展开为 `__stdcall`，Windows CRT 要求入口按此约定调用；<br>• 四个参数依次是 `hInstance`（实例句柄）、`hPrevInstance`（16 位时代遗留，恒为 NULL）、`lpCmdLine`（宽字符命令行）、`nCmdShow`（初始显示方式）；这里都用不到，所以省略参数名，避免未使用变量。<br>• 名字前的 `w` 表示宽字符命令行（`PWSTR`），与项目的 Unicode 设置一致；ANSI 版本叫 `WinMain`。 |
| 51 | `WNDCLASS wc = {};` | 声明窗口类结构体并**零初始化**。`{}` 会把所有未显式赋值的成员（如 `style`、`cbClsExtra`、`lpszMenuName` 等）全部置 0，避免读到栈上的垃圾值。 |
| 52 | `wc.lpfnWndProc = WndProc;` | `lpfn` = long pointer to function（函数指针）。把窗口过程函数地址登记进窗口类，Windows 之后就靠它回调。 |
| 53 | `wc.hInstance = GetModuleHandle(NULL);` | `hInstance` = 实例句柄，标识「这个窗口属于哪个程序（模块）」。`GetModuleHandle(NULL)` 传 `NULL` 返回**当前可执行文件的模块基址**，在只有单一模块的程序里等价于 `wWinMain` 的第一个 `hInstance` 参数（若想把第 50 行的参数命名并直接用它，也可以把这里改成 `hInstance`）。 |
| 54 | `wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);` | 设置窗口默认背景画刷为系统自带的黑色刷子。<br>• `GetStockObject` 获取 Windows 预置（stock）的 GDI 对象，不需要 `DeleteObject`；<br>• `BLACK_BRUSH` 是黑色刷子；<br>• `(HBRUSH)` 强制转换，因为 `GetStockObject` 返回 `HGDIOBJ`。<br>**为什么故意用黑色？** 因为第 84 行把黑色设为「透明色Key」，于是整个窗口背景都会变透明，只剩绿点。 |
| 55 | `wc.lpszClassName = L"CrosshairOverlay";` | `lpsz` = long pointer to zero-terminated string（指向以 `\0` 结尾的字符串的长指针），即窗口类的**名字**。<br>**注意前面的 `L`**：详见下方专题「为什么字符串前有个 L」。<br>⚠️ 这一行就是最初绿点不显示的根因：漏掉它会导致 `RegisterClass` 失败、`CreateWindowEx` 返回 `NULL`。 |
| 56 | `if (!RegisterClass(&wc)) {` | 向 Windows 注册这个窗口类，成功返回非零，失败返回 0。`&wc` 传结构体地址。`!` 是逻辑取反。检查返回值是好习惯（原版没检查，失败时静默无提示）。 |
| 57 | `MessageBox(NULL, L"RegisterClass failed", L"Error", MB_ICONERROR);` | 注册失败时弹一个错误对话框。<br>• 第 1 个参数 `NULL` = 无父窗口；<br>• 第 2 个是正文，第 3 个是标题（都要带 `L`）；<br>• `MB_ICONERROR` = Message Box Icon Error，显示红色错误图标。 |
| 58 | `return 1;` | 以非零退出码结束程序，表示异常退出。 |
| 59 | `}` | 结束 `if`。 |

### 第 61~86 行：创建透明置顶窗口、注册热键

| 行 | 代码 | 解释 |
|---|---|---|
| 60 | （空行） | 排版分隔。 |
| 61 | `int screenW = GetSystemMetrics(SM_CXSCREEN);` | 再次取屏幕宽度，用于窗口大小（局部变量作用域不同，和第 10 行不冲突）。 |
| 62 | `int screenH = GetSystemMetrics(SM_CYSCREEN);` | 再次取屏幕高度。 |
| 63 | （空行） | 排版分隔。 |
| 64 | `HWND hwnd = CreateWindowEx(` | 创建窗口并返回窗口句柄 `HWND`。下面 12 个参数逐一对应第 65–70 行。 |
| 65 | `WS_EX_LAYERED \| WS_EX_TRANSPARENT \| WS_EX_TOPMOST \| WS_EX_TOOLWINDOW,` | 第 1 个参数 `dwExStyle`（扩展样式），用位或 `\|` 组合四个标志：<br>• `WS_EX_LAYERED`：启用分层窗口，支持颜色键透明/整体透明度，这是「看得见绿点、看不见背景」的前提；<br>• `WS_EX_TRANSPARENT`：让**鼠标点击穿透**到下面的窗口（同时影响同线程兄弟窗口的绘制顺序；它并不控制颜色透明度，视觉透明靠 `LAYERED` + `COLORKEY`）；<br>• `WS_EX_TOPMOST`：置于所有普通窗口之上；<br>• `WS_EX_TOOLWINDOW`：工具窗口样式，不出现在任务栏、没有系统菜单，不会抢走底层窗口的焦点。 |
| 66 | `L"CrosshairOverlay",` | 第 2 个参数 `lpClassName`：要创建的窗口类名，**必须与第 55 行注册的名字完全一致**。 |
| 67 | `L"",` | 第 3 个参数 `lpWindowName`：窗口标题，空字符串 `L""`（宽字符串空字面量）。 |
| 68 | `WS_POPUP,` | 第 4 个参数 `dwStyle`：弹出式窗口，无标题栏、无边框、无菜单，正好当全屏覆盖层。 |
| 69 | `0, 0, screenW, screenH,` | 第 5–8 个参数：`x=0, y=0`（左上角位置）、`nWidth=screenW`、`nHeight=screenH`（覆盖整个主屏）。 |
| 70 | `NULL, NULL, GetModuleHandle(NULL), NULL` | 第 9–12 个参数：<br>• `hWndParent = NULL`：无父窗口；<br>• `hMenu = NULL`：无菜单；<br>• `hInstance = GetModuleHandle(NULL)`：所属模块实例；<br>• `lpParam = NULL`：传给 `WM_CREATE` 的附加创建数据，这里不需要。 |
| 71 | `);` | 结束函数调用。 |
| 72 | （空行） | 排版分隔。 |
| 73 | `if (!hwnd) {` | 检查窗口是否创建成功。创建失败时后续所有 API 都会对 `NULL` 句柄静默失败，所以必须尽早拦截。 |
| 74 | `MessageBox(NULL, L"CreateWindowEx  failed", L"Error", MB_ICONERROR);` | 弹窗报错（消息里多了一个空格，纯排版小瑕疵，不影响运行）。 |
| 75 | `return 1;` | 异常退出。 |
| 76 | `}` | 结束 `if`。 |
| 77 | （空行） | 排版分隔。 |
| 78 | `if (!RegisterHotKey(hwnd, HOTKEY_EXIT, MOD_CONTROL \| MOD_SHIFT \| MOD_NOREPEAT, 'Q')) {` | 注册全局热键 `Ctrl+Shift+Q`：<br>• 第 2 个参数是热键 ID（`HOTKEY_EXIT`）；<br>• 第 3 个参数是修饰键组合：`MOD_CONTROL`（Ctrl）、`MOD_SHIFT`（Shift）、`MOD_NOREPEAT`（长按不重复触发）；<br>• 第 4 个参数是虚拟键码 `'Q'`。<br>若已被其他程序占用会返回 0，需要检查。 |
| 79 | `MessageBox(hwnd, L"RegisterHotKey failed", L"Error", MB_ICONERROR);` | 注册失败时弹窗提示。第一个参数传 `hwnd` 让对话框归属于本窗口，比传 `NULL` 更规范。 |
| 80 | `DestroyWindow(hwnd);` | 热键失败时仍走统一清理路径销毁窗口，触发 `WM_DESTROY` 里的清理逻辑。 |
| 81 | `PostQuitMessage(0);` | 投递退出消息，让下面的消息循环结束。 |
| 82 | `return 1;` | 以非零退出码结束 `main`。 |
| 83 | `}` | 结束 `if`。 |
| 84 | `SetLayeredWindowAttributes(hwnd, RGB(0, 0, 0), 0, LWA_COLORKEY);` | 设置分层窗口的透明规则：<br>• 第 2 个参数 `RGB(0,0,0)` = 透明色键（黑色）；<br>• 第 3 个参数 `0` = 整体 alpha（仅在同时指定 `LWA_ALPHA` 时生效，这里不使用）；<br>• `LWA_COLORKEY` = Layered Window Attributes Color Key：窗口内**所有纯黑像素变完全透明**，其余像素正常显示。<br>配合第 54 行黑色背景 + 第 17/18 行绿色圆，效果就是「只有绿点浮在屏幕上」。 |
| 85 | `ShowWindow(hwnd, SW_SHOW);` | 显示窗口。`SW_SHOW` = Show Window 按当前状态显示。 |
| 86 | `UpdateWindow(hwnd);` | 立即向窗口发送一次 `WM_PAINT`（绕过消息队列直接调用 `WndProc`），让绿点立刻画出来，不等系统调度。 |

### 第 88~96 行：消息循环与退出

| 行 | 代码 | 解释 |
|---|---|---|
| 87 | （空行） | 排版分隔。 |
| 88 | `MSG msg;` | 声明消息结构体（`MSG` 内含 `hwnd`、`message`、`wParam`、`lParam`、`time`、`pt`）。 |
| 89 | `BOOL ret;` | 保存 `GetMessage` 的返回值，用来区分「正常消息」「退出」和「出错」。 |
| 90 | `while ((ret = GetMessage(&msg, NULL, 0, 0)) > 0 ) {` | 消息循环的核心：`GetMessage` 从本线程消息队列取一条消息，**没有消息时阻塞等待（不占用 CPU）**。<br>• 第 2 个参数 `NULL` = 接收本线程所有窗口的消息；<br>• 第 3、4 个参数是消息过滤范围 `0, 0` = 不过滤，全收；<br>• 返回 `> 0` 继续循环，收到 `WM_QUIT` 时返回 `0`，出错返回 `-1`。写成 `> 0` 可以避免 `-1` 被当成真而空转。 |
| 91 | `TranslateMessage(&msg);` | 把键盘的虚拟键消息转换成 `WM_CHAR` 字符消息（本程序用全局热键而非普通按键，保留它是 Win32 模板的标准写法）。 |
| 92 | `DispatchMessage(&msg);` | 根据 `msg.hwnd` 找到对应窗口的 `WndProc`，调用它处理这条消息。**绿点的绘制和热键退出都是在这里被触发的**。 |
| 93 | `}` | 结束循环。 |
| 94 | `if (ret < 0) { return 1; }` | `GetMessage` 出错（返回 `-1`）时以非零码退出，便于定位问题。 |
| 95 | `return 0;` | `WM_QUIT` 到达，程序正常退出，返回 0。 |
| 96 | `}` | 结束 `main`。 |

---

## 三、几个最容易困惑的概念

### 1. 为什么字符串前有个 `L`？

`L"CrosshairOverlay"` 中的 `L` 表示 **Wide（宽字符）字符串字面量**：

- 普通 `"abc"` 是 `const char[N]`，每个字符通常 1 字节（ANSI / UTF-8 视环境而定）；
- `L"abc"` 是 `const wchar_t[N]`，在 Windows 上每个字符固定 **2 字节 UTF-16**。

Win32 从 Windows NT 起内部全部使用 UTF-16，因此几乎所有 API 都有 A/W 两个版本：

| 你写的代码 | 实际展开（项目定义了 `UNICODE`） | 参数类型 |
|---|---|---|
| `RegisterClass(&wc)` | `RegisterClassW(&wc)` | `WNDCLASSW` |
| `CreateWindowEx(L"...", ...)` | `CreateWindowExW(...)` | `LPCWSTR`（`const wchar_t*`） |
| `MessageBox(NULL, L"...", ...)` | `MessageBoxW(...)` | `LPCWSTR` |

项目文件 `Crosshair.vcxproj` 里配置了 `<CharacterSet>Unicode</CharacterSet>`，编译器会定义 `UNICODE` 和 `_UNICODE` 宏，把不带后缀的函数名映射到 `...W` 版本。所以字符串**必须**带 `L`，否则 C++ 不允许 `const char*` 隐式转换成 `const wchar_t*`，会报类似 `cannot convert argument from 'const char[18]' to 'LPCWSTR'` 的编译错误。

如果想写「在 ANSI / Unicode 下都能编译」的代码，可以用 `TEXT("...")` 或 `_T("...")` 宏：在 Unicode 下它自动加 `L`，在 ANSI 下不加。

### 2. 匈牙利命名法：那些字母前缀是什么意思？

Win32 API 沿用 1980 年代 16 位 Windows 时代的命名习惯，前缀表示变量类型：

| 前缀 | 含义 | 代码中的例子 |
|---|---|---|
| `h` | Handle，句柄 | `hwnd`、`hdc`、`hInstance`、`hbrBackground`、`HPEN` |
| `lp` | Long Pointer，长指针（16 位时代区分 near/far 指针） | `lpfnWndProc`、`lpszClassName`、`lpParam`、`lpClassName` |
| `lpfn` | Long Pointer to Function，函数指针 | `lpfnWndProc` |
| `lpsz` | Long Pointer to Zero-terminated String，以 `\0` 结尾的字符串指针 | `lpszClassName` |
| `w` / `u` | Word（16 位无符号）/ Unsigned int | `wParam`（如今是指针宽度无符号整数） |
| `l` | Long（16 位时代 32 位长整数） | `lParam`（如今是指针宽度有符号整数） |
| `WS_` | Window Style，窗口样式 | `WS_POPUP` |
| `WS_EX_` | Window Style Extended，扩展窗口样式 | `WS_EX_LAYERED` |
| `WM_` | Window Message，窗口消息 | `WM_PAINT`、`WM_HOTKEY`、`WM_DESTROY` |
| `SM_` | System Metrics，系统度量 | `SM_CXSCREEN` |
| `LWA_` | Layered Window Attributes，分层窗口属性 | `LWA_COLORKEY` |
| `MOD_` | Modifier，热键修饰键 | `MOD_CONTROL`、`MOD_SHIFT`、`MOD_NOREPEAT` |
| `PS_` | Pen Style，画笔样式 | `PS_SOLID` |
| `MB_` | Message Box，消息框选项 | `MB_ICONERROR` |
| `SW_` | Show Window，窗口显示方式 | `SW_SHOW` |

「句柄（handle）」可以理解成 Windows 发给你的**编号牌**：你拿不到内核对象的真实内存地址，只拿到一个整数编号，之后所有操作都凭这个编号让系统去查表。

### 3. 透明是怎么实现的？

三层配合，缺一不可：

```
WS_EX_LAYERED        → 开启分层窗口（具备颜色键/透明度能力）
BLACK_BRUSH 背景     → 窗口未绘制区域全是纯黑 (0,0,0)
LWA_COLORKEY + 黑色  → 把所有纯黑像素变透明
绿色 Ellipse         → 绿色不是黑色，所以保留下来
```

`WS_EX_TRANSPARENT` 常被误解成「视觉透明」，它主要用于让**鼠标事件穿透**这个窗口交给下面的窗口（并影响同线程兄弟窗口的绘制顺序），本身不负责把背景像素变透明；真正让背景消失的是 `LWA_COLORKEY`。

### 4. 为什么 `WM_PAINT` 只画一次却一直显示？

Windows 窗口内容由系统保留在屏幕上，不会因为「没重画」就消失。只有窗口失效（首次显示、被遮挡后恢复、改分辨率等）时系统才发 `WM_PAINT`。所以一次画好就一直可见；反过来，如果全屏应用切换导致覆盖层失效，就需要定时 `InvalidateRect` 强制重绘。

### 5. 关于拼写：`Crosshair`，不是 `Crossair`

英文里正确的词是 **crosshair**（/ˈkrɔːsher/，十字准星）：`cross`（交叉）+ `hair`（细线），指瞄准器里交叉的细线。少一个 `h` 的 `Crossair` 是常见拼写错误。本项目已统一使用 `Crosshair`：

- 解决方案：`CrosshairOverlayDemo.sln`
- 项目目录与源码：`Crosshair/Crosshair.cpp`、`.vcxproj`、`.rc`
- 窗口类名：`L"CrosshairOverlay"`

### 6. 为什么双击没有黑框了：SubSystem、入口函数与 `WINAPI`

最初双击 `Crosshair.exe` 会带出一个黑色控制台窗口，因为它链接的是 **Console 子系统**。现在把它改成 **Windows 子系统**并把入口换成 `wWinMain`，黑框就消失了。这套机制由三部分组成。

#### 6.1 子系统（SubSystem）决定「启动环境」

EXE 是 PE 格式文件，文件头里有一个 `Subsystem` 字段，告诉 Windows 这个程序期望哪种运行环境：

| `.vcxproj` 设置 | 链接器选项 | PE 字段值 | Windows 启动时的行为 |
|---|---|---|---|
| `<SubSystem>Console</SubSystem>` | `/SUBSYSTEM:CONSOLE` | `3`（Windows CUI） | 自动分配/附加一个控制台：双击会新建黑框，从 cmd 启动则继承父控制台 |
| `<SubSystem>Windows</SubSystem>` | `/SUBSYSTEM:WINDOWS` | `2`（Windows GUI） | 不创建控制台，只按程序自己的代码创建窗口 |

> 别被名字误导：**Windows 子系统 ≠「带窗口的程序」**，它只表示「不自动给控制台」。Windows 子系统程序照样能 `CreateWindowEx` 建窗口，也能主动 `AllocConsole()` 开一个控制台；反过来，Console 子系统程序也能建窗口——本项目最初就是「控制台 + 透明覆盖窗口」的组合。

对本项目而言，控制台没有任何用处：源码里没有一处 `printf` / `cout` / `GetStdHandle`，报错全走 `MessageBox`，退出走全局热键；而且控制台的 `Ctrl+C` 会直接结束进程，绕过 `WM_DESTROY` 里的 `UnregisterHotKey` 清理。所以切到 Windows 子系统是纯粹的减负。

#### 6.2 入口函数必须与子系统配对

MSVC 的 C 运行库（CRT）在 `main` 之前先跑自己的启动代码，启动代码再根据子系统去找对应名字的入口函数：

```
/SUBSYSTEM:CONSOLE  →  CRT 找 main（或宽字符版 wmain）
/SUBSYSTEM:WINDOWS  →  CRT 找 WinMain（ANSI 命令行）或 wWinMain（宽字符命令行）
```

所以两者必须**一起改**：

- 只改 `<SubSystem>` 不改入口 → 链接报 `LNK2019: unresolved external symbol WinMain`（CRT 找不到入口）。
- 只改入口不改 `<SubSystem>` → 能编译运行，但黑框还在。
- 两处都改 → 无黑框，且链接正常。

#### 6.3 `int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)` 逐段拆开

```cpp
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
```

| 片段 | 含义 |
|---|---|
| `int` | 返回值是进程退出码，`0` 表示正常。虽然没有控制台显示它，但从 cmd 启动后用 `echo %ERRORLEVEL%`、PowerShell 用 `$LASTEXITCODE` 仍读得到 |
| `WINAPI` | 一个宏，展开为 `__stdcall`。**调用约定**（calling convention）规定参数如何传递、由谁清理栈、返回值放哪里；Win32 API 及其回调统一要求 `__stdcall`。在 32 位 x86 下，`__cdecl` 由调用者清栈、`__stdcall` 由被调函数清栈，约定不一致会导致栈失衡甚至崩溃；x64 下统一走寄存器传参，`__stdcall` 被忽略，但保留这个宏是 Win32 代码的标准写法，也能保证 32 位编译通过 |
| `wWinMain` | Windows 子系统入口名。前缀 `w` = wide（宽字符），表示第 3 个参数是 `PWSTR`（即 `wchar_t*`），与项目 `<CharacterSet>Unicode</CharacterSet>` 配套；不带 `w` 的 `WinMain` 对应 `LPSTR`（`char*`）命令行 |
| 第 1 个 `HINSTANCE` | `hInstance`：当前程序实例（模块）句柄。本程序第 53 行用 `GetModuleHandle(NULL)` 拿到的是同一个值，参数用不到，所以省略名字 |
| 第 2 个 `HINSTANCE` | `hPrevInstance`：16 位 Windows 时代的多实例句柄，32/64 位下恒为 `NULL`，纯历史遗留 |
| `PWSTR` | `lpCmdLine`：宽字符命令行字符串（不含程序名本身）。以后要支持命令行参数就靠它，配合 `GetCommandLineW` / `CommandLineToArgvW` 解析，不需要控制台 |
| `int` | `nCmdShow`：窗口初始显示方式（`SW_SHOW`、`SW_MAXIMIZE` 等）。本程序自己调 `ShowWindow(hwnd, SW_SHOW)`，所以不依赖它 |

C++ 允许**省略不用的形参名字**，只保留类型即可，既表明函数签名，又避免「未使用变量」告警。若想更地道，也可以把第一个参数命名为 `hInstance`，然后把第 53 行改成 `wc.hInstance = hInstance;`，少调一次 `GetModuleHandle(NULL)`。

#### 6.4 以后想看调试输出怎么办

去掉控制台不等于失去调试手段：

- **推荐**：`OutputDebugStringW(L"...")`，输出可在 Visual Studio 的「输出」窗口或 DebugView 中看到，无需任何窗口。
- **临时需要 `printf`**：在入口调用 `AllocConsole()` 手动开一个控制台，并用 `freopen_s` 把 `stdout` 重定向到它；用完 `FreeConsole()` 关闭。
- **查看最终 PE 子系统**：VS 开发人员命令提示符中执行 `dumpbin /headers x64\Release\Crosshair.exe | findstr /i subsystem`，`Windows GUI` 表示 2（Windows 子系统），`Windows CUI` 表示 3（控制台子系统）。

---

## 四、英文单词表（单词 · 音标 · 含义）

音标采用美式 IPA。按在代码中出现的顺序整理，方便对照源码记忆。

### A. 基础与类型

| 单词 | 音标 | 含义 / 在代码中的意思 |
|---|---|---|
| include | /ɪnˈkluːd/ | 包含（头文件） |
| header | /ˈhedər/ | 头文件 |
| define | /dɪˈfaɪn/ | 定义（预处理宏 `#define`） |
| window | /ˈwɪndoʊ/ | 窗口（`WndProc`、`HWND` 里的 "Wnd"） |
| procedure | /prəˈsiːdʒər/ | 过程、函数（`WndProc` = 窗口过程） |
| callback | /ˈkɔːlbæk/ | 回调；由系统反过来调用的函数 |
| handle | /ˈhændl/ | 句柄；也作「处理」。`HWND`、`HDC` 中的 `H` 即此词 |
| instance | /ˈɪnstəns/ | 实例；`hInstance` 标识程序实例/模块 |
| result | /rɪˈzʌlt/ | 结果；`LRESULT` = 长整型返回值 |
| unsigned | /ˌʌnˈsaɪnd/ | 无符号的；`UINT` = 无符号整数 |
| boolean | /ˈbuːliən/ | 布尔（真/假）；`BOOL` 是 Win32 的整型布尔 |
| integer | /ˈɪntɪdʒər/ | 整数（`int`） |
| pointer | /ˈpɔɪntər/ | 指针（`lp` 前缀的来源） |
| long | /lɔːŋ/ | 长（16 位时代的 32 位长度，`lp`/`lParam` 中的 `l`） |
| word | /wɜːrd/ | 字（16 位，`wParam` 中的 `w`） |
| wide | /waɪd/ | 宽的；`L"..."` 的 `L` 即 wide，宽字符 |
| string | /strɪŋ/ | 字符串（`lpsz` 中的 `sz` = string zero-terminated） |
| double | /ˈdʌbl/ | 双倍的（`DWORD` = double word，32 位） |
| structure | /ˈstrʌktʃər/ | 结构体（`WNDCLASS`、`PAINTSTRUCT`、`MSG`） |
| module | /ˈmɑːdʒuːl/ | 模块（EXE/DLL）；`GetModuleHandle` |
| macro | /ˈmækroʊ/ | 宏；`RGB()`、`#define` 都是预处理机制 |

### B. 窗口创建与管理

| 单词 | 音标 | 含义 / 在代码中的意思 |
|---|---|---|
| class | /klæs/ | 类；`WNDCLASS` 窗口类 |
| register | /ˈredʒɪstər/ | 注册；`RegisterClass`、`RegisterHotKey` |
| unregister | /ˌʌnˈredʒɪstər/ | 注销；`UnregisterHotKey` |
| create | /kriˈeɪt/ | 创建；`CreateWindowEx` |
| extended | /ɪkˈstendɪd/ | 扩展的；`WS_EX_*` 中的 `EX` |
| style | /staɪl/ | 样式；`WS_POPUP`、`WS_EX_TOPMOST` |
| popup | /ˈpɑːpʌp/ | 弹出式（窗口） |
| layered | /ˈleɪərd/ | 分层的；`WS_EX_LAYERED` |
| transparent | /trænsˈpærənt/ | 透明的；`WS_EX_TRANSPARENT` |
| topmost | /ˈtɑːpmoʊst/ | 最顶层的；`WS_EX_TOPMOST` |
| tool | /tuːl/ | 工具；`WS_EX_TOOLWINDOW` 工具窗口 |
| overlay | /ˌoʊvərˈleɪ/ | 覆盖层（`CrosshairOverlay` 类名） |
| crosshair | /ˈkrɔːsher/ | 十字准星（项目名称 `Crosshair` 的正确拼写） |
| attribute | /ˈætrɪbjuːt/ | 属性；`SetLayeredWindowAttributes` |
| color key | /ˈkʌlər kiː/ | 色键；`LWA_COLORKEY` 指定哪种颜色变透明 |
| visible | /ˈvɪzəbl/ | 可见的；`ShowWindow`、`IsWindowVisible` |
| update | /ˌʌpˈdeɪt/ | 更新；`UpdateWindow` 立即触发重绘 |
| show | /ʃoʊ/ | 显示；`SW_SHOW` |
| parent | /ˈperənt/ | 父（窗口）；`hWndParent` |
| menu | /ˈmenjuː/ | 菜单；`hMenu`、`lpszMenuName` |
| background | /ˈbækɡraʊnd/ | 背景；`hbrBackground` |

### C. 消息循环与退出

| 单词 | 音标 | 含义 / 在代码中的意思 |
|---|---|---|
| message | /ˈmesɪdʒ/ | 消息；`MSG`、`WM_*` |
| dispatch | /dɪˈspætʃ/ | 分派、发送；`DispatchMessage` 把消息送给窗口过程 |
| translate | /trænzˈleɪt/ | 转换；`TranslateMessage` 把按键转换成字符消息 |
| post | /poʊst/ | 投递（到消息队列）；`PostQuitMessage` |
| quit | /kwɪt/ | 退出；`WM_QUIT` |
| destroy | /dɪˈstrɔɪ/ | 销毁；`WM_DESTROY`、`DestroyWindow` |
| close | /kloʊz/ | 关闭；`WM_CLOSE` |
| default | /dɪˈfɔːlt/ | 默认；`DefWindowProc` 默认消息处理 |
| failure | /ˈfeɪljər/ | 失败；`RegisterClass failed` |
| error | /ˈerər/ | 错误；`MB_ICONERROR` |
| hotkey | /ˈhɑːtkiː/ | 热键；`WM_HOTKEY`、`RegisterHotKey` |
| modifier | /ˈmɑːdɪfaɪər/ | 修饰键；`MOD_CONTROL`、`MOD_SHIFT` |
| control | /kənˈtroʊl/ | 控制（键）；`MOD_CONTROL` 即 Ctrl |
| shift | /ʃɪft/ | 上档（键）；`MOD_SHIFT` 即 Shift |
| repeat | /rɪˈpiːt/ | 重复；`MOD_NOREPEAT` 禁止长按重复触发 |

### D. 绘制（GDI）

| 单词 | 音标 | 含义 / 在代码中的意思 |
|---|---|---|
| paint | /peɪnt/ | 绘制、油漆；`WM_PAINT`、`BeginPaint`、`EndPaint` |
| device | /dɪˈvaɪs/ | 设备；`HDC` = 设备上下文（画布） |
| context | /ˈkɑːntekst/ | 上下文；`HDC` 中的 `C` |
| region | /ˈriːdʒən/ | 区域；`PAINTSTRUCT` 里的待绘制区域 |
| client | /ˈklaɪənt/ | 客户区（窗口内不含标题栏边框的部分） |
| metric | /ˈmetrɪks/ | 度量；`GetSystemMetrics` |
| screen | /skriːn/ | 屏幕；`SM_CXSCREEN` |
| solid | /ˈsɑːlɪd/ | 纯色、实心；`CreateSolidBrush`、`PS_SOLID` |
| brush | /brʌʃ/ | 画刷（填充内部）；`HBRUSH` |
| pen | /pen/ | 画笔（画轮廓线）；`HPEN` |
| ellipse | /ɪˈlɪps/ | 椭圆；`Ellipse`（宽高相等即圆） |
| rectangle | /ˈrektæŋɡl/ | 矩形；`RECT`、`FillRect` |
| select | /sɪˈlekt/ | 选中；`SelectObject` 把 GDI 对象选入 `HDC` |
| object | /ˈɑːbdʒɪkt/ | 对象；`DeleteObject` 释放 GDI 对象 |
| delete | /dɪˈliːt/ | 删除、释放；`DeleteObject` |
| stock | /stɑːk/ | 库存、预置；`GetStockObject` 取系统自带对象 |
| bitmap | /ˈbɪtmæp/ | 位图；`BLACK_BRUSH` 与色键透明相关的基础概念 |
| color | /ˈkʌlər/ | 颜色；`RGB`、`COLORREF` |
| pixel | /ˈpɪksl/ | 像素；`dotSize = 6` 即 6 像素 |
| coordinate | /koʊˈɔːrdɪnət/ | 坐标；`x`、`y` |
| fill | /fɪl/ | 填充；`FillRect`（早期方形版本所用函数） |
| message box | /ˈmesɪdʒ bɑːks/ | 消息框；`MessageBox` |

### E. 子系统与入口（Windows 子系统专题）

| 单词 | 音标 | 含义 / 在代码中的意思 |
|---|---|---|
| subsystem | /ˈsʌbsɪstəm/ | 子系统；PE 文件头中的 `SubSystem` 字段决定启动环境 |
| console | /ˈkɑːnsoʊl/ | 控制台；`/SUBSYSTEM:CONSOLE` 对应的黑色命令行窗口 |
| executable | /ɪɡˈzekjətəbl/ | 可执行文件（EXE）；`GetModuleHandle(NULL)` 取的就是它的模块基址 |
| entry point | /ˈentri pɔɪnt/ | 入口点；CRT 启动代码调用的 `main` / `wWinMain` |
| startup | /ˈstɑːrtʌp/ | 启动；CRT startup 代码在 `wWinMain` 之前运行 |
| runtime | /ˈrʌntaɪm/ | 运行时；CRT = C Runtime Library（C 运行库） |
| library | /ˈlaɪbreri/ | 库；静态链接 `/MT` 会把运行库打进 EXE |
| calling convention | /ˈkɔːlɪŋ kənˈvenʃn/ | 调用约定；`WINAPI` 展开为 `__stdcall`，规定传参与清栈方式 |
| parameter | /pəˈræmɪtər/ | 形参；`wWinMain` 的四个参数可省略不用的名字 |
| argument | /ˈɑːrɡjəment/ | 实参；命令行参数（command-line arguments）由 `CommandLineToArgvW` 解析 |
| command line | /kəˈmænd laɪn/ | 命令行；`lpCmdLine` / `GetCommandLineW` |
| redirect | /ˌriːdəˈrekt/ | 重定向；`AllocConsole()` 后用 `freopen_s` 把 `stdout` 指到控制台 |
| debug | /ˌdiːˈbʌɡ/ | 调试；`OutputDebugStringW` 把文本送到调试器输出窗口 |
| inherit | /ɪnˈherɪt/ | 继承；从 cmd 启动的控制台程序会继承父控制台窗口 |

---

## 五、想继续改可以这样玩

| 需求 | 改法 |
|---|---|
| 圆大一点 | 第 13 行 `dotSize = 10;` 或 `12` |
| 换颜色 | 第 17、18 行的 `RGB(0, 255, 0)` 改成别的，如 `RGB(255, 0, 0)`（红）。注意别改成纯黑，会被色键变透明 |
| 空心圆环 | 第 17 行换成 `HBRUSH hollowBrush = (HBRUSH)GetStockObject(NULL_BRUSH);`，并把 `SelectObject` / `DeleteObject` 做相应调整（系统自带对象无需 `DeleteObject`） |
| 换退出热键 | 修改第 78 行的修饰键与虚拟键码，避开常用组合；记得同步更新本文档 |
| 加深色桌面入口 | 加 `Shell_NotifyIcon` 托盘图标 + 右键菜单，菜单项发 `WM_CLOSE` 即可复用现有退出链 |
| 防全屏切换后消失 | 加 `SetTimer`，在 `WM_TIMER` 中 `InvalidateRect(hwnd, NULL, FALSE)` 并重新 `SetWindowPos(hwnd, HWND_TOPMOST, ...)` |
| 在副屏也居中 | 不用 `SM_CXSCREEN`，改为获取目标应用窗口 `GetWindowRect` 后取中心 |
