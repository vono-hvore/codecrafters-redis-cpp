#pragma once
#include <functional>
#include <map>
#include <optional>

enum class Event {
  Await,
  Finish,
};

class ActionHandler {
public:
  ActionHandler(std::function<Event()> task);
  Event execute();

private:
  std::function<Event()> _task;
};

class EventLoop {
public:
  void post(int fd, ActionHandler);
  void start();
  void stop();

private:
  std::map<int, std::optional<ActionHandler>> _handlers;
  bool _running = false;
};
