#include "EventLoop.hpp"
#include <cerrno>
#include <format>
#include <optional>
#include <poll.h>
#include <stdexcept>
#include <string.h>
#include <vector>

Event start_loop(std::map<int, std::optional<ActionHandler>> &handlers);
void poll_error_handler(int);

ActionHandler::ActionHandler(std::function<Event()> task) { _task = task; }

Event ActionHandler::execute() { return _task(); }

void EventLoop::post(int fd, ActionHandler handler) {
  if (_handlers.contains(fd))
    return;
  _handlers.insert(std::make_pair(fd, handler));
}

void EventLoop::start() {
  _running = true;
  while (_running) {
    switch (start_loop(_handlers)) {
    case Event::Finish:
      _running = false;
      break;
    case Event::Await:
      break;
    }
  }
}

void EventLoop::stop() { _running = false; }

Event start_loop(std::map<int, std::optional<ActionHandler>> &handlers) {
  if (handlers.empty())
    return Event::Finish;

  std::vector<struct pollfd> pollfd_array;
  pollfd_array.reserve(handlers.size());
  for (auto [fd, _] : handlers)
    pollfd_array.push_back({
        .fd = fd,
        .events = POLLIN,
    });
  poll_error_handler(poll(pollfd_array.data(), pollfd_array.size(), -1));
  for (const auto &pollfd : pollfd_array) {
    if (pollfd.revents & POLLIN)
      if (auto some = handlers[pollfd.fd])
        switch (some->execute()) {
        case Event::Finish:
          handlers.erase(pollfd.fd);
          break;
        case Event::Await:
          break;
        }
  }

  return Event::Await;
}

void poll_error_handler(int error) {
  switch (error) {
  case 0: {
    std::string msg = "poll returns 0 though no timeout requested";
    throw std::runtime_error(msg);
  }
  case -1: {
    std::string msg = std::format("poll error ({},{})", errno, strerror(errno));
    throw std::runtime_error(msg);
  }
  default:
    break;
  };
}
