#ifndef TRIGGERRINGBUFFER_H
#define TRIGGERRINGBUFFER_H

#define GROUP_COUNT 24
#define GROUP_SIZE 20

typedef struct
{
    float data;
    int  time;
}TriggerDateGroup;

// 数据结构定义
typedef struct {
    TriggerDateGroup data[GROUP_SIZE];  // 每组20个float
    int write_index;         // 写入位置
    int is_full;             // 是否已满标志
} FloatGroup;

typedef struct {
    FloatGroup groups[GROUP_COUNT];  // 24组数据
} FloatBufferManager;

class triggerRingBuffer
{
public:
    triggerRingBuffer();
public:
    void init_buffer(FloatBufferManager* manager);
    void add_to_group(FloatBufferManager* manager, int group_id, TriggerDateGroup value);
    void get_group_data(const FloatBufferManager* manager, int group_id,
                        TriggerDateGroup* output, int* output_size);
    void get_all_groups_data(const FloatBufferManager* manager,
                             TriggerDateGroup output[GROUP_COUNT][GROUP_SIZE],
                             int sizes[GROUP_COUNT]);
};

#endif // TRIGGERRINGBUFFER_H
