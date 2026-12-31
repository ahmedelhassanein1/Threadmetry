#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <thread>

#include "server/bounded_queue.hpp"
#include "server/queue_types.hpp"

using namespace threadmetry;

TEST(BoundedQueueTest, PushPopMaintainsOrder) {
  BoundedQueue<QueueItem> q(4);
  QueueItem a;
  a.kind = QueueItem::Kind::Telemetry;
  a.telemetry.seq = 1;
  QueueItem b = a;
  b.telemetry.seq = 2;

  ASSERT_TRUE(q.push(a, std::chrono::milliseconds(100)));
  ASSERT_TRUE(q.push(b, std::chrono::milliseconds(100)));

  QueueItem out;
  ASSERT_TRUE(q.pop(out, std::chrono::milliseconds(100)));
  EXPECT_EQ(out.telemetry.seq, 1u);
  ASSERT_TRUE(q.pop(out, std::chrono::milliseconds(100)));
  EXPECT_EQ(out.telemetry.seq, 2u);
}

TEST(BoundedQueueTest, BlocksWhenFull) {
  BoundedQueue<int> q(1);
  ASSERT_TRUE(q.push(1, std::chrono::milliseconds(100)));

  std::atomic<bool> blocked{false};
  std::thread producer([&] {
    blocked = true;
    const bool ok = q.push(2, std::chrono::milliseconds(500));
    EXPECT_TRUE(ok);
  });

  std::this_thread::sleep_for(std::chrono::milliseconds(50));
  EXPECT_TRUE(blocked.load());

  int v = 0;
  ASSERT_TRUE(q.pop(v, std::chrono::milliseconds(100)));
  EXPECT_EQ(v, 1);

  producer.join();
}