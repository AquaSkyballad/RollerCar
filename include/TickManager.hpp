/*
 * TickManager.h (v2.0)
 * 简单的 Tick 管理器，适用于 Arduino 环境。
 * 特性：
 *  - TICKTIME 宏定义每个 tick 的周期（毫秒）
 *  - 定时任务接口（周期性）
 *  - 延时任务接口（一次性）
 *  - 8 位信号量
 */

#ifndef TICK_MANAGER_H
#define TICK_MANAGER_H

#include <Arduino.h>

#ifndef TICKTIME
  #define TICKTIME 10   // 默认 tick 周期 10ms
#endif

#define MAX_TASKS 8      // 可根据需要调整最大任务数

class TickManager {
public:
    typedef void (*TaskCallback)(void);

private:
    struct Task {
        bool active;
        TaskCallback callback;
        uint16_t step;      // tick 间隔
        uint16_t counter;   // 当前计数
        bool oneShot;       // true 为一次性任务，执行后自动移除
    };

    Task tasks[MAX_TASKS];
    unsigned long lastTick;
    uint32_t tickCount;
    volatile uint8_t _semaphore;

    TickManager() : lastTick(0), tickCount(0), _semaphore(0) {
        for (int i = 0; i < MAX_TASKS; i++) {
            tasks[i].active = false;
            tasks[i].oneShot = false;
        }
    }

public:
    static TickManager& getInstance() {
        static TickManager instance;
        return instance;
    }

    void begin() {
        lastTick = millis();
    }

    void update() {
        unsigned long now = millis();
        if (now - lastTick >= TICKTIME) {
            lastTick = now;
            tickCount++;

            for (int i = 0; i < MAX_TASKS; i++) {
                if (!tasks[i].active) continue;
                tasks[i].counter++;
                if (tasks[i].counter >= tasks[i].step) {
                    tasks[i].counter = 0;
                    if (tasks[i].callback) {
                        tasks[i].callback();
                    }
                    // 一次性任务执行后立即停用
                    if (tasks[i].oneShot) {
                        tasks[i].active = false;
                    }
                }
            }
        }
    }

    // 注册周期性任务
    int addTask(TaskCallback callback, uint16_t step) {
        if (step == 0) return -1;
        for (int i = 0; i < MAX_TASKS; i++) {
            if (!tasks[i].active) {
                tasks[i].active = true;
                tasks[i].callback = callback;
                tasks[i].step = step;
                tasks[i].counter = 0;
                tasks[i].oneShot = false;   // 周期性任务
                return i;
            }
        }
        return -1;
    }

    // 注册延时执行的一次性任务
    // delayTicks：延迟多少个 tick 后执行（>=1）
    int addDelayedTask(TaskCallback callback, uint16_t delayTicks) {
        if (delayTicks == 0) return -1;
        int id = addTask(callback, delayTicks);
        if (id >= 0) {
            tasks[id].oneShot = true;    // 标记为一次性
        }
        return id;
    }

    // 移除任务（对周期性和一次性任务均有效）
    void removeTask(int taskId) {
        if (taskId >= 0 && taskId < MAX_TASKS) {
            tasks[taskId].active = false;
        }
    }

    // ---------- 8 位信号量操作 ----------
    void semaphoreSet(uint8_t mask)   { _semaphore |= mask; }
    void semaphoreClear(uint8_t mask) { _semaphore &= ~mask; }
    uint8_t semaphoreGet() const      { return _semaphore; }
    bool semaphoreCheck(uint8_t mask) const { return (_semaphore & mask) == mask; }
    uint32_t getTickCount() const     { return tickCount; }
};

#define TickMgr TickManager::getInstance()

#endif