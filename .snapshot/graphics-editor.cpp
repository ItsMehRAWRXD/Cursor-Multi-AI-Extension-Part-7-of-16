#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>
#include <string>
#include <vector>

#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")

class GraphicsTextEditor {
private:
    HWND hwnd;
    ID2D1Factory* d2dFactory;
    ID2D1HwndRenderTarget* renderTarget;
    IDWriteFactory* writeFactory;
    IDWriteTextFormat* textFormat;
    ID2D1SolidColorBrush* textBrush;
    ID2D1SolidColorBrush* bgBrush;
    
    std::vector<std::wstring> lines;
    int cursorX = 0, cursorY = 0;
    
public:
    bool Initialize(HWND window) {
        hwnd = window;
        
        // Create D2D factory
        D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &d2dFactory);
        
        // Create render target
        RECT rc;
        GetClientRect(hwnd, &rc);
        D2D1_SIZE_U size = D2D1::SizeU(rc.right, rc.bottom);
        
        d2dFactory->CreateHwndRenderTarget(
            D2D1::RenderTargetProperties(),
            D2D1::HwndRenderTargetProperties(hwnd, size),
            &renderTarget
        );
        
        // Create DirectWrite factory
        DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(writeFactory), 
                           reinterpret_cast<IUnknown**>(&writeFactory));
        
        // Create text format
        writeFactory->CreateTextFormat(L"Consolas", NULL, DWRITE_FONT_WEIGHT_NORMAL,
                                     DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                     16.0f, L"", &textFormat);
        
        // Create brushes
        renderTarget->CreateSolidColorBrush(D2D1::ColorF(0.8f, 0.8f, 0.8f), &textBrush);
        renderTarget->CreateSolidColorBrush(D2D1::ColorF(0.1f, 0.1f, 0.1f), &bgBrush);
        
        lines.push_back(L"");
        return true;
    }
    
    void Render() {
        renderTarget->BeginDraw();
        renderTarget->Clear(D2D1::ColorF(0.1f, 0.1f, 0.1f));
        
        // Draw text lines
        for (size_t i = 0; i < lines.size(); i++) {
            D2D1_RECT_F rect = D2D1::RectF(10, i * 20 + 10, 800, (i + 1) * 20 + 10);
            renderTarget->DrawText(lines[i].c_str(), lines[i].length(), 
                                 textFormat, rect, textBrush);
        }
        
        // Draw cursor
        float cursorPosX = 10 + cursorX * 9.6f;
        float cursorPosY = cursorY * 20 + 10;
        D2D1_RECT_F cursor = D2D1::RectF(cursorPosX, cursorPosY, cursorPosX + 2, cursorPosY + 18);
        renderTarget->FillRectangle(cursor, textBrush);
        
        renderTarget->EndDraw();
    }
    
    void OnChar(wchar_t ch) {
        if (ch == L'\r' || ch == L'\n') {
            std::wstring remaining = lines[cursorY].substr(cursorX);
            lines[cursorY] = lines[cursorY].substr(0, cursorX);
            lines.insert(lines.begin() + cursorY + 1, remaining);
            cursorY++;
            cursorX = 0;
        } else if (ch == L'\b') {
            if (cursorX > 0) {
                lines[cursorY].erase(cursorX - 1, 1);
                cursorX--;
            } else if (cursorY > 0) {
                cursorX = lines[cursorY - 1].length();
                lines[cursorY - 1] += lines[cursorY];
                lines.erase(lines.begin() + cursorY);
                cursorY--;
            }
        } else if (ch >= 32) {
            lines[cursorY].insert(cursorX, 1, ch);
            cursorX++;
        }
        InvalidateRect(hwnd, NULL, FALSE);
    }
    
    void OnKey(int key) {
        switch (key) {
            case VK_LEFT: if (cursorX > 0) cursorX--; break;
            case VK_RIGHT: if (cursorX < lines[cursorY].length()) cursorX++; break;
            case VK_UP: if (cursorY > 0) { cursorY--; cursorX = min(cursorX, (int)lines[cursorY].length()); } break;
            case VK_DOWN: if (cursorY < lines.size() - 1) { cursorY++; cursorX = min(cursorX, (int)lines[cursorY].length()); } break;
        }
        InvalidateRect(hwnd, NULL, FALSE);
    }
};

GraphicsTextEditor editor;

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CREATE: editor.Initialize(hwnd); return 0;
        case WM_PAINT: editor.Render(); ValidateRect(hwnd, NULL); return 0;
        case WM_CHAR: editor.OnChar((wchar_t)wParam); return 0;
        case WM_KEYDOWN: editor.OnKey(wParam); return 0;
        case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASS wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"GraphicsTextEditor";
    wc.hCursor = LoadCursor(NULL, IDC_IBEAM);
    
    RegisterClass(&wc);
    
    HWND hwnd = CreateWindowEx(0, L"GraphicsTextEditor", L"Text Editor",
                              WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                              900, 600, NULL, NULL, hInstance, NULL);
    
    ShowWindow(hwnd, nCmdShow);
    
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    return 0;
}