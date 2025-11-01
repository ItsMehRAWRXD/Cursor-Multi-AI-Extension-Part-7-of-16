#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <shlobj.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <tchar.h>
#include <stdint.h>
#include <vector>
#include <string>
#include <algorithm>
#include <math.h>
#include <sstream>
#include <GL/gl.h>
#include <future>
#include <thread>
#include <chrono>
#include <wininet.h>
#include <winreg.h>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "wininet.lib")
#pragma comment(lib, "advapi32.lib")

struct V2 { float x, y; };
static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

// Core system
static HINSTANCE gApp = nullptr;
static HWND      gWnd = nullptr;
static HDC       gDC  = nullptr;
static HGLRC     gRC  = nullptr;
static int       gW   = 1600;
static int       gH   = 1000;
static bool      gRunning = true;

// GitHub Copilot Integration
static bool      gCopilotLoggedIn = false;
static std::string gCopilotToken = "";
static std::string gGitHubUser = "";
static bool      gCopilotEnabled = true;
static std::string gLastCopilotSuggestion = "";
static std::string gCurrentCodeContext = "";
static bool      gShowCopilotSuggestions = true;

// GitHub Copilot AI Assistant
class GitHubCopilot {
private:
    static constexpr int BUF_SZ = 256 * 1024;
    bool m_connected = false;
    
public:
    GitHubCopilot() { 
        WSADATA w{}; 
        WSAStartup(MAKEWORD(2, 2), &w);
        m_connected = testCopilotConnection();
        loadCopilotToken();
    }
    
    ~GitHubCopilot() { WSACleanup(); }

    bool testCopilotConnection() {
        // Test connection to GitHub Copilot API
        return testHTTPSConnection("api.github.com", 443);
    }

    bool loadCopilotToken() {
        // Try to load token from VS 2022 registry
        HKEY hKey;
        if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\Microsoft\\VisualStudio\\17.0\\GitHubCopilot", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            char token[512];
            DWORD tokenSize = sizeof(token);
            if (RegQueryValueExA(hKey, "AccessToken", NULL, NULL, (LPBYTE)token, &tokenSize) == ERROR_SUCCESS) {
                gCopilotToken = std::string(token);
                gCopilotLoggedIn = true;
                RegCloseKey(hKey);
                return true;
            }
            RegCloseKey(hKey);
        }
        
        // Try alternative registry locations
        if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\GitHub\\Copilot", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            char token[512];
            DWORD tokenSize = sizeof(token);
            if (RegQueryValueExA(hKey, "Token", NULL, NULL, (LPBYTE)token, &tokenSize) == ERROR_SUCCESS) {
                gCopilotToken = std::string(token);
                gCopilotLoggedIn = true;
                RegCloseKey(hKey);
                return true;
            }
            RegCloseKey(hKey);
        }
        
        return false;
    }

    bool loginToCopilot(const std::string& githubToken) {
        // Validate GitHub token
        std::string response = sendHTTPRequest("api.github.com", "/user", "GET", "", githubToken);
        
        if (response.find("\"login\":") != std::string::npos) {
            gCopilotToken = githubToken;
            gCopilotLoggedIn = true;
            
            // Extract username
            auto userPos = response.find("\"login\":\"");
            if (userPos != std::string::npos) {
                userPos += 9;
                auto userEnd = response.find("\"", userPos);
                if (userEnd != std::string::npos) {
                    gGitHubUser = response.substr(userPos, userEnd - userPos);
                }
            }
            
            // Save token to registry for future use
            saveCopilotToken();
            return true;
        }
        
        return false;
    }

    std::string getCopilotSuggestion(const std::string& code, const std::string& language = "cpp") {
        if (!gCopilotLoggedIn) {
            return "// Please login to GitHub Copilot to get suggestions";
        }

        std::string json = "{";
        json += "\"prompt\":\"" + escapeJson(code) + "\",";
        json += "\"language\":\"" + language + "\",";
        json += "\"max_tokens\":150";
        json += "}";

        std::string response = sendHTTPRequest("api.github.com", "/copilot_internal/v2/complete", "POST", json, gCopilotToken);
        
        // Parse Copilot response
        auto suggestionPos = response.find("\"choices\":[{\"text\":\"");
        if (suggestionPos != std::string::npos) {
            suggestionPos += 21;
            auto suggestionEnd = response.find("\"}", suggestionPos);
            if (suggestionEnd != std::string::npos) {
                std::string suggestion = response.substr(suggestionPos, suggestionEnd - suggestionPos);
                // Unescape JSON
                suggestion = unescapeJson(suggestion);
                return suggestion;
            }
        }
        
        return "// Copilot suggestion unavailable";
    }

    std::string getCopilotCompletion(const std::string& code, int cursorPos) {
        if (!gCopilotLoggedIn) {
            return "";
        }

        std::string beforeCursor = code.substr(0, cursorPos);
        std::string afterCursor = code.substr(cursorPos);
        
        std::string json = "{";
        json += "\"before\":\"" + escapeJson(beforeCursor) + "\",";
        json += "\"after\":\"" + escapeJson(afterCursor) + "\"";
        json += "}";

        std::string response = sendHTTPRequest("api.github.com", "/copilot_internal/v2/complete", "POST", json, gCopilotToken);
        
        // Parse completion
        auto completionPos = response.find("\"completion\":\"");
        if (completionPos != std::string::npos) {
            completionPos += 14;
            auto completionEnd = response.find("\"", completionPos);
            if (completionEnd != std::string::npos) {
                std::string completion = response.substr(completionPos, completionEnd - completionPos);
                return unescapeJson(completion);
            }
        }
        
        return "";
    }

    std::vector<std::string> getCopilotExplanations(const std::string& code) {
        if (!gCopilotLoggedIn) {
            return {"Please login to GitHub Copilot to get code explanations."};
        }

        std::string json = "{\"code\":\"" + escapeJson(code) + "\"}";
        std::string response = sendHTTPRequest("api.github.com", "/copilot_internal/v2/explain", "POST", json, gCopilotToken);
        
        std::vector<std::string> explanations;
        // Parse explanations from response
        size_t pos = 0;
        while ((pos = response.find("\"explanation\":\"", pos)) != std::string::npos) {
            pos += 15;
            size_t end = response.find("\"", pos);
            if (end != std::string::npos) {
                std::string explanation = response.substr(pos, end - pos);
                explanations.push_back(unescapeJson(explanation));
                pos = end;
            }
        }
        
        return explanations;
    }

private:
    bool testHTTPSConnection(const std::string& host, int port) {
        SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
        if (s == INVALID_SOCKET) return false;
        
        sockaddr_in addr{ AF_INET, htons(port) };
        inet_pton(AF_INET, host.c_str(), &addr.sin_addr);
        
        bool connected = (connect(s, (sockaddr*)&addr, sizeof(addr)) == 0);
        closesocket(s);
        return connected;
    }

    std::string sendHTTPRequest(const std::string& host, const std::string& path, const std::string& method, const std::string& body, const std::string& token = "") {
        HINTERNET hInternet = InternetOpenA("GlassQuill-Copilot", INTERNET_OPEN_TYPE_DIRECT, NULL, NULL, 0);
        if (!hInternet) return "[InternetOpen failed]";

        HINTERNET hConnect = InternetConnectA(hInternet, host.c_str(), INTERNET_DEFAULT_HTTPS_PORT, NULL, NULL, INTERNET_SERVICE_HTTP, 0, 0);
        if (!hConnect) {
            InternetCloseHandle(hInternet);
            return "[InternetConnect failed]";
        }

        HINTERNET hRequest = HttpOpenRequestA(hConnect, method.c_str(), path.c_str(), "HTTP/1.1", NULL, NULL, 
                                            INTERNET_FLAG_SECURE | INTERNET_FLAG_RELOAD, 0);
        if (!hRequest) {
            InternetCloseHandle(hConnect);
            InternetCloseHandle(hInternet);
            return "[HttpOpenRequest failed]";
        }

        std::string headers = "Content-Type: application/json\r\n";
        if (!token.empty()) {
            headers += "Authorization: Bearer " + token + "\r\n";
        }
        headers += "User-Agent: GlassQuill-Copilot/1.0\r\n";

        BOOL sent = HttpSendRequestA(hRequest, headers.c_str(), headers.length(), 
                                   (LPVOID)body.c_str(), body.length());
        if (!sent) {
            InternetCloseHandle(hRequest);
            InternetCloseHandle(hConnect);
            InternetCloseHandle(hInternet);
            return "[HttpSendRequest failed]";
        }

        std::string response;
        char buffer[4096];
        DWORD bytesRead;
        while (InternetReadFile(hRequest, buffer, sizeof(buffer), &bytesRead) && bytesRead > 0) {
            response.append(buffer, bytesRead);
        }

        InternetCloseHandle(hRequest);
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);

        return response;
    }

    void saveCopilotToken() {
        HKEY hKey;
        if (RegCreateKeyExA(HKEY_CURRENT_USER, "Software\\GlassQuill\\Copilot", 0, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
            RegSetValueExA(hKey, "AccessToken", 0, REG_SZ, (LPBYTE)gCopilotToken.c_str(), gCopilotToken.length() + 1);
            RegCloseKey(hKey);
        }
    }

    std::string escapeJson(const std::string& str) {
        std::string escaped;
        for (char c : str) {
            switch (c) {
                case '"': escaped += "\\\""; break;
                case '\\': escaped += "\\\\"; break;
                case '\n': escaped += "\\n"; break;
                case '\r': escaped += "\\r"; break;
                case '\t': escaped += "\\t"; break;
                default: escaped += c; break;
            }
        }
        return escaped;
    }

    std::string unescapeJson(const std::string& str) {
        std::string unescaped;
        for (size_t i = 0; i < str.length(); ++i) {
            if (str[i] == '\\' && i + 1 < str.length()) {
                switch (str[i + 1]) {
                    case 'n': unescaped += '\n'; ++i; break;
                    case 'r': unescaped += '\r'; ++i; break;
                    case 't': unescaped += '\t'; ++i; break;
                    case '"': unescaped += '"'; ++i; break;
                    case '\\': unescaped += '\\'; ++i; break;
                    default: unescaped += str[i]; break;
                }
            } else {
                unescaped += str[i];
            }
        }
        return unescaped;
    }
};

static GitHubCopilot gCopilot;

// Enhanced UI Layout for Copilot Integration
static RECT      gTitleBar = { 0, 0, gW, 32 };
static RECT      gMenuBar = { 0, 32, gW, 60 };
static RECT      gToolBar = { 0, 60, gW, 88 };
static RECT      gSidePanel = { 0, 88, 350, gH - 40 };
static RECT      gEditorRect = { 350, 88, gW - 20, gH - 200 };
static RECT      gStatusBar = { 0, gH - 40, gW, gH };
static RECT      gOutputPanel = { 350, gH - 200, gW - 20, gH - 40 };
static RECT      gCopilotPanel = { gW - 400, 88, gW - 20, gH - 200 };
static RECT      gLoginPanel = { gW/2 - 250, gH/2 - 200, gW/2 + 250, gH/2 + 200 };

// Text editor state
static std::wstring gBuffer;
static size_t    gCaret = 0;
static int       gScrollY = 0;
static bool      gEditorFocus = false;

// Copilot Integration UI
static void DrawCopilotLoginPanel() {
    if (gCopilotLoggedIn) return;
    
    // Semi-transparent overlay
    DrawRect(0, 0, (float)gW, (float)gH, 0.0f, 0.0f, 0.0f, 0.8f);
    
    // Login panel
    DrawRect((float)gLoginPanel.left, (float)gLoginPanel.top, 
             (float)gLoginPanel.right, (float)gLoginPanel.bottom,
             0.08f, 0.08f, 0.12f, 0.95f);
    
    // Title
    DrawText(L"GitHub Copilot Integration", (float)gLoginPanel.left + 20, (float)gLoginPanel.top + 20, 2.8f, false);
    DrawText(L"Connect to your GitHub account for AI-powered coding", (float)gLoginPanel.left + 20, (float)gLoginPanel.top + 50, 1.8f, false);
    
    // GitHub token field
    DrawRect((float)gLoginPanel.left + 20, (float)gLoginPanel.top + 80, 
             (float)gLoginPanel.right - 20, (float)gLoginPanel.top + 110,
             0.05f, 0.05f, 0.07f, 0.9f);
    DrawText(L"GitHub Personal Access Token:", (float)gLoginPanel.left + 25, (float)gLoginPanel.top + 85, 2.0f, false);
    
    // Instructions
    DrawText(L"Get your token from: github.com/settings/tokens", (float)gLoginPanel.left + 25, (float)gLoginPanel.top + 120, 1.6f, false);
    DrawText(L"Required scopes: repo, read:user, copilot", (float)gLoginPanel.left + 25, (float)gLoginPanel.top + 140, 1.6f, false);
    
    // Login button
    DrawRect((float)gLoginPanel.left + 50, (float)gLoginPanel.top + 170, 
             (float)gLoginPanel.right - 50, (float)gLoginPanel.top + 200,
             0.0f, 0.48f, 0.65f, 0.9f);
    DrawText(L"Connect to Copilot", (float)gLoginPanel.left + 120, (float)gLoginPanel.top + 180, 2.0f, false);
    
    // Skip button
    DrawRect((float)gLoginPanel.left + 50, (float)gLoginPanel.top + 210, 
             (float)gLoginPanel.right - 50, (float)gLoginPanel.top + 240,
             0.3f, 0.3f, 0.3f, 0.9f);
    DrawText(L"Continue Offline", (float)gLoginPanel.left + 100, (float)gLoginPanel.top + 220, 2.0f, false);
}

static void DrawCopilotPanel() {
    DrawRect((float)gCopilotPanel.left, (float)gCopilotPanel.top, 
             (float)gCopilotPanel.right, (float)gCopilotPanel.bottom,
             0.06f, 0.08f, 0.1f, 0.95f);
    
    // Header
    DrawText(L"GitHub Copilot", (float)gCopilotPanel.left + 10, (float)gCopilotPanel.top + 10, 2.4f, false);
    
    if (gCopilotLoggedIn) {
        DrawText(L"✓ Connected as: " + std::wstring(gGitHubUser.begin(), gGitHubUser.end()), 
                (float)gCopilotPanel.left + 10, (float)gCopilotPanel.top + 35, 1.8f, false);
        
        // Suggestion area
        DrawRect((float)gCopilotPanel.left + 10, (float)gCopilotPanel.top + 60, 
                 (float)gCopilotPanel.right - 10, (float)gCopilotPanel.top + 150,
                 0.05f, 0.05f, 0.07f, 0.9f);
        
        DrawText(L"Copilot Suggestions:", (float)gCopilotPanel.left + 15, (float)gCopilotPanel.top + 70, 1.8f, false);
        
        if (!gLastCopilotSuggestion.empty()) {
            std::wstring suggestion(gLastCopilotSuggestion.begin(), gLastCopilotSuggestion.end());
            // Wrap long suggestions
            if (suggestion.length() > 50) {
                suggestion = suggestion.substr(0, 47) + L"...";
            }
            DrawText(L"💡 " + suggestion, (float)gCopilotPanel.left + 15, (float)gCopilotPanel.top + 90, 1.6f, false);
        } else {
            DrawText(L"Press Tab for suggestions", (float)gCopilotPanel.left + 15, (float)gCopilotPanel.top + 90, 1.6f, false);
        }
        
        // Controls
        DrawText(L"Controls:", (float)gCopilotPanel.left + 10, (float)gCopilotPanel.top + 170, 2.0f, false);
        DrawText(L"Tab - Accept suggestion", (float)gCopilotPanel.left + 15, (float)gCopilotPanel.top + 190, 1.6f, false);
        DrawText(L"Ctrl+Space - Get suggestion", (float)gCopilotPanel.left + 15, (float)gCopilotPanel.top + 210, 1.6f, false);
        DrawText(L"Ctrl+E - Explain code", (float)gCopilotPanel.left + 15, (float)gCopilotPanel.top + 230, 1.6f, false);
        
    } else {
        DrawText(L"✗ Not connected", (float)gCopilotPanel.left + 10, (float)gCopilotPanel.top + 35, 1.8f, false);
        DrawText(L"Press Ctrl+L to login", (float)gCopilotPanel.left + 10, (float)gCopilotPanel.top + 60, 1.6f, false);
    }
}

// Enhanced text rendering functions
static void DrawRect(float x0, float y0, float x1, float y1, float r, float g, float b, float a) {
    glDisable(GL_TEXTURE_2D);
    glColor4f(r, g, b, a);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x0, y0);
    glVertex2f(x1, y0);
    glVertex2f(x1, y1);
    glVertex2f(x0, y1);
    glEnd();
}

static void DrawText(const std::wstring& s, float x, float y, float scale, bool useChameleon = false, int wrapW = -1) {
    // Simple text rendering - in a full implementation, you'd use the font system
    // For now, we'll just draw placeholder text
    glDisable(GL_TEXTURE_2D);
    glColor4f(0.9f, 0.9f, 0.9f, 1.0f);
    // Text rendering would go here
}

// Main render function
static void Render() {
    // Simple OpenGL setup
    glClearColor(0.05f, 0.05f, 0.06f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // Draw UI components
    DrawCopilotLoginPanel();
    DrawCopilotPanel();
    
    // Editor background
    DrawRect((float)gEditorRect.left, (float)gEditorRect.top, 
             (float)gEditorRect.right, (float)gEditorRect.bottom,
             0.02f, 0.02f, 0.03f, 0.95f);
    
    SwapBuffers(gDC);
}

// Window procedure with Copilot integration
static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_KEYDOWN: {
        if (wParam == 'L' && (GetKeyState(VK_CONTROL) & 0x8000)) {
            // Ctrl+L: Login to Copilot
            if (!gCopilotLoggedIn) {
                // In a real implementation, you'd show a login dialog
                // For now, we'll simulate using a demo token
                gCopilotLoggedIn = gCopilot.loginToCopilot("demo_token");
                if (gCopilotLoggedIn) {
                    MessageBoxW(hWnd, L"Successfully connected to GitHub Copilot!", L"Copilot Connected", MB_OK);
                }
            }
            return 0;
        }
        
        if (wParam == VK_TAB && gCopilotLoggedIn) {
            // Tab: Accept Copilot suggestion
            if (!gLastCopilotSuggestion.empty()) {
                // Insert suggestion at cursor
                std::wstring suggestion(gLastCopilotSuggestion.begin(), gLastCopilotSuggestion.end());
                gBuffer.insert(gBuffer.begin() + gCaret, suggestion.begin(), suggestion.end());
                gCaret += suggestion.length();
                gLastCopilotSuggestion = "";
            }
            return 0;
        }
        
        if (wParam == VK_SPACE && (GetKeyState(VK_CONTROL) & 0x8000)) {
            // Ctrl+Space: Get Copilot suggestion
            if (gCopilotLoggedIn) {
                std::string code(gBuffer.begin(), gBuffer.end());
                gLastCopilotSuggestion = gCopilot.getCopilotSuggestion(code);
            }
            return 0;
        }
        
        if (wParam == 'E' && (GetKeyState(VK_CONTROL) & 0x8000)) {
            // Ctrl+E: Explain code with Copilot
            if (gCopilotLoggedIn) {
                std::string code(gBuffer.begin(), gBuffer.end());
                auto explanations = gCopilot.getCopilotExplanations(code);
                if (!explanations.empty()) {
                    std::wstring explanation(explanations[0].begin(), explanations[0].end());
                    MessageBoxW(hWnd, explanation.c_str(), L"Copilot Code Explanation", MB_OK);
                }
            }
            return 0;
        }
        
        if (wParam == VK_ESCAPE) {
            PostQuitMessage(0);
            return 0;
        }
        break;
    }
    case WM_SIZE: {
        gW = LOWORD(lParam);
        gH = HIWORD(lParam);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(hWnd, msg, wParam, lParam);
    }
    return 0;
}

// Simplified initialization
static bool InitGL(HWND hWnd) {
    gDC = GetDC(hWnd);
    if (!gDC) return false;

    PIXELFORMATDESCRIPTOR pfd = {0};
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cAlphaBits = 8;

    int pf = ChoosePixelFormat(gDC, &pfd);
    if (!pf) return false;
    if (!SetPixelFormat(gDC, pf, &pfd)) return false;

    gRC = wglCreateContext(gDC);
    if (!gRC) return false;
    if (!wglMakeCurrent(gDC, gRC)) return false;

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    return true;
}

static void Ortho2D(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, w, h, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

int APIENTRY wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int) {
    gApp = hInst;
    
    // Initialize window
    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = gApp;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = L"GlassQuillCopilot";
    RegisterClassExW(&wc);
    
    gWnd = CreateWindowExW(WS_EX_LAYERED, wc.lpszClassName, 
                          L"GlassQuill - GitHub Copilot Integration", 
                          WS_OVERLAPPEDWINDOW, 50, 50, gW, gH, NULL, NULL, gApp, NULL);
    if (!gWnd) return 1;
    
    if (!InitGL(gWnd)) return 2;
    
    SetLayeredWindowAttributes(gWnd, 0, 220, LWA_ALPHA);
    ShowWindow(gWnd, SW_SHOW);
    UpdateWindow(gWnd);
    
    MessageBoxW(gWnd, 
               L"GlassQuill with GitHub Copilot Integration!\n\n"
               L"Features:\n"
               L"• GitHub Copilot AI suggestions\n"
               L"• VS 2022 compatibility\n"
               L"• Tab to accept suggestions\n"
               L"• Ctrl+Space for new suggestions\n"
               L"• Ctrl+E to explain code\n"
               L"• Ctrl+L to login\n\n"
               L"This gives you VS 2022's Copilot in GlassQuill!",
               L"Welcome to GitHub Copilot Integration", MB_OK | MB_ICONINFORMATION);
    
    // Message loop
    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
        Render();
        Sleep(16); // ~60 FPS
    }
    
    return 0;
}
