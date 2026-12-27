#include <filesystem>
#include <iostream>
#include <symplasmid/symplasmid.hpp>

int main(int argc, char **argv) {
  auto &app = symplasmid::Application::create({
      "example",
      "0.1.0",
  });

  app.on<symplasmid::ReadyEvent>([&](symplasmid::ReadyEvent &) {
    symplasmid::WindowOptions options;
    options.title = "Symplasmid Application";
    options.url = "file:///" +
                  (std::filesystem::path(argv[0]) / "../hello.html").string();
    auto window = app.createWindow(options);
    window->on<symplasmid::ReadyEvent>(
        [window](const symplasmid::ReadyEvent &) mutable { window->show(); });
    window->bind("greet", [&](std::string message) -> std::string {
      std::cout << "Messsage from js: " << message << std::endl;
      return "Hello JavaScript ~";
    });
  });

  app.run();
}