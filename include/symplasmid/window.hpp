#pragma once

#include "event.hpp"
#include "export.hpp"
#include "ipc/ipc.hpp"
#include "math.hpp"
#include "symplasmid/ipc/json.hpp"
#include <Windows.h>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <winuser.h>

namespace symplasmid {
struct WindowOptions {
  Size size = {800, 600};
#ifdef _WIN32
  Pos position = {CW_USEDEFAULT, CW_USEDEFAULT};
#else
  Pos position;
#endif
  std::string title = "Window";
  std::string icon = "";
  std::string url = "";
  std::optional<std::string> name = std::nullopt;
};

/**
 * @brief A window.
 */
class SYMPLASMID_EXPORT Window : public EventEmitter, public Registry {
  friend class Application;

private:
  WindowOptions options_;
  struct PlatformData;
  std::shared_ptr<PlatformData> platformData_ = nullptr;
  std::unordered_map<
      std::string,
      std::vector<std::function<void(const std::shared_ptr<Value> &)>>>
      messageHandlers_;

  std::string url_;
  Window(WindowOptions);
  std::unique_ptr<std::mutex> mutex_ = std::make_unique<std::mutex>();

public:
  int id;

  /**
   * @brief Shows the window.
   *
   */
  void show();

  void hide();

  bool isVisible();

  void minimize();

  void maximize();

  bool isMaximized();

  bool isMinimized();

  void setTitle(std::string title);

  std::string getTitle();

  void enable();

  void disable();

  bool isEnabled();

  void setEnabled(bool enabled);

  void resize(Size size);

  void move(Pos pos);

  void setRect(Rect rect);

  Rect getRect();

  void destroy();

  bool isDestroyed();

  void close();

  long long getHandle();

  void navigate(std::string url);

  std::string getUrl();

  void executeJavaScript(std::string script);

#ifdef _WIN32
  LRESULT WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
#endif

private:
  std::string toString();
};

struct ResizeEvent {
  Size size;
};
} // namespace symplasmid