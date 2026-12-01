//
// The MIT License (MIT)
//
// Copyright 2026 shaobing contributors
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
//

#include <gtest/gtest.h>

#include "comm/lidar_imu_data_queue.h"

TEST(ImuQueue, PreservesSensorMetadataAndMeasurements)
{
  livox_ros::LidarImuDataQueue queue;
  for (const auto slot : {3, 71, 200}) {
    livox_ros::ImuData input{};
    input.slot = slot;
    input.handle = 17;
    input.time_stamp = 123456;
    input.gyro_x = 0.5f;
    queue.Push(&input);
    livox_ros::ImuData output{};
    ASSERT_TRUE(queue.Pop(output));
    EXPECT_EQ(output.slot, slot);
    EXPECT_EQ(output.handle, 17u);
    EXPECT_EQ(output.time_stamp, 123456u);
    EXPECT_FLOAT_EQ(output.gyro_x, 0.5f);
    EXPECT_TRUE(queue.Empty());
  }
}
