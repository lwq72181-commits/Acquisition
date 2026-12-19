#include "triggerringbuffer.h"
#include <stdio.h>
#include <string.h>

triggerRingBuffer::triggerRingBuffer()
{
//    m_buffer = new FloatBufferManager();
//    init_buffer(m_buffer);
}

// 初始化缓冲区
void triggerRingBuffer::init_buffer(FloatBufferManager* manager) {
    for (int i = 0; i < GROUP_COUNT; i++) {
        manager->groups[i].write_index = 0;
        manager->groups[i].is_full = 0;
        // 可选：清空数据
        memset(manager->groups[i].data, 0, sizeof(TriggerDateGroup) * GROUP_SIZE);
    }
}

// 向指定组添加一个float
void triggerRingBuffer::add_to_group(FloatBufferManager* manager, int group_id, TriggerDateGroup value) {
    if (group_id < 0 || group_id >= GROUP_COUNT) {
        return;
    }

    FloatGroup* group = &manager->groups[group_id];

    // 写入数据
    group->data[group->write_index].data = value.data;
    group->data[group->write_index].time = value.time;

    // 更新写入位置
    group->write_index++;

    // 检查是否已满
    if (group->write_index >= GROUP_SIZE) {
        group->write_index = 0;   // 回到开头
        group->is_full = 1;       // 标记为已满
    }
}

// 获取指定组的数据（按时间顺序）
void triggerRingBuffer::get_group_data(const FloatBufferManager* manager, int group_id,
                    TriggerDateGroup* output, int* output_size) {
    if (group_id < 0 || group_id >= GROUP_COUNT) {
        *output_size = 0;
        return;
    }

    const FloatGroup* group = &manager->groups[group_id];

    if (!group->is_full) {
        // 未满，直接复制0到write_index-1的数据
        *output_size = group->write_index;
        memcpy(output, group->data, sizeof(TriggerDateGroup) * (*output_size));
    } else {
        // 已满，需要按时间顺序重组
        *output_size = GROUP_SIZE;

        // 从write_index开始（最旧的数据）
        for (int i = 0; i < GROUP_SIZE; i++) {
            int src_index = (group->write_index + i) % GROUP_SIZE;
            output[i].data = group->data[src_index].data;
            output[i].time = group->data[src_index].time;
        }
    }
}

//void triggerRingBuffer::get_last_group_data(const FloatBufferManager* manager, int group_id,
//                    TriggerDateGroup* output) {
//    if (group_id < 0 || group_id >= GROUP_COUNT) {
//        return;
//    }

//    const FloatGroup* group = &manager->groups[group_id];
//    memcpy(output, group->data[group->write_index-1], sizeof(TriggerDateGroup));
//}

// 获取所有组的数据
void triggerRingBuffer::get_all_groups_data(const FloatBufferManager* manager,
                         TriggerDateGroup output[GROUP_COUNT][GROUP_SIZE],
                         int sizes[GROUP_COUNT]) {
    for (int i = 0; i < GROUP_COUNT; i++) {
        get_group_data(manager, i, output[i], &sizes[i]);
    }
}
