#include <windows.h>
#define HOTKEY_EXIT 1

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
		case WM_PAINT: {
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hwnd, &ps);

			int screenW = GetSystemMetrics(SM_CXSCREEN);
			int screenH = GetSystemMetrics(SM_CYSCREEN);

			int dotSize = 6;
		
			int x = (screenW - dotSize) / 2;
			int y = (screenH - dotSize) / 2;
			HBRUSH greenBrush = CreateSolidBrush(RGB(0, 255, 0));
			HPEN greenPen = CreatePen(PS_SOLID, 1, RGB(0, 255, 0));
			HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, greenBrush);
			HPEN oldPen = (HPEN)SelectObject(hdc, greenPen);
			Ellipse(hdc, x, y, x + dotSize, y + dotSize);
			SelectObject(hdc, oldBrush);
			SelectObject(hdc, oldPen);
			DeleteObject(greenBrush);
			DeleteObject(greenPen);

			EndPaint(hwnd, &ps);
			return 0;
		}

		case WM_HOTKEY: {
			if (wParam == HOTKEY_EXIT) DestroyWindow(hwnd);
			return 0;
		}
		case WM_CLOSE: {
			DestroyWindow(hwnd);
			return 0;
		}
			
		case WM_DESTROY: {
			UnregisterHotKey(hwnd, HOTKEY_EXIT);
			PostQuitMessage(0);
			return 0;
		}
		
	}
	return DefWindowProc(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
	WNDCLASS wc = {};
	wc.lpfnWndProc = WndProc;
	wc.hInstance = GetModuleHandle(NULL);
	wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
	wc.lpszClassName = L"CrosshairOverlay";
	if (!RegisterClass(&wc)) {
		MessageBox(NULL, L"RegisterClass failed", L"Error", MB_ICONERROR);
		return 1;
	}

	int screenW = GetSystemMetrics(SM_CXSCREEN);
	int screenH = GetSystemMetrics(SM_CYSCREEN);

	HWND hwnd = CreateWindowEx(
		WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
		L"CrosshairOverlay",
		L"",
		WS_POPUP,
		0, 0, screenW, screenH,
		NULL, NULL, GetModuleHandle(NULL), NULL
	);

	if (!hwnd) {
		MessageBox(NULL, L"CreateWindowEx  failed", L"Error", MB_ICONERROR);
		return 1;
	}

	if (!RegisterHotKey(hwnd, HOTKEY_EXIT, MOD_CONTROL | MOD_SHIFT | MOD_NOREPEAT, 'Q')) {
		MessageBox(hwnd, L"RegisterHotKey failed", L"Error", MB_ICONERROR);
		DestroyWindow(hwnd);
		PostQuitMessage(0);
		return 1;
	}
	SetLayeredWindowAttributes(hwnd, RGB(0, 0, 0), 0, LWA_COLORKEY);
	ShowWindow(hwnd, SW_SHOW);
	UpdateWindow(hwnd);

	MSG msg;
	BOOL ret;
	while ((ret = GetMessage(&msg, NULL, 0, 0)) > 0 ) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
	if (ret < 0) { return 1; }
	return 0;
}