#include "EventLoop.hpp"
#include <gtest/gtest.h>
#include <unistd.h>

class EventLoopTest : public ::testing::Test {
protected:
  void SetUp() override {
    ASSERT_EQ(pipe(pipe_fds), 0);
    // Make the read end readable so poll() reports POLLIN.
    ASSERT_EQ(write(pipe_fds[1], "x", 1), 1);
    temp_socket = pipe_fds[0];
  }

  void TearDown() override {
    close(pipe_fds[0]);
    close(pipe_fds[1]);
  }

  int pipe_fds[2];
  int temp_socket;
  EventLoop event_loop;
};

TEST_F(EventLoopTest, PostHandlerWithFd) {
  int callback_count = 0;
  ActionHandler handler_first = ActionHandler([&callback_count] {
    callback_count++;
    return Event::Finish;
  });
  ActionHandler handler_second = ActionHandler([&callback_count] {
    callback_count++;
    return Event::Finish;
  });
  event_loop.post(temp_socket, handler_first);
  event_loop.post(temp_socket, handler_second);
  event_loop.start();

  ASSERT_EQ(callback_count, 1);
}

TEST_F(EventLoopTest, StartExecutesHandlerWhenFdIsReadable) {}

TEST_F(EventLoopTest, StartContinuesWhileHandlerAwaits) {}

TEST_F(EventLoopTest, StartReturnsWhenHandlerFinishes) {}

TEST_F(EventLoopTest, StopRemovesHandlers) {}

TEST_F(EventLoopTest, ThrowsOnError) {}
