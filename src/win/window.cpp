#include "symplasmid/window.hpp"
#include "symplasmid/application.hpp"
#include "symplasmid/event.hpp"
#include "symplasmid/ipc/json.hpp"
#include "symplasmid/windows/utils.hpp"
#include <WebView2.h>
#include <cstdint>
#include <exception>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <vector>
#include <wil/com.h>
#include <windef.h>
#include <winuser.h>
#include <wrl.h>
#include <wrl/event.h>

#include <symplasmid/internal/logging.hpp>

using namespace Microsoft::WRL;

struct ApplicationPlatformData {
  WNDCLASSEXW windowClass = {};
  std::wstring className;
  std::wstring appName;
  HINSTANCE hInstance;
  int nCmdShow;
  ICoreWebView2Environment *environment;
};

namespace symplasmid {
struct Window::PlatformData {
  ICoreWebView2Controller *controller = nullptr;
  ICoreWebView2 *webView = nullptr;
  HWND hWnd;
  std::shared_ptr<ApplicationPlatformData> applicationPlatformData;
  std::wstring title;
  EventRegistrationToken *webReqRecvEventToken;
};

Window::Window(WindowOptions options) {
  options_ = options;
  url_ = options.url;
  platformData_ = std::make_shared<PlatformData>();
  platformData_->title = string_utils::utf8ToWString(options.title);
  platformData_->applicationPlatformData =
      std::reinterpret_pointer_cast<ApplicationPlatformData>(
          Application::getInstance().platformData_);
  HWND hWnd = CreateWindowExW(
      0, platformData_->applicationPlatformData->className.c_str(),
      platformData_->title.c_str(), WS_OVERLAPPEDWINDOW | SW_HIDE,
      options.position.x, options.position.y, options.size.w, options.size.h,
      nullptr, nullptr, platformData_->applicationPlatformData->hInstance,
      this);
  if (!hWnd)
    throw std::runtime_error("Failed to create window.");
  platformData_->hWnd = hWnd;

  auto env = platformData_->applicationPlatformData->environment;
  if (!env) {
    throw std::runtime_error("WebView2 environment is not created.");
  }

  env->CreateCoreWebView2Controller(
      hWnd,
      Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
          [this](HRESULT ctrlResult, ICoreWebView2Controller *controller) {
            if (FAILED(ctrlResult) || !controller)
              return ctrlResult;
            this->platformData_->controller = controller;
            controller->AddRef();
            controller->get_CoreWebView2(&platformData_->webView);
            RECT rc;
            GetClientRect(platformData_->hWnd, &rc);
            platformData_->controller->put_Bounds(rc);
            platformData_->controller->put_IsVisible(true);
            SYMPLASMID_EMIT(ReadyEvent);
            platformData_->webView->AddScriptToExecuteOnDocumentCreated(
                string_utils::utf8ToWString(getPreloadScript()).c_str(),
                Callback<
                    ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler>(
                    [&](HRESULT error, PCWSTR id) -> HRESULT {
                      if (SUCCEEDED(error)) {
                        SYMPLASMID_DEBUG(
                            "[Success] Script added successfully with ID:", id,
                            ";script:", getPreloadScript());
                      }
                      return S_OK;
                    })
                    .Get());
            if (!this->url_.empty())
              navigate(url_);
            platformData_->webView->add_WebMessageReceived(
                Callback<ICoreWebView2WebMessageReceivedEventHandler>(
                    [this](ICoreWebView2 *sender,
                           ICoreWebView2WebMessageReceivedEventArgs *args) {
                      wil::unique_cotaskmem_string messageRaw;
                      RETURN_IF_FAILED(args->get_WebMessageAsJson(&messageRaw));
                      JSONDocument doc{
                          string_utils::wstringToUtf8(messageRaw.get())};
                      auto root = doc.root();
                      std::string s = root["type"].toString();
                      Value error;
                      Value result;
                      if (root["type"].as<std::string>() == "call") {
                        try {
                          result = call(root["name"].as<std::string>(),
                                        root["args"].toVector());
                        } catch (std::exception &e) {
                          error = std::string{e.what()};
                        }
                        JSONDocument doc(
                            R"({"id":0,"retValue":null,"error":null})");
                        doc["id"] = root["id"].as<int64_t>();
                        doc["retValue"] = result;
                        doc["error"] = error;
                        SYMPLASMID_DEBUG(doc.toJson());
                        platformData_->webView->PostWebMessageAsJson(
                            string_utils::utf8ToWString(doc.toJson()).c_str());
                      }
                      return S_OK;
                    })
                    .Get(),
                platformData_->webReqRecvEventToken);
            LPWSTR s;

            GetAvailableCoreWebView2BrowserVersionString(nullptr, &s);
            SYMPLASMID_DEBUG("Window created. WebView2 version:",
                             string_utils::wstringToUtf8(s));
            return S_OK;
          })
          .Get());
};

void Window::show() { ShowWindow(platformData_->hWnd, SW_SHOW); }

void Window::hide() { ShowWindow(platformData_->hWnd, SW_HIDE); }

void Window::maximize() { ShowWindow(platformData_->hWnd, SW_MAXIMIZE); }

void Window::minimize() { ShowWindow(platformData_->hWnd, SW_MINIMIZE); }

void Window::resize(Size size) {
  if (!IsWindow(platformData_->hWnd))
    return;
  SetWindowPos(platformData_->hWnd, nullptr, 0, 0, size.w, size.h,
               SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void Window::move(Pos pos) {
  if (!IsWindow(platformData_->hWnd))
    return;
  SetWindowPos(platformData_->hWnd, nullptr, pos.x, pos.y, 0, 0,
               SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void Window::setRect(Rect rect) {
  if (!IsWindow(platformData_->hWnd))
    return;
  SetWindowPos(platformData_->hWnd, nullptr, rect.x, rect.y, rect.w, rect.h,
               SWP_NOZORDER | SWP_NOACTIVATE);
}

Rect Window::getRect() {
  RECT r{};
  if (IsWindow(platformData_->hWnd))
    GetWindowRect(platformData_->hWnd, &r);
  return Rect{r.left, r.top, r.right - r.left, r.bottom - r.top};
}

void Window::navigate(std::string url) {
  if (platformData_->webView)
    platformData_->webView->Navigate(string_utils::utf8ToWString(url).c_str());
  this->url_ = url;
}

std::string Window::getUrl() { return url_; }

long long Window::getHandle() {
  return reinterpret_cast<long long>(platformData_->hWnd);
}

HRESULT sendViaSharedBuffer(const std::vector<BYTE> &data,
                            ICoreWebView2 *webView,
                            ICoreWebView2Environment *environment) {
  wil::com_ptr<ICoreWebView2Environment12> env12;
  RETURN_IF_FAILED(environment->QueryInterface(IID_PPV_ARGS(&env12)));

  wil::com_ptr<ICoreWebView2SharedBuffer> sharedBuffer;
  RETURN_IF_FAILED(env12->CreateSharedBuffer(data.size(), &sharedBuffer));

  wil::com_ptr<IStream> stream;
  RETURN_IF_FAILED(sharedBuffer->OpenStream(&stream));
  RETURN_IF_FAILED(
      stream->Write(data.data(), static_cast<ULONG>(data.size()), nullptr));

  wil::com_ptr<ICoreWebView2_17> webView17;
  RETURN_IF_FAILED(webView->QueryInterface(IID_PPV_ARGS(&webView17)));

  RETURN_IF_FAILED(webView17->PostSharedBufferToScript(
      sharedBuffer.get(), COREWEBVIEW2_SHARED_BUFFER_ACCESS_READ_ONLY,
      nullptr));
  RETURN_IF_FAILED(sharedBuffer->Close());

  return S_OK;
}

LRESULT Window::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
  switch (msg) {
  case WM_SIZE: {
    if (platformData_->controller) {
      RECT bounds;
      GetClientRect(hWnd, &bounds);
      platformData_->controller->put_Bounds(bounds);
      ResizeEvent resizeEvent{
          {bounds.top - bounds.bottom, bounds.right - bounds.left}};
      emit(resizeEvent);
    }
    break;
  }
  case WM_DESTROY:
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProcW(hWnd, msg, wParam, lParam);
}

std::string Window::toString() {
  return "Window{id=" + std::to_string(id) +
         ",name=" + options_.name.value_or("(unnamed)") +
         ",handle=" + std::to_string(getHandle()) + ")";
}
}; // namespace symplasmid