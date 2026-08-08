#pragma once

#include <condition_variable>
#include <deque>
#include <mutex>
#include <optional>

// Простая потокобезопасная очередь для передачи данных
// между потоком ввода и потоком записи в журнал.
template <typename T>
class SafeQueue {
public:
    void push(T value) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            queue_.push_back(std::move(value));
        }
        cv_.notify_one();
    }

    // Сигнал остановки: разбудить читающий поток без добавления элемента.
    void requestStop() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stopRequested_ = true;
        }
        cv_.notify_one();
    }

    // Блокируется до появления элемента или сигнала остановки.
    // Возвращает std::nullopt, если была запрошена остановка и очередь пуста.
    std::optional<T> pop() {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait(lock, [this] { return !queue_.empty() || stopRequested_; });

        if (queue_.empty()) {
            return std::nullopt;
        }

        T value = std::move(queue_.front());
        queue_.pop_front();
        return value;
    }

private:
    std::deque<T> queue_;
    std::mutex mutex_;
    std::condition_variable cv_;
    bool stopRequested_ = false;
};
