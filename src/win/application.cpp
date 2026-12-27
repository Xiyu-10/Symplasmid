#include "symplasmid/application.hpp"
#include "WebView2.h"
#include "symplasmid/windows/utils.hpp"
#include <memory>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include <winuser.h>
#include <wrl.h>

using namespace Microsoft::WRL;

std::shared_ptr<symplasmid::Application> applicationInstance = nullptr;

namespace symplasmid {
struct Application::PlatformData {
  WNDCLASSEXW windowClass = {};
  std::wstring className;
  std::wstring appName;
  HINSTANCE hInstance;
  int nCmdShow;
  ICoreWebView2Environment *environment;
};

Application &Application::create(ApplicationOptions options) {
  if (!applicationInstance)
    applicationInstance =
        std::shared_ptr<Application>(new Application(options));
  return *applicationInstance;
}

Application &Application::getInstance() {
  if (!applicationInstance)
    throw std::runtime_error("Application is not initialized.");
  return *applicationInstance;
}

Application::Application(ApplicationOptions options)
    : options_(options), platformData_(std::make_shared<PlatformData>()) {
  platformData_->className = string_utils::utf8ToWString(options_.name);
  platformData_->appName = string_utils::utf8ToWString(options_.name);
  platformData_->hInstance = GetModuleHandleW(NULL);

  STARTUPINFO si = {sizeof(si)};
  GetStartupInfo(&si);
  platformData_->nCmdShow =
      (si.dwFlags & STARTF_USESHOWWINDOW) ? si.wShowWindow : SW_SHOWDEFAULT;

  if (AttachConsole(ATTACH_PARENT_PROCESS)) {
    FILE *fp;
    freopen_s(&fp, "CONOUT$", "w", stdout);
    freopen_s(&fp, "CONOUT$", "w", stderr);
  }

  WNDCLASSEXW &wc = platformData_->windowClass;
  wc.cbSize = sizeof(WNDCLASSEX);
  wc.style = CS_HREDRAW | CS_VREDRAW;
  wc.lpfnWndProc = WndProc;
  wc.hInstance = platformData_->hInstance;
  wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
  wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
  wc.lpszClassName = platformData_->className.c_str();
  RegisterClassExW(&platformData_->windowClass);

  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

  CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
}

std::unordered_map<int, std::shared_ptr<Window>>
Application::getAllWindows() const {
  return windows_;
}

std::shared_ptr<Window> Application::getWindowByName(std::string name) {
  return windows_[windowsByName_[name]];
}

std::shared_ptr<Window> Application::createWindow(WindowOptions options) {
  int id = nextWindowId++;
  auto window = windows_[id] = std::shared_ptr<Window>(new Window(options));
  window->id = id;
  if (options.name.has_value()) {
    windowsByName_[options.name.value()] = id;
  }
  return window;
};

LRESULT CALLBACK Application::WndProc(HWND hWnd, UINT msg, WPARAM wParam,
                                      LPARAM lParam) {
  Window *pThis = nullptr;

  if (msg == WM_NCCREATE) {
    CREATESTRUCT *pCreate = reinterpret_cast<CREATESTRUCT *>(lParam);
    pThis = reinterpret_cast<Window *>(pCreate->lpCreateParams);
    SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));
  } else {
    pThis = reinterpret_cast<Window *>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));
  }

  if (pThis) {
    return pThis->WndProc(hWnd, msg, wParam, lParam);
  }
  return DefWindowProcW(hWnd, msg, wParam, lParam);
}

void Application::run() {
  CreateCoreWebView2EnvironmentWithOptions(
      nullptr, nullptr, nullptr,
      Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
          [this](HRESULT envResult, ICoreWebView2Environment *env) -> HRESULT {
            if (FAILED(envResult) || !env)
              return envResult;
            platformData_->environment = env;
            SYMPLASMID_EMIT(ReadyEvent);
            return S_OK;
          })
          .Get());
  MSG msg;
  while (GetMessageW(&msg, nullptr, 0, 0)) {
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
  SYMPLASMID_EMIT(QuitEvent);
}
}; // namespace symplasmid