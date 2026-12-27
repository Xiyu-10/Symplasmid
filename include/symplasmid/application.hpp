#pragma once

#include "event.hpp"
#include "export.hpp"
#include "window.hpp"
#include <limits>
#include <memory>
#include <string>
#include <unordered_map>

namespace symplasmid {

struct ApplicationOptions {
  std::string name;
  std::string version;
  std::string icon;
  std::string userDataFolder;
};
/**
 * @brief The Application class.
 *
 */
class SYMPLASMID_EXPORT Application : public EventEmitter {
  friend class Window;

private:
  Application(ApplicationOptions options);

  struct PlatformData;
  std::shared_ptr<PlatformData> platformData_;

  ApplicationOptions options_;
  std::unordered_map<int, std::shared_ptr<Window>> windows_;
  std::unordered_map<std::string, int> windowsByName_;

  int nextWindowId = std::numeric_limits<int>().min();

public:
  /**
   * @brief Gets the instance object
   *
   * @return Application&
   */
  static Application &getInstance();
  /**
   * @brief Creates an application. If the application is already created, it
   * will return the instance of current application.
   *
   * @param options
   * @return Application&
   */
  static Application &create(ApplicationOptions options);

  /**
   * @brief Gets all windows
   *
   * @return std::unordered_map<int, Window *>
   */
  std::unordered_map<int, std::shared_ptr<Window>> getAllWindows() const;

  /**
   * @brief Gets a window by name
   *
   * @return std::shared_ptr<Window>
   */
  std::shared_ptr<Window> getWindowByName(std::string);

  std::shared_ptr<Window> createWindow(WindowOptions options);

  /**
   * @brief Quits the application.
   *
   */
  void quit();

  /**
   * @brief Runs the application.
   *
   */
  void run();

  Event<ReadyEvent> ready{*this};

private:
#ifdef _WIN32
  static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam,
                                  LPARAM lParam);
#endif
};

struct QuitEvent {};
struct AllWindowClosedEvent {};
} // namespace symplasmid